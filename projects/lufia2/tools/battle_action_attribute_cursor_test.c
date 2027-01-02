#include "lufia2/battle_action_parameter_steps.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24 };
typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

int main(void) {
    Bus bus = { .bytes = calloc(BUS_SIZE, 1u) };
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    unsigned passed = 0u;
    for (unsigned field = 0u; field < 7u; ++field) {
        Lufia2CpuState cpu = { 0 };
        const uint16_t old_y = (uint16_t)(0x30u + field * 6u);
        const uint16_t old_x = (uint16_t)(0x3400u + field * 2u);
        const uint16_t next_y = (uint16_t)(old_y + 6u);
        cpu.program_bank = 0x85u;
        cpu.data_bank = 0x7eu;
        cpu.stack = 0x1ff0u;
        cpu.x = old_x;
        cpu.y = old_y;
        cpu.accumulator_is_8_bit = 0u;
        const Lufia2ExecutionResult result = Lufia2BattleActionParameterStep(
            &memory, &cpu, 0x85d3edu);
        const uint32_t expected_pc = next_y == 0x5au ? 0x85d3fdu : 0x85d33du;
        if (result.flow != LUFIA2_EXECUTION_BOUNDARY || result.pc != expected_pc ||
            cpu.x != (uint16_t)(old_x + 2u) || cpu.y != next_y || cpu.stack != 0x1ff0u ||
            cpu.program_bank != 0x85u || cpu.data_bank != 0x7eu ||
            cpu.accumulator_is_8_bit || cpu.index_is_8_bit || cpu.decimal || cpu.direct_page) {
            fprintf(stderr, "attribute cursor field=%u X=$%04X Y=$%04X PC=$%06X expectedPC=$%06X\n",
                    field, cpu.x, cpu.y, result.pc, expected_pc);
            free(bus.bytes);
            return 1;
        }
        ++passed;
    }
    free(bus.bytes);
    printf("battle attribute cursor: %u fields passed (Y=$30..$54 step 6; final Y=$5A)\n", passed);
    return 0;
}
