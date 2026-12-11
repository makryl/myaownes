#pragma once

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>

#define mn_tracef(...) printf(__VA_ARGS__)
#define mn_errorf(...) fprintf(stderr, __VA_ARGS__)

#define MN_CACHE_LINE alignas(64)
#define MN_INLINE __attribute__((always_inline)) inline
