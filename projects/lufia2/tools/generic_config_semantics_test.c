#include "config.h"
#include "display_aspect.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void Die(const char *error) {
  fprintf(stderr, "FAIL: Die(%s)\n", error ? error : "(null)");
  exit(2);
}

static unsigned g_checks;
static unsigned g_failures;

#define CHECK(condition, ...)                                                 \
  do {                                                                        \
    g_checks++;                                                               \
    if (!(condition)) {                                                       \
      fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__);                    \
      fprintf(stderr, __VA_ARGS__);                                           \
      fprintf(stderr, "\n");                                                  \
      g_failures++;                                                           \
    }                                                                         \
  } while (0)

static const char *kMainPath = "generic_config_semantics.ini";
static const char *kIncludePath = "generic_config_semantics_child.ini";

static void WriteFile(const char *path, const char *text) {
  FILE *file = fopen(path, "wb");
  if (!file) {
    perror(path);
    exit(2);
  }
  int failed = fputs(text, file) < 0;
  if (fclose(file) != 0)
    failed = 1;
  if (failed) {
    perror(path);
    exit(2);
  }
}

static void TestNarrowingAndInvalidValues(void) {
  WriteFile(kMainPath,
      "[Sound]\n"
      "Volume = -4\n"
      "AudioFreq = invalid\n"
      "AudioChannels = 256\n"
      "AudioSamples = 65537\n"
      "[Graphics]\n"
      "Fullscreen = 257\n"
      "WindowScale = 260\n"
      "OutputMethod = unknown-renderer\n"
      "FrameBlend = on\n"
      "FrameBlend = maybe\n"
      "[General]\n"
      "Autosave = 2\n"
      "RunAhead = -4\n"
      "SkipLauncher = maybe\n");
  ParseConfigFile(kMainPath);

  CHECK(g_config.volume == 0, "negative Volume should clamp to 0, got %d",
        g_config.volume);
  CHECK(g_config.audio_freq == 0,
        "nonnumeric AudioFreq uses strtol result 0, got %u",
        (unsigned)g_config.audio_freq);
  CHECK(g_config.audio_channels == 0,
        "AudioChannels narrows 256 to uint8, got %u",
        (unsigned)g_config.audio_channels);
  CHECK(g_config.audio_samples == 1,
        "AudioSamples narrows 65537 to uint16, got %u",
        (unsigned)g_config.audio_samples);
  CHECK(g_config.fullscreen == 1,
        "Fullscreen narrows 257 to uint8, got %u",
        (unsigned)g_config.fullscreen);
  CHECK(g_config.window_scale == 4,
        "WindowScale narrows 260 to uint8, got %u",
        (unsigned)g_config.window_scale);
  CHECK(g_config.output_method == kOutputMethod_SDL,
        "unknown OutputMethod falls through to SDL, got %u",
        (unsigned)g_config.output_method);
  CHECK(g_config.frame_blend,
        "invalid duplicate FrameBlend must preserve earlier valid true");
  CHECK(g_config.autosave, "Autosave uses nonzero strtol result");
  CHECK(g_config.run_ahead == -4, "RunAhead stores signed strtol result %d",
        g_config.run_ahead);
  CHECK(!g_config.skip_launcher,
        "invalid SkipLauncher must preserve the seeded false default");
}

static void TestInlineIncludeAndOverrideOrder(void) {
  WriteFile(kIncludePath, "[Sound]\nVolume = 25\n");
  WriteFile(kMainPath,
      "[Sound]\nVolume = 10\n"
      "!include \"generic_config_semantics_child.ini\"\n"
      "Volume = 90\n");
  ParseConfigFile(kMainPath);
  CHECK(g_config.volume == 90,
        "parent assignment after inline include must win, got %d",
        g_config.volume);
  remove(kIncludePath);
}

static void TestSettingFamiliesAndAliases(void) {
  WriteFile(kMainPath,
      "[Graphics]\n"
      "WindowSize = 640x480\n"
      "VSync = Adaptive\n"
      "OutputMethod = OpenGL\n"
      "DisplayAspect = SquarePixels\n"
      "NewRenderer = yes\n"
      "IgnoreAspectRatio = no\n"
      "LinearFiltering = true\n"
      "NoSpriteLimits = 1\n"
      "Widescreen = false\n"
      "[Sound]\nEnableAudio = off\n"
      "[Controller]\nSourceP1 = 2\nSourceP2 = 1\n"
      "RewindGesture = Select+R3\nLauncherGesture = Select+L3\n"
      "[Video]\nRunAhead = 3\n"
      "[Emulation]\nRunAhead = 4\n"
      "[Rewind]\nEnabled = true\nDepth = 120\nInterval = -2\n"
      "[Netplay]\nPlayerName = AuditFixture\n");
  ParseConfigFile(kMainPath);

  CHECK(g_config.window_width == 640 && g_config.window_height == 480,
        "WindowSize parses width and height, got %dx%d",
        g_config.window_width, g_config.window_height);
  CHECK(g_config.vsync == kSnesVSync_Adaptive,
        "VSync accepts adaptive, got %u", (unsigned)g_config.vsync);
  CHECK(g_config.output_method == kOutputMethod_OpenGL,
        "OutputMethod selects OpenGL, got %u",
        (unsigned)g_config.output_method);
  CHECK(g_config.display_aspect == kSnesDisplayAspect_SquarePixels8x7,
        "DisplayAspect accepts SquarePixels alias, got %u",
        (unsigned)g_config.display_aspect);
  CHECK(g_config.new_renderer && !g_config.ignore_aspect_ratio,
        "graphics booleans parse yes/no spellings");
  CHECK(g_config.linear_filtering && g_config.no_sprite_limits &&
        !g_config.widescreen,
        "graphics booleans parse true/1/false spellings");
  CHECK(!g_config.enable_audio, "EnableAudio parses off");
  CHECK(g_config.player_src[0] == 2 && g_config.player_src[1] == 1,
        "controller sources parse gamepad/keyboard IDs, got %d/%d",
        g_config.player_src[0], g_config.player_src[1]);
  CHECK(strcmp(g_config.rewind_gesture, "Select+R3") == 0 &&
        strcmp(g_config.launcher_gesture, "Select+L3") == 0,
        "controller gesture strings are copied");
  CHECK(g_config.run_ahead == 4,
        "later Emulation alias assignment overrides Video, got %d",
        g_config.run_ahead);
  CHECK(g_config.rewind_enabled && g_config.rewind_depth == 120 &&
        g_config.rewind_interval == -2,
        "rewind fields retain source integer/bool conversions");
  CHECK(strcmp(g_config.netplay_player_name, "AuditFixture") == 0,
        "Netplay PlayerName is copied");

  WriteFile(kMainPath, "[Video]\nVSync = Off\n");
  ParseConfigFile(kMainPath);
  CHECK(g_config.vsync == kSnesVSync_Off,
        "Video VSync alias writes the off value, got %u",
        (unsigned)g_config.vsync);

  WriteFile(kMainPath,
      "[Controller]\nSourceP1 = 2\nSourceP1 = 9\n");
  ParseConfigFile(kMainPath);
  CHECK(g_config.player_src[0] == 2,
        "invalid controller source retains previous valid value, got %d",
        g_config.player_src[0]);
}

static void TestMissingFileSeedsHostDefaults(void) {
  remove(kMainPath);
  g_config.fullscreen = 2;
  g_config.frame_blend = true;
  ParseConfigFile(kMainPath);
  CHECK(g_config.enable_audio, "missing file audio default");
  CHECK(g_config.vsync == kSnesVSync_On, "missing file vsync default");
  CHECK(g_config.volume == 100, "missing file volume default %d",
        g_config.volume);
  CHECK(g_config.audio_freq == 32040, "missing file sample rate %u",
        (unsigned)g_config.audio_freq);
  CHECK(g_config.audio_channels == 2, "missing file channel count %u",
        (unsigned)g_config.audio_channels);
  CHECK(g_config.audio_samples == 512, "missing file sample block %u",
        (unsigned)g_config.audio_samples);
  CHECK(g_config.player_src[0] == 1 && g_config.player_src[1] == 0,
        "missing file player sources %d/%d",
        g_config.player_src[0], g_config.player_src[1]);
  CHECK(g_config.rewind_enabled && g_config.rewind_depth == 60 &&
        g_config.rewind_interval == 6,
        "missing file rewind defaults %d/%d/%d", g_config.rewind_enabled,
        g_config.rewind_depth, g_config.rewind_interval);
  CHECK(g_config.enable_snes9x_oracle,
        "missing file oracle default is enabled");
  CHECK(g_config.fullscreen == 2,
        "ParseConfigFile does not reset unseeded fullscreen state");
  CHECK(g_config.frame_blend,
        "ParseConfigFile does not reset unseeded frame-blend state");
}

int main(void) {
  TestNarrowingAndInvalidValues();
  TestInlineIncludeAndOverrideOrder();
  TestSettingFamiliesAndAliases();
  TestMissingFileSeedsHostDefaults();
  remove(kMainPath);
  if (g_failures) {
    fprintf(stderr, "generic config semantics: %u/%u failed\n",
            g_failures, g_checks);
    return 1;
  }
  printf("generic config semantics: %u checks passed (numeric narrowing, setting families, aliases, invalid-value retention, includes, seeded defaults, partial reset semantics)\n",
         g_checks);
  return 0;
}
