#include "usb.h"

#define SYSTEM_PRCR     (*(volatile uint16_t *)0x000803FEu)
#define SYSTEM_MSTPCRB  (*(volatile uint32_t *)0x00080014u)
#define MSTPB_USB0      (1u << 19)

// USB0 のクロック供給を許可
#define USB0_SYSCFG     (*(volatile uint16_t *)0x000A0000u)
#define USB0_CFIFOSEL   (*(volatile uint16_t *)0x000A0020u)
#define USB0_CFIFO8     (*(volatile uint8_t *)0x000A0014u)
#define USB0_CFIFOCTR   (*(volatile uint16_t *)0x000A0022u)
#define USB0_D0FIFOSEL  (*(volatile uint16_t *)0x000A0028u)
#define USB0_D1FIFOSEL  (*(volatile uint16_t *)0x000A002Cu)
#define USB0_D1FIFO8    (*(volatile uint8_t *)0x000A001Cu)
#define USB0_D1FIFOCTR  (*(volatile uint16_t *)0x000A002Eu)
#define USB_BRDY_PIPE1  (1u << 1)
#define USB0_BRDYSTS    (*(volatile uint16_t *)0x000A0046u)
#define USB0_BEMPSTS    (*(volatile uint16_t *)0x000A004Au)
#define USB0_PIPESEL    (*(volatile uint16_t *)0x000A0064u)
#define USB0_PIPECFG    (*(volatile uint16_t *)0x000A0068u)
#define USB0_PIPEMAXP   (*(volatile uint16_t *)0x000A006Cu)
#define USB0_PIPEPERI   (*(volatile uint16_t *)0x000A006Eu)
#define USB0_PIPECTR(n) (*(volatile uint16_t *)(uintptr_t)(0x000A0070u + 2u * ((n) - 1u)))
#define USB0_D0FIFO8    (*(volatile uint8_t *)0x000A0018u)
#define USB0_D0FIFOCTR  (*(volatile uint16_t *)0x000A002Au)
#define USB_PIPE_PBUSY  (1u << 5)
#define USB_PIPE_SQCLR  (1u << 8)
#define USB_PIPE_ACLRM  (1u << 9)
#define USB_PID_NAK     0u
#define USB_PID_STALL   2u
#define USB_DVSQ_MASK   (7u << 4)
#define USB_DVSQ_DEFAULT (1u << 4)
#define USB_DVST        (1u << 12)
#define USB_CFIFO_FRDY  (1u << 13)
#define USB_CFIFO_BVAL  (1u << 15)  // CFIFOCTR のビット15
#define USB_CFIFO_ISEL  (1u << 5)
#define USB0_INTSTS0    (*(volatile uint16_t *)0x000A0040u)
#define USB0_DCPCTR     (*(volatile uint16_t *)0x000A0060u)
#define USB_DCP_PID_BUF 0x0001u     // EP0の制御レジスタ DCPCTR の下位2ビットの値 01
#define USB_VALID       (1u << 3)
#define USB_CTRT        (1u << 11)
#define USB_SCKE        (1u << 10)
#define USB_USBE        (1u << 0)

// ステータス段階
#define USB_CTSQ_NO_DATA_STATUS 0x0005u // データ段階のない要求のステータス段階
#define USB_CTSQ_MASK           0x0007u
#define USB_CTSQ_READ_STATUS    0x0002u
#define USB_CTSQ_READ_DATA      0x0001u // USB回路が「Macが基板からデータを読む段階」にいることを示す
#define USB_CTSQ_WRITE_DATA     0x0003u
#define USB_CTSQ_WRITE_STATUS   0x0004u
#define USB_DCP_CCPL            (1u << 2)

// ファンクションモード
#define USB_DPRPU       (1u << 4)  // D+ のプルアップ
#define USB_DRPD        (1u << 5)  // D+ と D− のプルダウン
#define USB_DCFM        (1u << 6)  // 0: デバイス側、1: ホスト側

#define PORT1_PDR       (*(volatile uint8_t *)0x0008C001u)
#define PORT1_PMR       (*(volatile uint8_t *)0x0008C061u)
#define MPC_PWPR        (*(volatile uint8_t *)0x0008C11Fu)
#define MPC_P16PFS      (*(volatile uint8_t *)0x0008C14Eu)
#define VBUS_PIN        (1u << 6)

#define MPC_P14PFS      (*(volatile uint8_t *)0x0008C14Cu)
#define DPUPE_PIN       (1u << 4)

// SETUP 要求の中身を読み取りに使う
#define USB0_USBREQ     (*(volatile uint16_t *)0x000A0054u)
#define USB0_USBVAL     (*(volatile uint16_t *)0x000A0056u)
#define USB0_USBINDX    (*(volatile uint16_t *)0x000A0058u)
#define USB0_USBLENG    (*(volatile uint16_t *)0x000A005Au)

#define USB_EP0_MAX_PACKET_SIZE 64u

struct usb_setup_request {
    uint16_t request;
    uint16_t value;
    uint16_t index;
    uint16_t length;
};

struct usb_device_reply {
    uint8_t data[18];
    uint16_t length;
    bool use_configuration;
};

const uint8_t usb_device_descriptor_prefix[] = {
    18u,                        // bLength：完成したディスクリプタ全体の長さ
    0x01u,                      // bDescriptorType：デバイスディスクリプタ
    0x00u, 0x02u,               // bcdUSB：USB 2.00（下位バイトから）
    0x02u,                      // bDeviceClass：通信デバイスクラス（CDC）
    0x00u,                      // bDeviceSubClass
    0x00u,                      // bDeviceProtocol
    USB_EP0_MAX_PACKET_SIZE,    // bMaxPacketSize0：実機で確認した EP0 の最大値
};

enum {
    USB_CONFIG_HEADER_LENGTH = 9,
    USB_CONFIG_TOTAL_LENGTH = 67
};

enum {
    USB_BULK_OUT = 0x01,
    USB_BULK_IN = 0x82,
    USB_NOTIFY_IN = 0x83,
    USB_NOTIFY_SIZE = 8
};

static const uint8_t usb_configuration_descriptor[] = {
    // 構成ヘッダ。先頭9バイトは実機で確認した値
    USB_CONFIG_HEADER_LENGTH, 0x02, USB_CONFIG_TOTAL_LENGTH, 0x00, 2, 1, 0, 0x80, 50,

    // インターフェース0：CDCの制御と通知
    9, 0x04, 0, 0, 1, 0x02, 0x02, 0, 0,
    5, 0x24, 0x00, 0x10, 0x01,       // CDCのバージョン 1.10
    4, 0x24, 0x02, 0x02,             // ACMが扱う制御要求
    5, 0x24, 0x06, 0, 1,             // 制御用の0番とデータ用の1番を関連付ける
    5, 0x24, 0x01, 0, 1,             // Call Management
    7, 0x05, USB_NOTIFY_IN, 0x03, USB_NOTIFY_SIZE, 0, 0xFF, // EP3 IN：基板からMacへの通知

    // インターフェース1：シリアルデータの送受信
    9, 0x04, 1, 0, 2, 0x0A, 0, 0, 0,
    7, 0x05, USB_BULK_OUT, 0x02, USB_BULK_SIZE, 0, 0,   // EP1 OUT：Macから基板へ
    7, 0x05, USB_BULK_IN, 0x02, USB_BULK_SIZE, 0, 0    // EP2 IN：基板からMacへ
};

_Static_assert(
    sizeof usb_configuration_descriptor == USB_CONFIG_TOTAL_LENGTH,
    "configuration descriptor length mismatch");

void usb_build_device_descriptor(uint8_t out[18], uint16_t vendor_id, uint16_t product_id)
{
    for (unsigned i = 0; i < sizeof usb_device_descriptor_prefix; ++i) {
        out[i] = usb_device_descriptor_prefix[i];
    }

    out[8]  = (uint8_t)vendor_id;           // idVendor 下位バイト
    out[9]  = (uint8_t)(vendor_id >> 8);    // idVendor 上位バイト
    out[10] = (uint8_t)product_id;
    out[11] = (uint8_t)(product_id >> 8);
    out[12] = 0x00;                         // bcdDevice = 0x0100（1.00）
    out[13] = 0x01;
    out[14] = 0;                            // iManufacturer
    out[15] = 0;                            // iProduct
    out[16] = 0;                            // iSerialNumber
    out[17] = 1;                            // bNumConfigurations
}

bool usb_is_device_descriptor_request(uint16_t request, uint16_t value, uint16_t index)
{
    return request == 0x0680u && value == 0x0100u && index == 0u;
}

// CPUが構成ディスクリプタの要求を見分けられるようにする
bool usb_is_configuration_descriptor_request(
    uint16_t request,
    uint16_t value,
    uint16_t index)
{
    return request == 0x0680u && value == 0x0200u && index == 0u;
}

uint16_t usb_descriptor_reply_length(uint16_t requested, uint16_t available)
{
    return requested < available ? requested : available;
}

// 次の1パケットの長さを求める
uint16_t usb_ep0_packet_length(uint16_t total, uint16_t offset)
{
    if (offset >= total) {
        return 0;
    }

    return usb_descriptor_reply_length(total - offset, USB_EP0_MAX_PACKET_SIZE);
}

bool usb_prepare_device_reply(
    const struct usb_setup_request *setup,
    uint16_t vendor_id, uint16_t product_id,
    struct usb_device_reply *reply)
{
    reply->use_configuration = false;
    reply->length = 0;
    if (!usb_is_device_descriptor_request(setup->request, setup->value, setup->index)) {
        return false;
    }

    usb_build_device_descriptor(reply->data, vendor_id, product_id);
    reply->length = usb_descriptor_reply_length(setup->length, sizeof reply->data);
    return true;
}

static bool usb_prepare_descriptor_reply(
    const struct usb_setup_request *setup,
    uint16_t vendor_id, uint16_t product_id,
    struct usb_device_reply *reply)
{
    if (!usb_is_configuration_descriptor_request(setup->request, setup->value,
                                                 setup->index)) {
        return usb_prepare_device_reply(setup, vendor_id, product_id, reply);
    }

    reply->use_configuration = true;
    reply->length = usb_descriptor_reply_length(setup->length,
                                               sizeof usb_configuration_descriptor);
    return reply->length != 0u;
}

static bool usb0_select_ep0_fifo(uint16_t direction)
{
    const uint16_t mask = 0x000Fu | USB_CFIFO_ISEL | (1u << 10);
    if ((USB0_CFIFOSEL & mask) != direction) {
        USB0_CFIFOSEL = direction;
    }
    return (USB0_CFIFOSEL & mask) == direction;
}

static bool usb0_try_write_ep0_packet(const uint8_t *data, uint16_t length)
{
    if (length == 0u || length > USB_EP0_MAX_PACKET_SIZE) {
        return false;
    }

    // CPUが、FIFOの設定がEP0・書き込み方向・8ビット幅かを確認する
    if (!usb0_select_ep0_fifo(USB_CFIFO_ISEL)) {
        return false;
    }

    // USB回路がFRDYを1にすると、CPUはFIFOに書き込める
    if ((USB0_CFIFOCTR & USB_CFIFO_FRDY) == 0u) {
        return false;
    }

    if (USB0_BEMPSTS & 1u) {
        USB0_BEMPSTS = (uint16_t)~1u;
    }
    for (uint16_t i = 0; i < length; ++i) {
        USB0_CFIFO8 = data[i];
    }

    if (length < USB_EP0_MAX_PACKET_SIZE) {
        USB0_CFIFOCTR = USB_CFIFO_BVAL;
    }
    USB0_DCPCTR = USB_DCP_PID_BUF;
    return true;
}

bool usb0_try_write_device_reply(
    const struct usb_device_reply *reply,
    uint16_t *offset)
{
    const uint8_t *source = reply->data;
    uint16_t available = sizeof reply->data;

    if (reply->use_configuration) {
        source = usb_configuration_descriptor;
        available = sizeof usb_configuration_descriptor;
    }

    if (reply->length > available) {
        return false;
    }

    uint16_t count = usb_ep0_packet_length(reply->length, *offset);
    if (count == 0u) {
        return false;
    }

    if (!usb0_try_write_ep0_packet(source + *offset, count)) {
        return false;
    }

    *offset += count;
    return true;
}

// ステータス段階
bool usb0_try_allow_read_status(void)
{
    uint16_t status = USB0_INTSTS0;

    // CPUは、新しいSETUP要求がある場合や、まだステータス段階に
    // 入っていない場合は、完了を許可せずに戻る。
    if ((status & USB_VALID) != 0u ||
        (status & USB_CTSQ_MASK) != USB_CTSQ_READ_STATUS) {
        return false;
    }

    // 1 | 4 = 5, ビット0で PID = BUF を保ち、ビット2で CCPL = 1
    USB0_DCPCTR = USB_DCP_PID_BUF | USB_DCP_CCPL;
    return true;
}

static bool usb0_try_finish_write(uint16_t expected_stage)
{
    uint16_t status = USB0_INTSTS0;
    if ((status & (USB_VALID | USB_CTRT)) != 0u ||
        (status & USB_CTSQ_MASK) != expected_stage) {
        return false;
    }

    USB0_DCPCTR = USB_DCP_PID_BUF;
    USB0_DCPCTR = USB_DCP_PID_BUF | USB_DCP_CCPL;
    return true;
}

bool usb0_try_allow_no_data_status(void)
{
    return usb0_try_finish_write(USB_CTSQ_NO_DATA_STATUS);
}

static void usb0_select_device_pins(void)
{
    const uint8_t pins = VBUS_PIN | DPUPE_PIN;
    PORT1_PDR &= (uint8_t)~pins;  // GPIO として出力しない状態で設定する
    PORT1_PMR &= (uint8_t)~pins;

    MPC_PWPR = 0x00u;
    MPC_PWPR = 0x40u;
    MPC_P16PFS = 0x11u;           // P16 → USB0_VBUS
    MPC_P14PFS = 0x11u;           // P14 → USB0_DPUPE
    MPC_PWPR = 0x00u;
    MPC_PWPR = 0x80u;

    PORT1_PMR |= pins;            // ここから両端子を USB0 が使う
}

void usb0_enable_module(void)
{
    SYSTEM_PRCR = 0xA502u;         // モジュールストップ設定への書き込みを許可
    SYSTEM_MSTPCRB &= ~MSTPB_USB0; // USB0 の停止を解除
    (void)SYSTEM_MSTPCRB;          // 書き込んだレジスタを読み戻す
    SYSTEM_PRCR = 0xA500u;         // 書き込み保護を戻す
    USB0_SYSCFG |= USB_SCKE;
    if ((USB0_SYSCFG & USB_SCKE) != 0u) {
        USB0_SYSCFG |= USB_USBE;

        // ファンクションモード
        USB0_SYSCFG &= (uint16_t)~(USB_DPRPU | USB_DRPD);
        if ((USB0_SYSCFG & (USB_DPRPU | USB_DRPD)) == 0u) {
            USB0_SYSCFG &= (uint16_t)~USB_DCFM;
            usb0_select_device_pins();
            USB0_CFIFOSEL = USB_CFIFO_ISEL; // CURPIPE と MBW にも 0 が入る
        }
    }
}

// CPUがUSBケーブルの電源（VBUS）を確認してからプルアップをオンにする
#define USB_VBSTS (1u << 7)
bool usb0_device_request_seen;
bool usb0_device_status_allowed;
bool usb0_config1_request_seen;

void usb0_attach_if_powered(void)
{
    if ((USB0_INTSTS0 & USB_VBSTS) != 0u) {
        USB0_SYSCFG |= USB_DPRPU;
    }
}

// Mac から新しい SETUP 要求が届いているか
bool usb0_setup_pending(void)
{
    return (USB0_INTSTS0 & USB_VALID) != 0u;
}

// SETUP 要求の中身を読み取る
void usb0_read_setup_fields(struct usb_setup_request *setup)
{
    setup->request = USB0_USBREQ;
    setup->value   = USB0_USBVAL;
    setup->index   = USB0_USBINDX;
    setup->length  = USB0_USBLENG;
}

// 新しい SETUP 要求を1件取り出す
bool usb0_try_read_setup(struct usb_setup_request *setup)
{
    if (!usb0_setup_pending()) {
        return false;
    }

    USB0_INTSTS0 = (uint16_t)~USB_VALID;

    struct usb_setup_request current;
    usb0_read_setup_fields(&current);

    if (usb0_setup_pending()) {
        return false;
    }

    *setup = current;
    return true;
}

// EPアドレスはMacに渡す構成記述子と共通。パイプ番号はRX63N内部の割り当て。
struct cdc_pipe {
    uint8_t number;
    uint8_t address;
    uint8_t interface;
    uint8_t max_packet;
    uint16_t type;
};


static const struct cdc_pipe cdc_pipes[] = {
    {1, USB_BULK_OUT,  1, USB_BULK_SIZE,   1u << 14},
    {2, USB_BULK_IN,   1, USB_BULK_SIZE,   1u << 14},
    {6, USB_NOTIFY_IN, 0, USB_NOTIFY_SIZE, 2u << 14}
};

static const struct cdc_pipe *usb_find_endpoint(uint16_t address)
{
    for (unsigned i = 0; i < sizeof cdc_pipes / sizeof cdc_pipes[0]; ++i) {
        if (cdc_pipes[i].address == address) {
            return &cdc_pipes[i];
        }
    }
    return 0;
}

// STALL(11) からは STALL(10) を経て NAK に戻す。転送中なら次のポーリングで再試行。
static bool usb0_stop_pipe(uint8_t number)
{
    if ((USB0_PIPECTR(number) & 3u) == 3u) {
        USB0_PIPECTR(number) = USB_PID_STALL;
    }
    USB0_PIPECTR(number) = USB_PID_NAK;
    return (USB0_PIPECTR(number) & (USB_PIPE_PBUSY | 3u)) == 0u;
}

enum { USB_ALL_INTERFACES = 2 };

static bool usb0_configure_pipes(uint8_t interface, bool enable)
{
    // CFIFO は常に EP0。ローダーが使った可能性のある他のFIFOを切り離す。
    USB0_D0FIFOSEL = 0;
    USB0_D1FIFOSEL = 0;
    if (((USB0_D0FIFOSEL | USB0_D1FIFOSEL | USB0_CFIFOSEL) & 0x0Fu) != 0u) {
        return false;
    }

    for (unsigned i = 0; i < sizeof cdc_pipes / sizeof cdc_pipes[0]; ++i) {
        const struct cdc_pipe *pipe = &cdc_pipes[i];
        if (interface != USB_ALL_INTERFACES && interface != pipe->interface) {
            continue;
        }
        if (!usb0_stop_pipe(pipe->number)) {
            return false;
        }
        USB0_PIPESEL = pipe->number;
        if ((USB0_PIPESEL & 0x0Fu) != pipe->number) {
            return false;
        }

        USB0_PIPECTR(pipe->number) = USB_PIPE_ACLRM;
        USB0_PIPECTR(pipe->number) = 0;
        USB0_PIPECTR(pipe->number) = USB_PIPE_SQCLR;
        uint16_t direction = (pipe->address & 0x80u) ? (1u << 4) : 0u;
        USB0_PIPECFG = enable ? pipe->type | direction | (pipe->address & 0x0Fu) : 0u;
        USB0_PIPEMAXP = enable ? pipe->max_packet : 0u;
        USB0_PIPEPERI = 0;
    }
    USB0_PIPESEL = 0;
    if (interface != 0u) {
        USB0_BRDYSTS = (uint16_t)~USB_BRDY_PIPE1;
    }
    if (enable && interface != 0u) {
        USB0_PIPECTR(1) = USB_DCP_PID_BUF;
    }
    return true;
}

enum usb_control_action {
    CONTROL_IDLE,
    SEND_REPLY,
    FINISH_READ,
    RECEIVE_LINE_CODING,
    FINISH_LINE_CODING,
    CONFIGURE_DEVICE,
    SELECT_INTERFACE,
    SET_CONTROL_LINES,
    SET_ENDPOINT_HALT,
    CLEAR_ENDPOINT_HALT,
    STALL_REQUEST
};

static const uint8_t default_line_coding[7] = {0x00, 0xC2, 0x01, 0, 0, 0, 8}; // 115200 8N1
static uint8_t line_coding[sizeof default_line_coding];
static uint8_t configuration;
static uint8_t control_lines;

static void usb_reset_line_settings(void)
{
    for (unsigned i = 0; i < sizeof line_coding; ++i) {
        line_coding[i] = default_line_coding[i];
    }
    control_lines = 0;
}

// request は上位バイトが bRequest、下位バイトが bmRequestType。
static enum usb_control_action usb_decode_setup(
    const struct usb_setup_request *s, uint16_t vendor_id, uint16_t product_id,
    struct usb_device_reply *reply)
{
    reply->use_configuration = false;
    reply->length = 0;
    if (usb_prepare_descriptor_reply(s, vendor_id, product_id, reply)) {
        usb0_device_request_seen = true;
        return SEND_REPLY;
    }

    switch (s->request) {
    case 0x0500: // SET_ADDRESS はUSB回路が処理する
        if (s->value <= 127u && s->index == 0 && s->length == 0) {
            return CONTROL_IDLE;
        }
        break;
    case 0x0900: // SET_CONFIGURATION
        if (s->value <= 1u && s->index == 0 && s->length == 0) {
            if (s->value == 1u) {
                usb0_config1_request_seen = true;
            }
            return CONFIGURE_DEVICE;
        }
        break;
    case 0x0880: // GET_CONFIGURATION
        if (s->value == 0 && s->index == 0 && s->length == 1) {
            reply->data[0] = configuration;
            reply->length = 1;
            return SEND_REPLY;
        }
        break;
    case 0x0080: // GET_STATUS (device)
    case 0x0081: // GET_STATUS (interface)
    case 0x0082: // GET_STATUS (endpoint)
        if (s->value != 0 || s->length != 2) {
            break;
        }
        reply->data[0] = 0;
        if (s->request == 0x0082 && s->index != 0 && s->index != 0x80) {
            const struct cdc_pipe *pipe = usb_find_endpoint(s->index);
            if (!configuration || !pipe) {
                break;
            }
            reply->data[0] = (USB0_PIPECTR(pipe->number) & USB_PID_STALL) != 0;
        }
        if ((s->request == 0x0080 && s->index != 0) ||
            (s->request == 0x0081 && (!configuration || s->index > 1u))) {
            break;
        }
        reply->data[1] = 0;
        reply->length = 2;
        return SEND_REPLY;
    case 0x0102: // CLEAR_FEATURE(ENDPOINT_HALT)
    case 0x0302: // SET_FEATURE(ENDPOINT_HALT)
        if (configuration && s->value == 0 && s->length == 0 && usb_find_endpoint(s->index)) {
            return s->request == 0x0102 ? CLEAR_ENDPOINT_HALT : SET_ENDPOINT_HALT;
        }
        break;
    case 0x0A81: // GET_INTERFACE
        if (configuration && s->index <= 1u && s->value == 0 && s->length == 1) {
            reply->length = 1;
            reply->data[0] = 0;
            return SEND_REPLY;
        }
        break;
    case 0x0B01: // SET_INTERFACE (alternate setting 0)
        if (configuration && s->index <= 1u && s->value == 0 && s->length == 0) {
            return SELECT_INTERFACE;
        }
        break;
    case 0x2021: // SET_LINE_CODING
    case 0x21A1: // GET_LINE_CODING
        if (!configuration || s->index != 0 || s->value != 0 || s->length != sizeof line_coding) {
            break;
        }
        if (s->request == 0x2021) {
            return RECEIVE_LINE_CODING;
        }
        for (unsigned i = 0; i < sizeof line_coding; ++i) {
            reply->data[i] = line_coding[i];
        }
        reply->length = sizeof line_coding;
        return SEND_REPLY;
    case 0x2221: // SET_CONTROL_LINE_STATE (DTR, RTS)
        if (configuration && s->index == 0 && (s->value & ~3u) == 0 && s->length == 0) {
            return SET_CONTROL_LINES;
        }
        break;
    }
    return STALL_REQUEST;
}

static bool usb0_apply_no_data(enum usb_control_action action, const struct usb_setup_request *s)
{
    switch (action) {
    case CONFIGURE_DEVICE:
        if (!usb0_configure_pipes(USB_ALL_INTERFACES, s->value != 0)) {
            return false;
        }
        break;
    case SELECT_INTERFACE:
        if (!usb0_configure_pipes(s->index, true)) {
            return false;
        }
        break;
    case SET_ENDPOINT_HALT:
    case CLEAR_ENDPOINT_HALT: {
        const struct cdc_pipe *pipe = usb_find_endpoint(s->index);
        if (!usb0_stop_pipe(pipe->number)) {
            return false;
        }
        if (action == SET_ENDPOINT_HALT) {
            USB0_PIPECTR(pipe->number) = USB_PID_STALL;
        } else {
            USB0_PIPECTR(pipe->number) = USB_PIPE_SQCLR;
            if (pipe->address == USB_BULK_OUT) {
                USB0_PIPECTR(pipe->number) = USB_DCP_PID_BUF;
            }
        }
        break;
    }
    case SET_CONTROL_LINES:
        break;
    default:
        return false;
    }

    if (!usb0_try_allow_no_data_status()) {
        return false;
    }
    if (action == CONFIGURE_DEVICE) {
        configuration = s->value;
        usb_reset_line_settings();
    } else if (action == SET_CONTROL_LINES) {
        control_lines = s->value;
    }
    return true;
}

void usb0_poll_device_reply(uint16_t vendor_id, uint16_t product_id)
{
    static struct usb_setup_request setup;
    static struct usb_device_reply reply;
    static enum usb_control_action action;
    static uint16_t offset;
    uint16_t status = USB0_INTSTS0;
    uint16_t stage = status & USB_CTSQ_MASK;

    if ((status & USB_DVST) != 0u) {
        USB0_INTSTS0 = (uint16_t)~USB_DVST;
        if ((status & USB_DVSQ_MASK) == USB_DVSQ_DEFAULT) {
            configuration = 0;
            usb_reset_line_settings();
            action = CONTROL_IDLE;
        }
        return;
    }
    if (status & USB_VALID) {
        action = CONTROL_IDLE;
        offset = 0;
        if (usb0_try_read_setup(&setup)) {
            if (USB0_BRDYSTS & 1u) {
                USB0_BRDYSTS = (uint16_t)~1u;
            }
            if (USB0_BEMPSTS & 1u) {
                USB0_BEMPSTS = (uint16_t)~1u;
            }
            action = usb_decode_setup(&setup, vendor_id, product_id, &reply);
        }
        return;
    }
    if (status & USB_CTRT) {
        USB0_INTSTS0 = (uint16_t)~USB_CTRT;
        return;
    }

    if (action == STALL_REQUEST) {
        // 新しいSETUPを受けるとUSB回路はEP0をNAKに戻す。
        USB0_DCPCTR = (USB0_DCPCTR & 1u) | USB_PID_STALL;
        action = CONTROL_IDLE;
    } else if (action == SEND_REPLY && stage == USB_CTSQ_READ_DATA) {
        if (offset != 0 && !(USB0_BEMPSTS & 1u)) {
            return; // Mac が直前のパケットを受け取るまで次を書かない
        }
        if (usb0_try_write_device_reply(&reply, &offset) && offset == reply.length) {
            action = FINISH_READ;
        }
    } else if (action == FINISH_READ && stage == USB_CTSQ_READ_STATUS) {
        if (usb0_try_allow_read_status()) {
            usb0_device_status_allowed = true;
            action = CONTROL_IDLE;
        }
    } else if (action == RECEIVE_LINE_CODING &&
               (stage == USB_CTSQ_WRITE_DATA || stage == USB_CTSQ_WRITE_STATUS)) {
        if (!usb0_select_ep0_fifo(0)) {
            return;
        }
        USB0_DCPCTR = USB_DCP_PID_BUF;
        if (!(USB0_BRDYSTS & 1u)) {
            return;
        }
        uint16_t fifo = USB0_CFIFOCTR;
        if (!(fifo & USB_CFIFO_FRDY)) {
            return;
        }
        USB0_BRDYSTS = (uint16_t)~1u;
        if ((fifo & 0x01FFu) != sizeof line_coding) {
            USB0_CFIFOCTR = 1u << 14; // BCLR
            action = STALL_REQUEST;
            return;
        }
        for (unsigned i = 0; i < sizeof line_coding; ++i) {
            reply.data[i] = USB0_CFIFO8;
        }
        action = FINISH_LINE_CODING;
    } else if (action == FINISH_LINE_CODING && usb0_try_finish_write(USB_CTSQ_WRITE_STATUS)) {
        for (unsigned i = 0; i < sizeof line_coding; ++i) {
            line_coding[i] = reply.data[i];
        }
        action = CONTROL_IDLE;
    } else if (stage == USB_CTSQ_NO_DATA_STATUS && usb0_apply_no_data(action, &setup)) {
        action = CONTROL_IDLE;
    } else if (stage == 0u || stage == 6u) {
        action = CONTROL_IDLE;
    }
}

bool usb0_cdc_is_open(void)
{
    return configuration == 1u && (control_lines & 1u) != 0u;
}

uint16_t usb0_read_bulk_out(uint8_t data[USB_BULK_SIZE])
{
    if (!configuration || !(USB0_BRDYSTS & USB_BRDY_PIPE1)) {
        return 0;
    }
    USB0_D1FIFOSEL = 1u; // CPUがPIPE1の受信データを8ビット幅で読む。
    if ((USB0_D1FIFOSEL & 0x040Fu) != 1u) {
        return 0;
    }
    uint16_t fifo = USB0_D1FIFOCTR;
    if (!(fifo & USB_CFIFO_FRDY)) {
        return 0;
    }
    USB0_BRDYSTS = (uint16_t)~USB_BRDY_PIPE1;
    uint16_t length = fifo & 0x01FFu;
    if (length == 0u || length > USB_BULK_SIZE) {
        USB0_D1FIFOCTR = 1u << 14; // BCLR
        return 0;
    }
    for (uint16_t i = 0; i < length; ++i) {
        data[i] = USB0_D1FIFO8;
    }
    return length;
}

bool usb0_try_write_bulk_in(const uint8_t *data, uint16_t length)
{
    if (!usb0_cdc_is_open() || length == 0u || length > USB_BULK_SIZE ||
        (USB0_PIPECTR(2) & USB_PID_STALL) != 0u) {
        return false;
    }

    // CPUがD0FIFOの接続先にPIPE2を選び、8ビット幅でアクセスする。
    USB0_D0FIFOSEL = 2u;
    if ((USB0_D0FIFOSEL & 0x040Fu) != 2u ||
        (USB0_D0FIFOCTR & USB_CFIFO_FRDY) == 0u) {
        return false;
    }

    for (uint16_t i = 0; i < length; ++i) {
        USB0_D0FIFO8 = data[i];
    }
    if (length < USB_BULK_SIZE) {
        USB0_D0FIFOCTR = USB_CFIFO_BVAL;
    }
    USB0_PIPECTR(2) = 1u;  // PID = BUF。USB回路がMacのIN要求に応答できる。
    return true;
}
