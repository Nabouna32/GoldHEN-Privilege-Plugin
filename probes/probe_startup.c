#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#ifndef PROBE_NAME
#error "PROBE_NAME must identify the PS4-Kit startup variant"
#endif

#ifndef PROBE_REPORT_PATH
#error "PROBE_REPORT_PATH must name the probe report"
#endif

int main(void)
{
    const char *canary = "/data/GoldHEN/plugins/.gh_probe_canary";
    errno = 0;
    int fd = open(canary, O_RDONLY);
    int open_errno = errno;
    char data[64] = {0};
    ssize_t n = -1;
    int read_errno = 0;
    if (fd >= 0) {
        errno = 0;
        n = read(fd, data, sizeof(data) - 1);
        read_errno = errno;
        close(fd);
    }

    FILE *out = fopen(PROBE_REPORT_PATH, "w");
    if (out) {
        fprintf(out,
                "probe=%s\ncanary=%s\nopen_fd=%d\nopen_errno=%d (%s)\n"
                "read_n=%ld\nread_errno=%d (%s)\ndata=%s\n",
                PROBE_NAME, canary, fd, open_errno, strerror(open_errno),
                (long)n, read_errno, strerror(read_errno), n > 0 ? data : "");
        fclose(out);
    }
    printf("GH-PROBE %s: fd=%d errno=%d; report=%s\n",
           PROBE_NAME, fd, open_errno, PROBE_REPORT_PATH);
    return 0;
}
