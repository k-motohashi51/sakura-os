#include <stdint.h>

uint16_t format_tick_line(uint8_t out[17], uint32_t number)
{
    static const char prefix[] = "tick ";
    uint16_t length = 0;
    for (unsigned i = 0; i < sizeof prefix - 1; ++i) {
        out[length++] = prefix[i];
    }

    uint8_t digits[10];
    unsigned count = 0;
    do {
        digits[count++] = '0' + number % 10u;
        number /= 10u;
    } while (number != 0u);

    while (count != 0u) {
        out[length++] = digits[--count];
    }
    out[length++] = '\r';
    out[length++] = '\n';
    return length;
}