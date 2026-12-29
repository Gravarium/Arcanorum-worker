#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, ACTION_SLOT_TABLE = 0x859eecu, POINTER_SCRATCH = 0x7e09fau };
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static uint16_t Read16(Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address & 0x00ffffffu] |
        ((uint16_t)bus->bytes[(address + 1u) & 0x00ffffffu] << 8));
}
static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address & 0x00ffffffu] = (uint8_t)value;
    bus->bytes[(address + 1u) & 0x00ffffffu] = (uint8_t)(value >> 8);
}
int main(void) {
    static const uint8_t markers[] = {
        0x01u, 0x02u, 0x04u, 0x08u, 0x10u, 0x20u,
        0x81u, 0x82u, 0x84u, 0x88u, 0x90u, 0xa0u
    };
    static const uint8_t slots[] = {0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u, 11u};
    Bus bus = { calloc(BUS_SIZE, 1u) };
    if (!bus.bytes) return 2;
    Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    for (unsigned slot = 0u; slot < 12u; ++slot)
        Write16(&bus, ACTION_SLOT_TABLE + slot * 2u, (uint16_t)(0x2000u + slot * 0x10u));
    for (unsigned i = 0u; i < sizeof(markers); ++i) {
        Lufia2CpuState cpu = { 0 };
        cpu.accumulator = markers[i];
        cpu.program_bank = 0x85u;
        cpu.data_bank = 0x7eu;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        cpu.index_is_8_bit = 0u;
        const Lufia2ExecutionResult result = Lufia2BattleActionRecordPointer(&memory, &cpu);
        const uint16_t expected = Read16(&bus, ACTION_SLOT_TABLE + slots[i] * 2u);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x85ce20u ||
            cpu.x != expected) {
            fprintf(stderr, "FAIL marker=$%02X slot=%u actual=$%04X expected=$%04X\n",
                    markers[i], slots[i], cpu.x, expected);
            free(bus.bytes);
            return 1;
        }
        uint8_t shifted = markers[i];
        uint8_t low_bit;
        do { low_bit = shifted & 0x01u; shifted >>= 1; } while (!low_bit);
        const uint8_t expected_base = markers[i] & 0x80u ? 6u : 0u;
        if (bus.bytes[POINTER_SCRATCH] != expected_base ||
            bus.bytes[POINTER_SCRATCH + 1u] != shifted) {
            fprintf(stderr, "FAIL pointer scratch marker=$%02X base=%u rest=$%02X\n",
                    markers[i], bus.bytes[POINTER_SCRATCH], bus.bytes[POINTER_SCRATCH + 1u]);
            free(bus.bytes);
            return 1;
        }
    }
    printf("battle action record pointer checks: %u passed\n", (unsigned)sizeof(markers));
    free(bus.bytes);
    return 0;
}
