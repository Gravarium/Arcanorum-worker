#include "core/cpu_internal.h"
#include "lufia2/system.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24, CAPSULE = 0x7e119du, OUTPUT = 0x7e3f67u };
typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    bus.bytes[0x30u] = 0x9du;
    bus.bytes[0x31u] = 0x11u;
    bus.bytes[0x32u] = 0x7eu;
    for (unsigned i = 0u; i < 0x3du; ++i)
        bus.bytes[CAPSULE + i] = (uint8_t)(i * 29u + 7u);
    for (unsigned i = 0u; i < 7u; ++i) {
        bus.bytes[CAPSULE + 7u + i] = (uint8_t)((i * 7u + 3u) & 0x1fu);
        bus.bytes[CAPSULE + 0x1eu + i] = (uint8_t)((i * 3u + 1u) & 0x0fu);
        const unsigned word = 0x2du + 2u * i;
        bus.bytes[CAPSULE + word] = (uint8_t)(0x10u + i);
        bus.bytes[CAPSULE + word + 1u] = (uint8_t)(i == 0u ? 0u :
            i == 6u ? 0x7fu : 0x20u + i);
    }
    uint8_t before[0x3du];
    for (unsigned i = 0u; i < sizeof(before); ++i)
        before[i] = bus.bytes[CAPSULE + i];

    cpu.x = OUTPUT & 0xffffu;
    const Lufia2ExecutionResult packed =
        Lufia2SavePackCapsuleRecord(&memory, &cpu);
    const uint16_t end_x = cpu.x;
    cpu.x = OUTPUT & 0xffffu;
    const Lufia2ExecutionResult unpacked =
        Lufia2SaveUnpackCapsuleRecord(&memory, &cpu);
    unsigned mismatches = 0u;
    for (unsigned i = 0u; i < 7u; ++i) {
        if (bus.bytes[CAPSULE + 7u + i] != before[7u + i] ||
            bus.bytes[CAPSULE + 0x1eu + i] != before[0x1eu + i])
            ++mismatches;
    }
    for (unsigned i = 0u; i < 7u; ++i) {
        const unsigned offset = 0x2du + 2u * i;
        if (bus.bytes[CAPSULE + offset] != before[offset] ||
            bus.bytes[CAPSULE + offset + 1u] != before[offset + 1u])
            ++mismatches;
    }
    const int ok = packed.flow == LUFIA2_EXECUTION_RETURNED &&
        packed.pc == 0x85cbd1u && end_x == (uint16_t)(OUTPUT + 23u) &&
        unpacked.flow == LUFIA2_EXECUTION_RETURNED &&
        unpacked.pc == 0x85c931u && mismatches == 0u;
    bus.bytes[CAPSULE + 0x2eu] = 0x80u;
    bus.bytes[0x23u] = 0u;
    cpu.x = OUTPUT & 0xffffu;
    const Lufia2ExecutionResult highbit_packed =
        Lufia2SavePackCapsuleRecord(&memory, &cpu);
    cpu.x = OUTPUT & 0xffffu;
    const Lufia2ExecutionResult highbit_unpacked =
        Lufia2SaveUnpackCapsuleRecord(&memory, &cpu);
    const int highbit_dropped =
        bus.bytes[CAPSULE + 0x2eu] == 0u &&
        highbit_packed.flow == LUFIA2_EXECUTION_RETURNED &&
        highbit_unpacked.flow == LUFIA2_EXECUTION_RETURNED;
    if (!ok)
        fprintf(stderr,
                "Capsule pack roundtrip: pack=%u/$%06X endX=$%04X unpack=%u/$%06X mismatches=%u\n",
                packed.flow, packed.pc, end_x, unpacked.flow, unpacked.pc,
                mismatches);
    if (!highbit_dropped)
        fprintf(stderr, "Capsule high-bit probe: input=$80 returned=$%02X\n",
                bus.bytes[CAPSULE + 0x2eu]);
    free(bus.bytes);
    if (!ok || !highbit_dropped) return 1;
    puts("Capsule record: 2 passed (23-byte roundtrip over 7 split fields/7 words; source drops bit 7 in tested packed word high byte)");
    return 0;
}
