/*
 * probe_plain.c — diagnostic homebrew probe.
 * Intentionally does NOT call syscall 500 or libjbc.
 * Build/link this source as a minimal OpenOrbis homebrew app.
 */
#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

int main(void)
{
    const char *path = "/data/GoldHEN/plugins/.gh_probe_canary";
    errno = 0;
    int fd = open(path, O_RDONLY);
    int saved_errno = errno;

    printf("GH-PROBE plain\n");
    printf("canary=%s\n", path);
    printf("open_fd=%d errno=%d (%s)\n", fd, saved_errno, strerror(saved_errno));

    if (fd >= 0) {
        char buf[32] = {0};
        ssize_t n = read(fd, buf, sizeof(buf) - 1);
        printf("read=%ld data=%s\n", (long)n, n > 0 ? buf : "");
        close(fd);
    }
    printf("Interpretation: compare plugin OFF vs ON; this path must be prepared deliberately.\n");
    return 0;
}
