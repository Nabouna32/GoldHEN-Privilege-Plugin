#include <Common.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <GoldHEN.h>

#define PLUGIN_NAME "gh_auto_jailbreak"

attr_public const char *g_pluginName = PLUGIN_NAME;
attr_public const char *g_pluginDesc = "Experimental per-process GoldHEN jailbreak probe.";
attr_public const char *g_pluginAuth = "Nabouna32";
attr_public u32 g_pluginVersion = 0x00000100;

static struct jailbreak_backup g_backup;
static int g_jailbreak_rc = -999;

attr_public s32 plugin_load(s32 argc, const char *argv[])
{
    (void)argc;
    (void)argv;
    memset(&g_backup, 0, sizeof(g_backup));
    g_jailbreak_rc = sys_sdk_jailbreak(&g_backup);
    final_printf("[%s] sys_sdk_version=0x%08x jailbreak_rc=%d\n",
                 PLUGIN_NAME, sys_sdk_version(), g_jailbreak_rc);
    return 0;
}

attr_public s32 plugin_unload(s32 argc, const char *argv[])
{
    (void)argc;
    (void)argv;
    /* Do not silently restore the original context on plugin unload: the
       experiment is specifically testing the lifetime of the target process.
       Restoration can be added as an explicit, separately tested option. */
    final_printf("[%s] unload; jailbreak_rc=%d\n", PLUGIN_NAME, g_jailbreak_rc);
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
