/*
 * Fallbacks for the type-analysis builtins that only Apple's clang provides, following PureDarwin.
 *
 * Every type is reported as pointer-free data (KT_SUMMARY_MASK_DATA), the only constant that
 * satisfies XNU's static assertions. This gives up kalloc's isolation of pointers from data, which
 * is a hardening measure, but does not affect allocation behaviour.
 */
#pragma once

#define __builtin_xnu_type_signature(type) ""
#define __builtin_xnu_type_summary(type) ((1UL << 0) | (1UL << 2))
#define __builtin_xnu_types_compatible(a, b) 1
