#pragma once

#include <cstdio>
#include <cstdlib>

#define TBD_ASSERT(expr)                                                                           \
    do                                                                                             \
    {                                                                                              \
        if (!(expr))                                                                               \
        {                                                                                          \
            std::fprintf(stderr, "[TEST FAIL] %s:%d: assertion failed: %s\n", __FILE__, __LINE__,  \
                         #expr);                                                                   \
            std::abort();                                                                          \
        }                                                                                          \
    } while (false)
