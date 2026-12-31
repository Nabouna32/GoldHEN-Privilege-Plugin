#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/sysctl.h>
#include <sys/types.h>
#include <unistd.h>

#ifndef PROBE_NAME
#error "PROBE_NAME must identify the PS4-Kit startup variant"
#endif
#ifndef PROBE_REPORT_PATH
#error "PROBE_REPORT_PATH must name the probe report"
#endif

typedef int (*temperature_fn)(int *temperature);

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
    FILE *out = fopen(PROBE_REPORT_PATH, "w");
    if (out == NULL) {
        printf("GH-PROBE %s: report open failed errno=%d (%s)\n",
               PROBE_NAME, errno, strerror(errno));
        return 1;
    }

    fprintf(out, "probe=%s\nuid=%u euid=%u gid=%u egid=%u\n",
            PROBE_NAME, (unsigned)getuid(), (unsigned)geteuid(),
            (unsigned)getgid(), (unsigned)getegid());

    const char *paths[] = {
        "/app0", "/savedata0", "/data", "/mnt", "/mnt/sandbox/pfsmnt",
        "/user", "/user/app", "/system_data", "/system_data/priv/mms/app.db",
        "/dev"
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

    report_sysctl(out, "kern.osrelease");
    report_sysctl(out, "hw.ncpu");
    report_jit_permission(out);

    /* Flush file and path evidence before the one-shot sensor calls. */
    fflush(out);
    report_temperature(out, "cpu_temperature", "sceKernelGetCpuTemperature", -1);
    report_temperature(out, "soc_temperature_0", "sceKernelGetSocSensorTemperature", 0);
    fclose(out);

    printf("GH-PROBE %s: uid=%u euid=%u; see %s\n",
           PROBE_NAME, (unsigned)getuid(), (unsigned)geteuid(), PROBE_REPORT_PATH);
    return 0;
}
