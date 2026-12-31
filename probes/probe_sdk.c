/*
 * probe_sdk.c — diagnostic probe using the documented GoldHEN SDK command.
 * This intentionally contrasts with probe_plain.c.
 */
#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stdint.h>
#include "GoldHEN.h"

int main(void)
{
    struct jailbreak_backup backup;
    memset(&backup, 0, sizeof(backup));
    int jb_rc = sys_sdk_jailbreak(&backup);

    const char *path = "/data/GoldHEN/plugins/.gh_probe_canary";
    errno = 0;
    int fd = open(path, O_RDONLY);
    int saved_errno = errno;

    printf("GH-PROBE sdk\n");
    printf("goldhen_version=0x%08x\n", sys_sdk_version());
    printf("jailbreak_rc=%d\n", jb_rc);
    printf("canary=%s\n", path);
    printf("open_fd=%d errno=%d (%s)\n", fd, saved_errno, strerror(saved_errno));

    if (fd >= 0) {
        char buf[32] = {0};
        ssize_t n = read(fd, buf, sizeof(buf) - 1);
        printf("read=%ld data=%s\n", (long)n, n > 0 ? buf : "");
        close(fd);
    }

    /* Restore only if the caller's integration expects the original context. */
    if (jb_rc == 0) {
        int restore_rc = sys_sdk_unjailbreak(&backup);
        printf("unjailbreak_rc=%d\n", restore_rc);
    }
    return 0;
}
