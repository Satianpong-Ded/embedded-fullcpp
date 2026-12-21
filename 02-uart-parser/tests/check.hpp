#ifndef CHECK_HPP
#define CHECK_HPP

#include <cstdio>
#include <cstdlib>

// Always evaluates its condition (unlike assert, it is not removed by NDEBUG)
// and reports the failing expression with file and line.
#define CHECK(expression)                                      \
    do {                                                       \
        if (!(expression)) {                                   \
            std::fprintf(                                      \
                stderr,                                        \
                "CHECK failed: %s (%s:%d)\n",                  \
                #expression,                                   \
                __FILE__,                                      \
                __LINE__                                       \
            );                                                 \
            std::exit(EXIT_FAILURE);                           \
        }                                                      \
    } while (false)

// Runs one test function and prints its name when it completes.
#define RUN_TEST(test)                                         \
    do {                                                       \
        test();                                                \
        std::printf("[PASS] %s\n", #test);                     \
    } while (false)

#endif
