// The layer's version has only a stand-in for struct knlist.
#pragma once
#define knote(list, hint, flags) node_knote(list, hint, flags) // XNU has a function of the same name
#include <../sys/sys/event.h>
