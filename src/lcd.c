#include <stdint.h>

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

void lcd_draw_boot_square(void)
{
    enum { width = 320, height = 240, side = 32 };
    // 起動クロックが遅い場合にも早く四角が見えるよう、赤を先に描く。
    lcd_fill_rect(0, 0, side, side, 0xF800u);
    lcd_fill_rect(side, 0, width - side, side, 0x0000u);
    lcd_fill_rect(0, side, width, height - side, 0x0000u);
}
