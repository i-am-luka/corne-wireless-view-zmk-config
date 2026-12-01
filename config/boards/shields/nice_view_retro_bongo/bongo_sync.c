/* SPDX-License-Identifier: MIT */
#define DT_DRV_COMPAT zmk_behavior_bongo_sync
#include <zephyr/kernel.h>
#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include <zmk/events/position_state_changed.h>
#include "bongo_sync.h"

ZMK_EVENT_IMPL(bongo_tap);

#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
#include <zmk/split/central.h>

static void send_tap(struct k_work *work) {
    struct zmk_behavior_binding binding = {.behavior_dev = DEVICE_DT_NAME(DT_NODELABEL(bongo))};
    struct zmk_behavior_binding_event event = {.timestamp = k_uptime_get()};
    /* A Corne has one peripheral, at source index zero. This uses the existing
     * run-behavior characteristic; it never sends a host keycode. */
    zmk_split_central_invoke_behavior(0, &binding, event, true);
}
K_WORK_DEFINE(send_tap_work, send_tap);

static int left_tap_listener(const zmk_event_t *eh) {
    const struct zmk_position_state_changed *ev = as_zmk_position_state_changed(eh);
    if (ev && ev->state && ev->source == ZMK_POSITION_STATE_CHANGE_SOURCE_LOCAL) {
        k_work_submit(&send_tap_work);
    }
    return ZMK_EV_EVENT_BUBBLE;
}
ZMK_LISTENER(bongo_sync, left_tap_listener);
ZMK_SUBSCRIPTION(bongo_sync, zmk_position_state_changed);
#endif

static int tap_pressed(struct zmk_behavior_binding *binding,
                       struct zmk_behavior_binding_event event) {
#if !IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    /* ZMK v0.3's activity listener only records activity and ignores its event
     * argument. Reuse it to wake the right screen and restart its idle timeout
     * without injecting synthetic key positions into the keymap. */
    extern const struct zmk_listener zmk_listener_activity;
    zmk_listener_activity.callback(NULL);
    return raise_bongo_tap((struct bongo_tap){0});
#else
    return 0;
#endif
}

static int tap_released(struct zmk_behavior_binding *binding,
                        struct zmk_behavior_binding_event event) { return 0; }

static const struct behavior_driver_api bongo_api = {
    .binding_pressed = tap_pressed,
    .binding_released = tap_released,
};
BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
                        CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &bongo_api);
