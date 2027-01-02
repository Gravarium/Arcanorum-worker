#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lufia2/event_script.h"
#include "lufia2/field.h"

typedef struct TestBus { uint8_t *bytes; } TestBus;
static uint8_t read_byte(void *context, uint32_t address) { return ((TestBus *)context)->bytes[address & 0xffffffu]; }
static void write_byte(void *context, uint32_t address, uint8_t value) { ((TestBus *)context)->bytes[address & 0xffffffu] = value; }
static uint8_t resolve_variable(void *context, Lufia2CpuState *cpu, uint32_t target, uint32_t site, uint8_t frame) {
    const Lufia2Memory *memory = context;
    (void)site;
    if (target != 0x80e9bcu || frame != 2u) return 0u;
    const Lufia2ExecutionResult result = Lufia2FieldResolveEventVariable(memory, cpu, NULL, NULL);
    if (result.flow != LUFIA2_EXECUTION_RETURNED) return 0u;
    cpu->stack = (uint16_t)(cpu->stack + 2u);
    return 1u;
}
static Lufia2ExecutionResult run_copy(const Lufia2Memory *memory, TestBus *bus,
                                      uint8_t opcode, uint8_t value_operand,
                                      uint8_t point_addend) {
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.y = 0x8000u;
    cpu.stack = 0x1ff0u;
    cpu.data_bank = 0x80u;
    cpu.program_bank = 0x80u;
    cpu.accumulator_is_8_bit = 1u;
    bus->bytes[0x808000u] = opcode;
    bus->bytes[0x808001u] = 0xfbu;
    bus->bytes[0x808002u] = value_operand;
    bus->bytes[0x808003u] = point_addend;
    bus->bytes[0x808004u] = 0x00u;
    const uint16_t handler = opcode == 0x9du ? 0xcfd8u : 0xcfeau;
    const uint32_t table_entry = 0x80e5a4u + (uint32_t)opcode * 2u;
    bus->bytes[0x80e5a4u] = 0x42u;
    bus->bytes[0x80e5a5u] = 0xccu;
    bus->bytes[table_entry] = (uint8_t)handler;
    bus->bytes[table_entry + 1u] = (uint8_t)(handler >> 8);
    bus->bytes[0x00a7u] = 0u;
    return Lufia2FieldRunEventScript(memory, &cpu, resolve_variable, (void *)memory);
}
static int passed(const char *label, Lufia2ExecutionResult result, uint8_t actual, uint8_t expected) {
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x80cc49u || actual != expected) {
        fprintf(stderr, "%s: flow=%u pc=%06x value=%02x expected=%02x\n", label,
                (unsigned)result.flow, (unsigned)result.pc, actual, expected);
        return 0;
    }
    return 1;
}
int main(void) {
    TestBus bus = {calloc(0x1000000u, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {read_byte, write_byte, &bus, NULL, NULL};
    unsigned checks = 0u;

    bus.bytes[0x7fd15cu] = 2u;
    bus.bytes[0x7fd1a3u] = 0x44u;
    Lufia2ExecutionResult result = run_copy(&memory, &bus, 0x9du, 0xfbu, 0xe5u);
    if (!passed("point-to-variable special value", result, bus.bytes[0x7fd076u], 0x44u)) return 1;
    ++checks;
    bus.bytes[0x7fd076u] = 0x5cu;
    result = run_copy(&memory, &bus, 0x9eu, 0xfbu, 0xe5u);
    if (!passed("variable-to-point special value", result, bus.bytes[0x7fd1a3u], 0x5cu)) return 1;
    ++checks;

    bus.bytes[0x7fd15cu] = 2u;
    bus.bytes[0x7fd114u] = 0xe2u;
    bus.bytes[0x7fd1a8u] = 0x77u;
    result = run_copy(&memory, &bus, 0x9du, 0xa0u, 0x03u);
    if (!passed("point-to-variable global value", result, bus.bytes[0x7fd076u], 0x77u)) return 1;
    ++checks;
    bus.bytes[0x7fd076u] = 0x6du;
    result = run_copy(&memory, &bus, 0x9eu, 0xa0u, 0x03u);
    if (!passed("variable-to-point global value", result, bus.bytes[0x7fd1a8u], 0x6du)) return 1;
    ++checks;

    /* Exhaust byte 3's 8-bit point-index addition in both directions. */
    for (unsigned addend = 0u; addend <= 255u; ++addend) {
        const uint8_t point_index = (uint8_t)(0x1bu + addend); /* $FB - $E0 */
        const uint8_t value = (uint8_t)(addend * 37u + 0x15u);
        const uint32_t point_address = 0x7fd1a3u + point_index;
        bus.bytes[0x7fd15cu] = 2u; /* $FB resolves to variable index 2. */
        bus.bytes[point_address] = value;
        result = run_copy(&memory, &bus, 0x9du, 0xfbu, (uint8_t)addend);
        if (!passed("exhaustive point-to-variable index", result,
                    bus.bytes[0x7fd076u], value)) return 1;
        ++checks;

        bus.bytes[0x7fd076u] = value;
        result = run_copy(&memory, &bus, 0x9eu, 0xfbu, (uint8_t)addend);
        if (!passed("exhaustive variable-to-point index", result,
                    bus.bytes[point_address], value)) return 1;
        ++checks;
    }
    printf("event point-variable opcode checks: %u passed\n", checks);
    free(bus.bytes);
    return 0;
}
