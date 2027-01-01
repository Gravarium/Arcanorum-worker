#include "common_rtl.h"
#include "cpu_state.h"
#include "apu_frame_clock.h"
#include "lufia2_runtime.h"
#include "lufia2_apu_clock_state.h"
#include "lufia2_apu_clock_state_host.h"
#include "lufia2_spc_native.h"
#include "lufia2_msu_driver.h"
#include "common_cpu_infra.h"
#include "snes/cx4.h"
#include "snes/cart.h"
#include "snes/dma.h"
#include "snes/interp_bridge.h"
#include "snes/snes.h"
#include "snes/ppu.h"
#include "snes/msu1.h"

Snes *g_snes;
bool g_fail;
CpuState g_cpu;
int snes_frame_counter;

static unsigned checks;
static unsigned failures;
static unsigned exec_apply_calls;
static unsigned msu_write_calls;
static unsigned achievement_apply_calls;
static RtlApuFrameClock test_apu_frame_clock;
static bool test_extended_apu_timing;
static uint8_t test_cpu_ram[0x20000];
const Lufia2ApuClockStateHost lufia2_apu_clock_state_host = {
    &test_apu_frame_clock, &test_extended_apu_timing};
static size_t ppu_chunk_offset;
static size_t msu_chunk_offset;
static size_t spc_chunk_offset;
static size_t apu_clock_chunk_offset;
static uint8_t buffer[65536];
static size_t buffer_size;

#define CHECK(condition, ...) do {                                           \
  ++checks;                                                                  \
  if (!(condition)) {                                                        \
    fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__);                     \
    fprintf(stderr, __VA_ARGS__);                                            \
    fprintf(stderr, "\n");                                                   \
    ++failures;                                                              \
  }                                                                          \
} while (0)

typedef struct TestIo {
  SaveLoadInfo sli;
  uint8_t *bytes;
  size_t size;
  size_t capacity;
  size_t position;
  bool writing;
  bool failed;
} TestIo;

static void TestFunc(SaveLoadInfo *sli, void *data, size_t size) {
  TestIo *io = (TestIo *)sli;
  if (io->writing) {
    if (io->position > io->capacity || size > io->capacity - io->position) {
      io->failed = true;
      return;
    }
    if (size >= sizeof(uint32_t)) {
      uint32_t magic;
      memcpy(&magic, data, sizeof(magic));
      if (magic == 0x4c325050u)
        ppu_chunk_offset = io->position;
      if (magic == 0x3255534du)
        msu_chunk_offset = io->position;
      if (magic == 0x4453324Cu)
        spc_chunk_offset = io->position;
      if (magic == 0x4c324143u)
        apu_clock_chunk_offset = io->position;
    }
    memcpy(io->bytes + io->position, data, size);
    io->position += size;
    io->size = io->position;
  } else {
    if (io->position > io->size || size > io->size - io->position) {
      io->failed = true;
      return;
    }
    memcpy(data, io->bytes + io->position, size);
    io->position += size;
  }
}

static bool TestPeek(SaveLoadInfo *sli, size_t offset, void *data,
                     size_t size) {
  TestIo *io = (TestIo *)sli;
  if (io->position > io->size || offset > io->size - io->position ||
      size > io->size - io->position - offset)
    return false;
  memcpy(data, io->bytes + io->position + offset, size);
  return true;
}

/* The harness isolates the top-level extension order. Runner residue and
 * achievements remain fixtures; MSU, SPC and frame-clock state use source. */
bool msu1_enabled(void) { return false; }
uint8_t msu1_read(uint16_t reg) {(void)reg; return 0;}
void msu1_write(uint16_t reg, uint8_t value) {
  (void)reg;
  (void)value;
  ++msu_write_calls;
}

bool Lufia2SpcImageSupported(const uint8_t *aram) {
  (void)aram;
  return false;
}
/* The save/load paths only bind callbacks; hardware execution stays outside
 * this serializer fixture. */
uint8_t apu_cpuRead(Apu *apu, uint16_t address) {
  (void)apu; (void)address; return 0;
}
void apu_cpuWrite(Apu *apu, uint16_t address, uint8_t value) {
  (void)apu; (void)address; (void)value;
}
uint8_t dsp_read(Dsp *dsp, uint8_t address) {
  (void)dsp; (void)address; return 0;
}
void dsp_write(Dsp *dsp, uint8_t address, uint8_t value) {
  (void)dsp; (void)address; (void)value;
}

void apu_port_sched_save(const Apu *apu, ApuPortSched *out) {
  (void)apu; memset(out, 0, sizeof(*out));
}
void apu_port_sched_restore(Apu *apu, const ApuPortSched *in) {
  (void)apu; (void)in; ++exec_apply_calls;
}
void snes_refresh_state_get(uint64_t *phase, uint64_t *charged_upto) {
  *phase = 0; *charged_upto = 0;
}
void snes_refresh_state_set(uint64_t phase, uint64_t charged_upto) {
  (void)phase; (void)charged_upto;
}
size_t interp_bridge_rb_state_size(void) { return 0; }
void interp_bridge_rb_state_save(void *out) { (void)out; }
void interp_bridge_rb_state_load(const void *in) { (void)in; }
uint8_t dma_hdma_pending_init_get(const Dma *dma) { (void)dma; return 0; }
void dma_hdma_pending_init_set(Dma *dma, uint8_t mask) {
  (void)dma; (void)mask;
}
void ppu_rb_residue_get(const Ppu *ppu, PpuRollbackResidue *out) {
  (void)ppu; memset(out, 0, sizeof(*out));
}
void ppu_rb_residue_set(Ppu *ppu, const PpuRollbackResidue *in) {
  (void)ppu; (void)in;
}
void cx4_saveload_clock(Cx4 *cx4, SaveLoadInfo *sli) {
  (void)cx4; (void)sli;
}

void Lufia2AchievementsSave(SaveLoadInfo *sli) {
  uint8_t header_and_payload[51] = {0x41, 0x43, 0x48, 0x31};
  sli->func(sli, header_and_payload, sizeof(header_and_payload));
}
void Lufia2AchievementsLoad(SaveLoadInfo *sli) {
  uint8_t header[4] = {0};
  if (sli->peek && sli->peek(sli, 0, header, sizeof(header)) &&
      header[0] == 0x41 && header[1] == 0x43 &&
      header[2] == 0x48 && header[3] == 0x31) {
    uint8_t data[51];
    sli->func(sli, data, sizeof(data));
  }
}
void Lufia2AchievementsApply(bool valid) {
  if (valid) ++achievement_apply_calls;
}

uint32_t interp_bridge_lle_resume_pc(void) { return 0x128ABCdu; }

static void ResetState(void) {
  static Snes snes;
  static Ppu ppu;
  static Apu apu;
  static Dma dma;
  static Cart cart;
  memset(&snes, 0, sizeof(snes));
  memset(&ppu, 0, sizeof(ppu));
  memset(&apu, 0, sizeof(apu));
  memset(&dma, 0, sizeof(dma));
  memset(&cart, 0, sizeof(cart));
  memset(&g_cpu, 0, sizeof(g_cpu));
  g_cpu.ram = test_cpu_ram;
  test_apu_frame_clock = (RtlApuFrameClock){11, 22, 33, 44};
  test_extended_apu_timing = true;
  snes.apu = &apu;
  snes.ppu = &ppu;
  snes.dma = &dma;
  snes.cart = &cart;
  g_snes = &snes;
  g_ppu = &ppu;
  g_fail = false;
  exec_apply_calls = 0;
  msu_write_calls = 0;
  achievement_apply_calls = 0;
  ppu_chunk_offset = 0;
  msu_chunk_offset = 0;
  spc_chunk_offset = 0;
  apu_clock_chunk_offset = 0;
}

static void SaveExtension(void) {
  TestIo io = {.sli = {.func = TestFunc, .peek = NULL},
               .bytes = buffer, .capacity = sizeof(buffer), .writing = true};
  Lufia2SetMovieMark((Lufia2MovieMark){.movie_id = 0x1122334455667788ull,
                                       .frame = 0x99AABBCCDDEEFF00ull});
  Lufia2SaveExecutionState(&io.sli);
  CHECK(!io.failed && io.position > 200,
        "actual Lufia save callback emits records (failed=%u pos=%zu ppu=%zu)",
        io.failed, io.position, ppu_chunk_offset);
  CHECK(msu_chunk_offset > 0 && spc_chunk_offset == msu_chunk_offset + 16,
        "actual MSU serializer emits its fixed 16-byte record");
  uint32_t spc_magic = 0, spc_version = 0, spc_queue_count = UINT32_MAX;
  memcpy(&spc_magic, buffer + spc_chunk_offset, sizeof(spc_magic));
  memcpy(&spc_version, buffer + spc_chunk_offset + 4, sizeof(spc_version));
  memcpy(&spc_queue_count, buffer + spc_chunk_offset + 28,
         sizeof(spc_queue_count));
  CHECK(spc_magic == 0x4453324Cu && spc_version == 1 &&
        spc_queue_count == 0 && apu_clock_chunk_offset == spc_chunk_offset + 32,
        "actual native SPC serializer emits its 32-byte v1 header and empty queue");
  buffer_size = io.size;
}

static void TestLufiaExtensionLoadAndApply(void) {
  ResetState();
  g_cpu.A = 0x1234;
  g_cpu.X = 0x5678;
  g_ppu->m7startX = -123;
  g_ppu->vramPointer = 0x1357;
  g_ppu->vramIncrement = 32;
  g_ppu->cgramPointer = 0x24;
  SaveExtension();
  CHECK(ppu_chunk_offset > 0, "actual PPU port record is located");

  g_cpu.A = 0xAAAA;
  g_cpu.X = 0xBBBB;
  g_ppu->m7startX = 555;
  g_ppu->vramPointer = 0xAAAA;
  g_ppu->vramIncrement = 1;
  g_ppu->cgramPointer = 0xEE;
  test_apu_frame_clock = (RtlApuFrameClock){101, 202, 303, 404};
  test_extended_apu_timing = false;
  TestIo io = {.sli = {.func = TestFunc, .peek = TestPeek},
               .bytes = buffer, .size = buffer_size};
  Lufia2LoadExecutionState(&io.sli, 9);
  CHECK(!io.failed && io.position == buffer_size,
        "actual Lufia load callback consumes all valid service records");
  CHECK(g_ppu->m7startX == 555 && g_ppu->vramPointer == 0xAAAA,
        "PPU port state is staged until on_state_loaded");
  CHECK(test_apu_frame_clock.next_guest == 303 && !test_extended_apu_timing,
        "actual APU clock state is staged until on_state_loaded");
  CHECK(Lufia2LoadedMovieMark().movie_id == 0x1122334455667788ull &&
        Lufia2LoadedMovieMark().frame == 0x99AABBCCDDEEFF00ull,
        "actual movie mark loader restores its 24-byte record");

  Lufia2ApplyExecutionState(9);
  CHECK(!g_fail && exec_apply_calls == 1 && msu_write_calls == 1 &&
        achievement_apply_calls == 1,
        "valid extension applies (fail=%u exec=%u MSU-writes=%u ach=%u)",
        g_fail, exec_apply_calls, msu_write_calls,
        achievement_apply_calls);
  CHECK(test_apu_frame_clock.start_master == 11 &&
        test_apu_frame_clock.start_guest == 22 &&
        test_apu_frame_clock.next_guest == 33 &&
        test_apu_frame_clock.last_duration == 44 && test_extended_apu_timing,
        "actual APU frame clock and extended-timing flag are restored on apply");
  CHECK(g_ppu->m7startX == -123 && g_ppu->vramPointer == 0x1357 &&
        g_ppu->vramIncrement == 32 && g_ppu->cgramPointer == 0x24,
        "actual PPU port state is applied after load");
  CHECK(g_cpu.A == 0x1234 && g_cpu.X == 0x5678 &&
        g_cpu.ram == test_cpu_ram,
        "actual runner residue restores CPU registers and preserves host RAM pointer");
  CHECK(Lufia2ResumePc() == 0x28ABCdu,
        "actual post-load hook resumes interpreter PC %06x",
        Lufia2ResumePc());
  const uint16_t loaded_a = g_cpu.A;
  const int16_t loaded_m7x = g_ppu->m7startX;
  Lufia2ResetRuntime();
  CHECK(Lufia2ResumePc() == 0x008000u,
        "actual runtime-reset callback restores reset resume PC %06x",
        Lufia2ResumePc());
  CHECK(!Lufia2PpuRasterHistory(NULL, NULL) &&
        Lufia2PpuRasterMemoryFlags() == 0u,
        "actual runtime-reset callback invalidates raster history and flags");
  CHECK(g_cpu.A == loaded_a && g_ppu->m7startX == loaded_m7x &&
        g_ppu->vramPointer == 0x1357,
        "runtime bookkeeping reset leaves emulated CPU/PPU registers intact");
}

static void TestLegacySnapshotWithoutApuClock(void) {
  ResetState();
  g_ppu->vramPointer = 0x2468;
  g_ppu->vramIncrement = 32;
  SaveExtension();
  test_apu_frame_clock = (RtlApuFrameClock){101, 202, 303, 404};
  test_extended_apu_timing = true;
  const size_t removed_size = 48;
  memmove(buffer + apu_clock_chunk_offset,
          buffer + apu_clock_chunk_offset + removed_size,
          buffer_size - apu_clock_chunk_offset - removed_size);
  buffer_size -= removed_size;
  g_ppu->vramPointer = 0xAAAA;

  TestIo io = {.sli = {.func = TestFunc, .peek = TestPeek},
               .bytes = buffer, .size = buffer_size};
  Lufia2LoadExecutionState(&io.sli, 9);
  CHECK(!io.failed && io.position == buffer_size,
        "legacy snapshot without an APU clock record still loads PPU state (failed=%u pos=%zu/%zu)",
        io.failed, io.position, buffer_size);
  CHECK(g_ppu->vramPointer == 0xAAAA,
        "legacy PPU latches remain staged before state application");
  Lufia2ApplyExecutionState(9);
  CHECK(!g_fail && g_ppu->vramPointer == 0x2468,
        "legacy fallback applies PPU state without shifting its record (fail=%u vram=%x)",
        g_fail, g_ppu->vramPointer);
  CHECK(!test_extended_apu_timing && test_apu_frame_clock.start_master == 101 &&
        test_apu_frame_clock.start_guest == 202 &&
        test_apu_frame_clock.next_guest == 303 &&
        test_apu_frame_clock.last_duration == 404,
        "legacy fallback clock outcome (extended=%u clock=%llu/%llu/%llu/%llu)",
        test_extended_apu_timing,
        (unsigned long long)test_apu_frame_clock.start_master,
        (unsigned long long)test_apu_frame_clock.start_guest,
        (unsigned long long)test_apu_frame_clock.next_guest,
        (unsigned long long)test_apu_frame_clock.last_duration);
}

static void TestInvalidPpuStateRefusesResume(void) {
  ResetState();
  SaveExtension();
  test_apu_frame_clock.next_guest = 909;
  test_extended_apu_timing = false;
  uint32_t bad_version = 99;
  memcpy(buffer + ppu_chunk_offset + sizeof(uint32_t),
         &bad_version, sizeof(bad_version));
  TestIo io = {.sli = {.func = TestFunc, .peek = TestPeek},
               .bytes = buffer, .size = buffer_size};
  Lufia2LoadExecutionState(&io.sli, 9);
  CHECK(!io.failed, "invalid PPU version is a game-state validation failure");
  Lufia2ApplyExecutionState(9);
  CHECK(g_fail && exec_apply_calls == 0 && msu_write_calls == 0 &&
        test_apu_frame_clock.next_guest == 909 && !test_extended_apu_timing,
        "invalid PPU state makes actual Lufia apply refuse hybrid resume");
  CHECK(achievement_apply_calls == 0,
        "invalid core extension does not apply achievements progress");
}

static void TestInvalidMsuStateRefusesResume(void) {
  ResetState();
  SaveExtension();
  test_apu_frame_clock.next_guest = 909;
  test_extended_apu_timing = false;
  uint32_t bad_version = 99;
  memcpy(buffer + msu_chunk_offset + sizeof(uint32_t),
         &bad_version, sizeof(bad_version));
  TestIo io = {.sli = {.func = TestFunc, .peek = TestPeek},
               .bytes = buffer, .size = buffer_size};
  Lufia2LoadExecutionState(&io.sli, 9);
  CHECK(!io.failed, "invalid MSU version is a game-state validation failure");
  Lufia2ApplyExecutionState(9);
  CHECK(g_fail && exec_apply_calls == 0 && msu_write_calls == 0 &&
        test_apu_frame_clock.next_guest == 909 && !test_extended_apu_timing,
        "invalid actual MSU state makes Lufia apply refuse hybrid resume");
  CHECK(achievement_apply_calls == 0,
        "invalid MSU state does not apply achievements progress");
}

static void TestNativeSpcQueuedAccessRoundTrip(void) {
  ResetState();
  uint8_t spc_record[40] = {0};
  const uint32_t magic = 0x4453324Cu;
  const uint32_t version = 1;
  const uint32_t queue_count = 1;
  const uint32_t due_delta = (uint32_t)-37;
  memcpy(spc_record, &magic, sizeof(magic));
  memcpy(spc_record + 4, &version, sizeof(version));
  memcpy(spc_record + 28, &queue_count, sizeof(queue_count));
  spc_record[32] = 1; /* queued DSP access */
  spc_record[33] = 0x4C;
  spc_record[34] = 0xA7;
  memcpy(spc_record + 36, &due_delta, sizeof(due_delta));
  g_snes->apu->cycles = 0x12345678u;
  TestIo load = {.sli = {.func = TestFunc, .peek = TestPeek},
                 .bytes = spc_record, .size = sizeof(spc_record)};
  CHECK(Lufia2SpcNativeLoadState(&load.sli, g_snes->apu),
        "actual native SPC loader accepts a one-entry queued-state record");
  CHECK(!load.failed && load.position == sizeof(spc_record),
        "actual native SPC loader consumes the header and queued access");
  uint8_t saved[40] = {0};
  TestIo save = {.sli = {.func = TestFunc, .peek = NULL},
                 .bytes = saved, .capacity = sizeof(saved), .writing = true};
  Lufia2SpcNativeSaveState(&save.sli, g_snes->apu);
  CHECK(!save.failed && save.size == sizeof(saved),
        "actual native SPC saver emits one queue entry after load");
  CHECK(memcmp(spc_record, saved, sizeof(spc_record)) == 0,
        "actual native SPC state round-trips queued access and relative due time");
}

static void TestNativeSpcRejectsInvalidCounts(void) {
  ResetState();
  const uint32_t magic = 0x4453324Cu;
  const uint32_t version = 1;
  const struct {
    size_t offset;
    uint32_t value;
    const char *name;
  } cases[] = {
      {11, 7, "step count above six"},
      {28, 8193, "queue count above 8192"},
  };
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
    uint8_t header[32] = {0};
    memcpy(header, &magic, sizeof(magic));
    memcpy(header + 4, &version, sizeof(version));
    memcpy(header + cases[i].offset, &cases[i].value,
           cases[i].offset == 11 ? sizeof(uint8_t) : sizeof(uint32_t));
    TestIo io = {.sli = {.func = TestFunc, .peek = TestPeek},
                 .bytes = header, .size = sizeof(header)};
    CHECK(!Lufia2SpcNativeLoadState(&io.sli, g_snes->apu) &&
          !io.failed && io.position == sizeof(header),
          "actual native SPC loader rejects %s before reading queue payload",
          cases[i].name);
  }
}

static void TestNativeApuClockRejectsInvalidHeader(void) {
  ResetState();
  SaveExtension();
  uint8_t state[48];
  memcpy(state, buffer + apu_clock_chunk_offset, sizeof(state));
  const uint32_t bad_values[] = {99, 1, 2};
  const size_t fields[] = {4, 12, 8};
  const char *names[] = {"version", "reserved field", "extended flag"};
  for (size_t i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i) {
    uint8_t invalid[48];
    memcpy(invalid, state, sizeof(invalid));
    memcpy(invalid + fields[i], &bad_values[i], sizeof(bad_values[i]));
    TestIo io = {.sli = {.func = TestFunc, .peek = TestPeek},
                 .bytes = invalid, .size = sizeof(invalid)};
    CHECK(!Lufia2ApuClockLoadState(&io.sli) && io.position == 0,
          "actual APU clock loader rejects invalid %s without consuming bytes",
          names[i]);
  }
}

static void TestRunnerExecutionResidueValidation(void) {
  ResetState();
  SaveExtension();
  uint32_t residue_size = 0, magic = 0, version = 0;
  memcpy(&residue_size, buffer, sizeof(residue_size));
  memcpy(&magic, buffer + 4, sizeof(magic));
  memcpy(&version, buffer + 8, sizeof(version));
  CHECK(residue_size > sizeof(CpuState) && magic == 0x53524252u &&
        version == 6,
        "actual runner residue stores its raw size and RBRS v6 header");

  const struct {
    size_t offset;
    uint32_t value;
    const char *name;
  } cases[] = {
      {0, residue_size + 1, "size mismatch"},
      {4, 0, "bad magic"},
      {8, 99, "bad version"},
  };
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
    uint8_t corrupted[65536];
    memcpy(corrupted, buffer, buffer_size);
    memcpy(corrupted + cases[i].offset, &cases[i].value,
           sizeof(cases[i].value));
    TestIo io = {.sli = {.func = TestFunc, .peek = TestPeek},
                 .bytes = corrupted, .size = buffer_size};
    g_cpu.A = 0xBEEF;
    CHECK(!RtlLoadExecutionState(&io.sli),
          "actual runner loader rejects %s", cases[i].name);
    CHECK(g_cpu.A == 0xBEEF,
          "actual runner loader does not apply rejected %s", cases[i].name);
  }
}

int main(void) {
  TestLufiaExtensionLoadAndApply();
  TestLegacySnapshotWithoutApuClock();
  TestInvalidPpuStateRefusesResume();
  TestInvalidMsuStateRefusesResume();
  TestNativeApuClockRejectsInvalidHeader();
  TestRunnerExecutionResidueValidation();
  TestNativeSpcQueuedAccessRoundTrip();
  TestNativeSpcRejectsInvalidCounts();
  if (failures) {
    fprintf(stderr, "Lufia snapshot extension checks: %u/%u failed\n",
            failures, checks);
    return 1;
  }
  printf("Lufia snapshot extension checks: %u passed (actual runtime-reset, snapshot, MSU, native-SPC paths; remaining service modules synthetic)\n",
         checks);
  return 0;
}
