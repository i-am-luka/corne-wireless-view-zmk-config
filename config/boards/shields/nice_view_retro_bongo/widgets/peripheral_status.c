/*
 * Copyright (c) 2023 The ZMK Contributors
 * Copyright (c) 2024 GPeye
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <zmk/battery.h>
#include <zmk/ble.h>
#include <zmk/display.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/events/split_peripheral_status_changed.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/split/bluetooth/peripheral.h>
#include <zmk/usb.h>

#include "bongocatart.h"
#include "peripheral_status.h"

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);
static bool alternate_paw;

struct peripheral_status_state {
    bool connected;
};

struct bongo_key_state {
    bool pressed;
};

static void draw_top(lv_obj_t *widget, lv_color_t cbuf[], const struct status_state *state) {
    lv_obj_t *canvas = lv_obj_get_child(widget, 0);
    lv_draw_label_dsc_t icon_dsc;
    lv_draw_label_dsc_t text_dsc;
    lv_draw_rect_dsc_t background_dsc;

    init_label_dsc(&icon_dsc, LVGL_FOREGROUND, &lv_font_montserrat_16,
                   LV_TEXT_ALIGN_RIGHT);
    init_label_dsc(&text_dsc, LVGL_FOREGROUND, &lv_font_unscii_8, LV_TEXT_ALIGN_LEFT);
    init_rect_dsc(&background_dsc, LVGL_BACKGROUND);

    lv_canvas_draw_rect(canvas, 0, 0, CANVAS_SIZE, CANVAS_SIZE, &background_dsc);
    draw_battery(canvas, state);
    lv_canvas_draw_text(canvas, 0, 0, CANVAS_SIZE, &icon_dsc,
                        state->connected ? LV_SYMBOL_WIFI : LV_SYMBOL_CLOSE);

    char battery_text[12] = {};
    snprintf(battery_text, sizeof(battery_text), "RIGHT %d%%", state->battery);
    lv_canvas_draw_text(canvas, 4, 25, 60, &text_dsc, battery_text);
    lv_canvas_draw_text(canvas, 4, 39, 60, &text_dsc,
                        state->connected ? "LINK: OK" : "LINK: WAIT");
    rotate_canvas(canvas, cbuf);
}

static void draw_bongo(lv_obj_t *widget, lv_color_t cbuf[], const lv_img_dsc_t *frame) {
    lv_obj_t *canvas = lv_obj_get_child(widget, 1);
    lv_draw_rect_dsc_t background_dsc;
    lv_draw_img_dsc_t image_dsc;

    init_rect_dsc(&background_dsc, LVGL_BACKGROUND);
    lv_draw_img_dsc_init(&image_dsc);
    lv_canvas_draw_rect(canvas, 0, 0, CANVAS_SIZE, CANVAS_SIZE, &background_dsc);
    lv_canvas_draw_img(canvas, 0, 15, frame, &image_dsc);
    rotate_canvas(canvas, cbuf);
}

static void draw_bottom(lv_obj_t *widget, lv_color_t cbuf[]) {
    lv_obj_t *canvas = lv_obj_get_child(widget, 2);
    lv_draw_rect_dsc_t background_dsc;
    lv_draw_label_dsc_t label_dsc;

    init_rect_dsc(&background_dsc, LVGL_BACKGROUND);
    init_label_dsc(&label_dsc, LVGL_FOREGROUND, &lv_font_montserrat_14,
                   LV_TEXT_ALIGN_CENTER);
    lv_canvas_draw_rect(canvas, 0, 0, CANVAS_SIZE, CANVAS_SIZE, &background_dsc);
    lv_canvas_draw_text(canvas, 0, 7, CANVAS_SIZE, &label_dsc, "BONGO");
    rotate_canvas(canvas, cbuf);
}

static void set_battery_status(struct zmk_widget_status *widget,
                               struct battery_status_state state) {
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
    widget->state.charging = state.usb_present;
#endif
    widget->state.battery = state.level;
    draw_top(widget->obj, widget->cbuf, &widget->state);
}

static void battery_status_update_cb(struct battery_status_state state) {
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_battery_status(widget, state); }
}

static struct battery_status_state battery_status_get_state(const zmk_event_t *eh) {
    return (struct battery_status_state){
        .level = zmk_battery_state_of_charge(),
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
        .usb_present = zmk_usb_is_powered(),
#endif
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_battery_status, struct battery_status_state,
                            battery_status_update_cb, battery_status_get_state)
ZMK_SUBSCRIPTION(widget_battery_status, zmk_battery_state_changed);
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(widget_battery_status, zmk_usb_conn_state_changed);
#endif

static struct peripheral_status_state connection_status_get_state(const zmk_event_t *eh) {
    return (struct peripheral_status_state){.connected = zmk_split_bt_peripheral_is_connected()};
}

static void connection_status_update_cb(struct peripheral_status_state state) {
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) {
        widget->state.connected = state.connected;
        draw_top(widget->obj, widget->cbuf, &widget->state);
    }
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_peripheral_status, struct peripheral_status_state,
                            connection_status_update_cb, connection_status_get_state)
ZMK_SUBSCRIPTION(widget_peripheral_status, zmk_split_peripheral_status_changed);

static struct bongo_key_state bongo_key_get_state(const zmk_event_t *eh) {
    const struct zmk_position_state_changed *event = as_zmk_position_state_changed(eh);
    return (struct bongo_key_state){.pressed = event != NULL && event->state};
}

static void bongo_key_update_cb(struct bongo_key_state state) {
    struct zmk_widget_status *widget;
    const lv_img_dsc_t *frame = &bongo_resting;

    if (state.pressed) {
        frame = alternate_paw ? &bongo_casualleft : &bongo_casualright;
        alternate_paw = !alternate_paw;
    }

    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) {
        draw_bongo(widget->obj, widget->cbuf2, frame);
    }
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_bongo_key, struct bongo_key_state, bongo_key_update_cb,
                            bongo_key_get_state)
ZMK_SUBSCRIPTION(widget_bongo_key, zmk_position_state_changed);

int zmk_widget_status_init(struct zmk_widget_status *widget, lv_obj_t *parent) {
    widget->obj = lv_obj_create(parent);
    lv_obj_set_size(widget->obj, 160, 68);

    lv_obj_t *top = lv_canvas_create(widget->obj);
    lv_obj_align(top, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_canvas_set_buffer(top, widget->cbuf, CANVAS_SIZE, CANVAS_SIZE, LV_IMG_CF_TRUE_COLOR);

    lv_obj_t *middle = lv_canvas_create(widget->obj);
    lv_obj_align(middle, LV_ALIGN_TOP_LEFT, 24, 0);
    lv_canvas_set_buffer(middle, widget->cbuf2, CANVAS_SIZE, CANVAS_SIZE, LV_IMG_CF_TRUE_COLOR);

    lv_obj_t *bottom = lv_canvas_create(widget->obj);
    lv_obj_align(bottom, LV_ALIGN_TOP_LEFT, -44, 0);
    lv_canvas_set_buffer(bottom, widget->cbuf3, CANVAS_SIZE, CANVAS_SIZE, LV_IMG_CF_TRUE_COLOR);

    draw_bongo(widget->obj, widget->cbuf2, &bongo_resting);
    draw_bottom(widget->obj, widget->cbuf3);

    sys_slist_append(&widgets, &widget->node);
    widget_battery_status_init();
    widget_peripheral_status_init();
    widget_bongo_key_init();
    return 0;
}

lv_obj_t *zmk_widget_status_obj(struct zmk_widget_status *widget) { return widget->obj; }
