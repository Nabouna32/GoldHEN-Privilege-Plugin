#include <stdint.h>

/* Exported marker for a no-op module. The PS4-Kit CRT owns module_start/stop. */
__attribute__((visibility("default")))
uint32_t gh_probe_witness_marker(void) { return UINT32_C(0x47575031); }
