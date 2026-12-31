#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lufia2/execution.h"
#include "lufia2/party.h"

enum { BUS_SIZE = 0x1000000u, MODE = 0x7e0a7fu };

typedef struct TestBus { uint8_t *bytes; } TestBus;

static uint8_t Read(void *context, uint32_t address) {
    TestBus *bus = (TestBus *)context;
    return bus->bytes[address & 0xffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = (TestBus *)context;
    bus->bytes[address & 0xffffffu] = value;
}

int main(void) {
    TestBus bus = {0};
    Lufia2Memory memory;
    unsigned checks = 0u;
    bus.bytes = (uint8_t *)calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;
    memory = (Lufia2Memory){Read, Write, &bus, NULL, NULL};

    for (unsigned mode = 0u; mode <= 255u; ++mode) {
        if (mode == 7u) continue;
        Lufia2CpuState cpu;
        memset(&cpu, 0, sizeof(cpu));
        cpu.stack = 0x1ff0u;
        cpu.program_bank = 0x82u;
        cpu.data_bank = 0x7eu;
        cpu.accumulator_is_8_bit = 1u;
        bus.bytes[MODE] = (uint8_t)mode;
        bus.bytes[0x7ff1a3u] = 0x91u;
        bus.bytes[0x7ff1aau] = 0x92u;
        bus.bytes[0x7e11bbu] = 0x93u;
        const Lufia2ExecutionResult result = Lufia2CapsuleReset(&memory, &cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82c351u ||
            cpu.stack != 0x1ff0u ||
            bus.bytes[0x7ff1a3u] != 0x91u ||
            bus.bytes[0x7ff1aau] != 0x92u ||
            bus.bytes[0x7e11bbu] != 0x93u) {
            fprintf(stderr, "capsule reset gate mismatch: mode=$%02x flow=%u pc=$%06x level=$%02x exp=$%02x flag=$%02x\n",
                    mode, (unsigned)result.flow, result.pc,
                    bus.bytes[0x7ff1a3u], bus.bytes[0x7ff1aau], bus.bytes[0x7e11bbu]);
            free(bus.bytes);
            return 1;
        }
        checks++;
    }

    for (unsigned run = 0u; run < 291u; ++run) {
        unsigned slot;
        unsigned value;
        if (run < 256u) {
            slot = run % 7u;
            value = run;
        } else {
            static const uint8_t boundaries[] = {0u, 1u, 2u, 0x80u, 0xffu};
            const unsigned boundary_case = run - 256u;
            slot = boundary_case / (sizeof(boundaries) / sizeof(boundaries[0]));
            value = boundaries[boundary_case % (sizeof(boundaries) / sizeof(boundaries[0]))];
        }
            Lufia2CpuState cpu;
            memset(&bus.bytes[0], 0, 0x10000u);
            memset(&bus.bytes[0x7e0000u], 0, 0x20000u);
            memset(&cpu, 0, sizeof(cpu));
            cpu.stack = 0x1ff0u;
            cpu.program_bank = 0x82u;
            cpu.data_bank = 0x7eu;
            cpu.accumulator_is_8_bit = 1u;
            bus.bytes[MODE] = 7u;
            memset(&bus.bytes[0x7ff1a3u], 0x99, 7u);
            memset(&bus.bytes[0x7ff1aau], 0x77, 21u);
            bus.bytes[0x7e11a5u] = 0xaau;
            memset(&bus.bytes[0x7e11c2u], 0xaau, 20u);
            bus.bytes[0x7e11bbu + slot] = (uint8_t)value;
            const Lufia2ExecutionResult active = Lufia2CapsuleReset(&memory, &cpu);
            if (active.flow != LUFIA2_EXECUTION_RETURNED || active.pc != 0x82c351u ||
                cpu.stack != 0x1ff0u) {
                fprintf(stderr, "active capsule reset did not return: slot=%u value=$%02x flow=%u pc=$%06x S=$%04x\n",
                        slot, value, (unsigned)active.flow, active.pc, cpu.stack);
                free(bus.bytes);
                return 1;
            }
            checks++;
            for (unsigned i = 0u; i < 7u; ++i) {
                if (bus.bytes[0x7ff1a3u + i] != 1u) {
                    fprintf(stderr, "capsule reset level[%u]=$%02x expected $01\n", i,
                            bus.bytes[0x7ff1a3u + i]);
                    free(bus.bytes);
                    return 1;
                }
                checks++;
            }
            for (unsigned i = 0u; i < 21u; ++i) {
                if (bus.bytes[0x7ff1aau + i] != 0u) {
                    fprintf(stderr, "capsule reset experience[%u]=$%02x expected $00\n", i,
                            bus.bytes[0x7ff1aau + i]);
                    free(bus.bytes);
                    return 1;
                }
                checks++;
            }
            if (bus.bytes[0x7e11a5u] != 0u) {
                fprintf(stderr, "capsule reset ANY flag was not cleared\n");
                free(bus.bytes);
                return 1;
            }
            checks++;
            for (unsigned i = 0u; i < 20u; ++i) {
                if (bus.bytes[0x7e11c2u + i] != 0u) {
                    fprintf(stderr, "capsule reset learned-flag byte[%u]=$%02x expected $00\n",
                            i, bus.bytes[0x7e11c2u + i]);
                    free(bus.bytes);
                    return 1;
                }
                checks++;
            }
            for (unsigned i = 0u; i < 7u; ++i) {
                const uint8_t expected = i == slot && value != 0u ? 1u : 0u;
                if (bus.bytes[0x7e11bbu + i] != expected) {
                    fprintf(stderr, "capsule reset presence[%u]=$%02x expected $%02x (slot=%u value=$%02x)\n",
                            i, bus.bytes[0x7e11bbu + i], expected, slot, value);
                    free(bus.bytes);
                    return 1;
                }
                checks++;
            }
    }
    printf("capsule reset checks: %u passed (255 gated modes; all byte values distributed across seven slots plus per-slot boundaries)\n", checks);
    free(bus.bytes);
    return 0;
}
