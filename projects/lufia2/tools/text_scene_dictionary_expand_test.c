#include "core/cpu_internal.h"
#include "lufia2/text.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, SOURCE = 0x878000u, OUTPUT = 0x7e0200u };
typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static int RunReference(uint8_t encoded_pointer_high, uint8_t length_nibble,
                        uint8_t expected_length) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x90u;
    cpu.stack = 0x1ff0u;
    cpu.x = 0u;
    cpu.y = 0x0200u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.direct_page = 0u;

    Write(&bus, SOURCE, (uint8_t)'A');
    Write(&bus, SOURCE + 1u, 0x0au);
    Write(&bus, SOURCE + 2u, 0x34u);
    Write(&bus, SOURCE + 3u, encoded_pointer_high);
    Write(&bus, SOURCE + 4u, (uint8_t)(length_nibble << 4));
    Write(&bus, SOURCE + 5u, 0u);
    for (uint8_t i = 0u; i < expected_length; ++i)
        Write(&bus, 0x878234u + i, (uint8_t)('a' + i));

    const Lufia2ExecutionResult result = Lufia2TextExpandSceneString(&memory, &cpu);
    int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        cpu.x == (length_nibble ? 5u : 4u) &&
        cpu.y == (uint16_t)(0x0201u + expected_length + (length_nibble ? 1u : 0u)) &&
        cpu.data_bank == 0x90u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x80u && cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit && Read(&bus, OUTPUT) == (uint8_t)'A' &&
        Read(&bus, OUTPUT + 1u) == (uint8_t)'a' &&
        Read(&bus, OUTPUT + expected_length) ==
            (uint8_t)('a' + expected_length - 1u) &&
        Read(&bus, OUTPUT + expected_length + 1u) ==
            (length_nibble ? (uint8_t)(length_nibble << 4) : 0u) &&
        (!length_nibble || Read(&bus, OUTPUT + expected_length + 2u) == 0u);
    if (!ok) {
        fprintf(stderr,
            "scene text reference high=$%02X length=%u flow=%u pc=$%06X x=$%04X y=$%04X db=$%02X stack=$%04X\n",
            encoded_pointer_high, expected_length, result.flow, result.pc,
            cpu.x, cpu.y, cpu.data_bank, cpu.stack);
        fprintf(stderr,
            "output head=$%02X,$%02X last=$%02X meta=$%02X end=$%02X\n",
            Read(&bus, OUTPUT), Read(&bus, OUTPUT + 1u),
            Read(&bus, OUTPUT + expected_length),
            Read(&bus, OUTPUT + expected_length + 1u),
            Read(&bus, OUTPUT + expected_length + 2u));
    }
    free(bus.bytes);
    return ok;
}

static int RunLiteralOnly(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x90u;
    cpu.stack = 0x1ff0u;
    cpu.y = 0x0200u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write(&bus, SOURCE, (uint8_t)'X');
    Write(&bus, SOURCE + 1u, (uint8_t)'Y');
    Write(&bus, SOURCE + 2u, 0u);

    const Lufia2ExecutionResult result = Lufia2TextExpandSceneString(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && cpu.x == 2u &&
        cpu.y == 0x0202u && cpu.stack == 0x1ff0u && cpu.data_bank == 0x90u &&
        Read(&bus, OUTPUT) == (uint8_t)'X' && Read(&bus, OUTPUT + 1u) == (uint8_t)'Y' &&
        Read(&bus, OUTPUT + 2u) == 0u;
    if (!ok) {
        fprintf(stderr,
            "literal flow=%u x=%u y=$%04X stack=$%04X db=$%02X out=$%02X,$%02X,$%02X\n",
            result.flow, cpu.x, cpu.y, cpu.stack, cpu.data_bank,
            Read(&bus, OUTPUT), Read(&bus, OUTPUT + 1u), Read(&bus, OUTPUT + 2u));
    }
    free(bus.bytes);
    return ok;
}

int main(void) {
    const unsigned passed = (unsigned)RunLiteralOnly() +
        (unsigned)RunReference(0x02u, 0u, 2u) +
        (unsigned)RunReference(0xf2u, 15u, 17u);
    if (passed != 3u) {
        fprintf(stderr, "scene text dictionary expansion checks: %u/3 passed\n", passed);
        return 1;
    }
    printf("scene text dictionary expansion checks: 3 passed (literal copy, minimum reference, 17-byte masked-offset reference, NUL termination and CPU restore)\n");
    return 0;
}
