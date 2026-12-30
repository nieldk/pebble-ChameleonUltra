#include "hexview.h"
#include "font5x8.h"

#define CW 5
#define LEFT 8
#define HEX_COLS 16
#define ASCII_X (LEFT + HEX_COLS * CW + 8)

static void glyph(char c, int x, int y, hexview_px px, void *ctx) {
    if (c < 32 || c > 126) {
        return;
    }
    for (int r = 0; r < 8; r++) {
        for (int b = 0; b < CW; b++) {
            if (FONT5X8[c - 32][r] & (0x10 >> b)) {
                px(ctx, x + b, y + r);
            }
        }
    }
}

static int nibble(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

void hexview_draw(const char *text, hexview_px px, void *ctx) {
    int x = LEFT;
    for (; *text && *text != '\n'; text++, x += CW) {
        glyph(*text, x, 4, px, ctx);
    }

    // two rows per block, wider gap between blocks
    for (int row = 0; *text == '\n'; row++) {
        text++;
        const int y = 22 + row * 12 + (row / 2) * 8;
        int i = 0;
        for (; text[i] && text[i] != '\n'; i++) {
            if (i >= HEX_COLS) {
                continue;
            }
            glyph(text[i], LEFT + i * CW, y, px, ctx);
            if (i & 1) {
                const int hi = nibble(text[i - 1]);
                const int lo = nibble(text[i]);
                char c = '-';   // unreadable
                if (hi >= 0 && lo >= 0) {
                    const int v = hi << 4 | lo;
                    c = v >= 32 && v <= 126 ? v : '.';
                }
                glyph(c, ASCII_X + (i / 2) * CW, y, px, ctx);
            }
        }
        text += i;
    }
}
