#include "common_rtl.c"

#include "snes/snes.h"
#include "snes/apu.h"
#include "snes/cart.h"
#include "snes/cpu.h"
#include "snes/dma.h"
#include "snes/dsp.h"
#include "snes/ppu.h"
#include "snes/joypad.h"
#include "snes/spc.h"
#include "snes/superfx.h"
#include "snes/cx4.h"
#include "snes/dsp1.h"
#include "snes/sdd1.h"
#include "snes/sa1.h"

CpuState g_cpu;
Snes *g_snes;
const RtlGameInfo *g_rtl_game_info;

void RtlApuLock(void) {}
void RtlApuUnlock(void) {}
void snes_mod_audio_stop_all(void) {}

/* cart_saveload references optional chip serializers even for this synthetic
 * no-coprocessor cartridge. The zeroed cart below never calls these stubs. */
void superfx_saveload(SuperFx *fx, SaveLoadInfo *sli) {(void)fx;(void)sli;}
void cx4_saveload(Cx4 *chip, SaveLoadInfo *sli) {(void)chip;(void)sli;}
void dsp1_saveload(Dsp1 *chip, SaveLoadInfo *sli) {(void)chip;(void)sli;}
void sdd1_saveload(Sdd1 *chip, SaveLoadInfo *sli) {(void)chip;(void)sli;}
void sa1_saveload(Sa1 *chip, SaveLoadInfo *sli) {(void)chip;(void)sli;}

static Snes snes;
static Cpu cpu;
static Apu apu;
static Dsp dsp;
static Spc spc;
static Dma dma;
static Ppu ppu;
static Cart cart;
static uint8_t snes_ram[0x20000];
static uint8_t cart_ram[8];
static uint8_t snapshot[1u << 20];
static size_t snapshot_size;
static size_t ppu_header_offset;
static unsigned checks;
static unsigned failures;
static unsigned post_load_calls;

#define CHECK(condition, ...) do {                                          \
  ++checks;                                                                 \
  if (!(condition)) {                                                       \
    fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__);                    \
    fprintf(stderr, __VA_ARGS__);                                           \
    fprintf(stderr, "\n");                                                  \
    ++failures;                                                             \
  }                                                                         \
} while (0)

static void PostLoad(uint32_t version) {
  (void)version;
  ++post_load_calls;
}

static RtlGameInfo game_info = {
  .on_state_loaded = PostLoad,
  .minimum_state_version = 6,
};

typedef struct BufferIo {
  SaveLoadInfo sli;
  uint8_t *bytes;
  size_t size;
  size_t capacity;
  size_t position;
  bool writing;
  bool failed;
} BufferIo;

static void BufferFunc(SaveLoadInfo *sli, void *data, size_t size) {
  BufferIo *io = (BufferIo *)sli;
  if (io->writing) {
    if (io->position > io->capacity || size > io->capacity - io->position) {
      io->failed = true;
      return;
    }
    if (size == 8) {
      uint32_t header[2];
      memcpy(header, data, sizeof(header));
      if (header[0] == 0x30555050u)
        ppu_header_offset = io->position;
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

static bool BufferPeek(SaveLoadInfo *sli, size_t offset, void *data,
                       size_t size) {
  BufferIo *io = (BufferIo *)sli;
  if (io->position > io->size || offset > io->size - io->position ||
      size > io->size - io->position - offset)
    return false;
  memcpy(data, io->bytes + io->position + offset, size);
  return true;
}

static void InitCore(void) {
  memset(&snes, 0, sizeof(snes));
  memset(&cpu, 0, sizeof(cpu));
  memset(&apu, 0, sizeof(apu));
  memset(&dsp, 0, sizeof(dsp));
  memset(&spc, 0, sizeof(spc));
  memset(&dma, 0, sizeof(dma));
  memset(&ppu, 0, sizeof(ppu));
  memset(&cart, 0, sizeof(cart));
  memset(snes_ram, 0, sizeof(snes_ram));
  memset(cart_ram, 0, sizeof(cart_ram));
  snes.cpu = &cpu;
  snes.apu = &apu;
  snes.dma = &dma;
  snes.ppu = &ppu;
  snes.cart = &cart;
  snes.ram = snes_ram;
  apu.dsp = &dsp;
  apu.spc = &spc;
  cart.ram = cart_ram;
  cart.ramSize = sizeof(cart_ram);
  g_snes = &snes;
  g_rtl_game_info = &game_info;
  memset(&g_cpu, 0, sizeof(g_cpu));
  g_cpu.master_cycles = 0x12345678u;
  post_load_calls = 0;
}

static void SaveProductionSnapshot(uint8_t version) {
  ppu_header_offset = 0;
  snapshot[0] = (uint8_t)RTL_SAV_MAGIC;
  snapshot[1] = (uint8_t)(RTL_SAV_MAGIC >> 8);
  snapshot[2] = (uint8_t)(RTL_SAV_MAGIC >> 16);
  snapshot[3] = (uint8_t)(RTL_SAV_MAGIC >> 24);
  snapshot[4] = version;
  snapshot[5] = snapshot[6] = snapshot[7] = 0;
  BufferIo io = {.sli = {.func = BufferFunc, .peek = NULL},
                 .bytes = snapshot + 8,
                 .capacity = sizeof(snapshot) - 8,
                 .writing = true};
  snes_saveload_set_version(version);
  snes_saveload(g_snes, &io.sli);
  CHECK(!io.failed, "production serializer fits in fixture buffer");
  snapshot_size = io.size + 8;
  ppu_header_offset += 8;
  CHECK(ppu_header_offset > 8 && ppu_header_offset < snapshot_size,
        "production PPU header offset is found in emitted data");
}

static void TestProductionTruncationBoundary(void) {
  InitCore();
  cpu.a = 0x1111;
  apu.ram[0] = 0x22;
  dma.channel[0].bAdr = 0x33;
  ppu.inidisp = 0x44;
  ppu.cgram[0] = 0x55;
  cart_ram[0] = 0x66;
  snes_ram[0] = 0x77;
  SaveProductionSnapshot(9);

  cpu.a = 0xA1A1;
  apu.ram[0] = 0xA2;
  dma.channel[0].bAdr = 0xA3;
  ppu.inidisp = 0xA4;
  ppu.cgram[0] = 0xA5;
  cart_ram[0] = 0xA6;
  snes_ram[0] = 0xA7;
  g_cpu.master_cycles = 0x87654321u;

  /* Cut exactly at the first production PPU chunk: CPU, APU and DMA have
   * completed their real requests; the PPU header request cannot complete. */
  bool loaded = RtlLoadSnapshotFromMemory(snapshot, ppu_header_offset);
  CHECK(!loaded, "truncation at PPU header fails real runner load");
  CHECK(cpu.a == 0x1111 && apu.ram[0] == 0x22 &&
        dma.channel[0].bAdr == 0x33,
        "actual CPU/APU/DMA serializer chunks mutate before PPU failure");
  CHECK(ppu.inidisp == 0xA4 && ppu.cgram[0] == 0xA5 &&
        cart_ram[0] == 0xA6 && snes_ram[0] == 0xA7,
        "failed PPU and later cart/RAM chunks remain unchanged");
  CHECK(post_load_calls == 0 && snes.beamMasterLast == 0,
        "failure skips post-load reconciliation and beam anchor update");
}

static void TestCompleteProductionLoad(void) {
  InitCore();
  cpu.a = 0x1357;
  apu.ram[0] = 0x24;
  dma.channel[0].bAdr = 0x36;
  ppu.inidisp = 0x48;
  ppu.cgram[0] = 0x5A;
  cart_ram[0] = 0x6C;
  snes_ram[0] = 0x7E;
  SaveProductionSnapshot(9);

  cpu.a = 0;
  apu.ram[0] = 0;
  dma.channel[0].bAdr = 0;
  ppu.inidisp = 0;
  ppu.cgram[0] = 0;
  cart_ram[0] = 0;
  snes_ram[0] = 0;
  post_load_calls = 0;
  g_cpu.master_cycles = 0x89ABCDEFu;

  CHECK(RtlLoadSnapshotFromMemory(snapshot, snapshot_size),
        "complete production serializer snapshot loads");
  CHECK(cpu.a == 0x1357 && apu.ram[0] == 0x24 &&
        dma.channel[0].bAdr == 0x36,
        "complete load restores actual CPU/APU/DMA chunks");
  CHECK(ppu.inidisp == 0x48 && ppu.cgram[0] == 0x5A &&
        cart_ram[0] == 0x6C && snes_ram[0] == 0x7E,
        "complete load restores actual PPU/cart/RAM chunks");
  CHECK(post_load_calls == 1 && snes.beamMasterLast == 0x89ABCDEFu,
        "complete load reaches production post-load reconciliation");
}

static void TestAcceptedProductionVersions(void) {
  size_t sizes[4] = {0};
  size_t joypad_blob_size = 0;
  (void)joypad_state_blob(&joypad_blob_size);
  for (uint8_t version = 6; version <= 9; ++version) {
    InitCore();
    cpu.a = (uint16_t)(0x6000u + version);
    snes_ram[0] = version;
    SaveProductionSnapshot(version);
    sizes[version - 6] = snapshot_size;
    cpu.a = 0;
    snes_ram[0] = 0;
    CHECK(RtlLoadSnapshotFromMemory(snapshot, snapshot_size),
          "production serializer snapshot version %u loads", version);
    CHECK(cpu.a == (uint16_t)(0x6000u + version) &&
          snes_ram[0] == version,
          "version %u restores actual CPU and SNES RAM chunks", version);
    CHECK(post_load_calls == 1,
          "version %u reaches post-load callback", version);
  }
  CHECK(sizes[1] == sizes[0] + 7,
        "version 7 adds seven two-pad state bytes to version 6");
  CHECK(sizes[2] == sizes[1] + joypad_blob_size,
        "version 8 adds the exact production joypad state blob");
  CHECK(sizes[3] == sizes[2],
        "version 9 adds no bytes without an active SuperFX cartridge");
}

int main(void) {
  TestProductionTruncationBoundary();
  TestCompleteProductionLoad();
  TestAcceptedProductionVersions();
  if (failures) {
    fprintf(stderr, "snapshot production serializer checks: %u/%u failed\n",
            failures, checks);
    return 1;
  }
  printf("snapshot production serializer checks: %u passed (actual runner and SNES serializer; synthetic core state)\n",
         checks);
  return 0;
}
