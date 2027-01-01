#include <Common.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifndef attr_public
#define attr_public __attribute__((visibility("default")))
#endif
#ifndef attr_module_hidden
#define attr_module_hidden __attribute__((weak, visibility("hidden")))
#endif

#define PLUGIN_NAME "gh_auto_jailbreak"
attr_public const char *g_pluginName = PLUGIN_NAME;
attr_public const char *g_pluginDesc = "GoldHEN sandbox escape for selected applications.";
attr_public const char *g_pluginAuth = "Nabouna32";
attr_public uint32_t g_pluginVersion = 0x00000101;

static struct jailbreak_backup g_backup;
static bool g_jailbroken;
static bool g_restore_complete;

static int32_t restore_privileges(void)
{
    if (!g_jailbroken || g_restore_complete)
        return 0;

    const int32_t result = sys_sdk_unjailbreak(&g_backup);
    if (result == 0) {
        g_restore_complete = true;
        g_jailbroken = false;
        klog("[gh_auto_jailbreak] sys_sdk_unjailbreak succeeded\n");
    } else {
        klog("[gh_auto_jailbreak] sys_sdk_unjailbreak failed: 0x%08x\n",
             (uint32_t)result);
    }

    return result;
}

static void restore_privileges_on_exit(void)
{
    (void)restore_privileges();
}

attr_public int32_t plugin_load(int32_t argc, const char *argv[])
{
    (void)argc;
    (void)argv;

    memset(&g_backup, 0, sizeof(g_backup));
    g_jailbroken = false;
    g_restore_complete = false;

    const int32_t result = sys_sdk_jailbreak(&g_backup);
    if (result != 0) {
        klog("[gh_auto_jailbreak] sys_sdk_jailbreak failed: 0x%08x\n",
             (uint32_t)result);
        return result;
    }

    g_jailbroken = true;
    if (atexit(restore_privileges_on_exit) != 0) {
        klog("[gh_auto_jailbreak] atexit registration failed\n");
        const int32_t restore_result = restore_privileges();
        return restore_result == 0 ? -1 : restore_result;
    }

    return 0;
}

attr_public int32_t plugin_unload(int32_t argc, const char *argv[])
{
    (void)argc;
    (void)argv;
    return restore_privileges();
}

int32_t attr_module_hidden module_start(int64_t argc, const void *args)
{
    (void)argc;
    (void)args;
    return 0;
}

int32_t attr_module_hidden module_stop(int64_t argc, const void *args)
{
    (void)argc;
    (void)args;
    return restore_privileges();
}
