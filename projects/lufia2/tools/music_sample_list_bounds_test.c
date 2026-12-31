#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/system/music.c"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    SAMPLE_LIST = 0x7e2052u,
    SAMPLE_CACHE = 0x7e2000u,
    LOOKUP_TABLE = 0x809a34u
};

typedef struct Bus {
    uint8_t *bytes;
    unsigned list_reads;
    unsigned out_of_range_reads;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    if (address >= SAMPLE_LIST && address <= SAMPLE_LIST + 32u) {
        ++bus->list_reads;
        if (address == SAMPLE_LIST + 32u)
            ++bus->out_of_range_reads;
    }
    return bus->bytes[address];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static int RunFullList(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x80u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    for (unsigned i = 0u; i < 32u; ++i)
        bus.bytes[SAMPLE_LIST + i] = (uint8_t)(0x80u | (i & 0x7fu));
    bus.bytes[SAMPLE_LIST + 32u] = 0x5au;
    bus.bytes[LOOKUP_TABLE] = 0u;

    const Lufia2ExecutionResult result = MusicLoadSamples(&memory, &cpu, NULL, NULL);
    int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x809506u && bus.list_reads == 33u &&
        bus.out_of_range_reads == 0u && cpu.x == 32u &&
        Read8(&memory, OpDp(&cpu, MUSIC_SAMPLE_COUNT)) == 0u &&
        Read8(&memory, OpDp(&cpu, MUSIC_SAMPLE_COUNT + 1u)) == 0u;
    for (unsigned i = 0u; i < 32u; ++i)
        ok = ok && bus.bytes[SAMPLE_CACHE + i] == 0xffu;
    if (!ok)
        fprintf(stderr,
                "full sample list flow=%u pc=$%06X reads=%u past-end=%u X=%u count=%02X%02X\n",
                result.flow, result.pc, bus.list_reads, bus.out_of_range_reads,
                cpu.x, bus.bytes[0x7e0058u], bus.bytes[0x7e0059u]);
    free(bus.bytes);
    return ok;
}

static int RunSentinelList(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x80u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    bus.bytes[SAMPLE_LIST] = 0xffu;
    bus.bytes[SAMPLE_LIST + 1u] = 0x5au;

    const Lufia2ExecutionResult result = MusicLoadSamples(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x809506u && bus.list_reads == 2u &&
        bus.out_of_range_reads == 0u && cpu.x == 0u;
    if (!ok)
        fprintf(stderr,
                "sentinel sample list flow=%u pc=$%06X reads=%u past-end=%u X=%u\n",
                result.flow, result.pc, bus.list_reads,
                bus.out_of_range_reads, cpu.x);
    free(bus.bytes);
    return ok;
}

int main(void) {
    if (!RunFullList() || !RunSentinelList()) return 1;
    puts("music sample list bounds: 2 passed (32-byte cap; $FF early end)");
    return 0;
}
