# Development environment

## Host

- macOS
- Apple Silicon

```
$ uname -m
arm64
```

## Target

| param          | value                        |
| -------------- | ---------------------------- |
| Board          | GR-SAKURA-FULL               |
| MCU            | Renesas RX63N / R5F563NBDxFP |
| ISA            | RXv1                         |
| GCC target CPU | RX600                        |
| Data endian    | little endian                |

## 1. Toolchain

GCC for Renesas RX 14.2.0.202607-GNURX

```
$ which rx-elf-gcc
/Users/<user>/opt/rx-elf/bin/rx-elf-gcc

$ rx-elf-gcc --version
rx-elf-gcc (GCC) 14.2.0

$ rx-elf-gcc -dumpmachine
rx-elf
```

RX63N向けのコンパイルでは以下を基本とする。
```
-mcpu=rx600
-mlittle-endian-data
```
GCC RX Options:
https://gcc.gnu.org/onlinedocs/gcc-14.1.0/gcc/RX-Options.html

## 2. Build system

not yet
## 3. Linker script

not yet

## 4. Startup

not yet

## 5. Binary generation

not yet

## 6. Flashing

not yet
