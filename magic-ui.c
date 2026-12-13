
#include "magic-ui.h"

#include <stdio.h>
#include <string.h>

#define DATA_MAX 64
#define NAME_MAX_LEN 64
#define VALUE_MAX 256
#define UI_MAX 64
#define TEXT_MAX 160

typedef struct {
    int used;
    char name[NAME_MAX_LEN];
    char value[VALUE_MAX];
} MagicVariable;

typedef struct {
    char kind[16];
    char text[TEXT_MAX];
    int a, b, c;
} MagicComponent;

static MagicVariable variables[DATA_MAX];
static MagicComponent components[UI_MAX];

static size_t component_count = 0;
static char current_ui[NAME_MAX_LEN] = "EKER UI";

static int find_variable(const char *name)
{
    if (!name) return -1;

    for (int i = 0; i < DATA_MAX; i++) {
        if (variables[i].used &&
            strcmp(variables[i].name, name) == 0)
            return i;
    }

    return -1;
}

/* DATA */

int magic_create(const char *name, const char *value)
{
    if (!name || !*name || strlen(name) >= NAME_MAX_LEN ||
        !value || strlen(value) >= VALUE_MAX ||
        find_variable(name) >= 0)
        return 0;

    for (int i = 0; i < DATA_MAX; i++) {
        if (!variables[i].used) {
            variables[i].used = 1;
            strcpy(variables[i].name, name);
            strcpy(variables[i].value, value);
            return 1;
        }
    }

    return 0;
}

int magic_show(const char *name)
{
    int i = find_variable(name);

    if (i < 0) return 0;

    printf("%s\n", variables[i].value);
    return 1;
}

int magic_input(const char *name)
{
    char value[VALUE_MAX];

    if (!name) return 0;

    int i = find_variable(name);

    if (i < 0) {
        if (!magic_create(name, ""))
            return 0;
    }

    printf("%s: ", name);
    fflush(stdout);

    if (!fgets(value, sizeof(value), stdin))
        return 0;

    value[strcspn(value, "\r\n")] = '\0';

    return magic_update(name, value);
}

int magic_update(const char *name, const char *value)
{
    int i = find_variable(name);

    if (i < 0 || !value || strlen(value) >= VALUE_MAX)
        return 0;

    strcpy(variables[i].value, value);
    return 1;
}

int magic_delete(const char *name)
{
    int i = find_variable(name);

    if (i < 0) return 0;

    memset(&variables[i], 0, sizeof(variables[i]));
    return 1;
}

int magic_exists(const char *name)
{
    return find_variable(name) >= 0;
}

int magic_copy(const char *name, const char *target)
{
    int i = find_variable(name);

    if (i < 0) return 0;

    return magic_create(target, variables[i].value);
}

int magic_rename(const char *name, const char *target)
{
    int i = find_variable(name);

    if (i < 0 || !target || !*target ||
        strlen(target) >= NAME_MAX_LEN ||
        find_variable(target) >= 0)
        return 0;

    strcpy(variables[i].name, target);
    return 1;
}

void magic_clear_data(void)
{
    memset(variables, 0, sizeof(variables));
}

size_t magic_data_count(void)
{
    size_t count = 0;

    for (int i = 0; i < DATA_MAX; i++)
        if (variables[i].used)
            count++;

    return count;
}

/* UI COMPONENT STORAGE */

static int add_component(
    const char *kind,
    const char *text,
    int a,
    int b,
    int c)
{
    if (component_count >= UI_MAX)
        return 0;

    MagicComponent *item = &components[component_count++];

    snprintf(item->kind, sizeof(item->kind), "%s", kind);
    snprintf(item->text, sizeof(item->text), "%s",
             text ? text : "");

    item->a = a;
    item->b = b;
    item->c = c;

    return 1;
}

void magic_ui_create(const char *name)
{
    component_count = 0;

    snprintf(current_ui, sizeof(current_ui), "%s",
             name && *name ? name : "EKER UI");
}

void magic_ui_destroy(void)
{
    component_count = 0;
    current_ui[0] = '\0';
}

void magic_ui_button(const char *label)
{
    add_component("BUTTON", label, 0, 0, 0);
}

void magic_ui_label(const char *text)
{
    add_component("LABEL", text, 0, 0, 0);
}

void magic_ui_panel(const char *title)
{
    add_component("PANEL", title, 0, 0, 0);
}

void magic_ui_window(const char *title)
{
    add_component("WINDOW", title, 0, 0, 0);
}

void magic_ui_checkbox(const char *label, int checked)
{
    add_component("CHECKBOX", label, !!checked, 0, 0);
}

void magic_ui_slider(const char *label, int value, int min, int max)
{
    if (max < min) return;

    if (value < min) value = min;
    if (value > max) value = max;

    add_component("SLIDER", label, value, min, max);
}

void magic_ui_progress(const char *label, int percent)
{
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;

    add_component("PROGRESS", label, percent, 0, 0);
}

void magic_ui_render(void)
{
    if (!current_ui[0]) {
        puts("MAGIC-UI: no active interface.");
        return;
    }

    puts("\n+--------------------------------------+");
    printf("| %-36.36s |\n", current_ui);
    puts("+--------------------------------------+");

    for (size_t i = 0; i < component_count; i++) {
        MagicComponent *item = &components[i];

        if (!strcmp(item->kind, "BUTTON"))
            printf("| [ %-.30s ]\n", item->text);

        else if (!strcmp(item->kind, "LABEL"))
            printf("| %-.36s\n", item->text);

        else if (!strcmp(item->kind, "PANEL"))
            printf("| +-- PANEL: %-.25s\n", item->text);

        else if (!strcmp(item->kind, "WINDOW"))
            printf("| +== WINDOW: %-.23s\n", item->text);

        else if (!strcmp(item->kind, "CHECKBOX"))
            printf("| [%c] %-.31s\n",
                   item->a ? 'x' : ' ', item->text);

        else if (!strcmp(item->kind, "SLIDER"))
            printf("| %-.20s: %d (%d..%d)\n",
                   item->text, item->a, item->b, item->c);

        else if (!strcmp(item->kind, "PROGRESS")) {
            int filled = item->a / 5;

            printf("| %-.16s [", item->text);

            for (int j = 0; j < 20; j++)
                putchar(j < filled ? '#' : '.');

            printf("] %d%%\n", item->a);
        }
    }

    puts("+--------------------------------------+\n");
}

