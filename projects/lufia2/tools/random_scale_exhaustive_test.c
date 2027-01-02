#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lufia2/system.h"

enum {
    BUS_SIZE = 0x1000000u,
    WRAM_RANDOM_TABLE = 0x800521u,
    WRAM_RANDOM_INDEX = 0x800559u,
};

typedef struct TestBus {
    uint8_t *bytes;
    uint8_t multiply_a;
    uint8_t multiply_high;
} TestBus;

static uint8_t read_byte(void *context, uint32_t address) {
    TestBus *bus = (TestBus *)context;
    if ((address & 0xffffu) == 0x4217u)
        return bus->multiply_high;
    return bus->bytes[address & 0xffffffu];
}

static void write_byte(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = (TestBus *)context;
    if ((address & 0xffffu) == 0x4202u) {
        bus->multiply_a = value;
    } else if ((address & 0xffffu) == 0x4203u) {
        bus->multiply_high = (uint8_t)(((uint16_t)bus->multiply_a * value) >> 8);
    }
    bus->bytes[address & 0xffffffu] = value;
}

static void init_cpu(Lufia2CpuState *cpu, uint8_t bound) {
    memset(cpu, 0, sizeof(*cpu));
    cpu->stack = 0x1ff0u;
    cpu->program_bank = 0x80u;
    cpu->data_bank = 0x7eu;
    cpu->accumulator = bound;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
}

int main(void) {
    TestBus bus = {0};
    Lufia2Memory memory;
    Lufia2CpuState cpu;
    unsigned checks = 0u;
    unsigned special_encounter_accepts = 0u;
    unsigned status_recovery_accepts = 0u;

    bus.bytes = (uint8_t *)calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;
    memory = (Lufia2Memory){read_byte, write_byte, &bus, NULL, NULL};

    for (unsigned bound = 1u; bound <= 255u; ++bound) {
        for (unsigned random_byte = 0u; random_byte <= 255u; ++random_byte) {
            init_cpu(&cpu, (uint8_t)bound);
            bus.bytes[WRAM_RANDOM_TABLE + 1u] = (uint8_t)random_byte;
            bus.bytes[WRAM_RANDOM_INDEX] = 0u;
            Lufia2RandomScale(&memory, &cpu);
            const uint8_t expected = (uint8_t)((bound * random_byte) >> 8);
            if (bound == 100u && expected < 40u)
                special_encounter_accepts++;
            if (bound == 7u && expected == 4u)
                status_recovery_accepts++;
            if ((uint8_t)cpu.accumulator != expected ||
                bus.bytes[WRAM_RANDOM_INDEX] != 1u || cpu.stack != 0x1ff0u ||
                !cpu.accumulator_is_8_bit || cpu.index_is_8_bit) {
                fprintf(stderr,
                        "bound=%u random=%u: A=$%02x expected=$%02x index=%u stack=$%04x M=%u X=%u\n",
                        bound, random_byte, (unsigned)(uint8_t)cpu.accumulator,
                        (unsigned)expected,
                        (unsigned)bus.bytes[WRAM_RANDOM_INDEX], (unsigned)cpu.stack,
                        (unsigned)cpu.accumulator_is_8_bit,
                        (unsigned)cpu.index_is_8_bit);
                free(bus.bytes);
                return 1;
            }
            checks++;
        }
    }

    if (special_encounter_accepts != 103u) {
        fprintf(stderr, "bound-100 / threshold-40 accepts %u bytes, expected 103\n",
                special_encounter_accepts);
        free(bus.bytes);
        return 1;
    }
    if (status_recovery_accepts != 36u) {
        fprintf(stderr, "bound-7 / result-4 accepts %u bytes, expected 36\n",
                status_recovery_accepts);
        free(bus.bytes);
        return 1;
    }

    printf("random scale exhaustive checks: %u passed; bound-100 gate %u/256; bound-7 cure %u/256\n",
           checks, special_encounter_accepts, status_recovery_accepts);
    free(bus.bytes);
    return 0;
}
