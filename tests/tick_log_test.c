#include <assert.h>
#include <stdint.h>
#include <string.h>

uint16_t format_tick_line(uint8_t out[17], uint32_t number);

static void check(uint32_t number, const char *expected)
{
    uint8_t line[17];
    uint16_t length = format_tick_line(line, number);
    assert(length == strlen(expected));
    assert(memcmp(line, expected, length) == 0);
}

int main(void)
{
    check(0, "tick 0\r\n");
    check(10, "tick 10\r\n");
    check(UINT32_MAX, "tick 4294967295\r\n");
    return 0;
}
