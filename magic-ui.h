
#ifndef MAGIC_UI_H
#define MAGIC_UI_H

#include <stddef.h>

/* =========================================
   MAGIC-UI 0.1.0
   PUBLIC API
   ========================================= */

/* DATA */

int magic_create(const char *name, const char *value);
int magic_show(const char *name);
int magic_input(const char *name);
int magic_update(const char *name, const char *value);
int magic_delete(const char *name);
int magic_exists(const char *name);
int magic_copy(const char *name, const char *target);
int magic_rename(const char *name, const char *target);
void magic_clear_data(void);
size_t magic_data_count(void);

/* INPUT */

int magic_key(const char *variable_name);
int magic_key_wait(void);
int magic_key_available(void);
void magic_key_clear(void);
int magic_text_input(const char *prompt, char *out, size_t out_size);
int magic_number_input(const char *prompt, double *out);
int magic_mouse_x(void);
int magic_mouse_y(void);
int magic_mouse_button(void);
void magic_input_cancel(void);

/* DISPLAY */

void magic_show_text(const char *text);
void magic_show_number(double number);
void magic_show_line(void);
void magic_show_box(const char *text);
void magic_show_center(const char *text);
void magic_show_title(const char *text);
void magic_show_color(int color);
void magic_show_background(int color);
void magic_show_cursor(void);
void magic_hide_cursor(void);

/* VIDEO */

void magic_v_clear(void);
void magic_v_hard_clear(void);
void magic_v_refresh(void);
int magic_v_set(int x, int y, int color);
int magic_v_get(int x, int y);
void magic_v_fill(int color);
void magic_v_line(int x1, int y1, int x2, int y2, int color);
void magic_v_rect(int x, int y, int width, int height, int color);
void magic_v_circle(int cx, int cy, int radius, int color);
void magic_v_resolution(int *width, int *height);

/* USER INTERFACE */

void magic_ui_create(const char *name);
void magic_ui_destroy(void);
void magic_ui_button(const char *label);
void magic_ui_label(const char *text);
void magic_ui_panel(const char *title);
void magic_ui_window(const char *title);
void magic_ui_checkbox(const char *label, int checked);
void magic_ui_slider(const char *label, int value, int min, int max);
void magic_ui_progress(const char *label, int percent);
void magic_ui_render(void);

#endif
