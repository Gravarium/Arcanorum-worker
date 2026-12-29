#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lufia2/event_script.h"

typedef struct TestBus { uint8_t *bytes; } TestBus;
static uint8_t read_byte(void *context, uint32_t address) { return ((TestBus *)context)->bytes[address & 0xffffffu]; }
static void write_byte(void *context, uint32_t address, uint8_t value) { ((TestBus *)context)->bytes[address & 0xffffffu] = value; }
static Lufia2ExecutionResult run_copy(const Lufia2Memory *memory, TestBus *bus, uint8_t opcode) {
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.y = 0x8000u;
    cpu.stack = 0x1ff0u;
    cpu.data_bank = 0x80u;
    cpu.program_bank = 0x80u;
    cpu.accumulator_is_8_bit = 1u;
    bus->bytes[0x808000u] = opcode;
    bus->bytes[0x808001u] = 0xfbu;
    bus->bytes[0x808002u] = 0xfbu;
    bus->bytes[0x808003u] = 0xe5u;
    bus->bytes[0x808004u] = 0x00u;
    const uint16_t handler = opcode == 0x9du ? 0xcfd8u : 0xcfeau;
    const uint32_t table_entry = 0x80e5a4u + (uint32_t)opcode * 2u;
    bus->bytes[0x80e5a4u] = 0x42u;
    bus->bytes[0x80e5a5u] = 0xccu;
    bus->bytes[table_entry] = (uint8_t)handler;
    bus->bytes[table_entry + 1u] = (uint8_t)(handler >> 8);
    bus->bytes[0x00a7u] = 0u;
    return Lufia2FieldRunEventScript(memory, &cpu, NULL, NULL);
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
    bus.bytes[0x7fd15cu] = 2u;
    bus.bytes[0x7fd1a3u] = 0x44u;
    Lufia2ExecutionResult result = run_copy(&memory, &bus, 0x9du);
    if (!passed("point-to-variable", result, bus.bytes[0x7fd076u], 0x44u)) return 1;
    bus.bytes[0x7fd076u] = 0x5cu;
    result = run_copy(&memory, &bus, 0x9eu);
    if (!passed("variable-to-point", result, bus.bytes[0x7fd1a3u], 0x5cu)) return 1;
    puts("event point-variable opcode checks: 2 passed");
    free(bus.bytes);
    return 0;
}
