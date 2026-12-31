#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <sys/stat.h>

/* Baseline probe: deliberately does not call syscall 500 or libjbc. */
int main(void)
{
    const char *canary = "/data/GoldHEN/plugins/.gh_probe_canary";
    const char *report = "/data/gh_probe_plain.txt";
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

    FILE *out = fopen(report, "w");
    if (out) {
        fprintf(out, "probe=plain\ncanary=%s\nopen_fd=%d\nopen_errno=%d (%s)\nread_n=%ld\nread_errno=%d (%s)\ndata=%s\n",
                canary, fd, open_errno, strerror(open_errno), (long)n,
                read_errno, strerror(read_errno), n > 0 ? data : "");
        fclose(out);
    }
    printf("GH-PROBE plain: fd=%d errno=%d; report=%s\n", fd, open_errno, report);
    return 0;
}
