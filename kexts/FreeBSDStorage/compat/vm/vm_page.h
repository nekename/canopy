// Drivers are only given mapped memory, never pages.
#pragma once
#include <vm/vm.h>

#define VM_PAGE_TO_PHYS(page) ((vm_paddr_t)0)
