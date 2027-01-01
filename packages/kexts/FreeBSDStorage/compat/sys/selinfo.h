// Programs that wait for a device are XNU's to wake.
#pragma once
#include <sys/event.h>
#include <sys/sigio.h>

struct selinfo {
	struct knlist si_note;
	int si_file;
};

struct thread;
// XNU has functions of the same names.
#define selrecord node_selrecord
#define selwakeup node_selwakeup
void selrecord(struct thread *td, struct selinfo *info);
void selwakeup(struct selinfo *info);
#define seldrain(info)
#define selwakeuppri(info, priority) selwakeup(info)
#define SEL_WAITING(info) ((info)->si_file != 0)
