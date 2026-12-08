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

## 2. ビルド

ルートで `make` を実行すると、`build/sketch.bin`、`build/sketch.elf`、`build/sketch.map` が揃います。既存の `kernel.elf` と `kernel.map` も使えます。[テスト手順](testing.md)

## 3. 基板への書き込み

station で `make ide` を実行し、`sakura-os` の **Board → Build & Flash** を押します。初回の書き込みは基板の赤い RESET ボタンで書き込みモードにします。
