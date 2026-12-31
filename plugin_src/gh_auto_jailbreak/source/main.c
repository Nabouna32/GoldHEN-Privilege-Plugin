#include <Common.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <GoldHEN.h>

#define PLUGIN_NAME "gh_auto_jailbreak"
attr_public const char *g_pluginName = PLUGIN_NAME;
attr_public const char *g_pluginDesc = "Experimental per-process GoldHEN jailbreak probe.";
attr_public const char *g_pluginAuth = "Nabouna32";
attr_public u32 g_pluginVersion = 0x00000101;
static struct jailbreak_backup g_backup;

attr_public s32 plugin_load(s32 argc, const char *argv[])
{
    (void)argc;
    (void)argv;

    memset(&g_backup, 0, sizeof(g_backup));
    (void)sys_sdk_jailbreak(&g_backup);
    return 0;
}

attr_public s32 plugin_unload(s32 argc, const char *argv[])
{
    (void)argc;
    (void)argv;
    return 0;
}

s32 attr_module_hidden module_start(s64 argc, const void *args)
{
    (void)argc;
    (void)args;
    return 0;
}

s32 attr_module_hidden module_stop(s64 argc, const void *args)
{
    (void)argc;
    (void)args;
    return 0;
}
