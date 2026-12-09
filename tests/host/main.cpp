#include "framework.hpp"

#include <cstdio>

void test_string();
void test_checksum();
void test_path();

int main()
{
    std::printf("TermuOS host tests\n");

    test_string();
    test_checksum();
    test_path();

    if (g_fails) {
        std::printf("%d failed (%d checks)\n", g_fails, g_checks);
        return 1;
    }

    std::printf("ok (%d checks)\n", g_checks);
    return 0;
}
