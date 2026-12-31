// FreeBSD's fixed-point time, which the compatibility layer lacks. Timers round to its ticks.
#pragma once

typedef long long sbintime_t;
#define SBT_1S ((sbintime_t)1 << 32)
#define SBT_1MS (SBT_1S / 1000)
#define SBT_1US (SBT_1S / 1000000)
#define SBT_MAX 0x7fffffffffffffffLL
#define C_PREL(x) 0
#define sbttoticks(sbt) ((int)max(1, ((sbt) * hz) >> 32))
static inline sbintime_t
getsbinuptime(void)
{
	bigtime_t now = system_time();

	return ((now / 1000000) << 32) + ((now % 1000000) << 32) / 1000000;
}
#define sbinuptime() getsbinuptime()
#define pause_sbt(wmesg, sbt, pr, flags) pause(wmesg, sbttoticks(sbt))
#define callout_reset_sbt_on(c, sbt, pr, fn, arg, cpu, flags) callout_reset(c, sbttoticks(sbt), fn, arg)
#define callout_schedule_sbt(c, sbt, pr, flags) callout_schedule(c, sbttoticks(sbt))
#define C_ABSOLUTE 0x0200
#define callout_reset_sbt(c, sbt, pr, fn, arg, flags) \
	callout_reset(c, sbttoticks(((flags) & C_ABSOLUTE) ? (sbt) - sbinuptime() : (sbt)), fn, arg)
