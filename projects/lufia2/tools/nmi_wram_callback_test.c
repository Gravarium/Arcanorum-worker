#include "core/cpu_internal.h"
#include "lufia2/nmi_calls.h"
#include "lufia2/system.h"
#include "system/scene_nmi_internal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, WRAM = 0x7e0000u };
typedef struct Bus { uint8_t *bytes; } Bus;

static uint32_t Canonical(uint32_t address) {
    address &= 0x00ffffffu;
    const uint32_t bank = address >> 16u;
    if ((bank <= 0x3fu || (bank >= 0x80u && bank <= 0xbfu)) &&
        (address & 0xffffu) < 0x2000u)
        return WRAM | (address & 0xffffu);
    return address;
}

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[Canonical(address)] = value;
}

static int Check(int ok, const char *label) {
    if (ok) return 0;
    fprintf(stderr, "FAIL %s\n", label);
    return 1;
}

static int CheckCallback(Bus *bus, const Lufia2Memory *memory,
                         uint32_t parent_site, uint32_t call_site,
                         uint16_t target, uint8_t target_bank,
                         uint32_t return_site, uint32_t parent_return) {
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.stack = 0x1ff0u;
    const Lufia2ExecutionResult begin =
        Lufia2NmiBeginChild(memory, &cpu, parent_site);
    int failures = 0;
    failures |= Check(begin.flow == LUFIA2_EXECUTION_BOUNDARY &&
                      begin.pc == call_site && cpu.stack == 0x1feeu,
                      "NMI JSR enters the WRAM callback stub");
    const uint32_t operand = call_site + 1u;
    Write(bus, operand, (uint8_t)target);
    Write(bus, operand + 1u, (uint8_t)(target >> 8u));
    Write(bus, operand + 2u, target_bank);

    const Lufia2ExecutionResult invoke =
        Lufia2NmiInvokeCallback(memory, &cpu, call_site);
    failures |= Check(invoke.flow == LUFIA2_EXECUTION_BOUNDARY &&
                      invoke.pc == (((uint32_t)target_bank << 16u) | target) &&
                      cpu.program_bank == target_bank,
                      "callback operand resolves to its 24-bit target");
    failures |= Check(cpu.stack == 0x1febu,
                      "dynamic JSL pushes three-byte return frame");

    cpu.program_bank = 0x80u;
    SimulateRtlFrame(memory, &cpu);
    const Lufia2ExecutionResult returned =
        Lufia2NmiReturnCallback(memory, &cpu, return_site);
    failures |= Check(returned.flow == LUFIA2_EXECUTION_BOUNDARY &&
                      returned.pc == parent_return && cpu.stack == 0x1ff0u,
                      "callback RTL then stub RTS restore both frames");
    return failures;
}

static int CheckRuntimeTemplates(Bus *bus, const Lufia2Memory *memory) {
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x80u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    Write(bus, 0x7e0068u, 0x34u);
    Write(bus, 0x7e0069u, 0x12u);
    Write(bus, 0x7e006du, 0x78u);
    Write(bus, 0x7e006eu, 0x56u);

    const Lufia2ExecutionResult initialized =
        Lufia2InitializeRuntimeDefaults(memory, &cpu);
    int failures = 0;
    failures |= Check(initialized.flow == LUFIA2_EXECUTION_RETURNED &&
                      initialized.pc == 0x808116u &&
                      Read(bus, 0x800067u) == 0x22u &&
                      Read(bus, 0x80006bu) == 0x60u &&
                      Read(bus, 0x80006cu) == 0x22u &&
                      Read(bus, 0x800070u) == 0x60u &&
                      Read(bus, 0x80006au) == 0u &&
                      Read(bus, 0x80006fu) == 0u,
                      "runtime init installs disabled JSL/RTS stub templates");

    Lufia2InstallSceneNmi(memory, &cpu, 0x9fa9u, 0x83u);
    failures |= Check(Read(bus, 0x800067u) == 0x22u &&
                      Read(bus, 0x800068u) == 0xa9u &&
                      Read(bus, 0x800069u) == 0x9fu &&
                      Read(bus, 0x80006au) == 0x83u &&
                      Read(bus, 0x80006bu) == 0x60u,
                      "scene NMI installer publishes target and bank");
    failures |= Check(Read(bus, 0x80006cu) == 0x22u &&
                      Read(bus, 0x80006du) == 0x78u &&
                      Read(bus, 0x80006eu) == 0x56u &&
                      Read(bus, 0x80006fu) == 0u &&
                      Read(bus, 0x800070u) == 0x60u,
                      "scene install leaves auxiliary stub disabled");
    return failures;
}

static int CheckCallbackGates(Bus *bus, const Lufia2Memory *memory) {
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 1u;
    int failures = 0;

    Write(bus, 0x7e006au, 0x82u);
    Write(bus, 0x7e006fu, 0u);
    Write(bus, 0x7e0071u, 0u);
    Lufia2ExecutionResult result =
        Lufia2MainNmiResume(memory, &cpu, 0x80864cu, NULL, NULL);
    failures |= Check(result.flow == LUFIA2_EXECUTION_BOUNDARY &&
                      result.pc == 0x808650u,
                      "$6A nonzero enters the primary NMI stub");

    Write(bus, 0x7e006au, 0u);
    result = Lufia2MainNmiResume(memory, &cpu, 0x80864cu, NULL, NULL);
    failures |= Check(result.flow == LUFIA2_EXECUTION_BOUNDARY &&
                      result.pc == 0x808661u,
                      "$6A zero skips primary callback");

    Write(bus, 0x7e006fu, 0x86u);
    result = Lufia2MainNmiResume(memory, &cpu, 0x808653u, NULL, NULL);
    failures |= Check(result.flow == LUFIA2_EXECUTION_BOUNDARY &&
                      result.pc == 0x808657u,
                      "$6F nonzero enters the secondary NMI stub");

    Write(bus, 0x7e006fu, 0u);
    result = Lufia2MainNmiResume(memory, &cpu, 0x808653u, NULL, NULL);
    failures |= Check(result.flow == LUFIA2_EXECUTION_BOUNDARY &&
                      result.pc == 0x808661u,
                      "$6F zero skips secondary callback");
    return failures;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    int failures = 0;
    failures |= CheckRuntimeTemplates(&bus, &memory);
    failures |= CheckCallbackGates(&bus, &memory);
    failures |= CheckCallback(&bus, &memory, 0x808650u, 0x800067u,
                              0x9234u, 0x83u, 0x80006bu, 0x808653u);
    failures |= CheckCallback(&bus, &memory, 0x808657u, 0x80006cu,
                              0xa156u, 0x8eu, 0x800070u, 0x80865au);

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.stack = 0x1ff0u;
    const Lufia2ExecutionResult invalid_site =
        Lufia2NmiInvokeCallback(&memory, &cpu, 0x800068u);
    failures |= Check(invalid_site.flow == LUFIA2_EXECUTION_BOUNDARY &&
                      invalid_site.pc == 0x800068u && cpu.stack == 0x1ff0u,
                      "non-entry callback address does not push a frame");
    cpu.program_bank = 0x7eu;
    const Lufia2ExecutionResult invalid_bank =
        Lufia2NmiInvokeCallback(&memory, &cpu, 0x800067u);
    failures |= Check(invalid_bank.flow == LUFIA2_EXECUTION_BOUNDARY &&
                      invalid_bank.pc == 0x800067u && cpu.stack == 0x1ff0u,
                      "wrong program bank rejects callback dispatch");
    if (!failures) puts("NMI WRAM callback checks: 17 passed");
    free(bus.bytes);
    return failures ? 1 : 0;
}
