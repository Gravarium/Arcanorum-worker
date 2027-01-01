#include "lufia2/ancient_cave.h"

#include <stdint.h>
#include <stdio.h>

int main(void) {
    Lufia2Memory memory = {0};
    unsigned checks = 0u;
    for (uint32_t input = 0u; input <= 0xffffu; ++input) {
        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x83u;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        cpu.accumulator = (uint16_t)input;
        const Lufia2ExecutionResult result =
            Lufia2CaveOffsetStairPosition(&memory, &cpu);
        const uint8_t old_x = (uint8_t)(input >> 8);
        const uint8_t old_y = (uint8_t)input;
        const uint16_t expected =
            (uint16_t)((uint8_t)(old_x + 2u) << 8) |
            (uint8_t)(old_y + 3u);
        ++checks;
        if (result.flow != LUFIA2_EXECUTION_RETURNED ||
            result.pc != 0x839b43u || cpu.program_bank != 0x83u ||
            cpu.stack != 0x1ff0u || cpu.accumulator != expected) {
            fprintf(stderr,
                    "stair offset input=$%04X returned flow=%u pc=$%06X A=$%04X expected=$%04X\n",
                    (unsigned)input, result.flow, result.pc, cpu.accumulator,
                    expected);
            return 1;
        }
    }
    printf("ancient cave stair offset: %u coordinate words passed (X+2/Y+3 with independent 8-bit wrap)\n",
           checks);
    return 0;
}
