#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, ACTION_TABLE = 0x97f63b };
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *ctx, uint32_t address) { return ((Bus *)ctx)->bytes[address & 0x00ffffffu]; }
static void Write(void *ctx, uint32_t address, uint8_t value) { ((Bus *)ctx)->bytes[address & 0x00ffffffu] = value; }
static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address & 0x00ffffffu] = (uint8_t)value;
    bus->bytes[(address + 1u) & 0x00ffffffu] = (uint8_t)(value >> 8);
}
int main(void) {
    static const uint16_t params[] = { 0u, 1u, 2u, 0x7fffu, 0x8000u, 0xffffu };
    static const uint16_t values[] = { 0u, 1u, 0x1234u, 0xffffu, 0x8000u, 0x0fffu };
    Bus bus = { calloc(BUS_SIZE, 1u) };
    Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    Lufia2CpuState cpu = { 0 };
    unsigned checks = 0u;
    if (!bus.bytes) return 2;
    cpu.program_bank = 0x81u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 0u;
    cpu.index_is_8_bit = 0u;
    for (unsigned i = 0u; i < sizeof params / sizeof params[0]; ++i) {
        const uint16_t doubled = (uint16_t)(params[i] << 1);
        const uint32_t entry = (ACTION_TABLE + doubled) & 0x00ffffffu;
        Write16(&bus, entry, values[i]);
        cpu.accumulator = params[i];
        const Lufia2ExecutionResult result = Lufia2CapsuleActionRecordPointer(&memory, &cpu);
        const uint16_t expected = (uint16_t)(0xf63bu + values[i]);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x81f480u ||
            cpu.accumulator != expected) {
            fprintf(stderr, "FAIL param=$%04X entry=$%06X got=$%04X expected=$%04X\n",
                    params[i], entry, cpu.accumulator, expected);
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }
    printf("capsule action pointer checks: %u passed\n", checks);
    free(bus.bytes);
    return 0;
}
