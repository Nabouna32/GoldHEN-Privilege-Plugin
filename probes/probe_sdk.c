#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stdint.h>
#include <GoldHEN.h>

/* Comparison probe: explicitly asks GoldHEN SDK to jailbreak this process. */
int main(void)
{
    struct jailbreak_backup backup;
    memset(&backup, 0, sizeof(backup));
    int sdk_version = (int)sys_sdk_version();
    int jb_rc = sys_sdk_jailbreak(&backup);

    const char *canary = "/data/GoldHEN/plugins/.gh_probe_canary";
    const char *report = "/data/gh_probe_sdk.txt";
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
        fprintf(out, "probe=sdk\nsdk_version=0x%08x\njailbreak_rc=%d\ncanary=%s\nopen_fd=%d\nopen_errno=%d (%s)\nread_n=%ld\nread_errno=%d (%s)\ndata=%s\n",
                sdk_version, jb_rc, canary, fd, open_errno, strerror(open_errno),
                (long)n, read_errno, strerror(read_errno), n > 0 ? data : "");
        fclose(out);
    }
    printf("GH-PROBE sdk: jailbreak=%d fd=%d errno=%d; report=%s\n",
           jb_rc, fd, open_errno, report);
    /* Deliberately leave the process context elevated until exit so the test
       can observe the post-jailbreak state. */
    return 0;
}
