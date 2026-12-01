/* SPDX-License-Identifier: MIT */
#include <stdio.h>
#include "util.h"

/* Five-pixel glyphs with a six-pixel cell: CON: FALSE fits in 60 of 68 pixels. */
static const struct { char letter; uint8_t rows[7]; } glyphs[] = {
    {'>', {16,8,4,2,4,8,16}}, {':', {0,4,4,0,4,4,0}},
    {'%', {17,2,4,4,8,16,17}},
    {'A', {14,17,17,31,17,17,17}}, {'B', {30,17,17,30,17,17,30}},
    {'C', {14,17,16,16,16,17,14}}, {'E', {31,16,16,30,16,16,31}},
    {'F', {31,16,16,30,16,16,16}}, {'L', {16,16,16,16,16,16,31}},
    {'N', {17,25,25,21,19,19,17}}, {'O', {14,17,17,17,17,17,14}},
    {'R', {30,17,17,30,20,18,17}}, {'S', {15,16,16,14,1,1,30}},
    {'T', {31,4,4,4,4,4,4}}, {'U', {17,17,17,17,17,17,14}},
    {'0', {14,17,19,21,25,17,14}}, {'1', {4,12,4,4,4,4,14}},
    {'2', {14,17,1,2,4,8,31}}, {'3', {30,1,1,14,1,1,30}},
    {'4', {2,6,10,18,31,2,2}}, {'5', {31,16,16,30,1,1,30}},
    {'6', {14,16,16,30,17,17,14}}, {'7', {31,1,2,4,8,8,8}},
    {'8', {14,17,17,14,17,17,14}}, {'9', {14,17,17,15,1,1,14}},
};

static void draw_text(lv_obj_t *canvas, int y, const char *text) {
    lv_draw_rect_dsc_t pixel;
    init_rect_dsc(&pixel, LVGL_FOREGROUND);
    for (int x = 4; *text && x + 5 <= CANVAS_SIZE; text++, x += 6) {
        for (size_t g = 0; g < ARRAY_SIZE(glyphs); g++) {
            if (glyphs[g].letter != *text) { continue; }
            for (int row = 0; row < 7; row++) {
                for (int col = 0; col < 5; col++) {
                    if (glyphs[g].rows[row] & BIT(4 - col)) {
                        lv_canvas_draw_rect(canvas, x + col, y + row, 1, 1, &pixel);
                    }
                }
            }
            break;
        }
    }
}

void draw_terminal_header(lv_obj_t *canvas, bool connected, uint8_t battery) {
    lv_draw_rect_dsc_t background;
    init_rect_dsc(&background, LVGL_BACKGROUND);
    lv_canvas_draw_rect(canvas, 0, 0, CANVAS_SIZE, CANVAS_SIZE, &background);
    draw_text(canvas, 4, "> CORNE");
    draw_text(canvas, 18, connected ? "CON: TRUE" : "CON: FALSE");
    char battery_text[12];
    snprintf(battery_text, sizeof(battery_text), "BAT: %u%%", (unsigned)battery);
    draw_text(canvas, 32, battery_text);
}
