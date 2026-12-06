#include <stdint.h>
#include <stdbool.h>

#define PORT3_PMR  (*(volatile uint8_t *)0x0008C063u)
#define PORT3_PODR (*(volatile uint8_t *)0x0008C023u)
#define PORT3_PDR  (*(volatile uint8_t *)0x0008C003u)
#define PORT2_PMR  (*(volatile uint8_t *)0x0008C062u)
#define PORT2_PDR  (*(volatile uint8_t *)0x0008C002u)
#define PORT2_PIDR (*(volatile uint8_t *)0x0008C042u)

#define TOUCH_CS_PIN  (1u << 3)  // IO7 / P33
#define TOUCH_IRQ_PIN (1u << 1)  // IO0 / P21

uint8_t rspi0_transfer_byte(uint8_t value);

void touch_init(void)
{
    PORT3_PMR  &= (uint8_t)~TOUCH_CS_PIN;
    PORT3_PODR |= TOUCH_CS_PIN;  // 出力する値を先に High にする
    PORT3_PDR  |= TOUCH_CS_PIN;  // P33 を出力にする

    PORT2_PDR &= (uint8_t)~TOUCH_IRQ_PIN;  // P21 を入力にする
    PORT2_PMR &= (uint8_t)~TOUCH_IRQ_PIN;  // GPIO として使う
}

uint32_t cmt0_get_ticks(void);

bool touch_is_pressed(void)
{
    static bool candidate;       // 現在ピンから読めている状態
    static bool stable;          // カーネルに返す確定状態
    static uint32_t changed_at;  // ピンの状態が最後に変わった時刻

    bool raw = (PORT2_PIDR & TOUCH_IRQ_PIN) == 0u;
    uint32_t now = cmt0_get_ticks();

    if (raw != candidate) {
        candidate = raw;
        changed_at = now;
    } else if (candidate != stable && now - changed_at >= 3u) {
        stable = candidate;
    }

    return stable;
}

static uint16_t touch_read_axis(uint8_t command)
{
    PORT3_PODR &= (uint8_t)~TOUCH_CS_PIN;
    (void)rspi0_transfer_byte(command);
    uint8_t high = rspi0_transfer_byte(0u);
    uint8_t low  = rspi0_transfer_byte(0u);
    PORT3_PODR |= TOUCH_CS_PIN;

    uint16_t response = ((uint16_t)high << 8) | low;
    return (response >> 3) & 0x0FFFu;
}

uint16_t touch_read_raw_x(void)
{
    return touch_read_axis(0xD0u);
}

uint16_t touch_read_raw_y(void)
{
    return touch_read_axis(0x90u);
}

static uint16_t map_touch_axis(
    int32_t raw, int32_t raw_first, int32_t raw_last,
    int32_t pixel_first, int32_t pixel_last, int32_t max_pixel)
{
    int32_t span = raw_first - raw_last;
    int32_t scaled = pixel_first * span + (raw_first - raw) * (pixel_last - pixel_first);
    int32_t pixel = (scaled + span / 2) / span;

    if (pixel < 0) return 0;
    if (pixel > max_pixel) return (uint16_t)max_pixel;
    return (uint16_t)pixel;
}

void touch_raw_to_screen(
    uint16_t raw_x, uint16_t raw_y,
    uint16_t *screen_x, uint16_t *screen_y)
{
    *screen_x = map_touch_axis(raw_y, 3498, 796, 40, 279, 319);
    *screen_y = map_touch_axis(raw_x, 3212, 723, 32, 207, 239);
}