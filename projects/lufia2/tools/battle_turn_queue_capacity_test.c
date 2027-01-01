#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include "system/wram.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, TURN_QUEUE = 0x851b8c,
       STAGED_ACTOR = 0x54, STAGED_PRIORITY = 0x56 };
typedef struct Bus {
    uint8_t *bytes;
    uint32_t writes;
    uint32_t min_write;
    uint32_t max_write;
} Bus;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    bus->bytes[address] = value;
    if ((address >> 16) == 0x85u || (address >> 16) == 0x86u) {
        ++bus->writes;
        if (address < bus->min_write) bus->min_write = address;
        if (address > bus->max_write) bus->max_write = address;
    }
}
static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address] = (uint8_t)value;
    bus->bytes[address + 1u] = (uint8_t)(value >> 8);
}
static uint16_t Read16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address] |
        ((uint16_t)bus->bytes[address + 1u] << 8));
}
int main(void) {
    static const uint8_t actors[11] = {1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u, 11u};
    static const uint16_t priorities[11] = {
        100u, 500u, 100u, 0u, 0xffffu, 500u, 1u, 100u, 0u, 300u, 50u
    };
    static const uint8_t expected_actors[11] = {
        5u, 2u, 6u, 10u, 1u, 3u, 8u, 11u, 7u, 4u, 9u
    };
    static const uint16_t expected_priorities[11] = {
        0xffffu, 500u, 500u, 300u, 100u, 100u, 100u, 50u, 1u, 0u, 0u
    };
    Bus bus = {calloc(BUS_SIZE, 1u), 0u, UINT32_MAX, 0u};
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    unsigned checks = 0u;
    if (!bus.bytes) return 2;
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x97u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    for (unsigned index = 0u; index < 11u; ++index) {
        bus.bytes[STAGED_ACTOR] = actors[index];
        Write16(&bus, STAGED_PRIORITY, priorities[index]);
        const Lufia2ExecutionResult result = Lufia2BattleInsertTurn(&memory, &cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x85937cu ||
            cpu.stack != 0x1ff0u || cpu.data_bank != 0x97u) {
            fprintf(stderr, "insert %u did not return with caller state\n", index + 1u);
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }
    for (unsigned index = 0u; index < 11u; ++index) {
        const uint32_t entry = TURN_QUEUE + index * 3u;
        if (bus.bytes[entry] != expected_actors[index] ||
            Read16(&bus, entry + 1u) != expected_priorities[index]) {
            fprintf(stderr, "queue entry %u mismatch: actor=%u priority=%04x\n",
                    index, bus.bytes[entry], Read16(&bus, entry + 1u));
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }
    if (bus.bytes[TURN_QUEUE + 11u * 3u] != 0u) {
        fprintf(stderr, "last queue slot is not the zero actor terminator\n");
        free(bus.bytes);
        return 1;
    }
    ++checks;
    bus.writes = 0u;
    bus.min_write = UINT32_MAX;
    bus.max_write = 0u;
    bus.bytes[STAGED_ACTOR] = 12u;
    Write16(&bus, STAGED_PRIORITY, 0u);
    const Lufia2ExecutionResult overflow = Lufia2BattleInsertTurn(&memory, &cpu);
    if (overflow.flow != LUFIA2_EXECUTION_RETURNED || overflow.pc != 0x85937cu ||
        cpu.stack != 0x1ff0u || cpu.data_bank != 0x97u) {
        fprintf(stderr, "over-capacity insertion did not return with caller state\n");
        free(bus.bytes);
        return 1;
    }
    ++checks;
    if (bus.writes != 196611u || bus.min_write != 0x851b8fu ||
        bus.max_write != 0x861b90u) {
        fprintf(stderr,
                "over-capacity write span mismatch: writes=%u min=%06x max=%06x\n",
                bus.writes, bus.min_write, bus.max_write);
        free(bus.bytes);
        return 1;
    }
    ++checks;
    if (bus.bytes[TURN_QUEUE + 11u * 3u] != 12u ||
        Read16(&bus, TURN_QUEUE + 11u * 3u + 1u) != 0u) {
        fprintf(stderr, "twelfth staged actor was not written after the wrap sweep\n");
        free(bus.bytes);
        return 1;
    }
    ++checks;
    free(bus.bytes);
    printf("battle turn queue capacity checks: %u passed\n", checks);
    return 0;
}
