#ifndef SAKURA_REBOOT_H
#define SAKURA_REBOOT_H

#include <stdbool.h>
#include <stdint.h>

bool reboot_command_byte(unsigned *matched, uint8_t byte);
_Noreturn void reboot_to_firmware(void);

#endif
