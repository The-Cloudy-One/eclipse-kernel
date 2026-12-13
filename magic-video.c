

#include "magic-ui.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define FB_WIDTH 80
#define FB_HEIGHT 25

static unsigned char framebuffer[FB_HEIGHT][FB_WIDTH];

static const char *colors[] = {
    "\033[0m",
    "\033[31m",
    "\033[32m",
    "\033[33m",
    "\033[34m",
    "\033[35m",
    "\033[36m",
    "\033[37m"
};

static void plot(int x, int y, int color)
{
    magic_v_set(x, y, color);
}

/* DISPLAY */

void magic_show_text(const char *text)
{
    puts(text ? text : "");
}

void magic_show_number(double number)
{
    printf("%g\n", number);
}

void magic_show_line(void)
{
    puts("----------------------------------------");
}

void magic_show_box(const char *text)
{
    const char *s = text ? text : "";
    size_t n = strlen(s);

    if (n > 72) n = 72;

    putchar('+');
    for (size_t i = 0; i < n + 2; i++) putchar('-');
    puts("+");

    printf("| %.*s |\n", (int)n, s);

    putchar('+');
    for (size_t i = 0; i < n + 2; i++) putchar('-');
    puts("+");
}

void magic_show_center(const char *text)
{
    const char *s = text ? text : "";
    int len = (int)strlen(s);
    int pad = (80 - len) / 2;

    if (pad < 0) pad = 0;

    printf("%*s%s\n", pad, "", s);
}

void magic_show_title(const char *text)
{
    magic_show_line();
    magic_show_center(text);
    magic_show_line();
}

void magic_show_color(int color)
{
    if (color < 0 || color > 7) color = 0;
    printf("%s", colors[color]);
}

void magic_show_background(int color)
{
    if (color < 0 || color > 7) color = 0;
    printf("\033[%dm", 40 + color);
}

void magic_show_cursor(void)
{
    printf("\033[?25h");
    fflush(stdout);
}

void magic_hide_cursor(void)
{
    printf("\033[?25l");
    fflush(stdout);
}

/* VIDEO */

void magic_v_clear(void)
{
    memset(framebuffer, 0, sizeof(framebuffer));
}

void magic_v_hard_clear(void)
{
    /* Clears only memory owned by MAGIC-UI. */
    memset(framebuffer, 0, sizeof(framebuffer));
}

void magic_v_refresh(void)
{
    printf("\033[H");

    for (int y = 0; y < FB_HEIGHT; y++) {
        for (int x = 0; x < FB_WIDTH; x++) {
            unsigned char pixel = framebuffer[y][x];
            putchar(pixel ? pixel : ' ');
        }

        putchar('\n');
    }

    fflush(stdout);
}

int magic_v_set(int x, int y, int color)
{
    if (x < 0 || x >= FB_WIDTH ||
        y < 0 || y >= FB_HEIGHT ||
        color < 0 || color > 255)
        return 0;

    framebuffer[y][x] = (unsigned char)color;
    return 1;
}

int magic_v_get(int x, int y)
{
    if (x < 0 || x >= FB_WIDTH ||
        y < 0 || y >= FB_HEIGHT)
        return -1;

    return framebuffer[y][x];
}

void magic_v_fill(int color)
{
    memset(framebuffer, color & 0xff, sizeof(framebuffer));
}

void magic_v_line(int x1, int y1, int x2, int y2, int color)
{
    int dx = abs(x2 - x1);
    int sx = x1 < x2 ? 1 : -1;

    int dy = -abs(y2 - y1);
    int sy = y1 < y2 ? 1 : -1;

    int err = dx + dy;

    for (;;) {
        plot(x1, y1, color);

        if (x1 == x2 && y1 == y2)
            break;

        int e2 = 2 * err;

        if (e2 >= dy) {
            err += dy;
            x1 += sx;
        }

        if (e2 <= dx) {
            err += dx;
            y1 += sy;
        }
    }
}

void magic_v_rect(int x, int y, int width, int height, int color)
{
    if (width <= 0 || height <= 0)
        return;

    for (int xx = x; xx < x + width; xx++) {
        plot(xx, y, color);
        plot(xx, y + height - 1, color);
    }

    for (int yy = y; yy < y + height; yy++) {
        plot(x, yy, color);
        plot(x + width - 1, yy, color);
    }
}

void magic_v_circle(int cx, int cy, int radius, int color)
{
    if (radius < 0 || radius > 10000)
        return;

    int x = radius;
    int y = 0;
    int err = 1 - x;

    while (x >= y) {
        plot(cx + x, cy + y, color);
        plot(cx + y, cy + x, color);
        plot(cx - y, cy + x, color);
        plot(cx - x, cy + y, color);
        plot(cx - x, cy - y, color);
        plot(cx - y, cy - x, color);
        plot(cx + y, cy - x, color);
        plot(cx + x, cy - y, color);

        y++;

        if (err < 0)
            err += 2 * y + 1;
        else {
            x--;
            err += 2 * (y - x) + 1;
        }
    }
}

void magic_v_resolution(int *width, int *height)
{
    if (width) *width = FB_WIDTH;
    if (height) *height = FB_HEIGHT;
}
