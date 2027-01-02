#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static int g_fail_next_alloc;
static unsigned g_overlay_calls;

static void *HarnessMalloc(size_t size) {
    if (g_fail_next_alloc) {
        g_fail_next_alloc = 0;
        return NULL;
    }
    return malloc(size);
}
static void HarnessFree(void *pointer) { free(pointer); }

#define malloc HarnessMalloc
#define free HarnessFree
#define main Lufia2EmbeddedProgramMain
#include "../upstream/Lufia2SNESRecomp/src/main.c"
#undef main
#undef free
#undef malloc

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
uint8 *g_sram;
int g_sram_size;

void RtlApuLock(void) {}
void RtlApuUnlock(void) {}
void snes_mod_audio_stop_all(void) {}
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
static unsigned post_load_calls;
static unsigned checks;

static int Check(int condition, const char *label) {
    ++checks;
    if (condition) return 1;
    fprintf(stderr, "FAIL %s\n", label);
    return 0;
}

static void PostLoad(uint32_t version) {
    if (version == 9u) ++post_load_calls;
}
static const RtlGameInfo game_info = {
    .on_state_loaded = PostLoad,
    .minimum_state_version = 6u,
};

typedef struct BufferIo {
    SaveLoadInfo sli;
    uint8_t *bytes;
    size_t size;
    size_t capacity;
    size_t position;
} BufferIo;

static void BufferWrite(SaveLoadInfo *sli, void *data, size_t size) {
    BufferIo *io = (BufferIo *)sli;
    if (io->position > io->capacity || size > io->capacity - io->position)
        abort();
    if (size == 8u) {
        uint32_t header[2];
        memcpy(header, data, sizeof(header));
        if (header[0] == 0x30555050u) ppu_header_offset = io->position + 8u;
    }
    memcpy(io->bytes + io->position, data, size);
    io->position += size;
    io->size = io->position;
}

void Lufia2OverlayUiPush(const char *message, int duration_ms) {
    (void)duration_ms;
    if (message && strcmp(message, "Reset unavailable") == 0) ++g_overlay_calls;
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
    snes.cpu = &cpu; snes.apu = &apu; snes.dma = &dma;
    snes.ppu = &ppu; snes.cart = &cart; snes.ram = snes_ram;
    apu.dsp = &dsp; apu.spc = &spc;
    cart.ram = cart_ram; cart.ramSize = sizeof(cart_ram);
    g_snes = &snes;
    g_rtl_game_info = &game_info;
    memset(&g_cpu, 0, sizeof(g_cpu));
    g_cpu.master_cycles = 0x12345678u;
    post_load_calls = 0;
}

static void SaveBaseline(void) {
    ppu_header_offset = 0;
    snapshot[0] = (uint8_t)RTL_SAV_MAGIC;
    snapshot[1] = (uint8_t)(RTL_SAV_MAGIC >> 8u);
    snapshot[2] = (uint8_t)(RTL_SAV_MAGIC >> 16u);
    snapshot[3] = (uint8_t)(RTL_SAV_MAGIC >> 24u);
    snapshot[4] = 9u;
    snapshot[5] = snapshot[6] = snapshot[7] = 0u;
    BufferIo io = {.sli = {.func = BufferWrite}, .bytes = snapshot + 8u,
                   .capacity = sizeof(snapshot) - 8u};
    snes_saveload_set_version(9u);
    snes_saveload(g_snes, &io.sli);
    snapshot_size = io.size + 8u;
}

int main(void) {
    static uint8_t sram[8];
    unsigned failed = 0;
    InitCore();
    cpu.a = 0x1357u; apu.ram[0] = 0x24u;
    dma.channel[0].bAdr = 0x36u; ppu.inidisp = 0x48u;
    ppu.cgram[0] = 0x5au; cart_ram[0] = 0x6cu; snes_ram[0] = 0x7eu;
    SaveBaseline();
    s_power_on_state = snapshot;
    s_power_on_size = snapshot_size;
    g_sram = sram; g_sram_size = (int)sizeof(sram);
    for (unsigned i = 0; i < sizeof(sram); ++i) sram[i] = (uint8_t)(0xa0u + i);

    cpu.a = 0; apu.ram[0] = 0; dma.channel[0].bAdr = 0;
    ppu.inidisp = 0; ppu.cgram[0] = 0; cart_ram[0] = 0; snes_ram[0] = 0;
    ResetConsole();
    failed += !Check(cpu.a == 0x1357u && apu.ram[0] == 0x24u &&
                     dma.channel[0].bAdr == 0x36u,
                     "production reset restores CPU/APU/DMA from baseline");
    failed += !Check(ppu.inidisp == 0x48u && ppu.cgram[0] == 0x5au &&
                     cart_ram[0] == 0x6cu && snes_ram[0] == 0x7eu,
                     "production reset restores PPU/cart/RAM from baseline");
    failed += !Check(post_load_calls == 1u,
                     "production reset reaches post-load callback");
    failed += !Check(sram[0] == 0xa0u && sram[7] == 0xa7u,
                     "production reset preserves current SRAM bytes");

    cpu.a = 0xaaaa; apu.ram[0] = 0xbb; dma.channel[0].bAdr = 0xcc;
    ppu.inidisp = 0xdd; ppu.cgram[0] = 0xee; cart_ram[0] = 0xf1;
    snes_ram[0] = 0xf2; post_load_calls = 0;
    s_power_on_size = ppu_header_offset;
    for (unsigned i = 0; i < sizeof(sram); ++i) sram[i] = (uint8_t)(0x50u + i);
    ResetConsole();
    failed += !Check(cpu.a == 0x1357u && apu.ram[0] == 0x24u &&
                     dma.channel[0].bAdr == 0x36u,
                     "truncated production reset retains earlier loaded chunks");
    failed += !Check(ppu.inidisp == 0xddu && ppu.cgram[0] == 0xeeu &&
                     cart_ram[0] == 0xf1u && snes_ram[0] == 0xf2u,
                     "truncated production reset leaves later chunks unchanged");
    failed += !Check(post_load_calls == 0u && sram[0] == 0x50u && sram[7] == 0x57u,
                     "failed production reset skips post-load and still preserves SRAM");

    for (unsigned i = 0; i < sizeof(sram); ++i) sram[i] = (uint8_t)(0x70u + i);
    g_overlay_calls = 0;
    g_fail_next_alloc = 1;
    ResetConsole();
    failed += !Check(g_overlay_calls == 1u && sram[0] == 0x70u && sram[7] == 0x77u,
                     "allocation failure reports unavailable without changing SRAM");

    s_power_on_state = NULL;
    g_overlay_calls = 0;
    ResetConsole();
    failed += !Check(g_overlay_calls == 1u && sram[0] == 0x70u && sram[7] == 0x77u,
                     "missing power-on snapshot reports unavailable without changing SRAM");
    if (failed) return 1;
    printf("console reset production integration: %u checks passed (actual snapshot serializer/loader, SRAM preservation, partial-load failure boundary)\n",
           checks);
    return 0;
}
