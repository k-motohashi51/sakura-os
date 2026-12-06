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

    for (;;) {
        uint32_t now = cmt0_get_ticks();

        if (now - last_toggle >= 100u) {
            last_toggle += 100u;    // 1tick/10ms -> 100tick/s
            square_on = !square_on;
            lcd_draw_tick_square(square_on);
        }
    }
}
