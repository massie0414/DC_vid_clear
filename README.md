# DC_vid_clear

KallistiOS の `vid_clear()` を使って、ドリームキャストの画面全体を指定した色で塗りつぶすサンプルプログラムです。

## vid_clear() について

```c
void vid_clear(uint8_t r, uint8_t g, uint8_t b);
```

- 現在の描画先フレームバッファ（`vram_s` / `vram_l` が指す領域）全体を、指定した RGB（各 0〜255）で塗りつぶします。
- 内部ではストアキューを使って高速に書き込みます。
- ピクセルモード（RGB555 / RGB565 / RGB0888 など）への変換は KallistiOS が行うので、8bit の RGB 値をそのまま渡せます。
- マルチバッファ時は「表示中」ではなく「次に表示する（描画中の）」フレームバッファがクリアされます。

## 動作内容

- 画面モードは 640x480 / RGB565 です。
- 毎フレーム `vid_clear(r, g, b)` で背景を塗りつぶし、その上に BIOS フォントで現在の色の値を表示します。
- フレームバッファ 2 枚のダブルバッファにして `vid_flip()` で切り替えるため、クリア途中の画面は見えません。
- 起動直後は自動モードで、背景色が虹色に変化し続けます。
- ボタン操作で、プリセット色の切り替えや R / G / B の値の個別調整ができます。

## 操作方法

| ボタン | 動作 |
| --- | --- |
| A | 次のプリセット色（Black / White / Red / Green / Blue / Yellow / Cyan / Magenta / Orange / Gray） |
| B | 前のプリセット色 |
| 十字キー 上 / 下 | 調整するチャンネル（R / G / B）を選択 |
| 十字キー 左 / 右 | 選択中のチャンネルの値を増減（押しっぱなしで連続変化） |
| Y | 自動モード（虹色）の ON / OFF |
| START | 終了 |

A / B / 十字キー左右を押すと自動モードは OFF になります。

## 必要な環境

- [DreamSDK](https://dreamsdk.org/)（`C:\DreamSDK` にインストール）
- [Flycast](https://github.com/flyinghead/flycast)（`C:\flycast\flycast.exe`）

## ビルド

PowerShell またはコマンドプロンプトから：

```powershell
.\build.bat
```

DreamSDK Shell を使う場合は、このフォルダで次を実行します。

```sh
make
```

ビルドに成功すると `vid_clear.elf` が生成されます。`build.bat clean` または `make clean` で生成物を削除できます。

## 実行（Flycast）

```powershell
.\run.bat
```

`vid_clear.elf` が無い場合は先にビルドしてから、Flycast で ELF を直接起動します。

実機で dcload を使う場合は、DreamSDK Shell から `make run` で `dc-tool` 経由の転送ができます。

## 注意点

`vid_set_mode()` に `DM_MULTIBUFFER` を付けると、KallistiOS は VRAM 全体を使ってフレームバッファを確保します（640x480 / RGB565 では 13 枚）。この状態では Flycast で画面が表示されなかったため、本サンプルでは次のようにフレームバッファを 2 枚に限定しています。

```c
vid_set_mode(DM_640x480, PM_RGB565);

vid_mode_t mode = *vid_mode;
mode.fb_count = 2;
vid_set_mode_ex(&mode);
vid_flip(0);   /* 0 番を表示、1 番を描画先にする */
```

## ファイル構成

| ファイル | 内容 |
| --- | --- |
| `main.c` | サンプル本体 |
| `Makefile` | KallistiOS 用 Makefile |
| `build.bat` | DreamSDK 環境で `make` を実行するスクリプト |
| `run.bat` | Flycast でサンプルを起動するスクリプト |
