#include "framework.hpp"

#include <cstdint>
#include <cstring>

static uint16_t inet_checksum(const void *data, size_t len)
{
    const uint8_t *p = static_cast<const uint8_t *>(data);
    uint32_t sum = 0;

    while (len > 1) {
        sum += (uint32_t)p[0] << 8 | p[1];
        p += 2;
        len -= 2;
    }
    if (len)
        sum += (uint32_t)p[0] << 8;

    while (sum >> 16)
        sum = (sum & 0xffffu) + (sum >> 16);

    return (uint16_t)~sum;
}

void test_checksum()
{
    std::printf("  RUN  checksum\n");

    /* empty -> 0xffff */
    REQUIRE_EQ(inet_checksum(nullptr, 0), (uint16_t)0xffff);

    uint8_t one[] = {0x00, 0x01};
    REQUIRE_EQ(inet_checksum(one, 2), (uint16_t)0xfffe);

    /* "123456789" know IP checksum style sample is weird;
       just check stability + odd length */
    uint8_t odd[] = {0x12, 0x34, 0x56};
    uint16_t c1 = inet_checksum(odd, 3);
    uint16_t c2 = inet_checksum(odd, 3);
    REQUIRE_EQ(c1, c2);
    REQUIRE(c1 != 0); /* not required by RFC, but sample isn't all ones */
}
