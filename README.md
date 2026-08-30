# sakura-os

GR-SAKURA / RX63N 向けの小規模な自作 OS。

## 目的

xv6 のような教育用 OS を参考にしつつ、RX63N の制約に合わせてシンプルなカーネルを実装する。

## 目標

RX63N の制限下で実現可能な xv6 の機能に加えて、以下の条件で実装する。

- MPU を利用した簡易メモリ保護 (RX63N には MMU がない)
- UART コンソール
- microSD を利用したファイルシステム
- LCD / タッチパネル対応
- GUI ランチャー
- GR-SAKURA 向けアプリケーションの実行

実装中に最適な選択肢があれば随時考慮する。

将来的には、既存の自作アプリ [sakura-minecraft][1] などを起動できるようにする。
既存アプリは必要に応じて移植または排他的実行を検討する。

## 対象

| param | value          |
|-------|----------------|
| Board | GR-SAKURA-FULL |
| MCU   | Renesas RX63N  |
| CPU   | RXv1           |
| Clock | 96 MHz         |
| RAM   | 128 KiB        |
| Flash | 1 MiB          |

## 設計

PC 向け OS の完全な再現ではなく、RX63N 向けの小さな OS として設計する。

RX63N には MMU がないため、仮想メモリやページングは実装せず、MPU による簡易的なメモリ保護を利用する予定。

同様の理由で、xv6 の `fork() + exec()` を中心としたプロセス生成モデルではなく、限られた RAM に適した `spawn()` 型のプロセス生成を基本にする予定。

より良い方法があれば随時考慮・更新する。

## 参考文献

下記内容はローカル `./references` にも保持している。 

- [RX63N グループ データシート][2]
- [RX63N グループ ユーザーズマニュアル HW 編][3]
- [RX ファミリ RXv1 ISA ユーザーズマニュアル SW 編][4]
- [xv6 ソースコード][5]
- [xv6 教科書][6]
- [xv6 教科書（日本語訳）][7]

[1]:https://github.com/k-motohashi51/sakura-minecraft
[2]:https://www.renesas.com/ja/document/dst/rx63n-rx631group-datasheet-rev180?r=1054446
[3]:https://www.renesas.com/ja/document/mah/rx63n-group-rx631-group-users-manual-hardware-rev180?r=1054446
[4]:https://www.renesas.com/ja/document/mas/rx-family-rxv1-instruction-set-architecture-users-manual-software-rev130?r=1054446
[5]:https://github.com/mit-pdos/xv6-riscv
[6]:https://pdos.csail.mit.edu/6.828/2019/xv6/book-riscv-rev0.pdf
[7]:https://www.sugawara-lab.jp/fig/xv6-riscv-jpn.pdf
