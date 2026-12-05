#include <stdint.h>

#define PORT2_PMR  (*(volatile uint8_t *)0x0008C062u)
#define MPC_PWPR   (*(volatile uint8_t *)0x0008C11Fu)
#define MPC_P20PFS (*(volatile uint8_t *)0x0008C150u)

#define SYSTEM_PRCR    (*(volatile uint16_t *)0x000803FEu)
#define SYSTEM_MSTPCRB (*(volatile uint32_t *)0x00080014u)

#define SCI0_SMR (*(volatile uint8_t *)0x0008A000u)
#define SCI0_SCR (*(volatile uint8_t *)0x0008A002u)

void uart_select_tx_pin(void)
{
    PORT2_PMR &= 0xFEu;   // P20 を汎用入出力モードにして設定を始める

    MPC_PWPR   = 0x00;    // B0WI = 0, PFSWE を変更できる
    MPC_PWPR   = 0x40;    // PFSWE = 1, P20PFS に書き込める
    MPC_P20PFS = 0x0A;    // P20 に TXD0 を割り当てる
    MPC_PWPR   = 0x00;    // PFSWE = 0, 端子設定を保護する
    MPC_PWPR   = 0x80;    // B0WI = 1, PFSWE 自体も保護する
}

void uart_enable_sci0(void)
{
    SYSTEM_PRCR = 0xA502u;
    SYSTEM_MSTPCRB &= 0x7FFFFFFFu;
    SYSTEM_PRCR = 0xA500u;
}

void uart_configure_8n1(void)
{
    SCI0_SCR = 0x00u;
    while ((SCI0_SCR & 0xF0u) != 0u) {
    }

    SCI0_SMR = 0x00u;
}
