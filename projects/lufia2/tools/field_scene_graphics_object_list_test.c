#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/field/field_scene_graphics.c"
#include "lufia2/actor.h"

enum { BUS_SIZE = 1 << 24 };
typedef struct Bus {
    uint8_t *bytes;
    const Lufia2Memory *memory;
    unsigned calls;
    uint16_t resource;
    uint16_t destination;
    uint8_t destination_bank;
    uint8_t multiply_a;
    uint8_t multiply_b;
} Bus;

static void Write16(Bus *bus, uint32_t address, uint16_t value);

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    bus->bytes[address] = value;
    if (address == SNES_WRMPYA) {
        bus->multiply_a = value;
    } else if (address == SNES_WRMPYB) {
        bus->multiply_b = value;
        Write16(bus, SNES_RDMPYL,
                (uint16_t)((uint16_t)bus->multiply_a * bus->multiply_b));
    }
}

static uint16_t Read16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address & 0x00ffffffu] |
                      ((uint16_t)bus->bytes[(address + 1u) & 0x00ffffffu] << 8));
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address & 0x00ffffffu] = (uint8_t)value;
    bus->bytes[(address + 1u) & 0x00ffffffu] = (uint8_t)(value >> 8);
}

typedef struct MetatileTrace {
    const Lufia2Memory *memory;
    unsigned calls;
    uint16_t tile_address;
    uint16_t attributes;
    uint16_t addresses[8];
    uint16_t attribute_words[8];
    uint8_t accumulator_is_8_bit;
} MetatileTrace;

typedef struct AssemblyTrace {
    const Lufia2Memory *memory;
    unsigned calls;
    unsigned map_offset_calls;
    uint16_t map_offset_x;
    uint16_t map_offset_product;
    uint32_t targets[4];
    uint32_t sites[4];
    uint8_t frames[4];
    uint8_t input_m8[4];
    uint8_t input_x8[4];
} AssemblyTrace;

static uint8_t CopyMetatile(void *context, Lufia2CpuState *cpu,
                            uint32_t target, uint32_t site, uint8_t frame) {
    MetatileTrace *trace = context;
    if (target != 0x80f35bu || site != 0x80f14au || frame != 2u) return 0u;
    trace->calls++;
    trace->tile_address = cpu->x;
    trace->attributes = cpu->accumulator;
    trace->addresses[trace->calls - 1u] = cpu->x;
    trace->attribute_words[trace->calls - 1u] = cpu->accumulator;
    trace->accumulator_is_8_bit = cpu->accumulator_is_8_bit;
    SimulateRtsFrame(trace->memory, cpu);
    return 1u;
}

static uint8_t AssembleChild(void *context, Lufia2CpuState *cpu,
                             uint32_t target, uint32_t site, uint8_t frame) {
    AssemblyTrace *trace = context;
    const unsigned call = trace->calls++;
    if (call >= 4u) return 0u;
    trace->targets[call] = target;
    trace->sites[call] = site;
    trace->frames[call] = frame;
    trace->input_m8[call] = cpu->accumulator_is_8_bit;
    trace->input_x8[call] = cpu->index_is_8_bit;
    switch (target) {
        case 0x83ab7cu:
            LoadA8(cpu, 2u);
            cpu->accumulator_is_8_bit = 1u;
            break;
        case 0x83abe9u:
            LoadA16(cpu, 0x6000u);
            cpu->accumulator_is_8_bit = 0u;
            break;
        case 0x83f9eeu:
            {
                const uint8_t caller_bank = cpu->program_bank;
                cpu->program_bank = 0x83u;
                const Lufia2ExecutionResult result =
                    Lufia2MapCellOffsetLong(trace->memory, cpu);
                cpu->program_bank = caller_bank;
                if (result.flow != LUFIA2_EXECUTION_RETURNED ||
                    result.pc != 0x83f9f1u)
                    return 0u;
                trace->map_offset_calls++;
                trace->map_offset_x = cpu->x;
                trace->map_offset_product = Read16((const Bus *)trace->memory->context,
                                                   SNES_RDMPYL);
            }
            break;
        case 0x80f35bu:
            LoadA16(cpu, cpu->accumulator);
            cpu->accumulator_is_8_bit = 0u;
            break;
        default: return 0u;
    }
    if (frame == 3u) SimulateRtlFrame(trace->memory, cpu);
    else SimulateRtsFrame(trace->memory, cpu);
    return 1u;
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

    Write16(&bus, WRAM_FIELD_SECTION_WIDTH, 10u);
    Lufia2CpuState coordinate_cpu = {0};
    coordinate_cpu.program_bank = 0x83u;
    coordinate_cpu.stack = 0x1ff0u;
    coordinate_cpu.accumulator = 0x0203u;
    coordinate_cpu.accumulator_is_8_bit = 1u;
    coordinate_cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult coordinate_result =
        Lufia2MapCellOffsetLong(&memory, &coordinate_cpu);
    if (coordinate_result.flow != LUFIA2_EXECUTION_RETURNED ||
        coordinate_result.pc != 0x83f9f1u || coordinate_cpu.x != 0x0040u ||
        bus.bytes[SNES_WRMPYA] != 3u || bus.bytes[SNES_WRMPYB] != 10u ||
        Read16(&bus, SNES_RDMPYL) != 30u || coordinate_cpu.stack != 0x1ff0u) {
        fprintf(stderr, "FAIL actual map-cell offset child: flow=%u pc=%06x "
                "A=%04x X=%04x mul=%u*%u=%u S=%04x\n", coordinate_result.flow,
                coordinate_result.pc, coordinate_cpu.accumulator, coordinate_cpu.x,
                bus.bytes[SNES_WRMPYA], bus.bytes[SNES_WRMPYB],
                Read16(&bus, SNES_RDMPYL), coordinate_cpu.stack);
        free(bus.bytes);
        return 1;
    }

    Lufia2CpuState vram_cpu = {0};
    vram_cpu.program_bank = 0x83u;
    vram_cpu.data_bank = 0x7eu;
    vram_cpu.stack = 0x1ff0u;
    vram_cpu.accumulator = 0x1200u;
    vram_cpu.accumulator_is_8_bit = 1u;
    vram_cpu.index_is_8_bit = 1u;
    const Lufia2ExecutionResult vram_result =
        Lufia2SpriteComputeVramBase(&memory, &vram_cpu);
    if (vram_result.flow != LUFIA2_EXECUTION_RETURNED ||
        vram_result.pc != 0x83abf3u || vram_cpu.accumulator != 0x2120u ||
        vram_cpu.accumulator_is_8_bit != 0u || vram_cpu.index_is_8_bit != 1u) {
        fprintf(stderr, "FAIL actual sprite VRAM-base child: flow=%u pc=%06x "
                "A=%04x M=%u X=%u\n", vram_result.flow, vram_result.pc,
                vram_cpu.accumulator, vram_cpu.accumulator_is_8_bit,
                vram_cpu.index_is_8_bit);
        free(bus.bytes);
        return 1;
    }

    Lufia2CpuState vram_x16_cpu = {0};
    vram_x16_cpu.program_bank = 0x83u;
    vram_x16_cpu.stack = 0x1ff0u;
    vram_x16_cpu.accumulator = 0x1200u;
    vram_x16_cpu.accumulator_is_8_bit = 1u;
    vram_x16_cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult vram_x16_result =
        Lufia2SpriteComputeVramBase(&memory, &vram_x16_cpu);
    if (vram_x16_result.flow != LUFIA2_EXECUTION_BOUNDARY ||
        vram_x16_result.pc != 0x83abe9u) {
        fprintf(stderr, "FAIL sprite VRAM-base X16 guard: flow=%u pc=%06x\n",
                vram_x16_result.flow, vram_x16_result.pc);
        free(bus.bytes);
        return 1;
    }

    Lufia2CpuState reserve_cpu = {0};
    reserve_cpu.program_bank = 0x83u;
    reserve_cpu.data_bank = 0x7eu;
    reserve_cpu.stack = 0x1ff0u;
    reserve_cpu.accumulator = 2u;
    reserve_cpu.accumulator_is_8_bit = 1u;
    reserve_cpu.index_is_8_bit = 1u;
    bus.bytes[DP_ACTOR_SLOT] = 5u;
    const Lufia2ExecutionResult reserve_result =
        Lufia2SpriteReserveAllocation(&memory, &reserve_cpu);
    if (reserve_result.flow != LUFIA2_EXECUTION_RETURNED ||
        reserve_result.pc != 0x83abcbu ||
        bus.bytes[WRAM_SPRITE_ALLOCATION_FLAGS] != 0x85u ||
        bus.bytes[WRAM_SPRITE_ALLOCATION_FLAGS + 1u] != 0x85u ||
        reserve_cpu.stack != 0x1ff0u || reserve_cpu.data_bank != 0x7eu) {
        fprintf(stderr, "FAIL actual sprite-slot allocator: flow=%u pc=%06x "
                "flags=%02x/%02x DB=%02x S=%04x\n", reserve_result.flow,
                reserve_result.pc, bus.bytes[WRAM_SPRITE_ALLOCATION_FLAGS],
                bus.bytes[WRAM_SPRITE_ALLOCATION_FLAGS + 1u],
                reserve_cpu.data_bank, reserve_cpu.stack);
        free(bus.bytes);
        return 1;
    }

    static const struct {
        uint8_t width;
        uint8_t height;
    } shape_cases[] = {
        {1u, 1u}, {3u, 2u}, {0u, 1u}, {1u, 0u}, {0u, 0u},
    };
    for (unsigned i = 0u; i < sizeof(shape_cases) / sizeof(shape_cases[0]); ++i) {
        const uint8_t width_minus_one = (uint8_t)(shape_cases[i].width - 1u);
        const uint8_t height_minus_one = (uint8_t)(shape_cases[i].height - 1u);
        const uint8_t width_bits = (uint8_t)(width_minus_one << 1u);
        const uint8_t shape = (uint8_t)(height_minus_one | width_bits);
        const uint8_t slot = 3u;
        bus.bytes[0x7ef000u] = slot;
        bus.bytes[0x7ef004u] = shape_cases[i].width;
        bus.bytes[0x7ef005u] = shape_cases[i].height;
        bus.bytes[OBJECT_SPRITE_SLOT_COUNTS + shape] = (uint8_t)(0x80u | shape);
        Lufia2CpuState probe = {0};
        probe.program_bank = 0x80u;
        probe.data_bank = 0x7eu;
        probe.stack = 0x1ff0u;
        probe.accumulator_is_8_bit = 1u;
        probe.index_is_8_bit = 0u;
        probe.y = 0u;
        AssembleReadRecord(&memory, &probe);
        if (bus.bytes[WRAM_FIELD_OBJECT_GRAPHICS_SHAPE + slot] != shape ||
            bus.bytes[0xa3u] != shape_cases[i].width || bus.bytes[0xa4u] != 0u ||
            bus.bytes[0xa5u] != shape_cases[i].height || bus.bytes[0xa6u] != 0u ||
            probe.accumulator != (uint8_t)(0x80u | shape) ||
            probe.stack != 0x1feeu || probe.y != 0u) {
            fprintf(stderr, "FAIL sprite shape %u: w=%u h=%u expected=%02x "
                    "stored=%02x dimensions=%02x%02x/%02x%02x A=%02x S=%04x\n",
                    i, shape_cases[i].width, shape_cases[i].height, shape,
                    bus.bytes[WRAM_FIELD_OBJECT_GRAPHICS_SHAPE + slot],
                    bus.bytes[0xa4u], bus.bytes[0xa3u], bus.bytes[0xa6u],
                    bus.bytes[0xa5u], probe.accumulator, probe.stack);
            free(bus.bytes);
            return 1;
        }
    }

    Write16(&bus, WRAM_FIELD_LAYER_CELL_BASE, 0x0800u);
    Write16(&bus, WRAM_FIELD_LAYER_CELL_BASE + 2u, 0x1000u);
    Write16(&bus, WRAM_FIELD_SECTION_WIDTH, 20u);
    Write16(&bus, 0xa3u, 3u);
    for (unsigned second_layer = 0u; second_layer < 2u; ++second_layer) {
        bus.bytes[0x7ef001u] = second_layer ? OBJECT_FLAG_SECOND_LAYER : 0u;
        Write16(&bus, 0x98u, 0x7777u);
        Lufia2CpuState locate_cpu = {0};
        locate_cpu.program_bank = 0x80u;
        locate_cpu.data_bank = 0x7eu;
        locate_cpu.stack = 0x1ff0u;
        locate_cpu.accumulator_is_8_bit = 1u;
        locate_cpu.index_is_8_bit = 0u;
        locate_cpu.x = 0x0040u;
        AssembleLocateSource(&memory, &locate_cpu);
        const uint16_t expected = second_layer ? 0x0840u : 0x1040u;
        if (locate_cpu.x != expected || Read16(&bus, 0x63u) != 0x0022u ||
            Read16(&bus, 0x98u) != 0u ||
            locate_cpu.accumulator_is_8_bit != 0u) {
            fprintf(stderr, "FAIL object layer %u: X=%04x expected=%04x "
                    "stride=%04x attr=%04x Z=%u M=%u\n", second_layer,
                    locate_cpu.x, expected, Read16(&bus, 0x63u),
                    Read16(&bus, 0x98u), locate_cpu.zero,
                    locate_cpu.accumulator_is_8_bit);
            free(bus.bytes);
            return 1;
        }
    }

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

    const uint16_t map_cell_index = 0x0100u;
    Write16(&bus, WRAM_FIELD_METATILE_BASE, 0x2000u);
    Write16(&bus, 0x7f0000u + map_cell_index, 0x0005u);
    Write16(&bus, 0x7f0000u + 0x2028u, 0xc405u);
    bus.bytes[0xa3u] = 1u;
    bus.bytes[0xa4u] = 0u;
    bus.bytes[0xa5u] = 1u;
    bus.bytes[0xa6u] = 0u;
    bus.bytes[0x5au] = 0u;
    bus.bytes[0x5bu] = 0u;
    Write16(&bus, 0x63u, 0x0020u);
    bus.bytes[0x98u] = 0u;
    bus.bytes[0x99u] = 0u;
    Lufia2CpuState metatile_cpu = {0};
    metatile_cpu.program_bank = 0x80u;
    metatile_cpu.data_bank = 0x80u;
    metatile_cpu.stack = 0x1ff0u;
    metatile_cpu.accumulator_is_8_bit = 0u;
    metatile_cpu.index_is_8_bit = 0u;
    metatile_cpu.x = map_cell_index;
    MetatileTrace trace = {0};
    trace.memory = &memory;
    unsigned metatiles_copied = 0u;
    const Lufia2ExecutionResult copied = AssembleCopyMetatiles(
        &memory, &metatile_cpu, CopyMetatile, &trace, &metatiles_copied);
    if (copied.flow != LUFIA2_EXECUTION_RETURNED || trace.calls != 1u ||
        trace.tile_address != 0x2028u || trace.attributes != 0xc405u ||
        trace.accumulator_is_8_bit != 0u || Read16(&bus, 0x98u) != 0xc405u ||
        metatiles_copied != 1u || metatile_cpu.x != 0x0122u ||
        metatile_cpu.stack != 0x1ff0u) {
        fprintf(stderr, "FAIL one metatile copy: flow=%u calls=%u tile=%04x "
                "attr=%04x DPattr=%04x copied=%u X=%04x S=%04x\n",
                copied.flow, trace.calls, trace.tile_address, trace.attributes,
                Read16(&bus, 0x98u), metatiles_copied, metatile_cpu.x,
                metatile_cpu.stack);
        free(bus.bytes);
        return 1;
    }

    static const struct {
        uint16_t cell_index;
        uint16_t cell_word;
        uint16_t expected_tile_address;
        uint16_t first_tile_word;
    } grid[] = {
        {0x0200u, 1u, 0x3008u, 0xa101u},
        {0x0202u, 2u, 0x3010u, 0xa202u},
        {0x0224u, 3u, 0x3018u, 0xa303u},
        {0x0226u, 4u, 0x3020u, 0xa404u},
    };
    Write16(&bus, WRAM_FIELD_METATILE_BASE, 0x3000u);
    for (unsigned i = 0u; i < sizeof(grid) / sizeof(grid[0]); ++i) {
        Write16(&bus, 0x7f0000u + grid[i].cell_index, grid[i].cell_word);
        Write16(&bus, 0x7f0000u + grid[i].expected_tile_address,
                grid[i].first_tile_word);
    }
    Write16(&bus, 0xa3u, 2u);
    Write16(&bus, 0xa5u, 2u);
    Write16(&bus, 0x63u, 0x0020u);
    Write16(&bus, 0x98u, 0u);
    Lufia2CpuState grid_cpu = {0};
    grid_cpu.program_bank = 0x80u;
    grid_cpu.data_bank = 0x80u;
    grid_cpu.stack = 0x1ff0u;
    grid_cpu.accumulator_is_8_bit = 0u;
    grid_cpu.index_is_8_bit = 0u;
    grid_cpu.x = 0x0200u;
    trace.calls = 0u;
    metatiles_copied = 0u;
    const Lufia2ExecutionResult grid_result = AssembleCopyMetatiles(
        &memory, &grid_cpu, CopyMetatile, &trace, &metatiles_copied);
    if (grid_result.flow != LUFIA2_EXECUTION_RETURNED || trace.calls != 4u ||
        metatiles_copied != 4u || grid_cpu.x != 0x0248u ||
        grid_cpu.stack != 0x1ff0u || Read16(&bus, 0x98u) != 0xa101u) {
        fprintf(stderr, "FAIL 2x2 metatile grid: flow=%u calls=%u copied=%u "
                "X=%04x attr=%04x S=%04x\n", grid_result.flow, trace.calls,
                metatiles_copied, grid_cpu.x, Read16(&bus, 0x98u), grid_cpu.stack);
        free(bus.bytes);
        return 1;
    }
    for (unsigned i = 0u; i < sizeof(grid) / sizeof(grid[0]); ++i) {
        if (trace.addresses[i] != grid[i].expected_tile_address ||
            trace.attribute_words[i] != 0xa101u) {
            fprintf(stderr, "FAIL 2x2 grid child %u: tile=%04x expected=%04x attr=%04x\n",
                    i, trace.addresses[i], grid[i].expected_tile_address,
                    trace.attribute_words[i]);
            free(bus.bytes);
            return 1;
        }
    }

    bus.bytes[0x7ef000u] = 1u;
    bus.bytes[0x7ef001u] = 0u;
    bus.bytes[0x7ef002u] = 0u;
    bus.bytes[0x7ef003u] = 0u;
    bus.bytes[0x7ef004u] = 1u;
    bus.bytes[0x7ef005u] = 1u;
    bus.bytes[0x7ef007u] = 0x0cu;
    bus.bytes[0x7ef008u] = 0u;
    bus.bytes[0x7ef002u] = 8u;
    bus.bytes[0x7ef003u] = 6u;
    bus.bytes[OBJECT_SPRITE_SLOT_COUNTS] = 2u;
    Write16(&bus, OBJECT_TILE_SHAPE_WORDS, 0x0010u);
    Write16(&bus, OBJECT_PLANE_SIZES, 0x0010u);
    Write16(&bus, WRAM_FIELD_LAYER_CELL_BASE, 0x0800u);
    Write16(&bus, WRAM_FIELD_LAYER_CELL_BASE + 2u, 0x1000u);
    Write16(&bus, WRAM_FIELD_METATILE_BASE, 0x2000u);
    Write16(&bus, WRAM_FIELD_SECTION_WIDTH, 20u);
    Write16(&bus, 0x7f0000u + 0x1100u, 5u);
    Write16(&bus, 0x7f0000u + 0x2028u, 0x0405u);
    Lufia2CpuState assembly_cpu = {0};
    assembly_cpu.program_bank = 0x80u;
    assembly_cpu.data_bank = 0x7eu;
    assembly_cpu.stack = 0x1ff0u;
    assembly_cpu.accumulator_is_8_bit = 1u;
    assembly_cpu.index_is_8_bit = 0u;
    AssemblyTrace assembly = {0};
    assembly.memory = &memory;
    metatiles_copied = 0u;
    const Lufia2ExecutionResult assembled = AssembleObjectGraphics(
        &memory, &assembly_cpu, AssembleChild, &assembly, &metatiles_copied);
    if (assembled.flow != LUFIA2_EXECUTION_RETURNED || assembled.pc != 0x80f1e0u ||
        assembly.calls != 4u || metatiles_copied != 1u ||
        assembly.map_offset_calls != 1u || assembly.map_offset_x != 0x0100u ||
        assembly.map_offset_product != 120u ||
        assembly.targets[0] != 0x83ab7cu || assembly.targets[1] != 0x83abe9u ||
        assembly.targets[2] != 0x83f9eeu || assembly.targets[3] != 0x80f35bu ||
        assembly.sites[0] != 0x80f0d4u || assembly.sites[1] != 0x80f0e3u ||
        assembly.sites[2] != 0x80f105u || assembly.sites[3] != 0x80f14au ||
        assembly.frames[0] != 3u || assembly.frames[1] != 3u ||
        assembly.frames[2] != 3u || assembly.frames[3] != 2u ||
        assembly.input_m8[1] != 1u || assembly.input_x8[1] != 0u ||
        bus.bytes[WRAM_FIELD_OBJECT_SPRITE_ALLOCATION + 1u] != 2u ||
        bus.bytes[WRAM_FIELD_OBJECT_GRAPHICS_PALETTE + 1u] != 1u ||
        Read16(&bus, 0x54u) != 0x0010u || Read16(&bus, 0x8du) != 0x6000u ||
        Read16(&bus, SNES_VMADDL) != 0x6100u ||
        Read16(&bus, SNES_A1TL(0)) != 0xd010u ||
        Read16(&bus, SNES_DASL(0)) != 0x0010u ||
        bus.bytes[SNES_A1B(0)] != 0x7eu ||
        bus.bytes[SNES_BBAD(0)] != VRAM_DATA_PORT ||
        bus.bytes[SNES_DMAP(0)] != DMA_WORD_PAIR ||
        bus.bytes[SNES_MDMAEN] != DMA_CHANNEL_0 ||
        assembly_cpu.stack != 0x1ff0u || assembly_cpu.data_bank != 0x7eu) {
        fprintf(stderr, "FAIL full object graphics: flow=%u pc=%06x calls=%u "
                "tiles=%u slotalloc=%02x palette=%02x resource=%04x vram=%04x "
                "source=%04x dma=%04x DB=%02x S=%04x\n", assembled.flow,
                assembled.pc, assembly.calls, metatiles_copied,
                bus.bytes[WRAM_FIELD_OBJECT_SPRITE_ALLOCATION + 1u],
                bus.bytes[WRAM_FIELD_OBJECT_GRAPHICS_PALETTE + 1u],
                Read16(&bus, 0x54u), Read16(&bus, 0x8du),
                Read16(&bus, SNES_A1TL(0)), Read16(&bus, SNES_DASL(0)),
                assembly_cpu.data_bank,
                assembly_cpu.stack);
        free(bus.bytes);
        return 1;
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
    puts("scene object-list checks: 20 passed (actual alloc/VRAM/map-offset helpers, shapes/layers, flags, copies, stubbed pipeline)");
    return 0;
}
