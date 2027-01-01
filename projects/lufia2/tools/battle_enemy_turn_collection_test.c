#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include "system/wram.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    ENEMY_RECORD_BASE = 0x7e3000u,
    ENEMY_RECORD_STRIDE = 0x0100u,
    ENEMY_STATUS = 0x0fu,
    ENEMY_BASE_PRIORITY = 0x2fu,
    ENEMY_PRIORITY_BONUS = 0x3du,
    TURN_QUEUE = 0x7e1b8cu,
    RANDOM_TABLE = 0x7e0521u,
    RANDOM_INDEX = 0x7e0559u,
};

typedef struct Bus { uint8_t *bytes; } Bus;

static uint32_t CanonicalAddress(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if ((bank <= 0x3fu || (bank >= 0x80u && bank <= 0xbfu)) && offset < 0x2000u)
        return 0x7e0000u | offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[CanonicalAddress(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[CanonicalAddress(address)] = value;
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[CanonicalAddress(address)] = (uint8_t)value;
    bus->bytes[CanonicalAddress(address + 1u)] = (uint8_t)(value >> 8);
}

static uint16_t Read16(const Bus *bus, uint32_t address) {
    const uint16_t low = bus->bytes[CanonicalAddress(address)];
    const uint16_t high = bus->bytes[CanonicalAddress(address + 1u)];
    return (uint16_t)(low | (uint16_t)(high << 8));
}

int main(void) {
    static const uint8_t status[6] = {0x00u, 0x04u, 0x00u, 0x20u, 0x00u, 0x08u};
    static const uint8_t expected_actor[3] = {0x81u, 0x84u, 0x90u};
    Bus bus = {calloc(BUS_SIZE, 1u)};
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    unsigned checks = 0u;
    if (!bus.bytes) return 2;
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    for (unsigned slot = 0u; slot < 6u; ++slot) {
        const uint32_t record = ENEMY_RECORD_BASE + slot * ENEMY_RECORD_STRIDE;
        Write16(&bus, 0x7e0a6eu + slot * 2u, (uint16_t)record);
        bus.bytes[record + ENEMY_STATUS] = status[slot];
    }
    for (unsigned i = 0u; i < 55u; ++i)
        bus.bytes[RANDOM_TABLE + i] = 0u;
    bus.bytes[RANDOM_INDEX] = 0u;

    const Lufia2ExecutionResult result = Lufia2BattleQueueEnemyTurns(&memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x81c293u ||
        cpu.stack != 0x1ff0u || cpu.data_bank != 0x7eu || cpu.program_bank != 0x81u) {
        fprintf(stderr, "enemy-turn collector did not return to its caller state\n");
        free(bus.bytes);
        return 1;
    }
    ++checks;

    for (unsigned entry = 0u; entry < 3u; ++entry) {
        const uint32_t address = TURN_QUEUE + entry * 3u;
        if (bus.bytes[address] != expected_actor[entry] || Read16(&bus, address + 1u) != 0u) {
            fprintf(stderr, "queue entry %u mismatch: actor=%02x priority=%04x\n",
                    entry, bus.bytes[address], Read16(&bus, address + 1u));
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }
    if (bus.bytes[TURN_QUEUE + 9u] != 0u) {
        fprintf(stderr, "enemy queue terminator moved past the three eligible slots\n");
        free(bus.bytes);
        return 1;
    }
    ++checks;
    if (bus.bytes[RANDOM_INDEX] != 18u) {
        fprintf(stderr, "expected six RNG draws per eligible enemy, got index %u\n",
                bus.bytes[RANDOM_INDEX]);
        free(bus.bytes);
        return 1;
    }
    ++checks;

    for (unsigned i = 0u; i < 12u; ++i)
        bus.bytes[TURN_QUEUE + i] = 0u;
    bus.bytes[RANDOM_INDEX] = 0u;
    Write16(&bus, ENEMY_RECORD_BASE + ENEMY_BASE_PRIORITY, 20u);
    Write16(&bus, ENEMY_RECORD_BASE + ENEMY_PRIORITY_BONUS, 0u);
    Write16(&bus, ENEMY_RECORD_BASE + 2u * ENEMY_RECORD_STRIDE + ENEMY_BASE_PRIORITY, 40u);
    Write16(&bus, ENEMY_RECORD_BASE + 2u * ENEMY_RECORD_STRIDE + ENEMY_PRIORITY_BONUS, 0u);
    Write16(&bus, ENEMY_RECORD_BASE + 4u * ENEMY_RECORD_STRIDE + ENEMY_BASE_PRIORITY, 60u);
    Write16(&bus, ENEMY_RECORD_BASE + 4u * ENEMY_RECORD_STRIDE + ENEMY_PRIORITY_BONUS, 0u);
    const Lufia2ExecutionResult ordered = Lufia2BattleQueueEnemyTurns(&memory, &cpu);
    if (ordered.flow != LUFIA2_EXECUTION_RETURNED || cpu.stack != 0x1ff0u ||
        cpu.data_bank != 0x7eu || cpu.program_bank != 0x81u) {
        fprintf(stderr, "priority-order collector did not restore caller state\n");
        free(bus.bytes);
        return 1;
    }
    ++checks;
    static const uint8_t ordered_actor[3] = {0x90u, 0x84u, 0x81u};
    static const uint16_t ordered_priority[3] = {59u, 39u, 19u};
    for (unsigned entry = 0u; entry < 3u; ++entry) {
        const uint32_t address = TURN_QUEUE + entry * 3u;
        if (bus.bytes[address] != ordered_actor[entry] ||
            Read16(&bus, address + 1u) != ordered_priority[entry]) {
            fprintf(stderr, "ordered entry %u mismatch: actor=%02x priority=%04x\n",
                    entry, bus.bytes[address], Read16(&bus, address + 1u));
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }
    if (bus.bytes[TURN_QUEUE + 9u] != 0u || bus.bytes[RANDOM_INDEX] != 18u) {
        fprintf(stderr, "priority-order terminator or RNG count mismatch\n");
        free(bus.bytes);
        return 1;
    }
    checks += 2u;

    free(bus.bytes);
    printf("battle enemy turn collection: %u checks passed (six slots, no-turn mask, stable ties, descending priority, RNG index)\n",
           checks);
    return 0;
}
