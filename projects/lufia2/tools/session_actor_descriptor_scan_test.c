#include "core/cpu_internal.h"
#include "actor/actor_internal.h"
#include "system/wram.h"
#include "lufia2/actor.h"
#include "field/field_session_setup.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, BANK = 0x7e };
typedef struct Bus {
    uint8_t *bytes;
    unsigned probes;
    unsigned installs;
    uint16_t seen[63];
    const Lufia2Memory *memory;
} Bus;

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
        Lufia2ActorRecordOffsets(bus->memory, cpu);
    } else if (target == 0x80c1a7u) {
        ++bus->installs;
    }
    if (frame == 3u) SimulateRtlFrame(bus->memory, cpu);
    else SimulateRtsFrame(bus->memory, cpu);
    return 1u;
}

int main(void) {
    Bus bus = { calloc(BUS_SIZE, 1u), 0u, 0u, {0u}, NULL };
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
    bus.bytes[(BANK << 16) | WRAM_FIELD_MAP_ID] = 0x11u;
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
    unsigned checks = 64u;

    /* Now match 41 ordinary records to expose the first 40-slot boundary. */
    memset(bus.bytes, 0, BUS_SIZE);
    bus.probes = 0u;
    bus.installs = 0u;
    memset(&cpu, 0, sizeof(cpu));
    cpu.program_bank = 0x83u;
    cpu.data_bank = BANK;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    bus.bytes[(BANK << 16) | WRAM_FIELD_MAP_ID] = 0x11u;
    for (unsigned i = 0u; i < 41u; ++i) {
        bus.bytes[(BANK << 16) | (0x081eu + i)] = (uint8_t)i;
        bus.bytes[(BANK << 16) | (0x085eu + i)] = 0x11u;
        bus.bytes[(BANK << 16) | (0x089eu + i)] = 0xffu;
        bus.bytes[(BANK << 16) | (0x08deu + i)] = (uint8_t)(0x40u + i);
    }
    bus.bytes[(BANK << 16) | 0x089du] = 0x22u;
    const Lufia2ExecutionResult matching = InstallSessionActors(
        &memory, &cpu, ReturnChild, &bus);
    if (matching.flow != LUFIA2_EXECUTION_RETURNED ||
        bus.probes != 63u || bus.installs != 41u ||
        bus.bytes[(BANK << 16) | 0x05d2u] != 0x68u ||
        bus.bytes[(BANK << 16) | 0x05fau] != 0x40u ||
        bus.bytes[(BANK << 16) | 0x0621u] != 0x01u ||
        bus.bytes[(BANK << 16) | 0x0622u] != 0x00u) {
        fprintf(stderr,
                "41-match route mismatch: flow=%u probes=%u installs=%u sprite0=$%02X alias=$%02X ID39=$%02X state0=$%02X\n",
                (unsigned)matching.flow, bus.probes, bus.installs,
                bus.bytes[(BANK << 16) | 0x05d2u],
                bus.bytes[(BANK << 16) | 0x05fau],
                bus.bytes[(BANK << 16) | 0x0621u],
                bus.bytes[(BANK << 16) | 0x0622u]);
        free(bus.bytes);
        return 1;
    }
    checks += 7u;
    printf("session actor descriptor scan checks: %u passed (62..0; no-match path; 41 matching installs reach actor slot 40)\n",
           checks);
    free(bus.bytes);
    return 0;
}
