#include "core/cpu_internal.h"
#include "lufia2/system.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24, SRAM_FLAGS = 0x700000u, SRAM_MIRROR = 0x702000u };
typedef struct Bus {
    uint8_t *bytes;
    uint8_t alias;
    uint8_t nmi_pending;
    unsigned nmi_reads;
} Bus;
typedef struct Trace {
    const Lufia2Memory *memory;
    uint32_t targets[16];
    unsigned calls;
    uint8_t signature_bad;
    uint32_t unwind_target;
    uint8_t malformed;
} Trace;

static uint32_t MapAddress(const Bus *bus, uint32_t address) {
    return bus->alias && address == SRAM_MIRROR ? SRAM_FLAGS :
        address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    const uint32_t mapped = MapAddress(bus, address);
    if (mapped == 0x6au) {
        ++bus->nmi_reads;
        return bus->nmi_pending;
    }
    return bus->bytes[mapped];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[MapAddress(bus, address)] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Trace *trace = context;
    (void)site;
    if (trace->calls >= 16u) trace->malformed = 1u;
    else trace->targets[trace->calls++] = target;
    if (target == 0x8099b2u) cpu->carry = trace->signature_bad;
    cpu->index_is_8_bit = target != 0x82e746u;
    cpu->data_bank = 0x80u;
    cpu->program_bank = 0x80u;
    cpu->accumulator_is_8_bit = 1u;
    if (frame_size == 2u) SimulateRtsFrame(trace->memory, cpu);
    else if (frame_size == 3u) SimulateRtlFrame(trace->memory, cpu);
    else trace->malformed = 1u;
    return trace->malformed || target == trace->unwind_target ? 0u : 1u;
}

static int RunFirstChildUnwind(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u), .alias = 1u};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    bus.bytes[SRAM_FLAGS] = 0xa5u;
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 1u;
    Trace trace = {.memory = &memory, .unwind_target = 0x808117u};
    const Lufia2ExecutionResult result =
        Lufia2RunBootSequence(&memory, &cpu, Child, &trace);
    const int okay = result.flow == LUFIA2_EXECUTION_CHILD_UNWOUND &&
        result.pc == 0x808040u && trace.calls == 1u && !trace.malformed &&
        bus.bytes[SRAM_FLAGS] == 0xa5u && bus.nmi_reads == 0u;
    free(bus.bytes);
    return okay;
}

static int Run(uint8_t signature_bad, uint16_t button_word,
               uint8_t mirror_alias, uint8_t nmi_pending,
               uint32_t expected_pc, uint8_t expected_flags,
               unsigned expected_nmi_reads, const uint32_t *expected,
               unsigned expected_count) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u), .alias = mirror_alias};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    bus.nmi_pending = nmi_pending;
    bus.bytes[SRAM_FLAGS] = 0xa5u;
    if (!mirror_alias) bus.bytes[SRAM_MIRROR] = 0x3cu;
    bus.bytes[0x46u] = (uint8_t)button_word;
    bus.bytes[0x47u] = (uint8_t)(button_word >> 8u);
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 1u;
    Trace trace = {.memory = &memory, .signature_bad = signature_bad};
    const Lufia2ExecutionResult result =
        Lufia2RunBootSequence(&memory, &cpu, Child, &trace);
    int okay = result.flow == LUFIA2_EXECUTION_BOUNDARY &&
        result.pc == expected_pc && !trace.malformed &&
        trace.calls == expected_count && bus.bytes[SRAM_FLAGS] == expected_flags &&
        bus.nmi_reads == expected_nmi_reads &&
        cpu.program_bank == 0x80u && cpu.data_bank == 0x80u &&
        cpu.accumulator_is_8_bit && cpu.index_is_8_bit;
    for (unsigned i = 0u; okay && i < expected_count; ++i)
        if (trace.targets[i] != expected[i]) okay = 0;
    if (!okay) {
        fprintf(stderr, "boot flow=%u pc=%06x calls=%u malformed=%u flags=%02x M8=%u X8=%u PB=%02x DB=%02x\n",
                (unsigned)result.flow, (unsigned)result.pc, trace.calls,
                trace.malformed, bus.bytes[SRAM_FLAGS],
                cpu.accumulator_is_8_bit, cpu.index_is_8_bit,
                cpu.program_bank, cpu.data_bank);
        for (unsigned i = 0u; i < trace.calls; ++i)
            fprintf(stderr, "%06x%s", trace.targets[i], i + 1u == trace.calls ? "\n" : " ");
    }
    free(bus.bytes);
    return okay;
}

int main(void) {
    static const uint32_t matching_signature[] = {
        0x808117u, 0x8080e1u, 0x809037u, 0x8099b2u,
        0x8080d3u, 0x8080e1u, 0x8091dfu, 0x809383u, 0x8082e7u
    };
    static const uint32_t mismatching_signature[] = {
        0x808117u, 0x8080e1u, 0x809037u, 0x8099b2u,
        0x8080e1u, 0x8091dfu, 0x809528u, 0x8095d2u, 0x8093d6u
    };
    static const uint32_t title_route[] = {
        0x808117u, 0x8080e1u, 0x809037u, 0x8099b2u,
        0x8080d3u, 0x8080e1u, 0x8091dfu, 0x809383u, 0x8082e7u,
        0x82e746u
    };
    if (!Run(0u, 0x0000u, 1u, 0u, 0x808281u, 0xa5u, 1u, matching_signature, 9u) ||
        !Run(1u, 0x0000u, 1u, 0u, 0x808281u, 0xa5u, 1u, mismatching_signature, 9u) ||
        !Run(0u, 0x3000u, 1u, 0u, 0x808281u, 0xa5u, 1u, title_route, 10u) ||
        !Run(0u, 0x2fffu, 1u, 0u, 0x808281u, 0xa5u, 1u, matching_signature, 9u) ||
        !Run(0u, 0x3001u, 1u, 0u, 0x808281u, 0xa5u, 1u, matching_signature, 9u) ||
        !Run(0u, 0x0000u, 0u, 0u, 0x808000u, 0x00u, 1u, matching_signature, 9u) ||
        !Run(0u, 0x0000u, 1u, 1u, 0x808084u, 0xa5u, 4096u,
             matching_signature, 9u) || !RunFirstChildUnwind()) return 1;
    puts("boot sequence route checks: passed (sound/title branches, SRAM paths, NMI timeout, order and handoff)");
    return 0;
}
