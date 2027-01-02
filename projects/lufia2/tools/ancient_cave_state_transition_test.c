#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lufia2/ancient_cave.h"
#include "lufia2/execution.h"
#include "system/wram.h"

enum { BUS_SIZE = 0x1000000u, SNAPSHOT_TABLE = 0x848b20u };

typedef struct TestBus {
    uint8_t *bytes;
    uint16_t wram_port_low;
    uint8_t wram_port_high;
} TestBus;
typedef struct ChildTrace {
    TestBus *bus;
    uint32_t targets[8];
    uint8_t quantities[256];
    unsigned item_calls;
    unsigned special_calls;
    unsigned count;
} ChildTrace;

static uint32_t NormalizeAddress(uint32_t address) {
    const uint32_t bank = (address >> 16) & 0xffu;
    const uint32_t offset = address & 0xffffu;
    if ((bank <= 0x3fu || (bank >= 0x80u && bank <= 0xbfu)) && offset < 0x2000u)
        return 0x7e0000u | offset;
    return address & 0xffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    TestBus *bus = (TestBus *)context;
    if ((address & 0xffffu) == 0x2180u) {
        const uint32_t offset = bus->wram_port_low |
            ((uint32_t)(bus->wram_port_high & 1u) << 16);
        const uint32_t address = offset < 0x10000u
            ? 0x7e0000u | offset
            : 0x7f0000u | (offset - 0x10000u);
        bus->wram_port_low = (uint16_t)(bus->wram_port_low + 1u);
        if (!bus->wram_port_low) bus->wram_port_high ^= 1u;
        return bus->bytes[address & 0xffffffu];
    }
    return bus->bytes[NormalizeAddress(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = (TestBus *)context;
    if ((address & 0xffffu) == 0x2180u) {
        const uint32_t offset = bus->wram_port_low |
            ((uint32_t)(bus->wram_port_high & 1u) << 16);
        const uint32_t target = offset < 0x10000u
            ? 0x7e0000u | offset
            : 0x7f0000u | (offset - 0x10000u);
        bus->bytes[target & 0xffffffu] = value;
        bus->wram_port_low = (uint16_t)(bus->wram_port_low + 1u);
        if (!bus->wram_port_low) bus->wram_port_high ^= 1u;
        return;
    }
    switch (address & 0xffffu) {
    case 0x2181u:
        bus->wram_port_low = (uint16_t)((bus->wram_port_low & 0xff00u) | value);
        break;
    case 0x2182u:
        bus->wram_port_low = (uint16_t)((bus->wram_port_low & 0x00ffu) |
                                       ((uint16_t)value << 8));
        break;
    case 0x2183u:
        bus->wram_port_high = value;
        break;
    default:
        break;
    }
    bus->bytes[NormalizeAddress(address)] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildTrace *trace = (ChildTrace *)context;
    (void)site;
    if ((frame_size != 2u && frame_size != 3u) || trace->count >= 512u)
        return 0u;
    if (trace->count < 8u)
        trace->targets[trace->count] = target;
    ++trace->count;
    if (target == 0x80be1au)
        ++trace->special_calls;
    if (target == 0x82e746u && trace->bus->bytes[0x7e0030u] == 4u) {
        if (trace->item_calls >= 256u) return 0u;
        trace->quantities[trace->item_calls++] = trace->bus->bytes[0x7e09cdu];
    }
    cpu->stack = (uint16_t)(cpu->stack + frame_size);
    return 1u;
}

int main(void) {
    TestBus bus = {0};
    Lufia2Memory memory;
    Lufia2CpuState cpu;
    ChildTrace trace;
    memset(&trace, 0, sizeof trace);
    trace.bus = &bus;
    bus.bytes = (uint8_t *)calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;
    memory = (Lufia2Memory){Read, Write, &bus, NULL, NULL};
    memset(&cpu, 0, sizeof cpu);
    cpu.stack = 0x1ff0u;
    cpu.program_bank = 0x84u;
    cpu.data_bank = 0x7eu;
    cpu.accumulator_is_8_bit = 1u;

    bus.bytes[SNAPSHOT_TABLE] = 0x34u;
    bus.bytes[SNAPSHOT_TABLE + 1u] = 0x12u;
    bus.bytes[SNAPSHOT_TABLE + 2u] = 0x7eu;
    bus.bytes[SNAPSHOT_TABLE + 3u] = 2u;
    bus.bytes[SNAPSHOT_TABLE + 4u] = 0u;
    bus.bytes[SNAPSHOT_TABLE + 5u] = 0xa0u;
    bus.bytes[SNAPSHOT_TABLE + 6u] = 0u;
    bus.bytes[SNAPSHOT_TABLE + 7u] = 0x7fu;
    bus.bytes[SNAPSHOT_TABLE + 8u] = 3u;
    bus.bytes[SNAPSHOT_TABLE + 9u] = 0u;
    bus.bytes[SNAPSHOT_TABLE + 10u] = 0xffu;
    bus.bytes[SNAPSHOT_TABLE + 11u] = 0xffu;
    bus.bytes[0x7fb000u] = 0x31u;
    bus.bytes[0x7fb001u] = 0x32u;
    bus.bytes[0x7fb002u] = 0x41u;
    bus.bytes[0x7fb003u] = 0x42u;
    bus.bytes[0x7fb004u] = 0x43u;
    bus.bytes[WRAM_ANCIENT_CAVE_INVENTORY_MODE] = 0xffu;
    bus.bytes[WRAM_ANCIENT_CAVE_SAVED_ITEMS] = 1u;
    bus.bytes[WRAM_ANCIENT_CAVE_SAVED_ITEMS + 1u] = 1u;
    bus.bytes[WRAM_ANCIENT_CAVE_SAVED_ITEMS + 2u] = 0u;
    bus.bytes[WRAM_ANCIENT_CAVE_SAVED_ITEMS + 3u] = 0u;

    const Lufia2ExecutionResult result =
        Lufia2AncientCaveExit(&memory, &cpu, Child, &trace);
    const uint32_t expected[] = {0x82e746u, 0x82c515u, 0x82c261u, 0x82e746u};
    int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x848af3u &&
        trace.count == 4u && trace.item_calls == 1u && trace.quantities[0] == 0u &&
        bus.bytes[0x7e1234u] == 0x31u && bus.bytes[0x7e1235u] == 0x32u &&
        bus.bytes[0x7f00a0u] == 0x41u && bus.bytes[0x7f00a1u] == 0x42u &&
        bus.bytes[0x7f00a2u] == 0x43u &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x84u;
    for (unsigned i = 0u; i < 4u && ok; ++i)
        ok = trace.targets[i] == expected[i];
    if (!ok) {
        fprintf(stderr, "Cave exit saved-item checks failed: flow=%u pc=$%06x children=%u items=%u qty0=%u S=$%04x DBR=$%02x\n",
                (unsigned)result.flow, result.pc, trace.count, trace.item_calls,
                trace.quantities[0], cpu.stack, cpu.data_bank);
        free(bus.bytes);
        return 1;
    }
    puts("ancient cave exit saved-item checks: 1 passed (two snapshot rows, zero quantity preserved, child order, CPU return state)");

    memset(bus.bytes, 0, BUS_SIZE);
    bus.wram_port_low = 0u;
    bus.wram_port_high = 0u;
    memset(&trace, 0, sizeof trace);
    trace.bus = &bus;
    memset(&cpu, 0, sizeof cpu);
    cpu.stack = 0x1ff0u;
    cpu.program_bank = 0x84u;
    cpu.data_bank = 0x7eu;
    cpu.accumulator_is_8_bit = 1u;
    bus.bytes[SNAPSHOT_TABLE] = 0xffu;
    bus.bytes[SNAPSHOT_TABLE + 1u] = 0xffu;
    bus.bytes[WRAM_ANCIENT_CAVE_INVENTORY_MODE] = 0u;
    bus.bytes[0x7e0a8du] = 1u;
    for (unsigned i = 0u; i < 9u; ++i) {
        bus.bytes[0x91ffcau + 2u * i] = 0xffu;
        bus.bytes[0x91ffcau + 2u * i + 1u] = 1u;
    }
    for (unsigned i = 0u; i < 41u; ++i) {
        bus.bytes[0x94eea0u + 2u * i] = 0xffu;
        bus.bytes[0x94eea0u + 2u * i + 1u] = 1u;
    }
    bus.bytes[0x94eea0u] = 1u;
    bus.bytes[0x94eea0u + 1u] = 0u;

    const Lufia2ExecutionResult carry_result =
        Lufia2AncientCaveExit(&memory, &cpu, Child, &trace);
    const uint32_t carry_expected[] = {0x82e746u, 0x82c515u, 0x82c261u, 0x82e746u};
    ok = carry_result.flow == LUFIA2_EXECUTION_RETURNED &&
        carry_result.pc == 0x848af3u && trace.count == 4u && trace.item_calls == 1u &&
        trace.quantities[0] == 1u && bus.bytes[WRAM_ANCIENT_CAVE_CARRY_COUNT] == 2u &&
        bus.bytes[WRAM_ANCIENT_CAVE_CARRY_ITEMS] == 1u &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x84u;
    for (unsigned i = 0u; i < 4u && ok; ++i)
        ok = trace.targets[i] == carry_expected[i];
    if (!ok) {
        fprintf(stderr, "Cave exit carry-item checks failed: flow=%u pc=$%06x children=%u items=%u qty0=%u carry_count=%u item_bytes=%02x,%02x S=$%04x DBR=$%02x\n",
                (unsigned)carry_result.flow, carry_result.pc, trace.count,
                trace.item_calls, trace.quantities[0],
                bus.bytes[WRAM_ANCIENT_CAVE_CARRY_COUNT],
                bus.bytes[WRAM_ANCIENT_CAVE_CARRY_ITEMS],
                bus.bytes[WRAM_ANCIENT_CAVE_CARRY_ITEMS + 1u],
                cpu.stack, cpu.data_bank);
        free(bus.bytes);
        return 1;
    }
    puts("ancient cave exit carry-item checks: 1 passed (blue-item scan, doubled byte count, quantity floor, restore and child order)");

    memset(bus.bytes, 0, BUS_SIZE);
    bus.wram_port_low = 0u;
    bus.wram_port_high = 0u;
    memset(&trace, 0, sizeof trace);
    trace.bus = &bus;
    memset(&cpu, 0, sizeof cpu);
    cpu.stack = 0x1ff0u;
    cpu.program_bank = 0x84u;
    cpu.data_bank = 0x7eu;
    cpu.accumulator_is_8_bit = 1u;
    bus.bytes[SNAPSHOT_TABLE] = 0xffu;
    bus.bytes[SNAPSHOT_TABLE + 1u] = 0xffu;
    bus.bytes[WRAM_ANCIENT_CAVE_INVENTORY_MODE] = 0u;
    for (unsigned i = 0u; i < 9u; ++i) {
        bus.bytes[0x91ffcau + 2u * i] = 0xffu;
        bus.bytes[0x91ffcau + 2u * i + 1u] = 1u;
    }
    for (unsigned i = 0u; i < 41u; ++i) {
        bus.bytes[0x94eea0u + 2u * i] = 0xffu;
        bus.bytes[0x94eea0u + 2u * i + 1u] = 1u;
    }
    bus.bytes[0x91ffcau] = 1u;
    bus.bytes[0x91ffcau + 1u] = 0u;
    bus.bytes[0x94eea0u] = 1u;
    bus.bytes[0x94eea0u + 1u] = 0u;
    for (unsigned i = 0u; i < 96u; ++i)
        bus.bytes[0x7e0a8du + 2u * i] = 1u;

    const Lufia2ExecutionResult overflow_result =
        Lufia2AncientCaveExit(&memory, &cpu, Child, &trace);
    ok = overflow_result.flow == LUFIA2_EXECUTION_RETURNED &&
        overflow_result.pc == 0x848af3u && trace.special_calls == 96u &&
        trace.item_calls == 64u && bus.bytes[WRAM_ANCIENT_CAVE_CARRY_COUNT] == 128u &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x84u;
    if (!ok) {
        fprintf(stderr, "Cave exit count-wrap checks failed: flow=%u pc=$%06x special=%u returned=%u stored_count=%u children=%u S=$%04x DBR=$%02x\n",
                (unsigned)overflow_result.flow, overflow_result.pc,
                trace.special_calls, trace.item_calls,
                bus.bytes[WRAM_ANCIENT_CAVE_CARRY_COUNT], trace.count,
                cpu.stack, cpu.data_bank);
        free(bus.bytes);
        return 1;
    }
    puts("ancient cave exit count-wrap checks: 1 passed (synthetic overlapping lookup entries: 192 collected, 128 byte-count after 8-bit doubling, 64 returned)");

    memset(bus.bytes, 0, BUS_SIZE);
    bus.wram_port_low = 0u;
    bus.wram_port_high = 0u;
    memset(&trace, 0, sizeof trace);
    trace.bus = &bus;
    memset(&cpu, 0, sizeof cpu);
    cpu.stack = 0x1ff0u;
    cpu.program_bank = 0x84u;
    cpu.data_bank = 0x7eu;
    cpu.accumulator_is_8_bit = 1u;
    bus.bytes[SNAPSHOT_TABLE] = 0x34u;
    bus.bytes[SNAPSHOT_TABLE + 1u] = 0x12u;
    bus.bytes[SNAPSHOT_TABLE + 2u] = 0x7eu;
    bus.bytes[SNAPSHOT_TABLE + 3u] = 3u;
    bus.bytes[SNAPSHOT_TABLE + 4u] = 0u;
    bus.bytes[SNAPSHOT_TABLE + 5u] = 0xffu;
    bus.bytes[SNAPSHOT_TABLE + 6u] = 0xffu;
    bus.bytes[0x7e1234u] = 0xa1u;
    bus.bytes[0x7e1235u] = 0xb2u;
    bus.bytes[0x7e1236u] = 0xc3u;
    bus.bytes[0x7e0000u | WRAM_ANCIENT_CAVE_ENTRY_COUNT] = 0xffu;
    bus.bytes[(0x7e0000u | WRAM_ANCIENT_CAVE_ENTRY_COUNT) + 1u] = 0xffu;
    bus.bytes[0x7fe696u] = 0x5au;
    bus.bytes[0x7fe697u] = 0xc3u;
    bus.bytes[0x7e0a8du] = 1u;
    for (unsigned i = 0u; i < 4u; ++i)
        bus.bytes[0x7e0a7bu + i] = 0xffu;
    for (unsigned i = 0u; i < 41u; ++i) {
        bus.bytes[0x94eea0u + 2u * i] = 0xffu;
        bus.bytes[0x94eea0u + 2u * i + 1u] = 1u;
    }
    bus.bytes[0x94eea0u] = 1u;
    bus.bytes[0x94eea0u + 1u] = 0u;

    const Lufia2ExecutionResult entry_result =
        Lufia2AncientCaveEnter(&memory, &cpu, Child, &trace);
    ok = entry_result.flow == LUFIA2_EXECUTION_RETURNED &&
        entry_result.pc == 0x848861u && trace.count == 1u &&
        trace.targets[0] == 0x848888u &&
        bus.bytes[0x7e0000u | WRAM_ANCIENT_CAVE_ENTRY_COUNT] == 0xffu &&
        bus.bytes[(0x7e0000u | WRAM_ANCIENT_CAVE_ENTRY_COUNT) + 1u] == 0xffu &&
        bus.bytes[0x7fe696u] == 0u && bus.bytes[0x7fe697u] == 0xc3u &&
        bus.bytes[WRAM_ANCIENT_CAVE_INVENTORY_MODE] == 0u &&
        bus.bytes[0x7e0a8du] == 0u && bus.bytes[0x7e0a8eu] == 0u &&
        bus.bytes[WRAM_ANCIENT_CAVE_SAVED_ITEMS] == 1u &&
        bus.bytes[WRAM_ANCIENT_CAVE_SAVED_ITEMS + 1u] == 0u &&
        bus.bytes[0x7fb000u] == 0xa1u && bus.bytes[0x7fb001u] == 0xb2u &&
        bus.bytes[0x7fb002u] == 0xc3u && cpu.stack == 0x1ff0u &&
        cpu.data_bank == 0x84u;
    if (!ok) {
        fprintf(stderr, "Cave entry checks failed: flow=%u pc=$%06x children=%u target=$%06x count=%02x%02x inventory=%02x%02x floor/theme=%02x/%02x saved=%02x%02x backup=%02x%02x%02x S=$%04x DBR=$%02x\n",
                (unsigned)entry_result.flow, entry_result.pc, trace.count,
                trace.count ? trace.targets[0] : 0u,
                bus.bytes[(0x7e0000u | WRAM_ANCIENT_CAVE_ENTRY_COUNT) + 1u],
                bus.bytes[0x7e0000u | WRAM_ANCIENT_CAVE_ENTRY_COUNT],
                bus.bytes[0x7e0a8du], bus.bytes[0x7e0a8eu],
                bus.bytes[0x7fe696u], bus.bytes[0x7fe697u],
                bus.bytes[WRAM_ANCIENT_CAVE_SAVED_ITEMS],
                bus.bytes[WRAM_ANCIENT_CAVE_SAVED_ITEMS + 1u],
                bus.bytes[0x7fb000u], bus.bytes[0x7fb001u],
                bus.bytes[0x7fb002u], cpu.stack, cpu.data_bank);
        free(bus.bytes);
        return 1;
    }
    puts("ancient cave entry checks: 1 passed (floor-byte clear/theme-byte preserve, entry count saturation, blue-item extraction, snapshot write, reset child)");
    free(bus.bytes);
    return 0;
}
