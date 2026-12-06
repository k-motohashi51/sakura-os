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

void touch_init(void)
{
    PORT3_PMR  &= (uint8_t)~TOUCH_CS_PIN;
    PORT3_PODR |= TOUCH_CS_PIN;  // 出力する値を先に High にする
    PORT3_PDR  |= TOUCH_CS_PIN;  // P33 を出力にする

    PORT2_PDR &= (uint8_t)~TOUCH_IRQ_PIN;  // P21 を入力にする
    PORT2_PMR &= (uint8_t)~TOUCH_IRQ_PIN;  // GPIO として使う
}

bool touch_is_pressed(void)
{
    return (PORT2_PIDR & TOUCH_IRQ_PIN) == 0u;
}