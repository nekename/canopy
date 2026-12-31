// Only for requests from programs, which cannot reach the drivers.
#pragma once

#define SIGIO 23
#define PROC_LOCK(p)
#define PROC_UNLOCK(p)
#define kern_psignal(p, signal)
#define devclass_get_softc(class, unit) NULL
