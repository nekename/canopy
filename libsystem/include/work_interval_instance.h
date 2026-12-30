/* The kernel has work intervals only on Arm, and Apple does not publish the library's side of them. */
#pragma once
#include <pd_work_interval_instance.h>
#include <string.h>

struct work_interval_data {
	uint32_t wid_external_wakeups;
	uint32_t wid_total_wakeups;
	uint64_t wid_user_time_mach;
	uint64_t wid_system_time_mach;
	uint64_t wid_cycles;
	uint64_t wid_instructions;
};

static inline void
work_interval_instance_set_complexity(work_interval_instance_t wii, uint64_t complexity)
{
	(void)wii; (void)complexity;
}

static inline void
work_interval_instance_get_telemetry_data(work_interval_instance_t wii, work_interval_data_t data, size_t size)
{
	(void)wii;
	memset(data, 0, size);
}
