#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/field/field_scene_graphics.c"

enum { BUS_SIZE = 1 << 24 };
typedef struct Bus {
    uint8_t *bytes;
    const Lufia2Memory *memory;
    unsigned calls;
    uint16_t resource;
    uint16_t destination;
    uint8_t destination_bank;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static uint16_t Read16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address & 0x00ffffffu] |
                      ((uint16_t)bus->bytes[(address + 1u) & 0x00ffffffu] << 8));
}

static uint8_t LoadTileset(void *context, Lufia2CpuState *cpu,
                           uint32_t target, uint32_t site, uint8_t frame) {
    Bus *bus = context;
    bus->calls++;
    if (target != 0x808e9du || frame != 3u) return 0u;
    bus->resource = Read16(bus, 0x54u);
    bus->destination = Read16(bus, 0x60u);
    bus->destination_bank = bus->bytes[0x62u];
    SimulateRtlFrame(bus->memory, cpu);
    (void)site;
    return 1u;
}

int main(void) {
    Bus bus = {0};
    bus.bytes = calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    bus.memory = &memory;

    static const struct {
        uint8_t flags_a;
        uint8_t flags_b;
        uint8_t uses_tiles;
    } flag_cases[] = {
        {0x00u, 0x00u, 0u}, {0x00u, 0x08u, 1u},
        {0x04u, 0x00u, 1u}, {0x0cu, 0x00u, 1u},
    };
    for (unsigned i = 0u; i < sizeof(flag_cases) / sizeof(flag_cases[0]); ++i) {
        bus.bytes[0x7ef007u] = flag_cases[i].flags_a;
        bus.bytes[0x7ef008u] = flag_cases[i].flags_b;
        Lufia2CpuState probe = {0};
        probe.data_bank = 0x7eu;
        probe.accumulator_is_8_bit = 1u;
        SceneTestObjectUsesTiles(&memory, &probe);
        if ((probe.zero == 0u) != (flag_cases[i].uses_tiles != 0u)) {
            fprintf(stderr, "FAIL object tile flag case %u: A=%02x B=%02x Z=%u\n",
                    i, flag_cases[i].flags_a, flag_cases[i].flags_b, probe.zero);
            free(bus.bytes);
            return 1;
        }
    }

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x80u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    bus.bytes[0x54u] = 0x34u;
    bus.bytes[0x55u] = 0x12u;
    bus.bytes[0x7e0000u + OBJECT_RECORDS_OFFSET] = 0u;
    bus.bytes[0x7e0000u + OBJECT_RECORDS_OFFSET + 1u] = 0u;
    bus.bytes[0x7e0000u + OBJECT_RECORDS_OFFSET + 2u] = 0u;
    bus.bytes[0x7ef000u] = 0xffu;
    bus.calls = 0u;

    const Lufia2ExecutionResult result =
        LoadTilesetAndObjects(&memory, &cpu, LoadTileset, &bus);
    const uint32_t dma_register_bank = 0x800000u;
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x80f1eeu ||
        bus.calls != 1u || bus.resource != 0x1234u ||
        bus.destination != 0x4000u || bus.destination_bank != 0x7eu ||
        Read16(&bus, dma_register_bank | SNES_VMADDL) != 0x4000u ||
        Read16(&bus, dma_register_bank | SNES_DASL(0)) != 0x0000u ||
        cpu.data_bank != 0x80u || cpu.stack != 0x1ff0u) {
        fprintf(stderr, "FAIL object-list sentinel: flow=%u pc=%06x calls=%u "
                "resource=%04x destination=%04x/%02x vram=%04x dma=%04x "
                "DB=%02x S=%04x\n", result.flow, result.pc, bus.calls,
                bus.resource, bus.destination, bus.destination_bank,
                Read16(&bus, dma_register_bank | SNES_VMADDL),
                Read16(&bus, dma_register_bank | SNES_DASL(0)), cpu.data_bank,
                cpu.stack);
        free(bus.bytes);
        return 1;
    }

    bus.bytes[0x7ef000u] = 1u;
    bus.bytes[0x7ef007u] = 0u;
    bus.bytes[0x7ef008u] = 0u;
    bus.bytes[0x7ef00au] = 0xffu;
    bus.calls = 0u;
    cpu = (Lufia2CpuState){0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x80u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult skipped =
        LoadTilesetAndObjects(&memory, &cpu, LoadTileset, &bus);
    if (skipped.flow != LUFIA2_EXECUTION_RETURNED || skipped.pc != 0x80f1eeu ||
        bus.calls != 1u || cpu.data_bank != 0x80u || cpu.stack != 0x1ff0u) {
        fprintf(stderr, "FAIL non-graphics record skip: flow=%u pc=%06x calls=%u "
                "DB=%02x S=%04x\n", skipped.flow, skipped.pc, bus.calls,
                cpu.data_bank, cpu.stack);
        free(bus.bytes);
        return 1;
    }

    free(bus.bytes);
    puts("scene object-list checks: 6 passed (tile-flag gate, sentinel, non-graphics 10-byte skip; DBR/stack restored)");
    return 0;
}
