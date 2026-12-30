#include "core/cpu_internal.h"
#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>

int main(void) {
    Lufia2CpuState cpu = {0};
    Lufia2Memory memory = {0};
    unsigned checks = 0u;
    for (unsigned coordinate = 0u; coordinate <= 0xffu; ++coordinate) {
        cpu = (Lufia2CpuState){0};
        cpu.program_bank = 0x86u;
        cpu.accumulator = (uint16_t)coordinate;
        cpu.accumulator_is_8_bit = 1u;
        const Lufia2ExecutionResult result = Lufia2WorldMapCellCenter(&memory, &cpu);
        const uint16_t expected = (uint16_t)(coordinate * 16u + 8u);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x86920du ||
            cpu.y != expected || !cpu.accumulator_is_8_bit || cpu.index_is_8_bit) {
            fprintf(stderr, "coordinate $%02X: flow=%u pc=$%06X Y=$%04X M=%u X=%u expected=$%04X\n",
                    coordinate, (unsigned)result.flow, (unsigned)result.pc,
                    cpu.y, cpu.accumulator_is_8_bit, cpu.index_is_8_bit, expected);
            return 1;
        }
        ++checks;
    }
    cpu = (Lufia2CpuState){0};
    cpu.program_bank = 0x86u;
    cpu.decimal = 1u;
    const Lufia2ExecutionResult invalid = Lufia2WorldMapCellCenter(&memory, &cpu);
    if (invalid.flow != LUFIA2_EXECUTION_BOUNDARY || invalid.pc != 0x8691feu) {
        fprintf(stderr, "decimal-mode entry did not hand off at $86:91FE\n");
        return 1;
    }
    ++checks;
    printf("world-map cell-center checks: %u passed (all byte coordinates + decimal guard)\n", checks);
    return 0;
}
