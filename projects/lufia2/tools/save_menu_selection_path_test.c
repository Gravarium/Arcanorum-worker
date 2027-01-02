#include "core/cpu_internal.h"
#include "lufia2/title.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24, SAVE_HEADER = 0x700000u,
       SAVE_SLOT = 2u, INITIAL_HEADER = 0xd5u };

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct Trace {
    const Lufia2Memory *memory;
    uint32_t targets[24];
    uint32_t sites[24];
    uint8_t slot;
    uint8_t poll_result;
    uint8_t malformed;
    uint8_t writes;
    uint8_t cancelled;
} Trace;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Trace *trace = context;
    if (trace->writes >= 24u) {
        trace->malformed = 1u;
        return 0u;
    }
    trace->targets[trace->writes] = target;
    trace->sites[trace->writes] = site;
    ++trace->writes;
    if (target == 0x828b08u) {
        cpu->accumulator = trace->poll_result;
    } else if (target == 0x80905fu) {
        cpu->carry = 0u;
    } else if (target == 0x82eb9au) {
        cpu->carry = 0u;
    } else if (target == 0x868b32u) {
        if (trace->poll_result == 3u) trace->cancelled = 1u;
    } else if (target == 0x8090c9u) {
        if ((uint8_t)cpu->accumulator != trace->slot || !cpu->accumulator_is_8_bit)
            trace->malformed = 1u;
    }
    if (frame_size == 2u)
        SimulateRtsFrame(trace->memory, cpu);
    else if (frame_size == 3u)
        SimulateRtlFrame(trace->memory, cpu);
    else
        trace->malformed = 1u;
    return trace->malformed ? 0u : 1u;
}

static int Run(uint8_t poll_result, uint8_t expect_write, const char *label) {
    static const uint32_t write_targets[] = {
        0x82f20au, 0x82e998u, 0x82f481u, 0x82eef7u, 0x82ef25u,
        0x828b08u, 0x82895bu, 0x868b55u, 0x80905fu, 0x80953bu,
        0x82eff6u, 0x82eb9au, 0x82efc5u, 0x8288a0u, 0x8090c9u,
        0x80953bu, 0x829330u, 0x868b32u, 0x82838fu
    };
    static const uint32_t cancel_targets[] = {
        0x82f20au, 0x82e998u, 0x82f481u, 0x82eef7u, 0x82ef25u,
        0x828b08u, 0x868b32u, 0x82838fu
    };
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Write(&bus, SAVE_HEADER, INITIAL_HEADER);
    Write(&bus, 0x7e0000u + WRAM_MENU_LIST_INDEX, SAVE_SLOT);
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x82u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    Trace trace = {.memory = &memory, .slot = SAVE_SLOT, .poll_result = poll_result};

    const Lufia2ExecutionResult result = Lufia2SaveRunSelection(
        &memory, &cpu, Child, &trace);
    const uint8_t expected_header = expect_write ?
        (uint8_t)((INITIAL_HEADER & 0xfcu) | SAVE_SLOT) : INITIAL_HEADER;
    const int okay = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x82eb90u && !trace.malformed &&
        Read(&bus, SAVE_HEADER) == expected_header &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x82u &&
        cpu.data_bank == 0x7eu && cpu.accumulator_is_8_bit &&
        (!!trace.cancelled == (poll_result == 3u)) &&
        (expect_write ? trace.writes == 19u : trace.writes == 8u);
    const uint32_t *expected_targets = expect_write ? write_targets : cancel_targets;
    const unsigned expected_count = expect_write ? 19u : 8u;
    for (unsigned index = 0u; index < expected_count; ++index) {
        if (trace.targets[index] != expected_targets[index]) {
            free(bus.bytes);
            return 0;
        }
    }
    if (!okay)
        fprintf(stderr, "%s flow=%u pc=%06x header=%02x writes=%u malformed=%u cancel=%u stack=%04x PB=%02x DB=%02x\n",
                label, (unsigned)result.flow, (unsigned)result.pc,
                Read(&bus, SAVE_HEADER), trace.writes, trace.malformed,
                trace.cancelled, cpu.stack, cpu.program_bank, cpu.data_bank);
    free(bus.bytes);
    return okay;
}

int main(void) {
    if (!Run(2u, 1u, "confirmed save path")) return 1;
    if (!Run(3u, 0u, "cancel path")) return 1;
    puts("save-menu selection checks: 2 passed (write route/header slot update, cancel route, return state)");
    return 0;
}
