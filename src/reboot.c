#include "reboot.h"

#define SYSTEM_RSTSR0 (*(volatile uint8_t *)0x0008C290u)
#define SYSTEM_RSTSR1 (*(volatile uint8_t *)0x0008C291u)
#define SYSTEM_RSTSR2 (*(volatile uint8_t *)0x000800C0u)
#define WDT_WDTRR     (*(volatile uint8_t *)0x00088020u)
#define WDT_WDTCR     (*(volatile uint16_t *)0x00088022u)
#define WDT_WDTRCR    (*(volatile uint8_t *)0x00088026u)

bool reboot_command_byte(unsigned *matched, uint8_t byte)
{
    static const char command[] = "REBOOT_FIRMWARE";
    if (byte == '\r' || byte == '\n') {
        bool complete = *matched == sizeof command - 1u;
        *matched = 0;
        return complete;
    }
    if (*matched < sizeof command - 1u && byte == (uint8_t)command[*matched]) {
        ++*matched;
    } else {
        *matched = sizeof command; // 改行までこの行を無視する。
    }
    return false;
}

_Noreturn void reboot_to_firmware(void)
{
    // GR-SAKURAのローダーがリセット要因を判別できるようにする。
    SYSTEM_RSTSR0 &= 0u;
    SYSTEM_RSTSR1 = 0u;
    SYSTEM_RSTSR2 &= 0u;
    WDT_WDTCR = 0x3310u;
    WDT_WDTRCR = 0x80u; // カウンタが満了したらウォッチドッグがCPUをリセットする。
    WDT_WDTRR = 0x00u;
    WDT_WDTRR = 0xFFu;
    for (;;) {
    }
}
