void uart_configure_8n1(void);
void uart_enable_sci0(void);
void uart_select_tx_pin(void);

int a = 42;
int b;

void kernel_main(void)
{
    uart_enable_sci0();
    uart_select_tx_pin();
    uart_configure_8n1();

    for (;;) {
    }
}
