#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lufia2/event_script.h"

typedef struct TestBus { uint8_t *bytes; } TestBus;
static uint8_t read_byte(void *context, uint32_t address) {
    return ((TestBus *)context)->bytes[address & 0xffffffu];
}
static void write_byte(void *context, uint32_t address, uint8_t value) {
    ((TestBus *)context)->bytes[address & 0xffffffu] = value;
}
static int run_case(const Lufia2Memory *memory, TestBus *bus, uint8_t opcode,
                    uint8_t point, uint8_t amount, uint32_t source,
                    uint32_t destination, uint8_t initial, uint8_t expected) {
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.y = 0x8000u;
    cpu.stack = 0x1ff0u;
    cpu.data_bank = 0x80u;
    cpu.program_bank = 0x80u;
    cpu.accumulator_is_8_bit = 1u;
    bus->bytes[0x808000u] = opcode;
    bus->bytes[0x808001u] = point;
    bus->bytes[0x808002u] = amount;
    bus->bytes[0x808003u] = 0x00u;
    const uint16_t handler = opcode == 0x83u ? 0xdac9u : 0xdad7u;
    const uint32_t table_entry = 0x80e5a4u + (uint32_t)opcode * 2u;
    bus->bytes[0x80e5a4u] = 0x42u;
    bus->bytes[0x80e5a5u] = 0xccu;
    bus->bytes[table_entry] = (uint8_t)handler;
    bus->bytes[table_entry + 1u] = (uint8_t)(handler >> 8);
    bus->bytes[source] = initial;
    const Lufia2ExecutionResult result = Lufia2FieldRunEventScript(memory, &cpu, NULL, NULL);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x80cc49u ||
        bus->bytes[destination] != expected) {
        fprintf(stderr, "opcode %02x: flow=%u pc=%06x result[%06x]=%02x expected=%02x\n",
                opcode, (unsigned)result.flow, (unsigned)result.pc,
                (unsigned)destination, bus->bytes[destination], expected);
        return 0;
    }
    return 1;
}
int main(void) {
    TestBus bus = {calloc(0x1000000u, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {read_byte, write_byte, &bus, NULL, NULL};
    unsigned checks = 0u;
    if (!run_case(&memory, &bus, 0x83u, 0xe1u, 0xfau,
                  0x7fd1a4u, 0x7fd224u, 0x10u, 0x0au)) return 1;
    ++checks;
    if (!run_case(&memory, &bus, 0x84u, 0xe0u, 0x03u,
                  0x7fd1e3u, 0x7fd263u, 0xfeu, 0x01u)) return 1;
    ++checks;
    printf("event point opcode checks: %u passed\n", checks);
    free(bus.bytes);
    return 0;
}
