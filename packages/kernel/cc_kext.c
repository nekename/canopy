/*
 * Stand-in for clang's libclang_rt.cc_kext. The kernel only needs its hooks for reading profiling
 * data out of instrumented kexts, which Canopy does not build, so these always report failure.
 */
#include <stdint.h>

uint64_t
__llvm_profile_get_size_for_buffer_internal(const char *data, const char *data_end,
    const char *counters, const char *counters_end, const char *bitmap, const char *bitmap_end,
    const char *names, const char *names_end, const char *vtables, const char *vtables_end,
    const char *vtable_names, const char *vtable_names_end)
{
	return 0;
}

int
__llvm_profile_write_buffer_internal(char *buffer, const char *data, const char *data_end,
    const char *counters, const char *counters_end, const char *bitmap, const char *bitmap_end,
    const char *names, const char *names_end)
{
	return -1;
}
