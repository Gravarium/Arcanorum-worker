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
  TestMissingFileSeedsHostDefaults();
  remove(kMainPath);
  if (g_failures) {
    fprintf(stderr, "generic config semantics: %u/%u failed\n",
            g_failures, g_checks);
    return 1;
  }
  printf("generic config semantics: %u checks passed (numeric narrowing, invalid-value retention, inline includes, override order, seeded defaults, partial reset semantics)\n",
         g_checks);
  return 0;
}
