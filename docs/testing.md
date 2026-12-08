# テスト

`make test` は Mac の C コンパイラで tick ログの書式と最大長を確認します。実機と RX ツールチェーンは単体テストには不要です。

`make test-boot` は実機用イメージを sim で起動し、描画と RX 命令トレースを検証します。`tests/boot-screen.sha256` は 320×240 の RGB 画素列の SHA-256 です。現行画面は起動メッセージ、診断表示、3点の校正マーカー、点灯した tick 表示を含みます。画面仕様を変更するときは描画内容から期待値を確認してください。

旧版 `b03bc05` の起動画面を確認する場合は、そのビルドを指定します。

```sh
python3 ../sakura-sim/tests/verify_boot.py /path/to/old-os/build/sketch.bin --elf /path/to/old-os/build/kernel.elf
```

実機では USB モニターで tick 行を受信し、タッチ操作で座標と押下・解放が報告されることを確認します。
