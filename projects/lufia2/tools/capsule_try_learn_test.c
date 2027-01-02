#include "core/cpu_internal.h"
#include "lufia2/menu.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    RANDOM_TABLE = 0x7e0521u,
    RANDOM_INDEX = 0x7e0559u,
    CAPSULE_ID = 0x7e11a3u,
    CAPSULE_FORM = 0x7e11a4u,
    CAPSULE_FLAGS = 0x7e11cau,
    SKILL_MASKS = 0x8ed8c3u,
    CAPSULE_RECORDS = 0x97dcb8u,
    RECORD = 0x97dcc8u,
    SKILL_BEFORE = 0x97dcd7u,
    SKILL_AFTER = 0x97dcdau
};

typedef struct Bus {
    uint8_t *bytes;
    uint8_t multiply_a;
    uint8_t multiply_high;
} Bus;

static uint32_t Physical(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (offset < 0x2000u && (bank < 0x40u || (bank >= 0x80u && bank < 0xc0u)))
        return 0x7e0000u | offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    if ((address & 0xffffu) == 0x4217u) return bus->multiply_high;
    return bus->bytes[Physical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    if ((address & 0xffffu) == 0x4202u) {
        bus->multiply_a = value;
    } else if ((address & 0xffffu) == 0x4203u) {
        bus->multiply_high = (uint8_t)(((uint16_t)bus->multiply_a * value) >> 8);
    }
    bus->bytes[Physical(address)] = value;
}

static void Put16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[Physical(address)] = (uint8_t)value;
    bus->bytes[Physical(address + 1u)] = (uint8_t)(value >> 8);
}

static void Init(Bus *bus, uint8_t first_raw, uint8_t second_raw,
                 uint16_t learned, uint8_t after_skill) {
    bus->multiply_a = 0u;
    bus->multiply_high = 0u;
    bus->bytes[Physical(RANDOM_TABLE)] = 0u;
    bus->bytes[Physical(RANDOM_TABLE + 1u)] = first_raw;
    bus->bytes[Physical(RANDOM_TABLE + 2u)] = second_raw;
    bus->bytes[Physical(RANDOM_INDEX)] = 0u;
    bus->bytes[Physical(CAPSULE_ID)] = 0u;
    bus->bytes[Physical(CAPSULE_FORM)] = 1u;
    Put16(bus, CAPSULE_FLAGS, learned);
    Put16(bus, SKILL_MASKS, 0x0001u);
    Put16(bus, SKILL_MASKS + 2u, 0x0002u);
    Put16(bus, SKILL_MASKS + 4u, 0x0004u);
    Put16(bus, CAPSULE_RECORDS, 0x0010u);
    for (unsigned slot = 0u; slot < 3u; ++slot) {
        bus->bytes[Physical(SKILL_BEFORE + slot)] = (uint8_t)(4u + slot);
        bus->bytes[Physical(SKILL_AFTER + slot)] = after_skill;
    }
}

static int Run(const char *label, uint8_t first_raw, uint8_t second_raw,
               uint16_t learned, uint8_t after_skill, uint8_t expected_index,
               uint16_t expected_flags, uint8_t expected_carry,
               uint8_t expected_skill) {
    Bus bus = { .bytes = calloc(BUS_SIZE, 1u) };
    if (!bus.bytes) return 0;
    Init(&bus, first_raw, second_raw, learned, after_skill);
    const Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    Lufia2CpuState cpu = { 0 };
    cpu.program_bank = 0x82u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result = Lufia2CapsuleTryLearn(&memory, &cpu);
    const uint8_t index = bus.bytes[Physical(RANDOM_INDEX)];
    const uint16_t flags = (uint16_t)(bus.bytes[Physical(CAPSULE_FLAGS)] |
        ((uint16_t)bus.bytes[Physical(CAPSULE_FLAGS + 1u)] << 8));
    const uint32_t expected_pc = expected_carry ? 0x82cd40u : 0x82cd3eu;
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == expected_pc &&
        index == expected_index && flags == expected_flags && cpu.carry == expected_carry &&
        (!expected_skill || (uint8_t)cpu.accumulator == expected_skill) &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x82u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit && !cpu.decimal && !cpu.direct_page;
    if (!ok) {
        fprintf(stderr, "%s: flow=%u pc=$%06X index=%u/%u flags=$%04X/$%04X C=%u/%u A=$%02X stack=$%04X PBR=$%02X DBR=$%02X M=%u X=%u D=%u DP=%u\n",
                label, (unsigned)result.flow, result.pc, index, expected_index,
                flags, expected_flags, cpu.carry, expected_carry,
                (uint8_t)cpu.accumulator, cpu.stack, cpu.program_bank, cpu.data_bank,
                cpu.accumulator_is_8_bit, cpu.index_is_8_bit, cpu.decimal, cpu.direct_page);
    }
    free(bus.bytes);
    return ok;
}

int main(void) {
    if (!Run("first roll fail at raw 32", 32u, 0u, 0u, 5u, 1u, 0u, 1u, 0u) ||
        !Run("first roll passes at raw 31; slot 0 learns", 31u, 0u, 0u, 5u,
             2u, 1u, 0u, 5u) ||
        !Run("slot 1 learns", 0u, 86u, 0u, 6u, 2u, 2u, 0u, 6u) ||
        !Run("slot 2 learns", 0u, 171u, 0u, 7u, 2u, 4u, 0u, 7u) ||
        !Run("already learned slot rejects", 0u, 0u, 1u, 5u, 2u, 1u, 1u, 0u) ||
        !Run("empty after-learning record rejects", 0u, 0u, 0u, 0u, 2u, 0u, 1u, 0u))
        return 1;
    puts("capsule skill learning: six actual-source cases cover 1-in-8 gate, slot buckets, learned mask and empty candidate");
    return 0;
}
