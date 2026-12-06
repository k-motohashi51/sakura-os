#include <stdint.h>
#include <stdbool.h>
#include "usb.h"
#include "reboot.h"

void uart_configure_8n1(void);
void uart_enable_sci0(void);
void uart_select_tx_pin(void);
void cmt_enable_unit0(void);
void lcd_init(void);
void touch_init(void);
bool touch_is_pressed(void);
uint16_t touch_read_raw_x(void);
uint16_t touch_read_raw_y(void);
void touch_raw_to_screen(uint16_t raw_x, uint16_t raw_y, uint16_t *screen_x, uint16_t *screen_y);
void lcd_draw_boot_square(void);
void lcd_draw_boot_message(void);
void lcd_draw_calibration_targets(void);
void lcd_draw_touch_mark(uint16_t x, uint16_t y);
void cmt0_interrupt_handler(void);
void cmt0_configure_interrupt_priority(void);
void cmt0_prepare_periodic_tick(void);
void cmt0_start(void);
void cmt0_enable_interrupt(void);
void lcd_draw_tick_square(bool on);
uint32_t cmt0_get_ticks(void);
uint16_t format_tick_line(uint8_t out[17], uint32_t number);

int a = 42;
int b;

void (*const interrupt_vectors[256])(void) = {
    [28] = cmt0_interrupt_handler,
};

static void write_four_digits(uint8_t *digits, uint16_t value)
{
    for (unsigned i = 4; i > 0; --i) {
        digits[i - 1u] = (uint8_t)('0' + value % 10u);
        value /= 10u;
    }
}

void kernel_main(void)
{
    uart_enable_sci0();
    uart_select_tx_pin();
    uart_configure_8n1();
    usb0_enable_module();

    cmt_enable_unit0();
    touch_init();
    lcd_init();
    lcd_draw_boot_square();
    lcd_draw_boot_message();
    lcd_draw_calibration_targets();
    lcd_draw_tick_square(true);

    cmt0_configure_interrupt_priority();
    cmt0_prepare_periodic_tick();
    cmt0_enable_interrupt();
    cmt0_start();
    __asm__ volatile ("setpsw i" ::: "memory"); // CPU の PSW.I ビットを 1 にする RX 命令

    bool square_on = true;  // 起動時に描いた緑の四角は点灯中
    uint32_t last_toggle = cmt0_get_ticks();

    // Macがシリアルポートを開いたら、基板が送る1行
    uint8_t line[17];
    uint16_t pending_length = 0;
    uint32_t next_number = 1;
    uint8_t received[USB_BULK_SIZE];
    unsigned matched = 0;

    // タッチ比較の基準と送信する文字列
    bool reported_pressed = touch_is_pressed();
    bool previous_pressed = reported_pressed;
    static uint8_t down[] = "touch down x=0000 y=0000\r\n";
    static const uint8_t up[] = "touch up\r\n";

    usb0_attach_if_powered();

    for (;;) {
        // USB回路の状態を調べる
        // ベンダーID 0x045B / 製品ID 0x0234, following GR-SAKURA基板のCDC参考実装
        usb0_poll_device_reply(0x045Bu, 0x0234u);

        bool port_open = usb0_cdc_is_open();
        uint16_t length = usb0_read_bulk_out(received);
        if (!port_open) {
            pending_length = 0;
            next_number = 1;
            matched = 0;
        } else {
            for (uint16_t i = 0; i < length; ++i) {
                if (reboot_command_byte(&matched, received[i])) {
                    reboot_to_firmware();
                }
            }
        }

        // 画面を押すと touch down、離すと touch up
        bool pressed = touch_is_pressed();
        if (pressed && !previous_pressed) {
            uint16_t raw_x = touch_read_raw_x();
            uint16_t raw_y = touch_read_raw_y();
            uint16_t screen_x, screen_y;
            touch_raw_to_screen(raw_x, raw_y, &screen_x, &screen_y);
            lcd_draw_touch_mark(screen_x, screen_y);

            write_four_digits(down + sizeof("touch down x=") - 1u, raw_x);
            write_four_digits(down + sizeof("touch down x=0000 y=") - 1u, raw_y);
        }
        previous_pressed = pressed;
        if (!port_open) {
            reported_pressed = pressed;
        } else if (pressed != reported_pressed) {
            const uint8_t *message = pressed ? down : up;
            uint16_t message_length = pressed ? sizeof down - 1u : sizeof up - 1u;
            if (usb0_try_write_bulk_in(message, message_length)) {
                reported_pressed = pressed;
            }
        }

        uint32_t now = cmt0_get_ticks();
        if (now - last_toggle >= 100u) {
            last_toggle += 100u;
            square_on = !square_on;
            lcd_draw_tick_square(square_on);

            if (port_open && pending_length == 0u) {
                pending_length = format_tick_line(line, next_number);
            }
        }

        if (pending_length != 0u && usb0_try_write_bulk_in(line, pending_length)) {
            pending_length = 0;
            ++next_number;
        }
    }
}
