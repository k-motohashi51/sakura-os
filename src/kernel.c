#include <stdint.h>
#include <stdbool.h>

void uart_configure_8n1(void);
void uart_enable_sci0(void);
void uart_select_tx_pin(void);
void cmt_enable_unit0(void);
void lcd_init(void);
void lcd_draw_boot_square(void);
void lcd_draw_boot_message(void);
void cmt0_interrupt_handler(void);
void cmt0_configure_interrupt_priority(void);
void cmt0_prepare_periodic_tick(void);
void cmt0_start(void);
void cmt0_enable_interrupt(void);
void lcd_draw_tick_square(bool on);
uint32_t cmt0_get_ticks(void);
void usb0_enable_module(void);
void usb0_poll_device_reply(uint16_t vendor_id, uint16_t product_id);
void usb0_attach_if_powered(void);

int a = 42;
int b;

void (*const interrupt_vectors[256])(void) = {
    [28] = cmt0_interrupt_handler,
};

void kernel_main(void)
{
    uart_enable_sci0();
    uart_select_tx_pin();
    uart_configure_8n1();
    usb0_enable_module();

    cmt_enable_unit0();
    lcd_init();
    lcd_draw_boot_square();
    lcd_draw_boot_message();
    lcd_draw_tick_square(true);

    cmt0_configure_interrupt_priority();
    cmt0_prepare_periodic_tick();
    cmt0_enable_interrupt();
    cmt0_start();
    __asm__ volatile ("setpsw i" ::: "memory"); // CPU の PSW.I ビットを 1 にする RX 命令

    bool square_on = true;  // 起動時に描いた緑の四角は点灯中
    uint32_t last_toggle = cmt0_get_ticks();

    usb0_attach_if_powered();

    for (;;) {
        // USB回路の状態を調べる
        // ベンダーID 0x045B / 製品ID 0x0234, following GR-SAKURA基板のCDC参考実装
        usb0_poll_device_reply(0x045Bu, 0x0234u);

        uint32_t now = cmt0_get_ticks();

        if (now - last_toggle >= 100u) {
            last_toggle += 100u;    // 1tick/10ms -> 100tick/s
            square_on = !square_on;
            lcd_draw_tick_square(square_on);
        }
    }
}
