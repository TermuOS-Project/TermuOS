#include "framework.hpp"

#include <cstdio>

void test_string();

int main()
{
    std::printf("TermuOS host tests\n");

    test_string();

    if (g_fails) {
        std::printf("%d failed (%d checks)\n", g_fails, g_checks);
        return 1;
    }

    std::printf("ok (%d checks)\n", g_checks);
    return 0;
}
