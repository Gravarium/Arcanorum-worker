#define _GNU_SOURCE
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

static FILE *g_fault_stream;
static unsigned g_output_open_failures;
static unsigned g_cookie_write_calls;
static unsigned g_cookie_close_calls;
static int g_cookie_close_result;

static ssize_t FailCookieWrite(void *cookie, const char *buffer, size_t size) {
    (void)cookie;
    (void)buffer;
    (void)size;
    ++g_cookie_write_calls;
    errno = ENOSPC;
    return -1;
}

static int CloseCookie(void *cookie) {
    (void)cookie;
    ++g_cookie_close_calls;
    return 0;
}

static FILE *HarnessFopen(const char *path, const char *mode) {
    if (strcmp(path, "__lufia_ini_open_failure") == 0 &&
        strcmp(mode, "wb") == 0) {
        ++g_output_open_failures;
        errno = EACCES;
        return NULL;
    }
    if (strcmp(path, "__lufia_ini_write_failure") == 0 &&
        strcmp(mode, "wb") == 0) {
        cookie_io_functions_t io = { .read = NULL, .write = FailCookieWrite,
                                     .seek = NULL, .close = CloseCookie };
        g_fault_stream = fopencookie(NULL, "w", io);
        return g_fault_stream;
    }
    return fopen(path, mode);
}

static int HarnessFclose(FILE *file) {
    const int is_fault_stream = file == g_fault_stream;
    const int result = fclose(file);
    if (is_fault_stream) g_cookie_close_result = result;
    return result;
}

#define fopen HarnessFopen
#define fclose HarnessFclose
#include "launcher_ini.inc"
#undef fopen
#undef fclose

static unsigned checks;

static int Check(int condition, const char *label) {
    ++checks;
    if (condition) return 1;
    fprintf(stderr, "FAIL %s\n", label);
    return 0;
}

static int WriteText(const char *path, const char *text) {
    FILE *file = fopen(path, "wb");
    if (!file) return 0;
    const size_t size = strlen(text);
    const int okay = fwrite(text, 1u, size, file) == size && fclose(file) == 0;
    return okay;
}

static int ReadText(const char *path, char *out, size_t capacity) {
    FILE *file = fopen(path, "rb");
    if (!file) return 0;
    const size_t size = fread(out, 1u, capacity - 1u, file);
    const int okay = !ferror(file) && feof(file) && fclose(file) == 0;
    out[size] = '\0';
    return okay;
}

int main(void) {
    char path[] = "build/lufia-ini-writer-XXXXXX";
    const int fd = mkstemp(path);
    if (fd < 0) {
        perror("mkstemp");
        return 2;
    }
    close(fd);
    char output[2048];
    int failures = 0;

    failures |= !WriteText(path,
        "# lead\r\n[Graphics]\r\n; retained\r\nFoo = old\r\n"
        "foo = shadow\r\n[graphics]\r\nFoo = later-section\r\n");
    launcher_ini_kv_write(path, "graphics", "Foo", "new");
    failures |= !Check(ReadText(path, output, sizeof(output)) &&
        strcmp(output,
          "# lead\n[Graphics]\n; retained\nFoo = new\nfoo = shadow\n"
          "[graphics]\nFoo = later-section\n") == 0,
        "updates first active key in first section, preserves duplicates and normalizes LF");

    failures |= !WriteText(path,
        "[Lufia2Features]\n# HDMode7 = placeholder\nOther = stay\n");
    launcher_ini_kv_write(path, "lufia2features", "HDMode7", "1");
    failures |= !Check(ReadText(path, output, sizeof(output)) &&
        strcmp(output, "[Lufia2Features]\nHDMode7 = 1\nOther = stay\n") == 0,
        "replaces a commented placeholder when no active key exists");

    failures |= !WriteText(path, "[Graphics]\n# Vsync = prose note\nVsync=0\n");
    launcher_ini_kv_write(path, "Graphics", "Vsync", "1");
    failures |= !Check(ReadText(path, output, sizeof(output)) &&
        strcmp(output, "[Graphics]\n# Vsync = prose note\nVsync = 1\n") == 0,
        "prefers an active key over an ambiguous commented assignment");

    failures |= !WriteText(path, "[Graphics]\n\n");
    launcher_ini_kv_write(path, "Graphics", "Added", "value");
    failures |= !Check(ReadText(path, output, sizeof(output)) &&
        strcmp(output, "[Graphics]\nAdded = value\n\n") == 0,
        "inserts an absent key before trailing blank lines");

    failures |= !WriteText(path, "");
    launcher_ini_kv_write(path, "NewSection", "Key", "Value");
    failures |= !Check(ReadText(path, output, sizeof(output)) &&
        strcmp(output, "[NewSection]\nKey = Value\n") == 0,
        "creates an absent section and key");

    launcher_ini_kv_write("__lufia_ini_open_failure", "Graphics", "X", "1");
    failures |= !Check(g_output_open_failures == 1,
        "output-open failure is attempted and the void writer returns");

    launcher_ini_kv_write("__lufia_ini_write_failure", "Graphics", "X", "1");
    failures |= !Check(g_cookie_write_calls > 0 && g_cookie_close_calls == 1 &&
                       g_cookie_close_result != 0,
        "injected ENOSPC reaches fwrite/close, but the void writer returns");

    if (unlink(path) != 0) failures |= 1;
    if (failures) {
        fprintf(stderr, "Lufia INI writer checks: %u completed with failures\n",
                checks);
        return 1;
    }
    printf("Lufia INI writer checks: %u passed\n", checks);
    return 0;
}
