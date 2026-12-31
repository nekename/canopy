// The layer's ticks is a macro, which this header uses as a parameter's name.
#pragma push_macro("ticks")
#undef ticks
#include_next <cam/cam_iosched.h>
#pragma pop_macro("ticks")
