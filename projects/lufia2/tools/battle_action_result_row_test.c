#include "core/cpu_internal.h"
#include "core/snes_registers.h"
#include "lufia2/battle.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    WRAM_PORT = 0x2180u,
    WRAM_PORT_LOW = 0x2181u,
    WRAM_PORT_MIDDLE = 0x2182u,
    WRAM_PORT_HIGH = 0x2183u,
    ABSOLUTE_BANK = 0x850000u,
    ACTION_SOURCE = 0x7f2000u,
    ROW_BASE = WRAM_BATTLE_ACTION_RESULT_RECORDS,
    ROW_BUFFER = WRAM_BATTLE_ACTION_RESULT_BUFFER,
    RESULT_VALUE = 0x0a62u,
    RESULT_BYTE_A = 0x0a35u,
    RESULT_BYTE_B = 0x0a36u,
    TARGET_COUNT = WRAM_BATTLE_DISPATCH_TARGET_COUNT,
    ROW_BYTES = 30u
};

typedef struct Bus {
    uint8_t *bytes;
    uint32_t wram_port_address;
    unsigned port_writes;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    const uint16_t io_address = (uint16_t)address;
    if (io_address == WRAM_PORT_LOW) {
        bus->wram_port_address =
            (bus->wram_port_address & 0x1ff00u) | value;
    } else if (io_address == WRAM_PORT_MIDDLE) {
        bus->wram_port_address =
            (bus->wram_port_address & 0x100ffu) | ((uint32_t)value << 8u);
    } else if (io_address == WRAM_PORT_HIGH) {
        bus->wram_port_address =
            (bus->wram_port_address & 0x0ffffu) | ((uint32_t)(value & 1u) << 16u);
    } else if (io_address == WRAM_PORT) {
        bus->bytes[0x7e0000u | (bus->wram_port_address & 0x1ffffu)] = value;
        bus->wram_port_address = (bus->wram_port_address + 1u) & 0x1ffffu;
        ++bus->port_writes;
    } else {
        bus->bytes[address] = value;
    }
}

static void Put16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8u));
}

static uint16_t Read16(Bus *bus, uint32_t address) {
    return (uint16_t)(Read(bus, address) |
        ((uint16_t)Read(bus, address + 1u) << 8u));
}

typedef struct ChildContext {
    const Lufia2Memory *memory;
    unsigned row_pointer_calls;
    unsigned adjustment_calls;
} ChildContext;

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildContext *child = context;
    if (target == 0x85d9c9u && site == 0x85d9acu && frame_size == 3u) {
        cpu->x = (uint16_t)ROW_BASE;
        ++child->row_pointer_calls;
        SimulateRtlFrame(child->memory, cpu);
        return 1u;
    }
    if (target == 0x85cfabu && frame_size == 2u) {
        const Lufia2ExecutionResult result =
            Lufia2BattleAccumulateActionAdjustment(child->memory, cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x85d024u) {
            fprintf(stderr, "adjustment child returned flow=%u pc=$%06X\n",
                    result.flow, result.pc);
            return 0u;
        }
        ++child->adjustment_calls;
        SimulateRtsFrame(child->memory, cpu);
        return 1u;
    }
    {
        fprintf(stderr, "unexpected child target=$%06X site=$%06X frame=%u\n",
                target, site, frame_size);
        return 0u;
    }
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    ChildContext child = {&memory, 0u, 0u};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x85u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    const uint32_t row_pointer = 0x7f2000u;
    Write(&bus, 0xb8u, (uint8_t)row_pointer);
    Write(&bus, 0xb9u, (uint8_t)(row_pointer >> 8u));
    Write(&bus, 0xbau, (uint8_t)(row_pointer >> 16u));
    Put16(&bus, WRAM_BATTLE_ACTION_WORK + 2u, 0x000bu);
    Put16(&bus, ABSOLUTE_BANK | TARGET_COUNT, 0x0080u);
    Write(&bus, ABSOLUTE_BANK | RESULT_VALUE, 0x34u);
    Write(&bus, ABSOLUTE_BANK | RESULT_BYTE_A, 0xa8u);
    Write(&bus, ABSOLUTE_BANK | RESULT_BYTE_B, 0xb6u);
    for (unsigned word = 0u; word < 11u; ++word) {
        const uint16_t value = (uint16_t)(0x1300u + word * 0x101u);
        Put16(&bus, ACTION_SOURCE + 20u + word * 6u, value);
    }
    for (unsigned byte = 0u; byte < ROW_BYTES; ++byte)
        Write(&bus, ROW_BASE + byte, 0xeeu);
    Write(&bus, ROW_BASE + ROW_BYTES, 0xdd);

    const Lufia2ExecutionResult result = Lufia2BattleStoreActionResult(
        &memory, &cpu, Child, &child);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x85d9c8u) {
        fprintf(stderr, "unexpected result flow=%u pc=$%06X\n",
                result.flow, result.pc);
        free(bus.bytes);
        return 1;
    }
    if (child.row_pointer_calls != 1u || bus.port_writes != ROW_BYTES) {
        fprintf(stderr, "unexpected child/port counts: row-child=%u writes=%u\n",
                child.row_pointer_calls, bus.port_writes);
        free(bus.bytes);
        return 1;
    }
    if (Read16(&bus, ROW_BASE) != 0x0080u ||
        Read16(&bus, ROW_BASE + 2u) != 0x0034u ||
        Read(&bus, ROW_BASE + 26u) != 0xb6u ||
        Read(&bus, ROW_BASE + 28u) != 0xa8u) {
        fprintf(stderr, "row header/tail mismatch: %04X %04X %02X %02X\n",
                Read16(&bus, ROW_BASE),
                Read16(&bus, ROW_BASE + 2u), Read(&bus, ROW_BASE + 26u),
                Read(&bus, ROW_BASE + 28u));
        free(bus.bytes);
        return 1;
    }
    for (unsigned word = 0u; word < 11u; ++word) {
        const uint16_t expected = (uint16_t)(0x1300u + word * 0x101u);
        const uint16_t actual = Read16(&bus, ROW_BASE + 4u + word * 2u);
        if (actual != expected) {
            fprintf(stderr, "row word %u actual=$%04X expected=$%04X\n",
                    word, actual, expected);
            free(bus.bytes);
            return 1;
        }
    }
    const Lufia2ExecutionResult adjustments = Lufia2BattleBuildActionAdjustments(
        &memory, &cpu, Child, &child);
    if (adjustments.flow != LUFIA2_EXECUTION_RETURNED ||
        adjustments.pc != 0x85cfaau || child.adjustment_calls != 11u) {
        fprintf(stderr, "adjustment pass flow=%u pc=$%06X rows=%u\n",
                adjustments.flow, adjustments.pc, child.adjustment_calls);
        free(bus.bytes);
        return 1;
    }
    for (unsigned word = 0u; word < 11u; ++word) {
        const uint16_t source = (uint16_t)(0x1300u + word * 0x101u);
        const uint16_t actual = Read16(&bus,
            WRAM_BATTLE_ACTION_WORK + 20u + word * 6u);
        const uint16_t expected = (uint16_t)(0u - source);
        if (actual != expected) {
            fprintf(stderr, "adjusted work word %u actual=$%04X expected=$%04X\n",
                    word, actual, expected);
            free(bus.bytes);
            return 1;
        }
    }
    cpu.data_bank = 0x7fu;
    cpu.accumulator_is_8_bit = 0u;
    cpu.x = (uint16_t)ROW_BASE;
    for (unsigned marker = 0u; marker < 256u; ++marker) {
        Write(&bus, ROW_BASE, (uint8_t)marker);
        for (unsigned word = 0u; word < 11u; ++word) {
            const uint16_t baseline = (uint16_t)(0x0200u + word);
            const uint16_t input = (uint16_t)(0x0100u + word * 3u);
            Put16(&bus, WRAM_BATTLE_ACTION_WORK + 20u + word * 6u, baseline);
            Put16(&bus, ROW_BASE + 4u + word * 2u, input);
        }
        const Lufia2ExecutionResult marker_result =
            Lufia2BattleAccumulateActionAdjustment(&memory, &cpu);
        if (marker_result.flow != LUFIA2_EXECUTION_RETURNED ||
            marker_result.pc != 0x85d024u) {
            fprintf(stderr, "marker $%02X returned flow=%u pc=$%06X\n",
                    marker, marker_result.flow, marker_result.pc);
            free(bus.bytes);
            return 1;
        }
        for (unsigned word = 0u; word < 11u; ++word) {
            const uint16_t baseline = (uint16_t)(0x0200u + word);
            const uint16_t input = (uint16_t)(0x0100u + word * 3u);
            const uint16_t expected = marker == 0x80u
                ? (uint16_t)(baseline + input) : baseline;
            const uint16_t actual = Read16(&bus,
                WRAM_BATTLE_ACTION_WORK + 20u + word * 6u);
            if (actual != expected) {
                fprintf(stderr,
                        "marker $%02X word %u actual=$%04X expected=$%04X\n",
                        marker, word, actual, expected);
                free(bus.bytes);
                return 1;
            }
        }
    }
    if (Read(&bus, ROW_BASE + ROW_BYTES) != 0xddu || cpu.stack != 0x1ff0u ||
        cpu.program_bank != 0x85u || cpu.data_bank != 0x7fu) {
        fprintf(stderr, "row overrun or caller state changed\n");
        free(bus.bytes);
        return 1;
    }
    printf("battle action result row: 30 WRAM-port writes; row fields, 11-row adjustment pass, all 256 marker bytes, and bounds passed\n");
    free(bus.bytes);
    return 0;
}
