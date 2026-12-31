#include <Common.h>
#include <stdint.h>
#include <string.h>

#ifndef attr_public
#define attr_public __attribute__((visibility("default")))
#endif
#ifndef attr_module_hidden
#define attr_module_hidden __attribute__((weak, visibility("hidden")))
#endif

#define PLUGIN_NAME "gh_auto_jailbreak"
attr_public const char *g_pluginName = PLUGIN_NAME;
attr_public const char *g_pluginDesc = "Experimental per-process GoldHEN jailbreak probe.";
attr_public const char *g_pluginAuth = "Nabouna32";
attr_public uint32_t g_pluginVersion = 0x00000101;
static struct jailbreak_backup g_backup;

attr_public int32_t plugin_load(int32_t argc, const char *argv[])
{
    (void)argc;
    (void)argv;
    memset(&g_backup, 0, sizeof(g_backup));
    (void)sys_sdk_jailbreak(&g_backup);
    return 0;
}

attr_public int32_t plugin_unload(int32_t argc, const char *argv[])
{
    (void)argc;
    (void)argv;
    return 0;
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
    return 0;
}
