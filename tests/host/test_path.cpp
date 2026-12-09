#include "framework.hpp"

#include <cstdio>
#include <cstring>

static void path_join(char *out, size_t cap, const char *base, const char *name)
{
    if (!out || cap == 0)
        return;
    out[0] = '\0';
    if (!base || !name)
        return;

    std::snprintf(out, cap, "%s", base);
    size_t n = std::strlen(out);

    if (n > 0 && out[n - 1] != '/' && n + 1 < cap) {
        out[n++] = '/';
        out[n] = '\0';
    }
    for (size_t i = 0; name[i] && n + 1 < cap; i++)
        out[n++] = name[i];
    out[n] = '\0';
}

void test_path()
{
    std::printf("  RUN   path\n");

    char buf[64];

    path_join(buf, sizeof buf, "/", "bin");
    REQUIRE(std::strcmp(buf, "/bin") == 0);

    path_join(buf, sizeof buf, "/usr", "lib");
    REQUIRE(std::strcmp(buf, "/usr/lib") == 0);

    path_join(buf, sizeof buf, "/usr/", "lib");
    REQUIRE(std::strcmp(buf, "/usr/lib") == 0);

    path_join(buf, sizeof buf, "/", "");
    REQUIRE(std::strcmp(buf, "/") == 0);
}
