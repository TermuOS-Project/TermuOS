#include "framework.hpp"

#include <cstring>

void test_string()
{
    std::printf("  RUN  string\n");

    REQUIRE(std::strlen("") == 0);
    REQUIRE(std::strlen("hi") == 2);
    REQUIRE(std::strcmp("a", "a") == 0);
    REQUIRE(std::strcmp("a", "b") < 0);
    REQUIRE(std::strncmp("hello", "help", 3) == 0);
}