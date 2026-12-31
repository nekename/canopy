// Programs cannot ask for signals.
#pragma once

#define SIGIO 23
#define fsetown(process, owner) ENOTTY
#define fgetown(owner) 0
#define funsetown(owner)
#define pgsigio(owner, signal, foreground)
