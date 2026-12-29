#include <pebble.h>

#define CMD_SCAN 1
#define CMD_NEXT 2
#define CMD_PREV 3

static Window *s_window;
static TextLayer *s_text;
static char s_buf[200];

static void show(const char *msg) {
    snprintf(s_buf, sizeof(s_buf), "%s", msg);
    text_layer_set_text(s_text, s_buf);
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

static void click_config(void *ctx) {
    window_single_click_subscribe(BUTTON_ID_SELECT, select_click);
    window_single_click_subscribe(BUTTON_ID_DOWN, down_click);
    window_single_click_subscribe(BUTTON_ID_UP, up_click);
}

static void inbox_received(DictionaryIterator *it, void *ctx) {
    Tuple *t = dict_find(it, MESSAGE_KEY_TEXT);
    if (t) {
        Tuple *small = dict_find(it, MESSAGE_KEY_SMALL);
        text_layer_set_font(s_text, fonts_get_system_font(
            small && small->value->int32 ? FONT_KEY_GOTHIC_14 : FONT_KEY_GOTHIC_24_BOLD));
        show(t->value->cstring);
    }
}

static void outbox_failed(DictionaryIterator *it, AppMessageResult reason, void *ctx) {
    show("Phone not reachable");
}

static void window_load(Window *window) {
    Layer *root = window_get_root_layer(window);
    s_text = text_layer_create(layer_get_bounds(root));
    text_layer_set_font(s_text, fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD));
    layer_add_child(root, text_layer_get_layer(s_text));
    show("Phreakbyte\nSELECT: read");
}

static void window_unload(Window *window) {
    text_layer_destroy(s_text);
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
