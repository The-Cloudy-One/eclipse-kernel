
#define _POSIX_C_SOURCE 200809L

#include "magic-ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>
#include <sys/select.h>

static int cancelled = 0;

static int read_key(int hide_echo)
{
    struct termios old_term;
    struct termios new_term;

    if (!isatty(STDIN_FILENO))
        return getchar();

    if (tcgetattr(STDIN_FILENO, &old_term) != 0)
        return getchar();

    new_term = old_term;
    new_term.c_lflag &= (tcflag_t)~ICANON;

    if (hide_echo)
        new_term.c_lflag &= (tcflag_t)~ECHO;

    new_term.c_cc[VMIN] = 1;
    new_term.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSANOW, &new_term) != 0)
        return getchar();

    int key = getchar();

    tcsetattr(STDIN_FILENO, TCSANOW, &old_term);

    return key;
}

int magic_key_wait(void)
{
    cancelled = 0;
    return read_key(1);
}

int magic_key(const char *variable_name)
{
    char value[2];

    if (!variable_name)
        return 0;

    int key = magic_key_wait();

    if (key == EOF)
        return 0;

    value[0] = (char)key;
    value[1] = '\0';

    if (magic_exists(variable_name))
        return magic_update(variable_name, value);

    return magic_create(variable_name, value);
}

int magic_key_available(void)
{
    fd_set set;
    struct timeval timeout = {0, 0};

    FD_ZERO(&set);
    FD_SET(STDIN_FILENO, &set);

    return select(STDIN_FILENO + 1,
                  &set, NULL, NULL, &timeout) > 0;
}

void magic_key_clear(void)
{
    if (isatty(STDIN_FILENO))
        tcflush(STDIN_FILENO, TCIFLUSH);
}

int magic_text_input(const char *prompt,
                     char *out,
                     size_t out_size)
{
    if (!out || out_size == 0)
        return 0;

    if (prompt) {
        fputs(prompt, stdout);
        fflush(stdout);
    }

    if (!fgets(out, (int)out_size, stdin))
        return 0;

    out[strcspn(out, "\r\n")] = '\0';

    return 1;
}

int magic_number_input(const char *prompt, double *out)
{
    char buffer[128];
    char *end;

    if (!out)
        return 0;

    if (!magic_text_input(prompt, buffer, sizeof(buffer)))
        return 0;

    double value = strtod(buffer, &end);

    if (end == buffer)
        return 0;

    while (*end == ' ' || *end == '\t')
        end++;

    if (*end != '\0')
        return 0;

    *out = value;
    return 1;
}

int magic_mouse_x(void)
{
    return -1;
}

int magic_mouse_y(void)
{
    return -1;
}

int magic_mouse_button(void)
{
    return -1;
}

void magic_input_cancel(void)
{
    cancelled = 1;
}

