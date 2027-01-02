#include "common_rtl.c"

CpuState g_cpu;
Snes *g_snes;
const RtlGameInfo *g_rtl_game_info;

static uint8_t g_core_a[4];
static uint8_t g_core_b[4];
static uint8_t g_core_c[4];
static uint8_t g_extra[2];
static unsigned g_saveload_calls;
static unsigned g_version_calls;
static unsigned g_extra_calls;
static unsigned g_post_load_calls;
static uint32_t g_last_version;

void RtlApuLock(void) {}
void RtlApuUnlock(void) {}
void snes_mod_audio_stop_all(void) {}
void PpuResetWidescreenOamHistory(Ppu *ppu) { (void)ppu; }

void snes_saveload_set_version(uint32_t version) {
  ++g_version_calls;
  g_last_version = version;
}

void snes_saveload(Snes *snes, SaveLoadInfo *sli) {
  (void)snes;
  ++g_saveload_calls;
  sli->func(sli, g_core_a, sizeof(g_core_a));
  sli->func(sli, g_core_b, sizeof(g_core_b));
  sli->func(sli, g_core_c, sizeof(g_core_c));
}

static void LoadExtra(SaveLoadInfo *sli, uint32_t version) {
  ++g_extra_calls;
  g_last_version = version;
  sli->func(sli, g_extra, sizeof(g_extra));
}

static void PostLoad(uint32_t version) {
  ++g_post_load_calls;
  g_last_version = version;
}

static unsigned g_checks;
static unsigned g_failures;

#define CHECK(condition, ...)                                                \
  do {                                                                       \
    ++g_checks;                                                              \
    if (!(condition)) {                                                      \
      fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__);                   \
      fprintf(stderr, __VA_ARGS__);                                          \
      fprintf(stderr, "\n");                                                 \
      ++g_failures;                                                          \
    }                                                                        \
  } while (0)

static RtlGameInfo g_info = {
  .state_load_extra = LoadExtra,
  .on_state_loaded = PostLoad,
  .minimum_state_version = 6,
};

static Snes g_fake_snes;
static uint32_t g_snapshot[4];

static void ResetFixture(void) {
  memset(g_core_a, 0xA1, sizeof(g_core_a));
  memset(g_core_b, 0xB2, sizeof(g_core_b));
  memset(g_core_c, 0xC3, sizeof(g_core_c));
  memset(g_extra, 0xD4, sizeof(g_extra));
  memset(&g_fake_snes, 0, sizeof(g_fake_snes));
  g_snes = &g_fake_snes;
  g_rtl_game_info = &g_info;
  memset(&g_cpu, 0, sizeof(g_cpu));
  g_cpu.master_cycles = 0x12345678u;
  g_saveload_calls = 0;
  g_version_calls = 0;
  g_extra_calls = 0;
  g_post_load_calls = 0;
  g_last_version = 0;
  g_snapshot[0] = RTL_SAV_MAGIC;
  g_snapshot[1] = 9u;
  g_snapshot[2] = 0;
  g_snapshot[3] = 0;
}

static void TestHeaderRejection(void) {
  ResetFixture();
  CHECK(!RtlLoadSnapshotFromMemory(NULL, sizeof(g_snapshot)),
        "null snapshot is rejected");
  CHECK(!RtlLoadSnapshotFromMemory(g_snapshot, 7),
        "short header is rejected");
  g_snapshot[0] ^= 1u;
  CHECK(!RtlLoadSnapshotFromMemory(g_snapshot, sizeof(g_snapshot)),
        "bad magic is rejected");
  g_snapshot[0] = RTL_SAV_MAGIC;
  g_snapshot[1] = 5u;
  CHECK(!RtlLoadSnapshotFromMemory(g_snapshot, sizeof(g_snapshot)),
        "unsupported old version is rejected");
  g_snapshot[1] = 10u;
  CHECK(!RtlLoadSnapshotFromMemory(g_snapshot, sizeof(g_snapshot)),
        "future version is rejected");
  g_snapshot[1] = 6u;
  g_info.minimum_state_version = 7u;
  CHECK(!RtlLoadSnapshotFromMemory(g_snapshot, sizeof(g_snapshot)),
        "game minimum version is enforced");
  CHECK(g_saveload_calls == 0 && g_version_calls == 0 &&
        g_extra_calls == 0 && g_post_load_calls == 0,
        "header failures occur before serializer or callbacks");
  CHECK(g_core_a[0] == 0xA1 && g_core_b[0] == 0xB2 && g_core_c[0] == 0xC3,
        "header failures leave synthetic guest chunks unchanged");
}

static void TestShortCoreChunkIsAtomicAndSticky(void) {
  ResetFixture();
  uint8_t truncated[8 + 4 + 2];
  memcpy(truncated, g_snapshot, 8);
  for (unsigned i = 8; i < sizeof(truncated); ++i)
    truncated[i] = (uint8_t)i;

  CHECK(!RtlLoadSnapshotFromMemory(truncated, sizeof(truncated)),
        "truncated second core chunk is rejected");
  CHECK(g_core_a[0] == 8 && g_core_a[3] == 11,
        "complete earlier chunk is applied before later truncation");
  CHECK(g_core_b[0] == 0xB2 && g_core_b[3] == 0xB2 &&
        g_core_c[0] == 0xC3,
        "short requested chunk is all-or-nothing and later chunk is ignored");
  CHECK(g_saveload_calls == 1 && g_extra_calls == 0 &&
        g_post_load_calls == 0,
        "error skips game extra and post-load callbacks");
}

static void TestTruncatedGameChunkSkipsPostLoad(void) {
  ResetFixture();
  uint8_t truncated[8 + 12 + 1];
  memcpy(truncated, g_snapshot, 8);
  for (unsigned i = 8; i < sizeof(truncated); ++i)
    truncated[i] = (uint8_t)i;

  CHECK(!RtlLoadSnapshotFromMemory(truncated, sizeof(truncated)),
        "truncated game extension is rejected");
  CHECK(g_core_a[0] == 8 && g_core_b[0] == 12 && g_core_c[0] == 16,
        "all complete core chunks are already applied");
  CHECK(g_extra_calls == 1 && g_extra[0] == 0xD4 && g_extra[1] == 0xD4,
        "short game extension chunk is atomic");
  CHECK(g_post_load_calls == 0,
        "failed extension does not call post-load reconciliation");
}

static void TestCompleteSyntheticLoad(void) {
  ResetFixture();
  uint8_t complete[8 + 12 + 2];
  memcpy(complete, g_snapshot, 8);
  for (unsigned i = 8; i < sizeof(complete); ++i)
    complete[i] = (uint8_t)i;

  CHECK(RtlLoadSnapshotFromMemory(complete, sizeof(complete)),
        "complete synthetic snapshot loads");
  CHECK(g_core_a[0] == 8 && g_core_b[0] == 12 && g_core_c[0] == 16 &&
        g_extra[0] == 20 && g_extra[1] == 21,
        "core chunks and game extension receive ordered bytes");
  CHECK(g_extra_calls == 1 && g_post_load_calls == 1 &&
        g_last_version == 9 && g_fake_snes.beamMasterLast == 0x12345678u,
        "success calls extra and post-load with version after core restore");
}

int main(void) {
  TestHeaderRejection();
  TestShortCoreChunkIsAtomicAndSticky();
  TestTruncatedGameChunkSkipsPostLoad();
  TestCompleteSyntheticLoad();
  if (g_failures) {
    fprintf(stderr, "snapshot decoder checks: %u/%u failed\n",
            g_failures, g_checks);
    return 1;
  }
  printf("snapshot decoder checks: %u passed (actual runner loader and MemorySli; synthetic SNES serializer chunks)\n",
         g_checks);
  return 0;
}
