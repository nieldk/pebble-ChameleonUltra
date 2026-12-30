#include <pebble.h>
#include "hexview.h"

#define CMD_SCAN 1
#define CMD_NEXT 2
#define CMD_PREV 3
#define CMD_NEXT_JUMP 4
#define CMD_PREV_JUMP 5

static Window *s_window;
static TextLayer *s_text;
static BitmapLayer *s_logo_layer;
static GBitmap *s_logo;
static char s_buf[200];
static Layer *s_hex;

static void show(const char *msg) {
    snprintf(s_buf, sizeof(s_buf), "%s", msg);
    text_layer_set_text(s_text, s_buf);
}

static void hex_pixel(void *ctx, int x, int y) {
    graphics_draw_pixel(ctx, GPoint(x, y));
}

static void hex_update(Layer *layer, GContext *ctx) {
    graphics_context_set_stroke_color(ctx, GColorBlack);
    hexview_draw(s_buf, hex_pixel, ctx);
}

// block data is drawn by s_hex, everything else by s_text
static void set_data(bool on) {
    layer_set_hidden(s_hex, !on);
    layer_set_hidden(text_layer_get_layer(s_text), on);
    layer_mark_dirty(s_hex);
}

// logo on top, text centred below; data screens use the full window
static void set_logo(bool on) {
    GRect b = layer_get_bounds(window_get_root_layer(s_window));
    layer_set_hidden(bitmap_layer_get_layer(s_logo_layer), !on);
    layer_set_frame(text_layer_get_layer(s_text), on ? GRect(0, 72, b.size.w, b.size.h - 72) : b);
    text_layer_set_text_alignment(s_text, on ? GTextAlignmentCenter : GTextAlignmentLeft);
}

static void request(uint8_t cmd) {
    DictionaryIterator *out;
    if (app_message_outbox_begin(&out) != APP_MSG_OK) {
        return;
    }
    dict_write_uint8(out, MESSAGE_KEY_CMD, cmd);
    app_message_outbox_send();
}

static void select_click(ClickRecognizerRef ref, void *ctx) {
    request(CMD_SCAN);
}

static void down_click(ClickRecognizerRef ref, void *ctx) {
    request(CMD_NEXT);
}

static void up_click(ClickRecognizerRef ref, void *ctx) {
    request(CMD_PREV);
}

static void down_long_click(ClickRecognizerRef ref, void *ctx) {
    request(CMD_NEXT_JUMP);
}

static void up_long_click(ClickRecognizerRef ref, void *ctx) {
    request(CMD_PREV_JUMP);
}

static void click_config(void *ctx) {
    window_single_click_subscribe(BUTTON_ID_SELECT, select_click);
    window_single_click_subscribe(BUTTON_ID_DOWN, down_click);
    window_single_click_subscribe(BUTTON_ID_UP, up_click);
    // held past 500ms: jump several pages instead of one
    window_long_click_subscribe(BUTTON_ID_DOWN, 500, down_long_click, NULL);
    window_long_click_subscribe(BUTTON_ID_UP, 500, up_long_click, NULL);
}

static void inbox_received(DictionaryIterator *it, void *ctx) {
    // boundary hit: no TEXT change, just a short buzz
    Tuple *vibe = dict_find(it, MESSAGE_KEY_VIBE);
    if (vibe) {
        vibes_short_pulse();
    }
    Tuple *t = dict_find(it, MESSAGE_KEY_TEXT);
    if (t) {
        Tuple *small = dict_find(it, MESSAGE_KEY_SMALL);
        Tuple *logo = dict_find(it, MESSAGE_KEY_LOGO);
        set_logo(logo && logo->value->int32);
        show(t->value->cstring);
        set_data(small && small->value->int32);
    }
}

static void outbox_failed(DictionaryIterator *it, AppMessageResult reason, void *ctx) {
    set_data(false);
    set_logo(true);
    show("Phone not reachable");
}

static void window_load(Window *window) {
    Layer *root = window_get_root_layer(window);
    s_text = text_layer_create(layer_get_bounds(root));
    text_layer_set_font(s_text, fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD));
    layer_add_child(root, text_layer_get_layer(s_text));
    s_logo = gbitmap_create_with_resource(RESOURCE_ID_LOGO);
    s_logo_layer = bitmap_layer_create(GRect(0, 8, 144, 54));
    bitmap_layer_set_bitmap(s_logo_layer, s_logo);
    layer_add_child(root, bitmap_layer_get_layer(s_logo_layer));
    s_hex = layer_create(layer_get_bounds(root));
    layer_set_update_proc(s_hex, hex_update);
    layer_add_child(root, s_hex);
    set_data(false);
    set_logo(true);
    show("SELECT: read");
}

static void window_unload(Window *window) {
    text_layer_destroy(s_text);
    bitmap_layer_destroy(s_logo_layer);
    gbitmap_destroy(s_logo);
    layer_destroy(s_hex);
}

int main(void) {
    s_window = window_create();
    window_set_click_config_provider(s_window, click_config);
    window_set_window_handlers(s_window, (WindowHandlers) {
        .load = window_load,
        .unload = window_unload,
    });
    app_message_register_inbox_received(inbox_received);
    app_message_register_outbox_failed(outbox_failed);
    app_message_open(256, 32);
    window_stack_push(s_window, true);
    app_event_loop();
    window_destroy(s_window);
}
