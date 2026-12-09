#pragma once

#include <cstdio>

inline int g_fails = 0;
inline int g_checks = 0;

#define REQUIRE(cond)                                                          \
    do {                                                                       \
        ++g_checks;                                                            \
        if (!(cond)) {                                                         \
            std::printf("  FAIL  %s:%d: %s\n", __FILE__, __LINE__, #cond);     \
            ++g_fails;                                                         \
        }                                                                      \
    } while (0)

#define REQUIRE_EQ(a, b)                                                       \
    do {                                                                       \
        ++g_checks;                                                            \
        auto _ra = (a);                                                        \
        auto _rb = (b);                                                        \
        if (_ra != _rb) {                                                      \
            std::printf("  FAIL  %s:%d: %s == %s\n", __FILE__, __LINE__,       \
                        #a, #b);                                               \
            ++g_fails;                                                         \
        }                                                                      \
    } while (0)