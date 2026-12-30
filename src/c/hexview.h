#pragma once

typedef void (*hexview_px)(void *ctx, int x, int y);

// line 0 is the title, then two lines of 16 hex chars per block
void hexview_draw(const char *text, hexview_px px, void *ctx);
