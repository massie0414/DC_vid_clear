/*
 * vid_clear サンプル (KallistiOS / Dreamcast)
 *
 * vid_clear(r, g, b) で画面全体を指定した色で塗りつぶします。
 * 毎フレーム vid_clear() で背景をクリアし、その上に BIOS フォントで
 * 現在の色を表示します。フレームバッファ 2 枚のダブルバッファと vid_flip() を
 * 使っているので、クリアと描画の途中経過は画面に見えません。
 *
 * 操作:
 *   A          : 次のプリセット色
 *   B          : 前のプリセット色
 *   十字キー上下 : 調整するチャンネル (R / G / B) を選択
 *   十字キー左右 : 選択中のチャンネルの値を増減 (押しっぱなしで連続変化)
 *   Y          : 自動モード (虹色に変化) の ON/OFF (初期値 ON)
 *   START      : 終了
 */

#include <kos.h>
#include <stdint.h>
#include <stdbool.h>

#define SCREEN_W 640

typedef struct {
    uint8_t     r, g, b;
    const char *name;
} preset_t;

static const preset_t presets[] = {
    {   0,   0,   0, "Black"   },
    { 255, 255, 255, "White"   },
    { 255,   0,   0, "Red"     },
    {   0, 255,   0, "Green"   },
    {   0,   0, 255, "Blue"    },
    { 255, 255,   0, "Yellow"  },
    {   0, 255, 255, "Cyan"    },
    { 255,   0, 255, "Magenta" },
    { 255, 128,   0, "Orange"  },
    {  64,  64,  64, "Gray"    },
};

#define NUM_PRESETS (sizeof(presets) / sizeof(presets[0]))

/* 色相 (0-1535) から虹色の RGB を求める */
static void hue_to_rgb(int hue, uint8_t *r, uint8_t *g, uint8_t *b) {
    int x = hue & 255;

    switch(hue >> 8) {
        case 0:  *r = 255;     *g = x;       *b = 0;       break;
        case 1:  *r = 255 - x; *g = 255;     *b = 0;       break;
        case 2:  *r = 0;       *g = 255;     *b = x;       break;
        case 3:  *r = 0;       *g = 255 - x; *b = 255;     break;
        case 4:  *r = x;       *g = 0;       *b = 255;     break;
        default: *r = 255;     *g = 0;       *b = 255 - x; break;
    }
}

/* vram_s の (x, y) に文字列を描画 (背景を黒で塗るので、どの色の上でも読める) */
#define TEXT(x, y, ...) \
    bfont_draw_str_fmt(vram_s + (y) * SCREEN_W + (x), SCREEN_W, true, __VA_ARGS__)

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;

    /* 640x480 / RGB565 に設定 */
    vid_set_mode(DM_640x480, PM_RGB565);

    /* フレームバッファを 2 枚にしてダブルバッファにする。
       (DM_MULTIBUFFER を付けると VRAM 全体 = 13 枚を確保し、
        Flycast では画面が表示されなかったため、2 枚に限定しています) */
    vid_mode_t mode = *vid_mode;
    mode.fb_count = 2;
    vid_set_mode_ex(&mode);
    vid_flip(0);   /* 0 番を表示、1 番を描画先 (vram_s) にする */

    uint8_t  rgb[3] = { 0, 0, 0 };   /* 現在の色 (R, G, B) */
    size_t   preset = 0;             /* 現在のプリセット番号 */
    int      channel = 0;            /* 調整中のチャンネル (0:R 1:G 2:B) */
    int      hue = 0;                /* 自動モードの色相 */
    bool     auto_mode = true;
    uint32_t prev_buttons = 0;
    bool     running = true;

    while(running) {
        /* ---- 入力 ---- */
        maple_device_t *dev = maple_enum_type(0, MAPLE_FUNC_CONTROLLER);
        uint32_t buttons = 0;

        if(dev) {
            cont_state_t *st = (cont_state_t *)maple_dev_status(dev);
            if(st)
                buttons = st->buttons;
        }

        uint32_t pressed = buttons & ~prev_buttons;   /* 押した瞬間だけ立つ */
        prev_buttons = buttons;

        if(pressed & CONT_START)
            running = false;

        if(pressed & CONT_Y)
            auto_mode = !auto_mode;

        if(pressed & (CONT_A | CONT_B)) {
            if(pressed & CONT_A)
                preset = (preset + 1) % NUM_PRESETS;
            else
                preset = (preset + NUM_PRESETS - 1) % NUM_PRESETS;

            rgb[0] = presets[preset].r;
            rgb[1] = presets[preset].g;
            rgb[2] = presets[preset].b;
            auto_mode = false;
        }

        if(pressed & CONT_DPAD_UP)
            channel = (channel + 2) % 3;
        if(pressed & CONT_DPAD_DOWN)
            channel = (channel + 1) % 3;

        if(buttons & (CONT_DPAD_LEFT | CONT_DPAD_RIGHT)) {
            int v = rgb[channel] + ((buttons & CONT_DPAD_RIGHT) ? 2 : -2);
            rgb[channel] = (uint8_t)(v < 0 ? 0 : (v > 255 ? 255 : v));
            auto_mode = false;
        }

        if(auto_mode) {
            hue = (hue + 4) % 1536;
            hue_to_rgb(hue, &rgb[0], &rgb[1], &rgb[2]);
        }

        /* ---- 描画 ---- */

        /* ここが本サンプルの主役: 描画先フレームバッファ全体を指定色で塗りつぶす */
        vid_clear(rgb[0], rgb[1], rgb[2]);

        TEXT(32, 32, "vid_clear(%3u, %3u, %3u);", rgb[0], rgb[1], rgb[2]);
        TEXT(32, 64, "Mode: %s", auto_mode ? "AUTO (rainbow)" : "MANUAL");
        TEXT(32, 88, "Preset: %s", presets[preset].name);

        static const char ch_name[3] = { 'R', 'G', 'B' };
        for(int i = 0; i < 3; i++)
            TEXT(32, 128 + i * 24, "%c %c = %3u", i == channel ? '>' : ' ',
                 ch_name[i], rgb[i]);

        TEXT(32, 360, "A/B : preset color");
        TEXT(32, 384, "UP/DOWN : select R/G/B");
        TEXT(32, 408, "LEFT/RIGHT : change value");
        TEXT(32, 432, "Y : auto ON/OFF   START : exit");

        /* 描き終えたバッファを表示し、次のバッファを描画先にする */
        vid_waitvbl();
        vid_flip(-1);
    }

    /* 終了前に画面を黒でクリア */
    vid_clear(0, 0, 0);
    vid_flip(-1);
    vid_clear(0, 0, 0);

    return 0;
}
