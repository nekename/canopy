// The one epoch that input drivers use.
#pragma once

struct epoch_context {
	int unused;
};
typedef struct epoch_context *epoch_context_t;
struct epoch_tracker {
	int unused;
};

void epoch_enter(void);
void epoch_exit(void);
void epoch_wait(void);
#define epoch_enter_preempt(epoch, tracker) ((void)(tracker), epoch_enter())
#define epoch_exit_preempt(epoch, tracker) ((void)(tracker), epoch_exit())
#define epoch_wait_preempt(epoch) epoch_wait()
#define epoch_call(epoch, callback, context) (epoch_wait(), (callback)(context))
#define in_epoch(epoch) 1
