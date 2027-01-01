#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#ifndef PROBE_NAME
#error "PROBE_NAME must identify the probe variant"
#endif
#ifndef PROBE_BUILD_ID
#define PROBE_BUILD_ID "unknown"
#endif
#ifndef PROBE_TREE_STATE
#define PROBE_TREE_STATE "unknown"
#endif
#ifndef PROBE_MODULE_PATH
#error "PROBE_MODULE_PATH must name the packaged witness module"
#endif
#ifndef PROBE_REPORT_PATH
#error "PROBE_REPORT_PATH must name the report"
#endif
#ifndef PROBE_FALLBACK_REPORT_PATH
#error "PROBE_FALLBACK_REPORT_PATH must name the fallback report"
#endif
extern uint32_t sceKernelLoadStartModule(const char *, size_t, const void *, uint32_t, void *, void *);
extern int32_t sceKernelDlsym(int32_t, const char *, void **);

static FILE *open_report(char *actual_path, size_t actual_size)
{
    char preferred[256], fallback[256];
    snprintf(preferred, sizeof(preferred), "%s_%d.txt", PROBE_REPORT_PATH, (int)getpid());
    snprintf(fallback, sizeof(fallback), "%s_%d.txt", PROBE_FALLBACK_REPORT_PATH, (int)getpid());
    FILE *out = fopen(preferred, "w");
    if (out != NULL) { snprintf(actual_path, actual_size, "%s", preferred); return out; }
    int first_errno = errno;
    out = fopen(fallback, "w");
    if (out != NULL) { snprintf(actual_path, actual_size, "%s", fallback); return out; }
    snprintf(actual_path, actual_size, "stdout");
    fprintf(stdout, "report_open preferred_errno=%d fallback_errno=%d\n", first_errno, errno);
    return stdout;
}
static void test_bind(FILE *out, int type, const char *transport, uint16_t port)
{
    int fd = socket(AF_INET, type, 0), socket_errno = errno;
    if (fd < 0) { fprintf(out, "bind transport=%s port=%u socket_rc=-1 errno=%d\n", transport, port, socket_errno); return; }
    struct sockaddr_in local; memset(&local, 0, sizeof(local));
    local.sin_len = sizeof(local); local.sin_family = AF_INET; local.sin_port = htons(port);
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    errno = 0; int rc = bind(fd, (struct sockaddr *)&local, sizeof(local)); int saved_errno = errno;
    fprintf(out, "bind transport=%s port=%u rc=%d errno=%d\n", transport, port, rc, saved_errno);
    close(fd);
}
static void test_da0_first_sector(FILE *out)
{
    unsigned char sector[512]; int fd = open("/dev/da0", O_RDONLY | O_NONBLOCK), open_errno = errno;
    if (fd < 0) { fprintf(out, "da0_sector0 open_rc=-1 errno=%d\n", open_errno); return; }
    errno = 0; ssize_t count = pread(fd, sector, sizeof(sector), 0); int read_errno = errno;
    int mbr = count == (ssize_t)sizeof(sector) && sector[510] == 0x55 && sector[511] == 0xaa;
    fprintf(out, "da0_sector0 read_bytes=%ld errno=%d mbr_signature=%s content_logged=no\n", (long)count, read_errno, mbr ? "yes" : "no");
    close(fd);
}
static void test_dynamic_module(FILE *out)
{
    errno = 0;
    uint32_t result = sceKernelLoadStartModule(PROBE_MODULE_PATH, 0, NULL, 0, NULL, NULL);
    int load_errno = errno;
    fprintf(out, "module_load path=%s result=0x%08x errno=%d\n", PROBE_MODULE_PATH, result, load_errno);
    if ((int32_t)result < 0) return;
    void *address = NULL;
    errno = 0;
    int32_t dlsym_rc = sceKernelDlsym((int32_t)result, "gh_probe_witness_marker", &address);
    int dlsym_errno = errno;
    uint32_t marker = 0;
    if (dlsym_rc == 0 && address != NULL) {
        uint32_t (*get_marker)(void) = (uint32_t (*)(void))address;
        marker = get_marker();
    }
    fprintf(out, "module_symbol name=gh_probe_witness_marker dlsym_rc=%d errno=%d address_present=%s value=0x%08x\n",
            dlsym_rc, dlsym_errno, address != NULL ? "yes" : "no", marker);
}
static void copy_report_to_stdout(FILE *out)
{
    if (out == stdout) { fflush(stdout); return; }
    fflush(out); rewind(out); char buffer[512];
    while (fgets(buffer, sizeof(buffer), out) != NULL) fputs(buffer, stdout);
    fflush(stdout); fclose(out);
}
int main(void)
{
    char actual_path[256]; FILE *out = open_report(actual_path, sizeof(actual_path));
    fprintf(out, "probe=%s version=01.07 build=%s tree=%s\nuid=%u euid=%u gid=%u egid=%u pid=%d\nreport_path=%s\n",
            PROBE_NAME, PROBE_BUILD_ID, PROBE_TREE_STATE,
            (unsigned)getuid(), (unsigned)geteuid(),
            (unsigned)getgid(), (unsigned)getegid(), (int)getpid(), actual_path);
    test_bind(out, SOCK_STREAM, "tcp", 53); test_bind(out, SOCK_DGRAM, "udp", 53);
    test_bind(out, SOCK_STREAM, "tcp", 443); test_bind(out, SOCK_DGRAM, "udp", 443);
    test_da0_first_sector(out); test_dynamic_module(out);
    copy_report_to_stdout(out);
    printf("GH-PROBE %s: report complete at %s\n", PROBE_NAME, actual_path); fflush(stdout); return 0;
}
