#include <arpa/inet.h>
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/sysctl.h>
#include <sys/types.h>
#include <unistd.h>

#ifndef PROBE_NAME
#error "PROBE_NAME must identify the PS4-Kit startup variant"
#endif
#ifndef PROBE_REPORT_PATH
#error "PROBE_REPORT_PATH must name the preferred report path"
#endif
#ifndef PROBE_FALLBACK_REPORT_PATH
#error "PROBE_FALLBACK_REPORT_PATH must name the sandbox-writable report path"
#endif

#define SBI_GET_CPU_TEMPERATURE 0x4004A501UL
#define SBI_GET_SOC_TEMPERATURE 0xC008A502UL
#define MAX_SOC_SENSOR_IDS 16

typedef int (*temperature_fn)(int *temperature);
typedef struct {
    int32_t sensor_id;
    int32_t temperature;
} soc_temperature_request;

static FILE *open_report(char *actual_path, size_t actual_path_size)
{
    FILE *out = fopen(PROBE_REPORT_PATH, "w");
    if (out != NULL) {
        snprintf(actual_path, actual_path_size, "%s", PROBE_REPORT_PATH);
        return out;
    }

    int preferred_errno = errno;
    out = fopen(PROBE_FALLBACK_REPORT_PATH, "w");
    if (out != NULL) {
        snprintf(actual_path, actual_path_size, "%s", PROBE_FALLBACK_REPORT_PATH);
        return out;
    }

    snprintf(actual_path, actual_path_size, "stdout");
    fprintf(stdout, "report_open preferred=%s errno=%d fallback=%s errno=%d\n",
            PROBE_REPORT_PATH, preferred_errno, PROBE_FALLBACK_REPORT_PATH, errno);
    return stdout;
}

static void report_path(FILE *out, const char *path)
{
    struct stat st;
    errno = 0;
    int rc = stat(path, &st);
    int saved_errno = errno;
    fprintf(out, "stat path=%s rc=%d errno=%d (%s)", path, rc, saved_errno,
            strerror(saved_errno));
    if (rc == 0)
        fprintf(out, " type=%s mode=%04o size=%lld",
                S_ISDIR(st.st_mode) ? "dir" : S_ISREG(st.st_mode) ? "file" : "other",
                (unsigned)(st.st_mode & 07777), (long long)st.st_size);
    fputc('\n', out);

    if (rc != 0 || !S_ISDIR(st.st_mode))
        return;

    errno = 0;
    DIR *dir = opendir(path);
    saved_errno = errno;
    if (dir == NULL) {
        fprintf(out, "opendir path=%s rc=-1 errno=%d (%s)\n",
                path, saved_errno, strerror(saved_errno));
        return;
    }

    unsigned entries = 0;
    errno = 0;
    while (readdir(dir) != NULL)
        ++entries;
    int read_errno = errno;
    closedir(dir);
    fprintf(out, "readdir path=%s entries=%u errno=%d (%s)\n",
            path, entries, read_errno, strerror(read_errno));
}

static void report_device(FILE *out, const char *path)
{
    struct stat st;
    errno = 0;
    int stat_rc = stat(path, &st);
    int stat_errno = errno;
    errno = 0;
    int access_rc = access(path, R_OK);
    int access_errno = errno;
    errno = 0;
    int fd = open(path, O_RDONLY | O_NONBLOCK);
    int open_errno = errno;
    fprintf(out,
            "device path=%s stat_rc=%d stat_errno=%d access_rc=%d access_errno=%d open_fd=%d open_errno=%d\n",
            path, stat_rc, stat_errno, access_rc, access_errno, fd, open_errno);
    if (fd >= 0)
        close(fd);
}

static void report_usb_file(FILE *out, const char *path)
{
    errno = 0;
    int fd = open(path, O_RDONLY);
    int saved_errno = errno;
    fprintf(out, "usb_canary path=%s fd=%d errno=%d (%s)", path, fd,
            saved_errno, strerror(saved_errno));
    if (fd < 0) {
        fputc('\n', out);
        return;
    }

    char data[64] = {0};
    errno = 0;
    ssize_t count = read(fd, data, sizeof(data) - 1);
    int read_errno = errno;
    close(fd);
    fprintf(out, " read=%ld read_errno=%d (%s) data=", (long)count,
            read_errno, strerror(read_errno));
    if (count > 0) {
        for (ssize_t i = 0; i < count; ++i) {
            unsigned char ch = (unsigned char)data[i];
            fputc(ch >= 32 && ch < 127 ? ch : '.', out);
        }
    }
    fputc('\n', out);
}

static void report_temperature(FILE *out, const char *name, const char *symbol_name,
                               int sensor_id)
{
    static const char *modules[] = {
        "libkernel.sprx", "libkernel_web.sprx", "libkernel_sys.sprx"
    };
    void *symbol = dlsym(RTLD_DEFAULT, symbol_name);
    void *module_handle = NULL;
    const char *resolved_from = symbol ? "RTLD_DEFAULT" : NULL;

    for (size_t i = 0; symbol == NULL && i < sizeof(modules) / sizeof(modules[0]); ++i) {
        void *handle = dlopen(modules[i], RTLD_LAZY);
        if (handle == NULL)
            continue;
        symbol = dlsym(handle, symbol_name);
        if (symbol != NULL) {
            module_handle = handle;
            resolved_from = modules[i];
        } else {
            dlclose(handle);
        }
    }

    if (symbol == NULL) {
        fprintf(out, "%s symbol=missing\n", name);
        return;
    }

    int value = -1;
    errno = 0;
    int rc = sensor_id < 0
        ? ((temperature_fn)symbol)(&value)
        : ((int (*)(int, int *))symbol)(sensor_id, &value);
    int saved_errno = errno;
    fprintf(out, "%s symbol=found module=%s rc=%d errno=%d (%s) celsius=%d\n",
            name, resolved_from, rc, saved_errno, strerror(saved_errno), value);
    if (module_handle != NULL)
        dlclose(module_handle);
}

static void report_sbi_temperatures(FILE *out)
{
    errno = 0;
    int fd = open("/dev/sbi", O_RDONLY | O_NONBLOCK);
    int open_errno = errno;
    fprintf(out, "sbi open_fd=%d errno=%d (%s)\n", fd, open_errno, strerror(open_errno));
    if (fd < 0)
        return;

    int cpu_celsius = -1;
    errno = 0;
    int cpu_rc = ioctl(fd, SBI_GET_CPU_TEMPERATURE, &cpu_celsius);
    int cpu_errno = errno;
    fprintf(out, "sbi_cpu ioctl=0x%08lx rc=%d errno=%d (%s) celsius=%d\n",
            SBI_GET_CPU_TEMPERATURE, cpu_rc, cpu_errno, strerror(cpu_errno), cpu_celsius);

    for (int sensor_id = 0; sensor_id < MAX_SOC_SENSOR_IDS; ++sensor_id) {
        soc_temperature_request request = {sensor_id, -1};
        errno = 0;
        int rc = ioctl(fd, SBI_GET_SOC_TEMPERATURE, &request);
        int saved_errno = errno;
        fprintf(out, "sbi_soc ioctl=0x%08lx sensor_id=%d rc=%d errno=%d (%s) celsius=%d\n",
                SBI_GET_SOC_TEMPERATURE, sensor_id, rc, saved_errno,
                strerror(saved_errno), request.temperature);
    }
    close(fd);
}

static void report_sysctl_int(FILE *out, const char *name)
{
    int value = -1;
    size_t size = sizeof(value);
    errno = 0;
    int rc = sysctlbyname(name, &value, &size, NULL, 0);
    int saved_errno = errno;
    fprintf(out, "sysctl name=%s type=int rc=%d errno=%d (%s) value=%d size=%lu\n",
            name, rc, saved_errno, strerror(saved_errno), value, (unsigned long)size);
}

static void report_interfaces(FILE *out)
{
    struct ifaddrs *interfaces = NULL;
    errno = 0;
    int rc = getifaddrs(&interfaces);
    int saved_errno = errno;
    fprintf(out, "network getifaddrs_rc=%d errno=%d (%s)\n",
            rc, saved_errno, strerror(saved_errno));
    if (rc != 0)
        return;

    for (struct ifaddrs *it = interfaces; it != NULL; it = it->ifa_next) {
        if (it->ifa_addr == NULL)
            continue;
        int family = it->ifa_addr->sa_family;
        if (family == AF_INET || family == AF_INET6)
            fprintf(out, "interface name=%s family=%s flags=0x%x\n",
                    it->ifa_name ? it->ifa_name : "(null)",
                    family == AF_INET ? "inet" : "inet6", it->ifa_flags);
    }
    freeifaddrs(interfaces);
}

static void report_low_port_bind(FILE *out, uint16_t port)
{
    errno = 0;
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    int socket_errno = errno;
    if (fd < 0) {
        fprintf(out, "tcp_bind port=%u socket_fd=-1 errno=%d (%s)\n",
                (unsigned)port, socket_errno, strerror(socket_errno));
        return;
    }

    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_len = sizeof(address);
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    errno = 0;
    int rc = bind(fd, (struct sockaddr *)&address, sizeof(address));
    int saved_errno = errno;
    fprintf(out, "tcp_bind port=%u rc=%d errno=%d (%s)\n",
            (unsigned)port, rc, saved_errno, strerror(saved_errno));
    close(fd);
}

static void report_multicast_join(FILE *out, const char *group, uint16_t port)
{
    errno = 0;
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    int socket_errno = errno;
    if (fd < 0) {
        fprintf(out, "multicast group=%s port=%u socket_fd=-1 errno=%d (%s)\n",
                group, (unsigned)port, socket_errno, strerror(socket_errno));
        return;
    }
    int reuse = 1;
    errno = 0;
    int reuse_rc = setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
    int reuse_errno = errno;

    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_len = sizeof(address);
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    errno = 0;
    int bind_rc = bind(fd, (struct sockaddr *)&address, sizeof(address));
    int bind_errno = errno;

    struct ip_mreq membership;
    memset(&membership, 0, sizeof(membership));
    membership.imr_multiaddr.s_addr = inet_addr(group);
    membership.imr_interface.s_addr = htonl(INADDR_ANY);
    errno = 0;
    int join_rc = setsockopt(fd, IPPROTO_IP, IP_ADD_MEMBERSHIP,
                             &membership, sizeof(membership));
    int join_errno = errno;
    fprintf(out, "multicast group=%s port=%u reuse_rc=%d reuse_errno=%d bind_rc=%d bind_errno=%d join_rc=%d join_errno=%d (%s) received=no sent=no\n",
            group, (unsigned)port, reuse_rc, reuse_errno, bind_rc, bind_errno,
            join_rc, join_errno, strerror(join_errno));
    close(fd);
}

static void report_raw_icmp_socket(FILE *out)
{
    errno = 0;
    int fd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
    int saved_errno = errno;
    fprintf(out, "raw_icmp socket_fd=%d errno=%d (%s) sent=no\n",
            fd, saved_errno, strerror(saved_errno));
    if (fd >= 0)
        close(fd);
}

static void copy_report_to_stdout(FILE *out)
{
    if (out == stdout) {
        fflush(stdout);
        return;
    }
    fflush(out);
    rewind(out);
    char buffer[512];
    while (fgets(buffer, sizeof(buffer), out) != NULL)
        fputs(buffer, stdout);
    fflush(stdout);
    fclose(out);
}

static void report_sysctl(FILE *out, const char *name)
{
    char value[64] = {0};
    size_t size = sizeof(value) - 1;
    errno = 0;
    int rc = sysctlbyname(name, value, &size, NULL, 0);
    int saved_errno = errno;
    if (rc == 0 && size < sizeof(value))
        value[size] = '\0';
    fprintf(out, "sysctl name=%s rc=%d errno=%d (%s) value=%s\n",
            name, rc, saved_errno, strerror(saved_errno), rc == 0 ? value : "");
}

static void report_jit_permission(FILE *out)
{
    long page_size = sysconf(_SC_PAGESIZE);
    if (page_size <= 0) {
        fprintf(out, "jit page_size=%ld skipped=invalid_page_size\n", page_size);
        return;
    }

    errno = 0;
    void *memory = mmap(NULL, (size_t)page_size, PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    int map_errno = errno;
    if (memory == MAP_FAILED) {
        fprintf(out, "jit mmap_rw=failed errno=%d (%s)\n",
                map_errno, strerror(map_errno));
        return;
    }

    errno = 0;
    int protect_rc = mprotect(memory, (size_t)page_size, PROT_READ | PROT_EXEC);
    int protect_errno = errno;
    fprintf(out, "jit mmap_rw=ok mprotect_rx_rc=%d errno=%d (%s) executed=no\n",
            protect_rc, protect_errno, strerror(protect_errno));
    munmap(memory, (size_t)page_size);
}

int main(void)
{
    char actual_report_path[256];
    FILE *out = open_report(actual_report_path, sizeof(actual_report_path));
    fprintf(out, "probe=%s\nuid=%u euid=%u gid=%u egid=%u pid=%d\n",
            PROBE_NAME, (unsigned)getuid(), (unsigned)geteuid(),
            (unsigned)getgid(), (unsigned)getegid(), (int)getpid());
    fprintf(out, "report_path=%s\n", actual_report_path);

    const char *paths[] = {
        "/app0", "/savedata0", "/data", "/mnt", "/mnt/sandbox/pfsmnt",
        "/user", "/user/app", "/system_data", "/system_data/priv/mms/app.db",
        "/system", "/system_ex", "/dev"
    };
    for (size_t i = 0; i < sizeof(paths) / sizeof(paths[0]); ++i)
        report_path(out, paths[i]);

    for (unsigned i = 0; i < 8; ++i) {
        char path[32];
        snprintf(path, sizeof(path), "/mnt/usb%u", i);
        report_path(out, path);
    }
    report_usb_file(out, "/mnt/usb0/probe_result_normal.txt");

    const char *devices[] = {
        "/dev/sbi", "/dev/icc_fan", "/dev/icc", "/dev/cd0",
        "/dev/da0", "/dev/ada0"
    };
    for (size_t i = 0; i < sizeof(devices) / sizeof(devices[0]); ++i)
        report_device(out, devices[i]);

    report_sysctl(out, "kern.ostype");
    report_sysctl(out, "kern.osrelease");
    report_sysctl_int(out, "hw.ncpu");
    report_interfaces(out);
    report_low_port_bind(out, 80);
    report_multicast_join(out, "224.0.0.251", 5353);
    report_multicast_join(out, "239.255.255.250", 1900);
    report_raw_icmp_socket(out);

    report_temperature(out, "cpu_temperature_symbol",
                       "sceKernelGetCpuTemperature", -1);
    report_temperature(out, "soc_temperature_symbol_0",
                       "sceKernelGetSocSensorTemperature", 0);
    report_sbi_temperatures(out);
    report_jit_permission(out);

    copy_report_to_stdout(out);
    printf("GH-PROBE %s: report complete at %s\n",
           PROBE_NAME, actual_report_path);
    fflush(stdout);
    return 0;
}
