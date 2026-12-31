/*
 * gh_auto_jailbreak.c — experimental GoldHEN PRX prototype.
 *
 * It attempts to jailbreak only the process in which this PRX is loaded.
 * It cannot elevate arbitrary unrelated processes from this code alone.
 * Build integration/entrypoint must be validated against the installed
 * GoldHEN Plugin SDK before deployment.
 */
#include <stdint.h>
#include <string.h>
#include "GoldHEN.h"

static struct jailbreak_backup g_backup;
static int g_jailbreak_rc = -999;
static int g_restore_on_stop = 0;

/* GoldHEN PRX entry points used by the plugin toolchain. */
int module_start(size_t argc, const void *args)
{
    (void)argc;
    (void)args;
    memset(&g_backup, 0, sizeof(g_backup));

    if (sys_sdk_version() == 0) {
        g_jailbreak_rc = -1000; /* SDK gateway unavailable */
        return 0;
    }

    g_jailbreak_rc = sys_sdk_jailbreak(&g_backup);
    return 0;
}

int module_stop(size_t argc, const void *args)
{
    (void)argc;
    (void)args;

    /* Opt-in restore only; default is to leave the target process as-is.
       Set g_restore_on_stop in a future tested configuration if required. */
    if (g_restore_on_stop && g_jailbreak_rc == 0)
        sys_sdk_unjailbreak(&g_backup);
    return 0;
}
