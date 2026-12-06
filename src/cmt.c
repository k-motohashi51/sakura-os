#include <stdint.h>

#define SYSTEM_PRCR     (*(volatile uint16_t *)0x000803FEu)
#define SYSTEM_MSTPCRA  (*(volatile uint32_t *)0x00080010u)
#define SYSTEM_SCKCR    (*(volatile uint32_t *)0x00080020u)
#define SYSTEM_SCKCR3   (*(volatile uint16_t *)0x00080026u)
#define SYSTEM_PLLCR    (*(volatile uint16_t *)0x00080028u)
#define MSTPA_CMT01     (1u << 15)
#define CMT0_CMCOR      (*(volatile uint16_t *)0x00088006u)
#define CMT0_CMCR       (*(volatile uint16_t *)0x00088002u)
#define CMT_CMSTR0      (*(volatile uint16_t *)0x00088000u)
#define CMT0_CMCNT      (*(volatile uint16_t *)0x00088004u)
#define CMT_STR0        (1u << 0)
#define ICU_IR028       (*(volatile uint8_t  *)0x0008701Cu)

// CMT0 の割り込み優先度を設定
#define ICU_IER03       (*(volatile uint8_t  *)0x00087203u)
#define ICU_IPR004      (*(volatile uint8_t  *)0x00087304u)
#define ICU_IEN_CMI0    (1u << 4)

static volatile uint32_t cmt0_ticks;

void cmt_enable_unit0(void)
{
    SYSTEM_PRCR = 0xA502u;          // モジュールストップ設定への書き込みを許可
    SYSTEM_MSTPCRA &= ~MSTPA_CMT01; // ビット15を0にしてCMT0・CMT1の停止を解除
    (void)SYSTEM_MSTPCRA;           // 書き込み先を読み戻す
    SYSTEM_PRCR = 0xA500u;          // 再び書き込みを保護
}

void cmt0_set_compare(uint16_t compare_value)
{
    CMT0_CMCOR = compare_value;
}

void cmt0_configure(void)
{
    CMT0_CMCR = 0x00C0u;
}

void cmt0_reset_counter(void)
{
    CMT_CMSTR0 &= (uint16_t)~CMT_STR0;  // CMT0を止める
    CMT0_CMCNT = 0u;                    // 現在のカウントをゼロに戻す
}

void cmt0_start(void)
{
    CMT_CMSTR0 |= CMT_STR0;
}

uint8_t cmt0_compare_pending(void)
{
    return ICU_IR028 & 1u;
}

void cmt0_clear_compare_request(void)
{
    ICU_IR028 = 0u;
}

void cmt0_wait_compare(uint16_t compare_value)
{
    cmt0_reset_counter();
    cmt0_configure();
    cmt0_set_compare(compare_value);
    cmt0_clear_compare_request();
    cmt0_start();

    while (cmt0_compare_pending() == 0u) {
    }

    cmt0_reset_counter();
    cmt0_clear_compare_request();  // 今回の待ちに使った比較一致要求を消す
}

// GR-SAKURA-FULLの主発振子は12 MHz。内蔵発振器は仕様の上限周波数で
// 計算し、個体差があってもLCDが必要とする待ち時間を確保する。
static uint32_t pclkb_hz_for_delay(void)
{
    uint32_t source_hz;
    switch ((SYSTEM_SCKCR3 >> 8) & 7u) {
    case 0:  // LOCO
        source_hz = 143750u;
        break;
    case 1:  // HOCO
        source_hz = 55000000u;
        break;
    case 2:  // メインクロック
        source_hz = 12000000u;
        break;
    case 3:  // サブクロック
        source_hz = 32768u;
        break;
    case 4: {
        uint16_t pll = SYSTEM_PLLCR;
        uint32_t pll_input_hz = 12000000u >> (pll & 3u);
        source_hz = pll_input_hz * (1u + ((pll >> 8) & 0x3Fu));
        break;
    }
    default:
        return 50000000u;  // PCLKBの仕様上限
    }
    return source_hz >> ((SYSTEM_SCKCR >> 8) & 0x0Fu);
}

void cmt0_wait_ms(uint16_t milliseconds)
{
    const uint32_t pclkb_hz = pclkb_hz_for_delay();
    while (milliseconds > 0u) {
        // PCLKBの8分周なら、55 MHzで計算しても8 msは16ビットに収まる。
        uint16_t interval_ms = milliseconds > 8u ? 8u : milliseconds;
        uint32_t ticks = (pclkb_hz * interval_ms + 7999u) / 8000u;
        cmt0_wait_compare((uint16_t)(ticks - 1u));
        milliseconds -= interval_ms;
    }
}

__attribute__((interrupt))
void cmt0_interrupt_handler(void)
{
    cmt0_ticks++;
}

uint32_t cmt0_get_ticks(void)
{
    return cmt0_ticks;
}

// CMT0 の割り込み優先度を設定
void cmt0_configure_interrupt_priority(void)
{
    ICU_IER03 &= (uint8_t)~ICU_IEN_CMI0;
    ICU_IPR004 = 1u;
}

// PCLKB=48MHz, 48MHz / 8分周 / 100(s->ms) = 60K per 10 ms
void cmt0_prepare_periodic_tick(void)
{
    cmt0_configure();
    cmt0_set_compare(59999u);
}

void cmt0_enable_interrupt(void)
{
    ICU_IER03 |= ICU_IEN_CMI0;
}