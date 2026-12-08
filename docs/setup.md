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

## 3. Mac から基板に書き込む

GR-SAKURA を USB で 1 台接続し、プロジェクトのルートで実行する。Mac 側では Python 3.11 以上と sakura-ide の書き込み処理を使う。station には同梱されている。OS を単独で使う場合は、同じ親ディレクトリに sakura-ide を clone するか、使用する Python 環境にインストールする。

```sh
make flash
```

初回は、赤い RESET ボタンを押し、Finder に `GR-SAKURA` ドライブが表示されてから実行する。
Mac は `build/sketch.bin` をビルドし、基板のドライブへコピーする。

次回からは、基板でこのカーネルが動作していれば、同じ `make flash` だけで更新できる。
Mac が USB シリアル経由で `REBOOT_FIRMWARE` と改行を送り、基板が書き込みモードで再起動する。
Mac は同じ USB ポートに基板のドライブが現れるのを最大 15 秒待ってからコピーする。
カーネルが応答しない場合は、初回と同じ赤い RESET の手順で書き込める。

