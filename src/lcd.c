#include <stdint.h>
#include <stdbool.h>

extern bool usb0_device_request_seen;
extern bool usb0_device_status_allowed;
extern bool usb0_config1_request_seen;

void rspi0_write_byte(uint8_t value);
void rspi0_init(void);
void cmt0_wait_ms(uint16_t milliseconds);

#define PORT3_PMR  (*(volatile uint8_t *)0x0008C063u)
#define PORT3_PODR (*(volatile uint8_t *)0x0008C023u)
#define PORT3_PDR  (*(volatile uint8_t *)0x0008C003u)
#define LCD_BACKLIGHT_PIN (1u << 2)  // IO6 / P32, active high

#define PORTC_PMR  (*(volatile uint8_t *)0x0008C06Cu)
#define PORTC_PODR (*(volatile uint8_t *)0x0008C02Cu)
#define PORTC_PDR  (*(volatile uint8_t *)0x0008C00Cu)

#define LCD_RESET_PIN   (1u << 2)
#define LCD_CS_PIN      (1u << 4)
#define LCD_DC_PIN      (1u << 3)

void lcd_prepare_reset_pin(void)
{
    PORTC_PMR  &= (uint8_t)~LCD_RESET_PIN;  // PC2をGPIOとして使う
    PORTC_PODR |= LCD_RESET_PIN;            // 出力する値を先にHIGHにする
    PORTC_PDR  |= LCD_RESET_PIN;            // PC2を出力に切り替える
}

void lcd_assert_reset(void)
{
    PORTC_PODR &= (uint8_t)~LCD_RESET_PIN;
}

void lcd_release_reset(void)
{
    PORTC_PODR |= LCD_RESET_PIN;
}

void lcd_prepare_control_pins(void)
{
    const uint8_t pins = LCD_CS_PIN | LCD_DC_PIN;

    PORTC_PMR  &= (uint8_t)~pins;  // PC4とPC3をGPIOにする
    PORTC_PODR |= pins;            // 出力する値を先にHIGHにする
    PORTC_PDR  |= pins;            // 2本を出力に切り替える
}

void lcd_write_command(uint8_t command)
{
    PORTC_PODR &= (uint8_t)~LCD_DC_PIN;  // 次の1バイトをコマンドとして扱う
    PORTC_PODR &= (uint8_t)~LCD_CS_PIN;  // LCDを選択
    rspi0_write_byte(command);
    PORTC_PODR |= LCD_CS_PIN;            // 送信完了後に選択を解除
    PORTC_PODR |= LCD_DC_PIN;
}

// lcd_write_command()はDCをHIGHに戻すため、そのままデータを送れる。
static void lcd_write_parameters(uint8_t command, const uint8_t *data, unsigned count)
{
    lcd_write_command(command);
    PORTC_PODR &= (uint8_t)~LCD_CS_PIN;
    for (unsigned i = 0; i < count; ++i) {
        rspi0_write_byte(data[i]);
    }
    PORTC_PODR |= LCD_CS_PIN;
}

void lcd_init(void)
{
    // sakura-networkと同じMSP2807（ILI9341）の初期化値。
    static const struct {
        uint8_t command;
        uint8_t count;
        uint8_t data[3];
    } settings[] = {
        {0xC0, 1, {0x23}},              // Power control 1
        {0xC1, 1, {0x10}},              // Power control 2
        {0xC5, 2, {0x3E, 0x28}},        // VCOM control 1
        {0xC7, 1, {0x86}},              // VCOM control 2
        {0x36, 1, {0x28}},              // Landscape, BGR panel
        {0x3A, 1, {0x55}},              // RGB565
        {0xB1, 2, {0x00, 0x18}},        // Frame rate
        {0xB6, 3, {0x08, 0x82, 0x27}},  // Display function
        {0xF2, 1, {0x00}},              // Disable 3-gamma
        {0x26, 1, {0x01}},              // Gamma curve 1
    };

    PORT3_PMR &= (uint8_t)~LCD_BACKLIGHT_PIN;
    PORT3_PODR |= LCD_BACKLIGHT_PIN;
    PORT3_PDR |= LCD_BACKLIGHT_PIN;

    lcd_prepare_control_pins();
    rspi0_init();
    lcd_prepare_reset_pin();
    cmt0_wait_ms(10u);
    lcd_assert_reset();
    cmt0_wait_ms(20u);
    lcd_release_reset();
    cmt0_wait_ms(150u);

    lcd_write_command(0x01u);  // Software reset
    cmt0_wait_ms(150u);
    for (unsigned i = 0; i < sizeof(settings) / sizeof(settings[0]); ++i) {
        lcd_write_parameters(settings[i].command, settings[i].data, settings[i].count);
    }
    lcd_write_command(0x11u);  // Sleep out
    cmt0_wait_ms(150u);
    lcd_write_command(0x29u);  // Display on
    cmt0_wait_ms(50u);
}

static void lcd_set_axis(uint8_t command, uint16_t start, uint16_t end)
{
    const uint8_t range[] = {
        (uint8_t)(start >> 8), (uint8_t)start,
        (uint8_t)(end >> 8), (uint8_t)end
    };
    lcd_write_parameters(command, range, sizeof(range));
}

static void lcd_fill_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                          uint16_t color)
{
    lcd_set_axis(0x2Au, x, x + width - 1u);
    lcd_set_axis(0x2Bu, y, y + height - 1u);
    lcd_write_command(0x2Cu);  // Memory write

    PORTC_PODR &= (uint8_t)~LCD_CS_PIN;
    uint32_t pixels = (uint32_t)width * height;
    for (uint32_t i = 0; i < pixels; ++i) {
        rspi0_write_byte((uint8_t)(color >> 8));
        rspi0_write_byte((uint8_t)color);
    }
    PORTC_PODR |= LCD_CS_PIN;
}

void lcd_draw_calibration_targets(void)
{
    lcd_fill_rect(38,  30, 5, 5, 0xFFFFu);  // 左上寄り：中心 (40, 32)
    lcd_fill_rect(277, 205, 5, 5, 0xFFFFu); // 右下寄り：中心 (279, 207)
    lcd_fill_rect(158, 118, 5, 5, 0xFFFFu); // 画面中央：中心 (160, 120)
}

void lcd_draw_touch_mark(uint16_t x, uint16_t y)
{
    uint16_t left   = x >= 2u ? x - 2u : 0u;
    uint16_t right  = x <= 317u ? x + 2u : 319u;
    uint16_t top    = y >= 2u ? y - 2u : 0u;
    uint16_t bottom = y <= 237u ? y + 2u : 239u;

    lcd_fill_rect(left, top, right - left + 1u, bottom - top + 1u, 0xF800u);
}

void lcd_draw_boot_square(void)
{
    enum { width = 320, height = 240, side = 32 };

    // USB クロックを何分周に設定しているかの確認
    uint16_t sckcr2 = *(volatile uint16_t *)0x00080024u;
    uint16_t uck = (sckcr2 >> 4) & 0x0Fu;

    uint16_t color = 0xFFFFu;  // 白：その他の値
    if (uck == 3u) {
        color = 0xFFE0u;       // 黄：4分周
    } else if (uck == 2u) {
        color = 0x001Fu;       // 青：3分周
    }
    lcd_fill_rect(0, 0, side, side, color);

    lcd_fill_rect(side, 0, width - side, side, 0x0000u);
    lcd_fill_rect(0, side, width, height - side, 0x0000u);

    // UCLK が 48 MHz (分周前が 192 MHz) かの確認
    uint16_t sckcr3 = *(volatile uint16_t *)0x00080026u;
    uint16_t pllcr  = *(volatile uint16_t *)0x00080028u;

    bool pll_selected = ((sckcr3 >> 8) & 7u) == 4u;
    bool input_div1   = (pllcr & 3u) == 0u;
    bool multiply16   = ((pllcr >> 8) & 0x3Fu) == 15u;

    uint16_t pll_color = (pll_selected && input_div1 && multiply16) ? 0x07FFu : 0xF81Fu;
    lcd_fill_rect(24, 40, 16, 16, pll_color);

    // SCKE を 1 と読み戻したかの確認
    uint16_t syscfg = *(volatile uint16_t *)0x000A0000u;
    bool scke = (syscfg & (1u << 10)) != 0u;
    lcd_fill_rect(48, 40, 16, 16, scke ? 0x07E0u : 0xF800u);

    // USB コントローラ自体の動作を許可できているかの確認
    bool usbe = (syscfg & 1u) != 0u;
    lcd_fill_rect(72, 40, 16, 16, usbe ? 0xFFFFu : 0xF800u);

    // 基板を USB デバイス側に設定する確認
    bool function_mode = (syscfg & (1u << 6)) == 0u;
    bool pulls_off = (syscfg & ((1u << 4) | (1u << 5))) == 0u;
    lcd_fill_rect(96, 40, 16, 16, (function_mode && pulls_off) ? 0x001Fu : 0xF800u);

    // USB ケーブルの電源線（VBUS）が来ていることを、基板側から確認
    // Mac につないだ状態で USB0_VBUS 入力が High と読めるか
    uint16_t intsts0 = *(volatile uint16_t *)0x000A0040u;
    bool vbus_high = (intsts0 & (1u << 7)) != 0u;
    lcd_fill_rect(120, 40, 16, 16, vbus_high ? 0xFFE0u : 0xF800u);

    // P14 を USB0_DPUPE に割り当てたか
    uint8_t p14pfs = *(volatile uint8_t *)0x0008C14Cu;
    uint8_t pmr1   = *(volatile uint8_t *)0x0008C061u;
    bool dpupe_selected = (p14pfs & 0x1Fu) == 0x11u && (pmr1 & (1u << 4)) != 0u;
    lcd_fill_rect(144, 40, 16, 16, dpupe_selected ? 0xF81Fu : 0xF800u);

    // EP0の最大パケットサイズが64byteか？
    uint16_t dcpmaxp = *(volatile uint16_t *)0x000A005Eu;
    uint16_t ep0_packet_size = dcpmaxp & 0x007Fu;
    lcd_fill_rect(168, 40, 16, 16, ep0_packet_size == 64u ? 0x07E0u : 0xF800u);

    // EP0の送信バッファを選んだ結果
    uint16_t cfifosel = *(volatile uint16_t *)0x000A0020u;
    bool ep0_write = (cfifosel & 0x000Fu) == 0u &&      // CURPIPE = 0
                    (cfifosel & (1u << 5)) != 0u &&     // ISEL = 1
                    (cfifosel & (1u << 10)) == 0u;      // MBW = 0
    lcd_fill_rect(192, 40, 16, 16, ep0_write ? 0x07FFu : 0xF800u);

    // FRDY が1になっているかの確認
    uint16_t cfifoctr = *(volatile uint16_t *)0x000A0022u;
    bool fifo_ready = (cfifoctr & (1u << 13)) != 0u;
    lcd_fill_rect(216, 40, 16, 16, fifo_ready ? 0xFFFFu : 0xF800u);
}

void lcd_draw_tick_square(bool on)
{
    uint16_t on_color = usb0_device_request_seen ? 0xFFE0u : 0x07E0u;
    if (usb0_device_status_allowed) {
        on_color = 0x07FFu;  // 水色
    }
    if (usb0_config1_request_seen) {
        on_color = 0xF81Fu;  // マゼンタ
    }
    uint16_t color = on ? on_color : 0x0000u;
    lcd_fill_rect(0, 40, 16, 16, color);
}

enum { glyph_width = 5, glyph_height = 7, glyph_scale = 2 };

static void lcd_draw_glyph(uint16_t left, uint16_t top, const uint8_t rows[glyph_height])
{
    for (unsigned y = 0; y < glyph_height; ++y) {
        for (unsigned x = 0; x < glyph_width; ++x) {
            if (rows[y] & (0x10u >> x)) {
                lcd_fill_rect(left + x * glyph_scale, top + y * glyph_scale,
                              glyph_scale, glyph_scale, 0xFFFFu);
            }
        }
    }
}

void lcd_draw_boot_message(void)
{
    static const char message[] = "sakura-os booting...";
    // 各行の下位5ビットが左から右の5ドットに対応する。
    static const struct {
        char letter;
        uint8_t rows[glyph_height];
    } font[] = {
        {'-', {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}},
        {'.', {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04}},
        {'a', {0x00, 0x00, 0x0E, 0x01, 0x0F, 0x11, 0x0F}},
        {'b', {0x10, 0x10, 0x16, 0x19, 0x11, 0x11, 0x1E}},
        {'g', {0x00, 0x0F, 0x11, 0x11, 0x0F, 0x01, 0x0E}},
        {'i', {0x04, 0x00, 0x0C, 0x04, 0x04, 0x04, 0x0E}},
        {'k', {0x10, 0x10, 0x12, 0x14, 0x18, 0x14, 0x12}},
        {'n', {0x00, 0x00, 0x16, 0x19, 0x11, 0x11, 0x11}},
        {'o', {0x00, 0x00, 0x0E, 0x11, 0x11, 0x11, 0x0E}},
        {'r', {0x00, 0x00, 0x16, 0x19, 0x10, 0x10, 0x10}},
        {'s', {0x00, 0x00, 0x0F, 0x10, 0x0E, 0x01, 0x1E}},
        {'t', {0x08, 0x08, 0x1E, 0x08, 0x08, 0x09, 0x06}},
        {'u', {0x00, 0x00, 0x11, 0x11, 0x11, 0x13, 0x0D}},
    };

    uint16_t left = 40;
    for (unsigned i = 0; message[i] != '\0'; ++i) {
        for (unsigned j = 0; j < sizeof(font) / sizeof(font[0]); ++j) {
            if (font[j].letter == message[i]) {
                lcd_draw_glyph(left, 9, font[j].rows);
                break;
            }
        }
        // 空白も1文字分進め、文字間には1ドットの余白を取る。
        left += (glyph_width + 1) * glyph_scale;
    }
}
