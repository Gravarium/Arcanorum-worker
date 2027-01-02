#define _GNU_SOURCE
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>

typedef struct InjectedIniStream {
    const char *bytes;
    size_t length;
    size_t position;
    size_t max_chunk;
    int error_at_end;
} InjectedIniStream;

static InjectedIniStream g_injected_ini;

static ssize_t InjectedIniRead(void *context, char *buffer, size_t requested) {
    InjectedIniStream *stream = context;
    if (stream->position == stream->length) {
        if (stream->error_at_end) {
            errno = EIO;
            return -1;
        }
        return 0;
    }
    size_t count = stream->length - stream->position;
    if (count > requested) count = requested;
    if (count > stream->max_chunk) count = stream->max_chunk;
    memcpy(buffer, stream->bytes + stream->position, count);
    stream->position += count;
    return (ssize_t)count;
}

static ssize_t InjectedIniWrite(void *context, const char *buffer,
                                size_t requested) {
    (void)context;
    (void)buffer;
    (void)requested;
    errno = EIO;
    return -1;
}

static FILE *ReadHarnessFopen(const char *path, const char *mode) {
    if (strcmp(path, "__lufia_ini_write_failure") == 0) {
        if (mode[0] == 'r') return NULL;
        const cookie_io_functions_t io = {.write = InjectedIniWrite};
        return fopencookie(NULL, "w", io);
    }
    if (strcmp(path, "__lufia_ini_short_chunks") != 0 &&
        strcmp(path, "__lufia_ini_partial_error") != 0)
        return fopen(path, mode);
    const cookie_io_functions_t io = {.read = InjectedIniRead};
    return fopencookie(&g_injected_ini, "r", io);
}

#define fopen ReadHarnessFopen
#define main Lufia2EmbeddedProgramMain
#include "../upstream/Lufia2SNESRecomp/src/main.c"
#undef main
#undef fopen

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
    static const struct {
        const char *section;
        const char *key;
        const char *expected;
    } defaults[] = {
        {"General", "SkipLauncher", "0"},
        {"General", "DisplayPerfInTitle", "0"},
        {"General", "DisableFrameDelay", "0"},
        {"Graphics", "WindowScale", "3"},
        {"Graphics", "Fullscreen", "0"},
        {"Graphics", "IgnoreAspectRatio", "0"},
        {"Graphics", "DisplayAspect", "4:3"},
        {"Graphics", "OutputMethod", "OpenGL"},
        {"Graphics", "LinearFiltering", "0"},
        {"Graphics", "Shader", ""},
        {"Graphics", "VisualPreset", "CleanHD"},
        {"Graphics", "HDMode7", "2x"},
        {"Graphics", "HDMode7Filter", "Off"},
        {"Graphics", "HDMode7Perspective", "On"},
        {"Graphics", "HideBottomScanline", "On"},
        {"Graphics", "MotionInterpolation", "Off"},
        {"Graphics", "PresentRate", "Guest"},
        {"Graphics", "PresentRateHz", "0"},
        {"Graphics", "NewRenderer", "0"},
        {"Graphics", "NoSpriteLimits", "0"},
        {"Graphics", "Widescreen", "1"},
        {"Sound", "EnableAudio", "1"},
        {"Sound", "AudioFreq", "32040"},
        {"Sound", "AudioChannels", "2"},
        {"Sound", "AudioSamples", "512"},
        {"Lufia2Features", "FixSoundMenu", "1"},
        {"Lufia2Features", "AchievementKey", "F10"},
        {"GamepadMap", "EnableGamepad1", "true"},
        {"GamepadMap", "EnableGamepad2", "false"},
        {"GamepadMap", "GamepadDeadzone", "10000"},
        {"KeyMap", "Load", ""},
        {"KeyMap", "Save", ""},
        {"KeyMap", "Reset", "Ctrl+r"},
        {"KeyMap", "ToggleWidescreen", ""},
        {"KeyMap", "Fullscreen", "Alt+Return"},
        {"KeyMap", "Pause", "Shift+p"},
        {"KeyMap", "PauseDimmed", "p"},
        {"KeyMap", "Turbo", "Tab"},
        {"KeyMap", "DisplayPerf", "f"},
        {"KeyMap", "ToggleRenderer", "r"},
        {"KeyMap", "WindowBigger", ""},
        {"KeyMap", "WindowSmaller", ""},
        {"KeyMap", "VolumeUp", ""},
        {"KeyMap", "VolumeDown", ""},
        {"KeyMap", "SaveStateMenu", "F11"},
        {"KeyMap", "Rewind", "F12"},
    };
    for (size_t i = 0u; i < sizeof(defaults) / sizeof(defaults[0]); ++i) {
        char label[128];
        snprintf(label, sizeof(label), "compiled default %s.%s",
                 defaults[i].section, defaults[i].key);
        failures |= !Check(ReadIniText(path, defaults[i].section,
                                       defaults[i].key, text, sizeof(text)) &&
                           strcmp(text, defaults[i].expected) == 0, label);
    }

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
    failures |= !Check(!EnsureDefaultConfig("__lufia_ini_write_failure"),
                       "config creator reports fwrite failure");
    failures |= !Check(!EnsureDefaultPlatformConfig(
                           "__lufia_ini_write_failure"),
                       "platform creator reports fwrite failure");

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

    g_injected_ini = (InjectedIniStream){
        .bytes = "[Features]\nValue=short chunks\n",
        .length = sizeof("[Features]\nValue=short chunks\n") - 1u,
        .max_chunk = 2u
    };
    failures |= !Check(ReadIniText("__lufia_ini_short_chunks", "Features", "Value",
                                   text, sizeof(text)) &&
                       strcmp(text, "short chunks") == 0,
                       "fgets joins successful short underlying reads");

    g_injected_ini = (InjectedIniStream){
        .bytes = "[Features]\nValue=part",
        .length = sizeof("[Features]\nValue=part") - 1u,
        .max_chunk = 3u,
        .error_at_end = 1
    };
    failures |= !Check(!ReadIniText("__lufia_ini_partial_error", "Features", "Value",
                                    text, sizeof(text)) && text[0] == '\0',
                       "glibc fgets drops a line when the cookie errors mid-line");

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
    printf("Lufia INI local-reader checks: %u passed (first match, comments, empty/invalid values, truncation, open failure, short reads and mid-line read error)\n",
           checks);
    return 0;
}
