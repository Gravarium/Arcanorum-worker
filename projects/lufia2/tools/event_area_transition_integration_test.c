#include "core/cpu_internal.h"
#include "field/event_script_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    SCRIPT_BANK = 0x90u,
    SCRIPT_START = 0x9000u,
    HEADER_KEY = 0x03u,
    HEADER_OFFSET = 0x0020u,
};

typedef struct TestBus {
    uint8_t *bytes;
    Lufia2Memory *memory;
    uint32_t targets[8];
    unsigned calls;
} TestBus;

static uint32_t physical(uint32_t address) {
    address &= 0x00ffffffu;
    if (address <= 0x1fffu)
        address |= 0x7e0000u;
    return address;
}

static uint8_t read_byte(void *context, uint32_t address) {
    TestBus *bus = context;
    return bus->bytes[physical(address)];
}

static void write_byte(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    bus->bytes[physical(address)] = value;
}

static uint8_t child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    TestBus *bus = context;
    if (bus->calls < 8u)
        bus->targets[bus->calls] = target;
    ++bus->calls;

    Lufia2ExecutionResult result = {LUFIA2_EXECUTION_RETURNED, 0u, 0u};
    cpu->program_bank = (uint8_t)(target >> 16u);
    if (target == 0x80e8b9u) {
        Lufia2EventNextByte(bus->memory, cpu, (uint16_t)(site + 2u));
    } else if (target == 0x80ea47u) {
        result = Lufia2FieldSaveActorSlot(bus->memory, cpu);
    } else if (target == 0x80bfaau) {
        result = Lufia2FieldFindHeaderRecord(bus->memory, cpu);
    } else if (target == 0x83b76eu) {
        result = Lufia2FieldApplyAreaTransition(bus->memory, cpu, child, context);
    } else if (target == 0x80ea50u) {
        result = Lufia2FieldRestoreActorSlot(bus->memory, cpu);
    } else {
        fprintf(stderr, "unexpected area-transition child $%06X\n", target);
        return 0u;
    }
    if (result.flow != LUFIA2_EXECUTION_RETURNED) {
        fprintf(stderr, "area-transition child $%06X stopped at $%06X flow=%u\n",
                target, result.pc, (unsigned)result.flow);
        return 0u;
    }

    if (frame_size == 3u) {
        (void)Pull8(bus->memory, cpu);
        (void)Pull8(bus->memory, cpu);
        cpu->program_bank = Pull8(bus->memory, cpu);
    } else {
        (void)Pull8(bus->memory, cpu);
        (void)Pull8(bus->memory, cpu);
    }
    (void)site;
    return 1u;
}

static int run_case(uint8_t key, uint8_t record_key,
                    uint8_t parameters, uint8_t x, uint8_t y,
                    uint8_t map_override, uint8_t expected_map,
                    uint8_t expected_x, uint8_t expected_y,
                    uint8_t expected_parameters, uint8_t expected_reload) {
    TestBus bus = {0};
    bus.bytes = calloc(BUS_SIZE, 1u);
    if (!bus.bytes)
        return 0;
    Lufia2Memory memory = {read_byte, write_byte, &bus, NULL, NULL};
    bus.memory = &memory;

    bus.bytes[((uint32_t)SCRIPT_BANK << 16u) | SCRIPT_START] = key;
    Write16Long(&memory, 0x7ef006u, HEADER_OFFSET);
    bus.bytes[0x7e0000u + 0xf000u + HEADER_OFFSET] = record_key;
    bus.bytes[0x7e0000u + 0xf000u + HEADER_OFFSET + 5u] = parameters;
    bus.bytes[0x7e0000u + 0xf000u + HEADER_OFFSET + 6u] = x;
    bus.bytes[0x7e0000u + 0xf000u + HEADER_OFFSET + 7u] = y;
    bus.bytes[0x7e0000u + 0xf000u + HEADER_OFFSET + 8u] = map_override;
    bus.bytes[0x7e0000u + 0x05acu] = 0x04u;

    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.program_bank = 0x80u;
    cpu.data_bank = SCRIPT_BANK;
    cpu.stack = 0x1ff0u;
    cpu.y = SCRIPT_START;
    cpu.accumulator_is_8_bit = 1u;

    const Lufia2ExecutionResult result = Lufia2FieldApplyEventAreaTransition(
        &memory, &cpu, child, &bus);
    const uint32_t expected[] = {
        0x80e8b9u, 0x80ea47u, 0x80bfaau, 0x83b76eu, 0x80ea50u};
    int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY &&
        result.pc == 0x80cc35u && cpu.y == SCRIPT_START + 1u &&
        cpu.stack == 0x1ff0u && cpu.data_bank == SCRIPT_BANK &&
        bus.calls == 5u &&
        bus.bytes[0x7e0000u + WRAM_FIELD_DESTINATION_MAP] == expected_map &&
        bus.bytes[0x7e0000u + WRAM_FIELD_DESTINATION_X] == expected_x &&
        bus.bytes[0x7e0000u + WRAM_FIELD_DESTINATION_Y] == expected_y &&
        bus.bytes[0x7e0000u + WRAM_FIELD_DESTINATION_PARAMETERS] == expected_parameters &&
        bus.bytes[0x7e0000u + WRAM_FIELD_RELOAD_FLAGS] == expected_reload;
    for (unsigned i = 0u; i < 5u; ++i)
        ok = ok && bus.targets[i] == expected[i];
    if (!ok) {
        fprintf(stderr,
                "area transition key=$%02X record=$%02X flow=%u pc=$%06X Y=$%04X S=$%04X DB=$%02X calls=%u dest=$%02X/$%02X/$%02X/%02X reload=$%02X\n",
                key, record_key, (unsigned)result.flow, result.pc, cpu.y,
                cpu.stack, cpu.data_bank, bus.calls,
                bus.bytes[0x7e0000u + WRAM_FIELD_DESTINATION_MAP],
                bus.bytes[0x7e0000u + WRAM_FIELD_DESTINATION_X],
                bus.bytes[0x7e0000u + WRAM_FIELD_DESTINATION_Y],
                bus.bytes[0x7e0000u + WRAM_FIELD_DESTINATION_PARAMETERS],
                bus.bytes[0x7e0000u + WRAM_FIELD_RELOAD_FLAGS]);
    }
    free(bus.bytes);
    return ok;
}

int main(void) {
    const int found = run_case(HEADER_KEY, HEADER_KEY, 0x02u, 0x34u, 0x56u,
                               0xffu, 0x04u, 0x34u, 0x56u, 0x02u, 0x06u);
    const int missing_zero_payload = run_case(
        0x04u, 0xffu, 0x00u, 0x00u, 0x00u, 0x00u,
        0x00u, 0x00u, 0x00u, 0x00u, 0x02u);
    const int missing_nonzero_payload = run_case(
        0x04u, 0xffu, 0x02u, 0x34u, 0x56u, 0xffu,
        0x04u, 0x34u, 0x56u, 0x02u, 0x06u);
    if (!found || !missing_zero_payload || !missing_nonzero_payload) {
        fprintf(stderr,
                "event $1A exit integration: found=%d miss-zero=%d miss-data=%d\n",
                found, missing_zero_payload, missing_nonzero_payload);
        return 1;
    }
    puts("event $1A exit integration: 3 passed (matching key; $FF terminator miss with zero and nonzero payload)");
    return 0;
}
