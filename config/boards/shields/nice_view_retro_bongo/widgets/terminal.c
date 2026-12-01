/* SPDX-License-Identifier: MIT */
#include <stdio.h>
#include <zephyr/kernel.h>
#include "util.h"

/* Six-by-nine pixel letters. Narrow punctuation and spaces keep CON: FALSE
 * within 61 pixels, leaving a margin on the 68-pixel-wide screen. */
static const struct { char letter; uint8_t rows[9]; } glyphs[] = {
    {'>', {32,16,8,4,2,4,8,16,32}}, {':', {0,1,1,0,0,1,1,0,0}},
    {'%', {48,49,2,4,8,16,32,35,3}},
    {'A', {30,33,33,33,63,33,33,33,33}}, {'B', {62,33,33,33,62,33,33,33,62}},
    {'C', {30,33,32,32,32,32,32,33,30}}, {'E', {63,32,32,32,62,32,32,32,63}},
    {'F', {63,32,32,32,62,32,32,32,32}}, {'L', {32,32,32,32,32,32,32,32,63}},
    {'N', {33,49,49,41,41,37,35,35,33}}, {'O', {30,33,33,33,33,33,33,33,30}},
    {'R', {62,33,33,33,62,40,36,34,33}}, {'S', {31,32,32,32,30,1,1,1,62}},
    {'T', {63,12,12,12,12,12,12,12,12}}, {'U', {33,33,33,33,33,33,33,33,30}},
    {'0', {30,33,35,37,41,49,33,33,30}}, {'1', {4,12,20,4,4,4,4,4,31}},
    {'2', {30,33,1,1,2,4,8,16,63}}, {'3', {62,1,1,1,30,1,1,1,62}},
    {'4', {2,6,10,18,34,63,2,2,2}}, {'5', {63,32,32,32,62,1,1,1,62}},
    {'6', {30,32,32,32,62,33,33,33,30}}, {'7', {63,1,2,4,8,16,16,16,16}},
    {'8', {30,33,33,33,30,33,33,33,30}}, {'9', {30,33,33,33,31,1,1,1,30}},
};

static void draw_text(lv_obj_t *canvas, int y, const char *text) {
    lv_draw_rect_dsc_t pixel;
    init_rect_dsc(&pixel, LVGL_FOREGROUND);
    int x = 3;
    for (; *text; text++) {
        if (*text == ' ') { x += 3; continue; }
        int width = (*text == ':') ? 1 : 6;
        if (x + width > CANVAS_SIZE) { break; }
        for (size_t g = 0; g < ARRAY_SIZE(glyphs); g++) {
            if (glyphs[g].letter != *text) { continue; }
            for (int row = 0; row < 9; row++) {
                for (int col = 0; col < width; col++) {
                    if (glyphs[g].rows[row] & BIT(width - 1 - col)) {
                        lv_canvas_draw_rect(canvas, x + col, y + row, 1, 1, &pixel);
                    }
                }
            }
            break;
        }
        x += (*text == ':') ? 3 : 7;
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
