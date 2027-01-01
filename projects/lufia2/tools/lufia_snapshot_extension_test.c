#include "common_rtl.h"
#include "lufia2_runtime.h"
#include "lufia2_apu_clock_state.h"
#include "lufia2_spc_native.h"
#include "lufia2_msu_driver.h"
#include "snes/snes.h"
#include "snes/ppu.h"
#include "snes/msu1.h"

Snes *g_snes;
Ppu *g_ppu;
bool g_fail;

static unsigned checks;
static unsigned failures;
static unsigned exec_apply_calls;
static unsigned msu_write_calls;
static unsigned apu_clock_apply_calls;
static unsigned achievement_apply_calls;
static size_t ppu_chunk_offset;
static size_t msu_chunk_offset;
static size_t spc_chunk_offset;
static uint8_t buffer[4096];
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
      if (magic == 0x31435053u)
        spc_chunk_offset = io->position;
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

/* The harness isolates the top-level Lufia extension order. These service
 * records stand in for the independently tested runner/SPC/clock/RA APIs. */
void RtlSaveExecutionState(SaveLoadInfo *sli) {
  uint32_t value = 0x52544c31u;
  sli->func(sli, &value, sizeof(value));
}
bool RtlLoadExecutionState(SaveLoadInfo *sli) {
  uint32_t value = 0;
  sli->func(sli, &value, sizeof(value));
  return value == 0x52544c31u;
}
void RtlApplyExecutionState(void) { ++exec_apply_calls; }

bool msu1_enabled(void) { return false; }
uint8_t msu1_read(uint16_t reg) {(void)reg; return 0;}
void msu1_write(uint16_t reg, uint8_t value) {
  (void)reg;
  (void)value;
  ++msu_write_calls;
}

void Lufia2SpcNativeSaveState(SaveLoadInfo *sli, const Apu *apu) {
  (void)apu;
  uint8_t header[32] = {0x53, 0x50, 0x43, 0x31};
  uint8_t one_queue_entry[8] = {1, 2, 3, 4, 5, 6, 7, 8};
  sli->func(sli, header, sizeof(header));
  sli->func(sli, one_queue_entry, sizeof(one_queue_entry));
}
bool Lufia2SpcNativeLoadState(SaveLoadInfo *sli, Apu *apu) {
  (void)apu;
  uint8_t header[32] = {0};
  uint8_t one_queue_entry[8] = {0};
  sli->func(sli, header, sizeof(header));
  sli->func(sli, one_queue_entry, sizeof(one_queue_entry));
  return header[0] == 0x53 && header[1] == 0x50 &&
         header[2] == 0x43 && header[3] == 0x31;
}

void Lufia2ApuClockSaveState(SaveLoadInfo *sli) {
  uint8_t state[48] = {0x41, 0x50, 0x55, 0x31};
  sli->func(sli, state, sizeof(state));
}
bool Lufia2ApuClockLoadState(SaveLoadInfo *sli) {
  uint8_t state[48] = {0};
  sli->func(sli, state, sizeof(state));
  return state[0] == 0x41 && state[1] == 0x50 &&
         state[2] == 0x55 && state[3] == 0x31;
}
void Lufia2ApuClockApplyLoadedState(void) { ++apu_clock_apply_calls; }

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
  memset(&snes, 0, sizeof(snes));
  memset(&ppu, 0, sizeof(ppu));
  memset(&apu, 0, sizeof(apu));
  snes.apu = &apu;
  g_snes = &snes;
  g_ppu = &ppu;
  g_fail = false;
  exec_apply_calls = 0;
  msu_write_calls = 0;
  apu_clock_apply_calls = 0;
  achievement_apply_calls = 0;
  ppu_chunk_offset = 0;
  msu_chunk_offset = 0;
  spc_chunk_offset = 0;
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
  buffer_size = io.size;
}

static void TestLufiaExtensionLoadAndApply(void) {
  ResetState();
  g_ppu->m7startX = -123;
  g_ppu->vramPointer = 0x1357;
  g_ppu->vramIncrement = 32;
  g_ppu->cgramPointer = 0x24;
  SaveExtension();
  CHECK(ppu_chunk_offset > 0, "actual PPU port record is located");

  g_ppu->m7startX = 555;
  g_ppu->vramPointer = 0xAAAA;
  g_ppu->vramIncrement = 1;
  g_ppu->cgramPointer = 0xEE;
  TestIo io = {.sli = {.func = TestFunc, .peek = TestPeek},
               .bytes = buffer, .size = buffer_size};
  Lufia2LoadExecutionState(&io.sli, 9);
  CHECK(!io.failed && io.position == buffer_size,
        "actual Lufia load callback consumes all valid service records");
  CHECK(g_ppu->m7startX == 555 && g_ppu->vramPointer == 0xAAAA,
        "PPU port state is staged until on_state_loaded");
  CHECK(Lufia2LoadedMovieMark().movie_id == 0x1122334455667788ull &&
        Lufia2LoadedMovieMark().frame == 0x99AABBCCDDEEFF00ull,
        "actual movie mark loader restores its 24-byte record");

  Lufia2ApplyExecutionState(9);
  CHECK(!g_fail && exec_apply_calls == 1 && msu_write_calls == 1 &&
        apu_clock_apply_calls == 1 && achievement_apply_calls == 1,
        "valid extension applies (fail=%u exec=%u MSU-writes=%u clock=%u ach=%u)",
        g_fail, exec_apply_calls, msu_write_calls, apu_clock_apply_calls,
        achievement_apply_calls);
  CHECK(g_ppu->m7startX == -123 && g_ppu->vramPointer == 0x1357 &&
        g_ppu->vramIncrement == 32 && g_ppu->cgramPointer == 0x24,
        "actual PPU port state is applied after load");
  CHECK(Lufia2ResumePc() == 0x28ABCdu,
        "actual post-load hook resumes interpreter PC %06x",
        Lufia2ResumePc());
}

static void TestInvalidPpuStateRefusesResume(void) {
  ResetState();
  SaveExtension();
  uint32_t bad_version = 99;
  memcpy(buffer + ppu_chunk_offset + sizeof(uint32_t),
         &bad_version, sizeof(bad_version));
  TestIo io = {.sli = {.func = TestFunc, .peek = TestPeek},
               .bytes = buffer, .size = buffer_size};
  Lufia2LoadExecutionState(&io.sli, 9);
  CHECK(!io.failed, "invalid PPU version is a game-state validation failure");
  Lufia2ApplyExecutionState(9);
  CHECK(g_fail && exec_apply_calls == 0 && msu_write_calls == 0 &&
        apu_clock_apply_calls == 0,
        "invalid PPU state makes actual Lufia apply refuse hybrid resume");
  CHECK(achievement_apply_calls == 0,
        "invalid core extension does not apply achievements progress");
}

static void TestInvalidMsuStateRefusesResume(void) {
  ResetState();
  SaveExtension();
  uint32_t bad_version = 99;
  memcpy(buffer + msu_chunk_offset + sizeof(uint32_t),
         &bad_version, sizeof(bad_version));
  TestIo io = {.sli = {.func = TestFunc, .peek = TestPeek},
               .bytes = buffer, .size = buffer_size};
  Lufia2LoadExecutionState(&io.sli, 9);
  CHECK(!io.failed, "invalid MSU version is a game-state validation failure");
  Lufia2ApplyExecutionState(9);
  CHECK(g_fail && exec_apply_calls == 0 && msu_write_calls == 0 &&
        apu_clock_apply_calls == 0,
        "invalid actual MSU state makes Lufia apply refuse hybrid resume");
  CHECK(achievement_apply_calls == 0,
        "invalid MSU state does not apply achievements progress");
}

int main(void) {
  TestLufiaExtensionLoadAndApply();
  TestInvalidPpuStateRefusesResume();
  TestInvalidMsuStateRefusesResume();
  if (failures) {
    fprintf(stderr, "Lufia snapshot extension checks: %u/%u failed\n",
            failures, checks);
    return 1;
  }
  printf("Lufia snapshot extension checks: %u passed (actual runtime/MSU callbacks; remaining service modules synthetic)\n",
         checks);
  return 0;
}
