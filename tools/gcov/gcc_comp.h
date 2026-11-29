#ifndef XXC_GCOV_GCC_COMP_H
#define XXC_GCOV_GCC_COMP_H

#if __GNUC__ >= 15
#define GCOV_COUNTERS 10
#elif __GNUC__ >= 14
#define GCOV_COUNTERS  9
#elif __GNUC__ >= 12
#define GCOV_COUNTERS  8
#else
#error "libminicrt's gcov requires GCC 12 or newer"
#endif

#endif