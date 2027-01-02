#include "../upstream/Lufia2SNESRecomp/src/lufia2_ppu_capture.c"

#include <stdio.h>
#include <string.h>

enum { TEST_ROWS = 224, TEST_STRIDE = PPU_SAVESTATE_REGS_SIZE };
static uint8_t test_rows[TEST_ROWS][TEST_STRIDE];
static size_t test_stride = TEST_STRIDE;
static bool test_history_valid;
static bool test_history_rows_null;

bool Lufia2PpuRasterHistory(const uint8_t **rows, size_t *stride) {
    if (rows) *rows = test_history_rows_null ? NULL : &test_rows[0][0];
    if (stride) *stride = test_stride;
    return test_history_valid;
}

static void Store16(uint8_t *row, size_t offset, uint16_t value) {
    row[offset] = (uint8_t)value;
    row[offset + 1u] = (uint8_t)(value >> 8);
}

static int RunExtraction(void) {
    uint16_t h[3] = {0xffffu, 0xffffu, 0xffffu};
    uint16_t v[3] = {0xffffu, 0xffffu, 0xffffu};
    uint8_t mosaic[3] = {0xffu, 0xffu, 0xffu};
    const size_t h_offset = offsetof(Ppu, hScroll) - offsetof(Ppu, inidisp);
    const size_t v_offset = offsetof(Ppu, vScroll) - offsetof(Ppu, inidisp);
    const size_t mosaic_offset = offsetof(Ppu, mosaic) - offsetof(Ppu, inidisp);
    for (size_t line = 0; line < 3u; ++line) {
        Store16(test_rows[line], h_offset + 2u * 2u, (uint16_t)(0x1100u + line));
        Store16(test_rows[line], v_offset + 2u * 2u, (uint16_t)(0x2200u + line));
        test_rows[line][mosaic_offset] = (uint8_t)(0x30u + line);
    }
    test_history_valid = true;
    const bool ok = Lufia2CapturePpuRasterEffects(2u, h, v, mosaic, 3u) &&
        h[0] == 0x1100u && h[1] == 0x1101u && h[2] == 0x1102u &&
        v[0] == 0x2200u && v[1] == 0x2201u && v[2] == 0x2202u &&
        mosaic[0] == 0x30u && mosaic[1] == 0x31u && mosaic[2] == 0x32u;
    if (!ok) fprintf(stderr, "valid raster row extraction failed\n");
    return ok;
}

static int RunRejectsWithoutOutputMutation(void) {
    uint16_t h[1] = {0xa55au};
    uint16_t v[1] = {0x5aa5u};
    uint8_t mosaic[1] = {0xacu};
    int okay = 1;
    test_history_valid = false;
    okay &= !Lufia2CapturePpuRasterEffects(0u, h, v, mosaic, 1u);
    test_history_valid = true;
    test_history_rows_null = true;
    okay &= !Lufia2CapturePpuRasterEffects(0u, h, v, mosaic, 1u);
    test_history_rows_null = false;
    okay &= !Lufia2CapturePpuRasterEffects(4u, h, v, mosaic, 1u);
    okay &= !Lufia2CapturePpuRasterEffects(0u, NULL, v, mosaic, 1u);
    okay &= !Lufia2CapturePpuRasterEffects(0u, h, NULL, mosaic, 1u);
    okay &= !Lufia2CapturePpuRasterEffects(0u, h, v, NULL, 1u);
    okay &= !Lufia2CapturePpuRasterEffects(0u, h, v, mosaic,
                                            LUFIA2_PPU_VISIBLE_LINES + 1u);
    test_stride = PPU_SAVESTATE_REGS_SIZE - 1u;
    okay &= !Lufia2CapturePpuRasterEffects(0u, h, v, mosaic, 1u);
    test_stride = TEST_STRIDE;
    okay &= h[0] == 0xa55au && v[0] == 0x5aa5u && mosaic[0] == 0xacu;
    if (!okay) fprintf(stderr, "invalid raster-history boundary mutated output or returned success\n");
    return okay;
}

int main(void) {
    if (!RunExtraction() || !RunRejectsWithoutOutputMutation()) return 1;
    puts("PPU raster-history harness: passed (BG scroll/mosaic extraction and validity/shape gates)");
    return 0;
}
