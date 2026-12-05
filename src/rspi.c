#include <stdint.h>

#define SYSTEM_PRCR     (*(volatile uint16_t *)0x000803FEu)
#define SYSTEM_MSTPCRB  (*(volatile uint32_t *)0x00080014u)
#define MSTPB_RSPI0     (1u << 17)

#define PORTC_PMR       (*(volatile uint8_t *)0x0008C06Cu)
#define MPC_PWPR        (*(volatile uint8_t *)0x0008C11Fu)
#define MPC_PC5PFS      (*(volatile uint8_t *)0x0008C1A5u)
#define MPC_PC6PFS      (*(volatile uint8_t *)0x0008C1A6u)

#define RSPI0_TX_PINS   ((1u << 5) | (1u << 6))

#define RSPI0_SPCR      (*(volatile uint8_t  *)0x00088380u)
#define RSPI0_SPPCR     (*(volatile uint8_t  *)0x00088382u)
#define RSPI0_SPSR      (*(volatile uint8_t  *)0x00088383u)
#define RSPI0_SPSCR     (*(volatile uint8_t  *)0x00088388u)
#define RSPI0_SPBR      (*(volatile uint8_t  *)0x0008838Au)
#define RSPI0_SPDCR     (*(volatile uint8_t  *)0x0008838Bu)
#define RSPI0_SPCR2     (*(volatile uint8_t  *)0x0008838Fu)
#define RSPI0_SPCMD0    (*(volatile uint16_t *)0x00088390u)
#define RSPI0_SPDR      (*(volatile uint32_t *)0x00088384u)

#define RSPI_SPE        (1u << 6)
#define RSPI_MSTR       (1u << 3)
#define RSPI_TXMD       (1u << 1)
#define RSPI_IDLNF      (1u << 1)

void rspi0_enable_module(void)
{
    SYSTEM_PRCR = 0xA502u;
    SYSTEM_MSTPCRB &= ~MSTPB_RSPI0;
    (void)SYSTEM_MSTPCRB;
    SYSTEM_PRCR = 0xA500u;
}

void rspi0_select_tx_pins(void)
{
    PORTC_PMR &= (uint8_t)~RSPI0_TX_PINS;

    MPC_PWPR = 0x00u;
    MPC_PWPR = 0x40u;       // 端子機能レジスタへの書き込みを許可
    MPC_PC5PFS = 0x0Du;     // PC5 → RSPCKA
    MPC_PC6PFS = 0x0Du;     // PC6 → MOSIA
    MPC_PWPR = 0x00u;
    MPC_PWPR = 0x80u;       // 書き込みを再び保護

    PORTC_PMR |= RSPI0_TX_PINS;
}

void rspi0_init(void)
{
    rspi0_enable_module();
    RSPI0_SPCR &= (uint8_t)~RSPI_SPE;
    RSPI0_SPCR = RSPI_MSTR | RSPI_TXMD;

    RSPI0_SPPCR = 0u;        // MOSIを通常出力にする
    RSPI0_SPCR2 = 0u;        // パリティとアイドル割り込みを無効にする
    RSPI0_SPSCR = 0u;        // 全フレームでSPCMD0を使う
    RSPI0_SPBR = 3u;         // BRDV=0のとき、RSPCK = PCLKB / (2 × (3 + 1))
    RSPI0_SPDCR = 0x20u;     // SPDRは32ビット幅でアクセスし、1回に1フレーム転送
    RSPI0_SPCMD0 = 0x0700u;  // 8ビット、MSB先頭、モード0、BRDV=0

    rspi0_select_tx_pins();
    (void)RSPI0_SPSR;
    RSPI0_SPSR = 0xA0u;      // エラーフラグをクリア。予約ビット7・5には1を書く
    RSPI0_SPCR |= RSPI_SPE;
}

void rspi0_write_byte(uint8_t value)
{
    RSPI0_SPDR = value;
    (void)RSPI0_SPSR;  // 書き込み直後のステータスを1回読み捨てる

    while ((RSPI0_SPSR & RSPI_IDLNF) != 0u) {
    }
}
