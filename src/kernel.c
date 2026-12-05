void uart_configure_8n1(void);
void uart_enable_sci0(void);
void uart_select_tx_pin(void);
void cmt_enable_unit0(void);
void lcd_init(void);
void lcd_draw_boot_square(void);
void lcd_draw_boot_message(void);

int a = 42;
int b;

void kernel_main(void)
{
    uart_enable_sci0();
    uart_select_tx_pin();
    uart_configure_8n1();

    cmt_enable_unit0();
    lcd_init();
    lcd_draw_boot_square();
    lcd_draw_boot_message();

    for (;;) {
    }
}
