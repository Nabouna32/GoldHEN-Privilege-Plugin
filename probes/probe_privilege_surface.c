#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/sysctl.h>
#include <unistd.h>
#include <netinet/in.h>

#ifndef PROBE_NAME
#error "PROBE_NAME must identify the probe variant"
#endif
#ifndef PROBE_BUILD_ID
#define PROBE_BUILD_ID "unknown"
#endif
#ifndef PROBE_TREE_STATE
#define PROBE_TREE_STATE "unknown"
#endif
#ifndef PROBE_REPORT_PATH
#error "PROBE_REPORT_PATH must name the report"
#endif
#ifndef PROBE_FALLBACK_REPORT_PATH
#error "PROBE_FALLBACK_REPORT_PATH must name the fallback report"
#endif

struct sysctl_case {
    const char *name;
};

static const struct sysctl_case sysctls[] = {
    { "kern.ostype" },
    { "kern.osrelease" },
    { "hw.ncpu" },
    { "hw.pagesize" }
};

static const char *const device_nodes[] = {
    "/dev/sflash0",
    "/dev/sflash1",
    "/dev/sflash2",
    "/dev/uhid0",
    "/dev/uhid1",
    "/dev/icc"
};

static FILE *open_report(char *actual_path, size_t actual_size)
{
    char preferred[256], fallback[256];
    snprintf(preferred, sizeof(preferred), "%s_%d.txt", PROBE_REPORT_PATH, (int)getpid());
    snprintf(fallback, sizeof(fallback), "%s_%d.txt", PROBE_FALLBACK_REPORT_PATH, (int)getpid());
    FILE *out = fopen(preferred, "w");
    if (out != NULL) {
        snprintf(actual_path, actual_size, "%s", preferred);
        return out;
    }
    int first_errno = errno;
    out = fopen(fallback, "w");
    if (out != NULL) {
        snprintf(actual_path, actual_size, "%s", fallback);
        return out;
    }
    snprintf(actual_path, actual_size, "stdout");
    fprintf(stdout, "report_open preferred_errno=%d fallback_errno=%d\n", first_errno, errno);
    return stdout;
}

static void test_sysctl_reads(FILE *out)
{
    for (size_t i = 0; i < sizeof(sysctls) / sizeof(sysctls[0]); ++i) {
        unsigned char value[128];
        size_t length = sizeof(value);
        errno = 0;
        int rc = sysctlbyname(sysctls[i].name, value, &length, NULL, 0);
        int saved_errno = errno;
        fprintf(out, "sysctl name=%s rc=%d errno=%d returned_length=%lu value_logged=no\n",
                sysctls[i].name, rc, saved_errno, (unsigned long)length);
    }
}

static void test_socket_open_close(FILE *out, int domain, int protocol, const char *name)
{
    errno = 0;
    int fd = socket(domain, SOCK_RAW, protocol);
    int saved_errno = errno;
    fprintf(out, "raw_socket kind=%s socket_rc=%d errno=%d\n", name, fd < 0 ? -1 : 0, saved_errno);
    if (fd >= 0) {
        errno = 0;
        int close_rc = close(fd);
        int close_errno = errno;
        fprintf(out, "raw_socket_close kind=%s rc=%d errno=%d\n", name, close_rc, close_errno);
    }
}

static void test_executable_mappings(FILE *out)
{
    const size_t length = 4096;
    errno = 0;
    void *rwx = mmap(NULL, length, PROT_READ | PROT_WRITE | PROT_EXEC,
                     MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    int rwx_errno = errno;
    fprintf(out, "mmap_rwx rc=%d errno=%d\n", rwx == MAP_FAILED ? -1 : 0, rwx_errno);
    if (rwx != MAP_FAILED) {
        errno = 0;
        int rc = munmap(rwx, length);
        int saved_errno = errno;
        fprintf(out, "munmap_rwx rc=%d errno=%d\n", rc, saved_errno);
    }

    errno = 0;
    void *rw = mmap(NULL, length, PROT_READ | PROT_WRITE,
                    MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    int map_errno = errno;
    fprintf(out, "mmap_rw rc=%d errno=%d\n", rw == MAP_FAILED ? -1 : 0, map_errno);
    if (rw != MAP_FAILED) {
        errno = 0;
        int rc = mprotect(rw, length, PROT_READ | PROT_EXEC);
        int saved_errno = errno;
        fprintf(out, "mprotect_rw_to_rx rc=%d errno=%d code_written=no code_executed=no\n", rc, saved_errno);
        errno = 0;
        int unmap_rc = munmap(rw, length);
        int unmap_errno = errno;
        fprintf(out, "munmap_rw_to_rx rc=%d errno=%d\n", unmap_rc, unmap_errno);
    }
}

static void test_device_open_close(FILE *out)
{
    for (size_t i = 0; i < sizeof(device_nodes) / sizeof(device_nodes[0]); ++i) {
        errno = 0;
        int fd = open(device_nodes[i], O_RDONLY | O_NONBLOCK);
        int saved_errno = errno;
        fprintf(out, "device_open path=%s rc=%d errno=%d content_read=no ioctl_called=no\n",
                device_nodes[i], fd < 0 ? -1 : 0, saved_errno);
        if (fd >= 0) {
            errno = 0;
            int close_rc = close(fd);
            int close_errno = errno;
            fprintf(out, "device_close path=%s rc=%d errno=%d\n", device_nodes[i], close_rc, close_errno);
        }
    }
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
    while (fgets(buffer, sizeof(buffer), out) != NULL) fputs(buffer, stdout);
    fflush(stdout);
    fclose(out);
}

int main(void)
{
    char actual_path[256];
    FILE *out = open_report(actual_path, sizeof(actual_path));
    fprintf(out, "probe=%s version=01.08 build=%s tree=%s pid=%d\nreport_path=%s\n",
            PROBE_NAME, PROBE_BUILD_ID, PROBE_TREE_STATE, (int)getpid(), actual_path);
    test_sysctl_reads(out);
    test_socket_open_close(out, AF_INET, IPPROTO_ICMP, "icmp");
    test_socket_open_close(out, AF_ROUTE, 0, "route");
    test_executable_mappings(out);
    test_device_open_close(out);
    copy_report_to_stdout(out);
    printf("GH-PROBE %s: report complete at %s\n", PROBE_NAME, actual_path);
    fflush(stdout);
    return 0;
}
