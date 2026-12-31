#define main Lufia2EmbeddedProgramMain
#include "../upstream/Lufia2SNESRecomp/src/main.c"
#undef main

#include <unistd.h>

static unsigned checks;

static int Check(int condition, const char *label) {
    ++checks;
    if (condition) return 1;
    fprintf(stderr, "FAIL %s\n", label);
    return 0;
}

static int WriteConfig(const char *path, const char *contents) {
    FILE *file = fopen(path, "wb");
    if (!file) return 0;
    const size_t length = strlen(contents);
    const int wrote = fwrite(contents, 1u, length, file) == length;
    const int closed = fclose(file) == 0;
    return wrote && closed;
}

int main(void) {
    char path[] = "build/lufia2-ini-reader-XXXXXX";
    const int fd = mkstemp(path);
    if (fd < 0) {
        perror("mkstemp");
        return 2;
    }
    close(fd);
    int failures = 0;
    char text[32];
    char missing_path[sizeof(path) + sizeof(".missing")];
    snprintf(missing_path, sizeof(missing_path), "%s.missing", path);
    (void)remove(missing_path);
    char failed_path[sizeof(path) + sizeof("/blocked.ini")];
    snprintf(failed_path, sizeof(failed_path), "%s/blocked.ini", path);

    failures |= remove(path) != 0;
    failures |= !Check(EnsureDefaultConfig(path),
                       "missing config receives compiled defaults");
    failures |= !Check(ReadIniText(path, "Graphics", "VisualPreset", text,
                                   sizeof(text)) && strcmp(text, "CleanHD") == 0,
                       "created config contains compiled visual default");

    failures |= !WriteConfig(path,
        "[Graphics]\nVisualPreset = Original\nunknown partial line\n");
    failures |= !Check(EnsureDefaultConfig(path) &&
                       ReadIniText(path, "Graphics", "VisualPreset", text,
                                   sizeof(text)) && strcmp(text, "Original") == 0,
                       "existing partial config is not replaced by defaults");

    failures |= remove(path) != 0;
    failures |= !Check(EnsureDefaultPlatformConfig(path),
                       "missing platform config receives compiled defaults");
    failures |= !Check(ReadIniBool(path, "Video", "VSync", false),
                       "created platform config enables VSync");
    failures |= !WriteConfig(path, "[Video]\nVSync=0\n");
    failures |= !Check(EnsureDefaultPlatformConfig(path) &&
                       !ReadIniBool(path, "Video", "VSync", true),
                       "existing platform config is preserved");
    failures |= !Check(!EnsureDefaultConfig(failed_path) &&
                       !EnsureDefaultPlatformConfig(failed_path),
                       "both default creators report open failure");

    failures |= !WriteConfig(path,
        "[Graphics]\n Value = First ; ignored\nvalue=Second\n");
    failures |= !Check(ReadIniText(path, "graphics", "VALUE", text,
                                   sizeof(text)) && strcmp(text, "First") == 0,
                       "case-insensitive first text match and semicolon comment");

    failures |= !WriteConfig(path,
        "[Features]\nEnabled = off\nenabled=on\nHash = before#after\n");
    failures |= !Check(!ReadIniBool(path, "features", "ENABLED", true),
                       "first matching boolean key wins");
    failures |= !Check(ReadIniText(path, "Features", "Hash", text,
                                   sizeof(text)) && strcmp(text, "before") == 0,
                       "hash truncates value text");

    failures |= !WriteConfig(path, "[Features]\nEmpty=\nInvalid=perhaps\n");
    text[0] = 'x';
    failures |= !Check(ReadIniText(path, "Features", "Empty", text,
                                   sizeof(text)) && text[0] == '\0',
                       "empty text value is a match");
    failures |= !Check(ReadIniBool(path, "Features", "Empty", true),
                       "empty boolean returns caller fallback");
    failures |= !Check(!ReadIniBool(path, "Features", "Invalid", false),
                       "invalid boolean returns caller fallback");

    failures |= !WriteConfig(path, "[Features]\nLong=abcdef\n");
    char short_text[4];
    failures |= !Check(ReadIniText(path, "Features", "Long", short_text,
                                   sizeof(short_text)) &&
                       strcmp(short_text, "abc") == 0,
                       "text truncation still reports a match");
    failures |= !Check(!ReadIniText(missing_path,
                                    "Features", "Long", text, sizeof(text)),
                       "unreadable text file reports no match");
    failures |= !Check(ReadIniBool(missing_path,
                                   "Features", "Long", true),
                       "unreadable boolean file returns fallback");

    char error_dir_template[] = "build/lufia2-ini-read-error-XXXXXX";
    char *error_dir = mkdtemp(error_dir_template);
    if (!error_dir) {
        perror("mkdtemp read-error fixture");
        (void)remove(path);
        return 2;
    }
    FILE *directory_stream = fopen(error_dir, "rb");
    int observed_read_error = 0;
    if (directory_stream) {
        char chunk[512];
        (void)fgets(chunk, sizeof(chunk), directory_stream);
        observed_read_error = ferror(directory_stream) != 0;
        (void)fclose(directory_stream);
    }
    failures |= !Check(observed_read_error,
                       "directory fixture produces a stream read error");
    failures |= !Check(!ReadIniText(error_dir, "Features", "Long",
                                    text, sizeof(text)),
                       "text reader maps read error to no match");
    failures |= !Check(ReadIniBool(error_dir, "Features", "Long", true),
                       "boolean reader maps read error to caller fallback");
    failures |= rmdir(error_dir) != 0;

    FILE *long_file = fopen(path, "wb");
    if (!long_file) {
        perror("fopen long-line fixture");
        (void)remove(path);
        return 2;
    }
    const char prefix[] = "[Graphics]\n";
    failures |= fwrite(prefix, 1u, sizeof(prefix) - 1u, long_file) !=
        sizeof(prefix) - 1u;
    for (unsigned i = 0u; i < 511u; ++i)
        failures |= fputc('x', long_file) == EOF;
    failures |= fputs("ChunkKey=seen\n", long_file) < 0;
    failures |= fclose(long_file) != 0;
    failures |= !Check(ReadIniText(path, "Graphics", "ChunkKey", text,
                                   sizeof(text)) && strcmp(text, "seen") == 0,
                       "second fgets chunk is parsed as a key line");

    if (remove(path) != 0) failures |= 1;
    if (failures) {
        fprintf(stderr, "Lufia INI reader checks: %u completed with failures\n",
                checks);
        return 1;
    }
    printf("Lufia INI local-reader checks: %u passed (first match, comments, empty/invalid values, truncation, open failure)\n",
           checks);
    return 0;
}
