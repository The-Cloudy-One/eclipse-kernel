
#define _POSIX_C_SOURCE 200809L

#include "magic-ui.h"
#include <sys/wait.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>
#include <unistd.h>
#include <sys/stat.h>
#include <limits.h>
#include <time.h>
#include <pwd.h>

#define INPUT_SIZE 1024
#define ARGS_MAX 32
#define HISTORY_MAX 100

static char history[HISTORY_MAX][INPUT_SIZE];
static int history_count = 0;

static void add_history(const char *line)
{
    if (history_count < HISTORY_MAX) {
        snprintf(history[history_count++], INPUT_SIZE, "%s", line);
    }
}

static int parse_input(char *input, char *args[])
{
    int count = 0;
    char *p = input;

    while (*p && count < ARGS_MAX - 1) {
        while (isspace((unsigned char)*p)) p++;
        if (!*p) break;

        if (*p == '"' || *p == '\'') {
            char quote = *p++;
            args[count++] = p;

            while (*p && *p != quote) p++;
            if (*p) *p++ = '\0';
        } else {
            args[count++] = p;

            while (*p && !isspace((unsigned char)*p)) p++;
            if (*p) *p++ = '\0';
        }
    }

    args[count] = NULL;
    return count;
}
static int run_external(char *const argv[])
{
    pid_t pid = fork();

    if (pid < 0) {
        perror("fork");
        return -1;
    }

    if (pid == 0) {
        execvp(argv[0], argv);
        perror(argv[0]);
        _exit(127);
    }

    int status;

    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) {
            perror("waitpid");
            return -1;
        }
    }

    if (WIFEXITED(status))
        return WEXITSTATUS(status);

    return -1;
}

static void compile_command(char *args[])
{
    if (!args[1] || !args[2]) {
        puts("Usage:");
        puts("  compile -c fichier.c");
        puts("  compile -asm fichier.asm");
        puts("  compile -c++ fichier.cpp");
        return;
    }

    char *source = args[2];
    char output[PATH_MAX];
    char object[PATH_MAX];

    snprintf(output, sizeof(output), "%s", source);

    char *dot = strrchr(output, '.');

    if (dot)
        *dot = '\0';

    if (!strcmp(args[1], "-c")) {
        char *cmd[] = {
            "gcc", "-std=c11", "-Wall", "-Wextra",
            source, "-o", output, NULL
        };

        run_external(cmd);
    }
    else if (!strcmp(args[1], "-c++")) {
        char *cmd[] = {
            "g++", "-std=c++17", "-Wall", "-Wextra",
            source, "-o", output, NULL
        };

        run_external(cmd);
    }
    else if (!strcmp(args[1], "-asm")) {
        snprintf(object, sizeof(object), "%s.o", output);

        char *assemble[] = {
            "nasm", "-f", "elf64",
            source, "-o", object, NULL
        };

        if (run_external(assemble) != 0) {
            puts("EKER: assembly failed.");
            return;
        }

        char *link[] = {
            "ld", "-o", output, object, NULL
        };

        run_external(link);
    }
    else {
        puts("EKER: unknown compiler.");
    }
}

static void header(void)
{
    puts("\n================================");
    puts("          N E B U L A");
    puts("           EKER 0.2.0");
    puts("          Eclipse Kernel");
    puts("================================");
    puts("       MAGIC-UI 0.1.0\n");
}

static void dir_list(const char *path)
{
    DIR *d = opendir(path);
    struct dirent *entry;

    if (!d) {
        perror("dir-list");
        return;
    }

    while ((entry = readdir(d))) {
        if (strcmp(entry->d_name, ".") &&
            strcmp(entry->d_name, ".."))
            puts(entry->d_name);
    }

    closedir(d);
}

static void dir_tree(const char *path, int depth)
{
    DIR *d = opendir(path);
    struct dirent *entry;

    if (!d) return;

    while ((entry = readdir(d))) {
        char full[PATH_MAX];
        struct stat st;

        if (!strcmp(entry->d_name, ".") ||
            !strcmp(entry->d_name, ".."))
            continue;

        for (int i = 0; i < depth; i++)
            printf("  ");

        printf("|-- %s\n", entry->d_name);

        if (snprintf(full, sizeof(full), "%s/%s",
                     path, entry->d_name) >= (int)sizeof(full))
            continue;

        if (stat(full, &st) == 0 && S_ISDIR(st.st_mode))
            dir_tree(full, depth + 1);
    }

    closedir(d);
}

static void file_see(const char *path)
{
    FILE *f = fopen(path, "r");
    char buffer[1024];

    if (!f) {
        perror("file-see");
        return;
    }

    while (fgets(buffer, sizeof(buffer), f))
        fputs(buffer, stdout);

    fclose(f);
}

static void file_copy(const char *src, const char *dst)
{
    FILE *in = fopen(src, "rb");
    FILE *out;
    char buffer[4096];
    size_t n;

    if (!in) {
        perror("copy-source");
        return;
    }

    out = fopen(dst, "wb");

    if (!out) {
        perror("copy-destination");
        fclose(in);
        return;
    }

    while ((n = fread(buffer, 1, sizeof(buffer), in)) > 0) {
        if (fwrite(buffer, 1, n, out) != n) {
            perror("copy-write");
            break;
        }
    }

    fclose(in);
    fclose(out);
}

static void file_look(const char *path, const char *name)
{
    DIR *d = opendir(path);
    struct dirent *entry;

    if (!d) return;

    while ((entry = readdir(d))) {
        char full[PATH_MAX];
        struct stat st;

        if (!strcmp(entry->d_name, ".") ||
            !strcmp(entry->d_name, ".."))
            continue;

        if (snprintf(full, sizeof(full), "%s/%s",
                     path, entry->d_name) >= (int)sizeof(full))
            continue;

        if (strstr(entry->d_name, name))
            puts(full);

        if (stat(full, &st) == 0 && S_ISDIR(st.st_mode))
            file_look(full, name);
    }

    closedir(d);
}

static void show_history(void)
{
    for (int i = 0; i < history_count; i++)
        printf("%d  %s\n", i + 1, history[i]);
}

static void help(void)
{
    puts("\nEKER SHELL 0.2.0");

    puts("\nDIR:");
    puts("  dir -race");
    puts("  dir -list [path]");
    puts("  dir -jump [path]");
    puts("  dir -path [path]");

    puts("\nFILE:");
    puts("  file -see [file]");
    puts("  file -create.file [file]");
    puts("  file -create.folder [folder]");
    puts("  file -copy [src] [dst]");
    puts("  file -jump [src] [dst]");
    puts("  file -look [name]");

    puts("\nDIRECT:");
    puts("  help echo refresh clear history version about exit");
    puts("  uname hostname uptime date free whoami");
    puts("  magic-demo magic-count");
    puts("\nDEVELOPMENT:");
puts("  compile -c file.c");
puts("  compile -asm file.asm");
puts("  compile -c++ file.cpp");
puts("  nano <file>");
puts("  ./<program>");
}

static void show_date(void)
{
    time_t now = time(NULL);
    struct tm *t = localtime(&now);

    if (t)
        printf("%04d-%02d-%02d %02d:%02d:%02d\n",
               t->tm_year + 1900, t->tm_mon + 1,
               t->tm_mday, t->tm_hour, t->tm_min, t->tm_sec);
}

static void show_uptime(void)
{
    FILE *f = fopen("/proc/uptime", "r");
    double seconds;

    if (!f) {
        puts("Uptime unavailable.");
        return;
    }

    if (fscanf(f, "%lf", &seconds) == 1)
        printf("Uptime: %.0f seconds\n", seconds);

    fclose(f);
}

static void show_memory(void)
{
    FILE *f = fopen("/proc/meminfo", "r");
    char line[256];

    if (!f) {
        puts("Memory information unavailable.");
        return;
    }

    while (fgets(line, sizeof(line), f)) {
        if (strstr(line, "MemTotal:") ||
            strstr(line, "MemAvailable:"))
            fputs(line, stdout);
    }

    fclose(f);
}

static void magic_demo(void)
{
    int width, height;

    magic_ui_create("MAGIC-UI DEMO");
    magic_ui_label("Welcome to EKER.");
    magic_ui_button("Continue");
    magic_ui_checkbox("Enable MAGIC-UI", 1);
    magic_ui_slider("Volume", 65, 0, 100);
    magic_ui_progress("Loading", 75);
    magic_ui_render();

    magic_v_resolution(&width, &height);
    printf("Framebuffer: %d x %d\n", width, height);
}

static void execute(char *args[])
{
    if (!args[0]) return;

    if (!strcmp(args[0], "dir")) {
        if (!args[1]) {
            puts("Missing dir variation.");
            return;
        }

        if (!strcmp(args[1], "-race")) {
            char cwd[PATH_MAX];
            if (getcwd(cwd, sizeof(cwd))) puts(cwd);
        }
        else if (!strcmp(args[1], "-list"))
            dir_list(args[2] ? args[2] : ".");
        else if (!strcmp(args[1], "-jump")) {
            if (args[2] && chdir(args[2]) != 0)
                perror("dir-jump");
        }
        else if (!strcmp(args[1], "-path"))
            dir_tree(args[2] ? args[2] : ".", 0);
        else
            puts("Unknown dir variation.");

        return;
    }

    if (!strcmp(args[0], "file")) {
        if (!args[1]) {
            puts("Missing file variation.");
            return;
        }

        if (!strcmp(args[1], "-see")) {
            if (args[2]) file_see(args[2]);
            else puts("Missing filename.");
        }
        else if (!strcmp(args[1], "-create.file")) {
            if (!args[2]) {
                puts("Missing filename.");
                return;
            }

            FILE *f = fopen(args[2], "a");
            if (!f) perror("create-file");
            else fclose(f);
        }
        else if (!strcmp(args[1], "-create.folder")) {
            if (!args[2]) puts("Missing folder name.");
            else if (mkdir(args[2], 0755) != 0)
                perror("create-folder");
        }
        else if (!strcmp(args[1], "-copy")) {
            if (args[2] && args[3])
                file_copy(args[2], args[3]);
            else puts("Usage: file -copy src dst");
        }
        else if (!strcmp(args[1], "-jump")) {
            if (args[2] && args[3]) {
                if (rename(args[2], args[3]) != 0)
                    perror("file-jump");
            } else puts("Usage: file -jump src dst");
        }
        else if (!strcmp(args[1], "-look")) {
            if (args[2]) file_look(".", args[2]);
            else puts("Missing search name.");
        }
        else puts("Unknown file variation.");

        return;
    }

    if (!strcmp(args[0], "compile"))
    compile_command(args);
else if (!strcmp(args[0], "nano")) {
    if (!args[1])
        puts("Usage: nano <file>");
    else
        run_external(args);
}
else if (!strncmp(args[0], "./", 2))
    run_external(args);
else if (!strcmp(args[0], "help")) help();
    else if (!strcmp(args[0], "version"))
        puts("EKER 0.2.0 | MAGIC-UI 0.1.0");
    else if (!strcmp(args[0], "about"))
        puts("NÈBULA Project Group | Eclipse Kernel");
    else if (!strcmp(args[0], "uname"))
        file_see("eclipse-info.txt");
    else if (!strcmp(args[0], "uptime"))
        show_uptime();
    else if (!strcmp(args[0], "date"))
        show_date();
    else if (!strcmp(args[0], "free"))
        show_memory();
    else if (!strcmp(args[0], "hostname")) {
        char name[256];
        if (gethostname(name, sizeof(name)) == 0)
            puts(name);
    }
    else if (!strcmp(args[0], "whoami")) {
        struct passwd *pw = getpwuid(geteuid());
        if (pw) puts(pw->pw_name);
    }
    else if (!strcmp(args[0], "history"))
        show_history();
    else if (!strcmp(args[0], "magic-demo"))
        magic_demo();
    else if (!strcmp(args[0], "magic-count"))
        printf("Variables: %zu\n", magic_data_count());
    else if (!strcmp(args[0], "clear") ||
             !strcmp(args[0], "refresh"))
        printf("\033[2J\033[H");
    else if (!strcmp(args[0], "echo")) {
        for (int i = 1; args[i]; i++)
            printf("%s%s", args[i], args[i + 1] ? " " : "");
        putchar('\n');
    }
    else if (!strcmp(args[0], "exit"))
        exit(0);
    else
        puts("EKER: unknown command. Type help.");
}

int main(void)
{
    char input[INPUT_SIZE];
    char *args[ARGS_MAX];

    header();

    while (1) {
        char cwd[PATH_MAX];

        if (getcwd(cwd, sizeof(cwd)))
            printf("eker:%s> ", cwd);
        else
            printf("eker> ");

        fflush(stdout);

        if (!fgets(input, sizeof(input), stdin))
            break;

        input[strcspn(input, "\r\n")] = '\0';

        if (!input[0]) continue;

        add_history(input);
        parse_input(input, args);
        execute(args);
    }

    magic_clear_data();
    return 0;
}

