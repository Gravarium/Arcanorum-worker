#include "core/cpu_internal.h"
#include "system/wram.h"
#include "field/field_session_setup.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, BANK = 0x7e };
typedef struct Bus { uint8_t *bytes; unsigned probes; uint16_t seen[63]; const Lufia2Memory *memory; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static uint8_t ReturnChild(void *context, Lufia2CpuState *cpu,
                           uint32_t target, uint32_t site, uint8_t frame) {
    Bus *bus = context;
    (void)site;
    if (target == 0x83ab4fu) {
        if (bus->probes < 63u) bus->seen[bus->probes] = cpu->x;
        ++bus->probes;
    }
    if (frame == 3u) SimulateRtlFrame(bus->memory, cpu);
    else SimulateRtsFrame(bus->memory, cpu);
    return 1u;
}

int main(void) {
    Bus bus = { calloc(BUS_SIZE, 1u), 0u, {0u}, NULL };
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    bus.memory = &memory;
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.program_bank = 0x83u;
    cpu.data_bank = BANK;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    /* Every ordinary descriptor is present but belongs to another map. */
    for (unsigned i = 0u; i < 63u; ++i) {
        bus.bytes[(BANK << 16) | (0x081eu + i)] = (uint8_t)i;
        bus.bytes[(BANK << 16) | (0x085eu + i)] = 0x22u;
    }
    bus.bytes[(BANK << 16) | 0x089du] = 0x22u;
    bus.bytes[(BANK << 16) | 0x05a0u] = 0x11u;
    const Lufia2ExecutionResult result = InstallSessionActors(
        &memory, &cpu, ReturnChild, &bus);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || bus.probes != 63u) {
        fprintf(stderr, "expected 63 descriptor probes and return; flow=%u probes=%u\n",
                (unsigned)result.flow, bus.probes);
        free(bus.bytes);
        return 1;
    }
    for (unsigned i = 0u; i < 63u; ++i) {
        const uint16_t expected = (uint16_t)(62u - i);
        if (bus.seen[i] != expected) {
            fprintf(stderr, "probe %u visited %u; expected %u\n",
                    i, bus.seen[i], expected);
            free(bus.bytes);
            return 1;
        }
    }
    printf("session actor descriptor scan checks: 64 passed (indices 62..0, no map matches)\n");
    free(bus.bytes);
    return 0;
}
