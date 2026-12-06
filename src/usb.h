#ifndef SAKURA_USB_H
#define SAKURA_USB_H

#include <stdbool.h>
#include <stdint.h>

enum { USB_BULK_SIZE = 64 };

void usb0_enable_module(void);
void usb0_attach_if_powered(void);
void usb0_poll_device_reply(uint16_t vendor_id, uint16_t product_id);
bool usb0_cdc_is_open(void);
uint16_t usb0_read_bulk_out(uint8_t data[USB_BULK_SIZE]);
bool usb0_try_write_bulk_in(const uint8_t *data, uint16_t length);

#endif
