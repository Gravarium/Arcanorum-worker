#include "core/cpu_internal.h"
#include "lufia2/system.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24, PARTY = 0x7e0badu, COUNTER = 0x000022u };

typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static void Write24(Bus *bus, uint32_t address, uint32_t value) {
    for (unsigned byte = 0u; byte < 3u; ++byte)
        Write(bus, address + byte, (uint8_t)(value >> (8u * byte)));
}

static int RunCase(uint32_t experience, uint32_t threshold, uint8_t level,
                   uint8_t start, uint8_t expected) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes)
        return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Write24(&bus, PARTY + 0x5fu, experience);
    Write24(&bus, PARTY + 0x62u, threshold);
    Write(&bus, PARTY + 0x0eu, level);
    Write(&bus, COUNTER, start);

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.y = (uint16_t)PARTY;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    const Lufia2ExecutionResult result =
        Lufia2SaveFlagPartyLevelMismatch(&memory, &cpu);
    const int okay = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85c953u && Read(&bus, COUNTER) == expected &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x7eu && cpu.y == (uint16_t)PARTY;
    free(bus.bytes);
    return okay;
}

int main(void) {
    static const struct {
        uint32_t experience;
        uint32_t threshold;
        uint8_t level;
        uint8_t start;
        uint8_t expected;
    } cases[] = {
        {0x00ffffu, 0x010000u, 10u, 4u, 4u}, /* 24-bit borrow boundary */
        {0x010000u, 0x010000u, 10u, 4u, 5u}, /* exact threshold */
        {0x010001u, 0x010000u, 10u, 4u, 5u}, /* above threshold */
        {0x010000u, 0x010000u, 99u, 4u, 4u}, /* maximum level exemption */
        {0x010000u, 0x010000u, 100u, 4u, 5u}, /* source compares equality with 99 */
        {0xffffffu, 0x000000u, 10u, 0xffu, 0x00u} /* 8-bit mismatch counter wraps */
    };
    for (unsigned i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        if (!RunCase(cases[i].experience, cases[i].threshold, cases[i].level,
                     cases[i].start, cases[i].expected)) {
            fprintf(stderr, "party level mismatch case %u failed\n", i);
            return 1;
        }
    }
    puts("party level mismatch checks: 6 passed (24-bit compare, exact/above threshold, level-99 gate, 8-bit counter wrap)");
    return 0;
}
