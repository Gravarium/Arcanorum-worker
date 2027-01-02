#include "lufia2/battle.h"
#include "lufia2/battle_action_work_steps.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    SOURCE_BASE = 0x7f0000u,
    SOURCE_OFFSET = 0x20u,
    DESTINATION = 0x7ff44eu,
    DP_ACTION_RECORD = 0x00b8u,
    ACTION_RECORD_BYTES = 12u,
    RECORD_COPY_SPAN_MAX = 5u
};

typedef struct Bus {
    uint8_t *bytes;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;

    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const uint8_t destination_pointer[3] = {0x4eu, 0xf4u, 0x7fu};
    for (unsigned byte = 0; byte < sizeof(destination_pointer); ++byte)
        bus.bytes[DP_ACTION_RECORD + byte] = destination_pointer[byte];

    uint8_t expected[ACTION_RECORD_BYTES];
    for (unsigned byte = 0; byte < ACTION_RECORD_BYTES; ++byte) {
        expected[byte] = (uint8_t)(0x31u + byte * 13u);
        bus.bytes[SOURCE_BASE + SOURCE_OFFSET + byte] = expected[byte];
        bus.bytes[DESTINATION + byte] = 0xeeu;
    }
    bus.bytes[DESTINATION + ACTION_RECORD_BYTES] = 0xeeu;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x85u;
    cpu.stack = 0x1ff0u;
    cpu.x = SOURCE_OFFSET;
    cpu.y = 0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    const unsigned spans[] = {RECORD_COPY_SPAN_MAX, RECORD_COPY_SPAN_MAX, 2u};
    Lufia2ExecutionResult result = {0};
    for (unsigned span = 0; span < sizeof(spans) / sizeof(spans[0]); ++span) {
        result = Lufia2BattleCopyActionRecordSpan(
            &memory, &cpu, 0x85cde5u, spans[span]);
        const uint32_t expected_pc = span + 1u == sizeof(spans) / sizeof(spans[0])
            ? 0x85cdf2u : 0x85cde5u;
        if (result.flow != LUFIA2_EXECUTION_BOUNDARY || result.pc != expected_pc) {
            fprintf(stderr, "FAIL span %u flow=%u pc=$%06X expected=$%06X\n",
                    span, (unsigned)result.flow, result.pc, expected_pc);
            free(bus.bytes);
            return 1;
        }
    }
    if (cpu.x != SOURCE_OFFSET + ACTION_RECORD_BYTES || cpu.y != ACTION_RECORD_BYTES) {
        fprintf(stderr, "FAIL final cursor X=$%04X Y=$%04X\n", cpu.x, cpu.y);
        free(bus.bytes);
        return 1;
    }

    for (unsigned byte = 0; byte < ACTION_RECORD_BYTES; ++byte) {
        const uint8_t actual = bus.bytes[DESTINATION + byte];
        if (actual != expected[byte]) {
            fprintf(stderr, "FAIL record byte +%u actual=$%02X expected=$%02X\n",
                    byte, actual, expected[byte]);
            free(bus.bytes);
            return 1;
        }
    }
    if (bus.bytes[DESTINATION + ACTION_RECORD_BYTES] != 0xeeu) {
        fprintf(stderr, "FAIL copy wrote past the 12-byte record\n");
        free(bus.bytes);
        return 1;
    }

    printf("battle action record parameter-copy checks: %u passed\n",
           ACTION_RECORD_BYTES + 2u);
    free(bus.bytes);
    return 0;
}
