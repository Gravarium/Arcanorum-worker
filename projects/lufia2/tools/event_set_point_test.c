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
static int run_case(const Lufia2Memory *memory, TestBus *bus, uint8_t opcode,
                    uint8_t point_operand, uint8_t box_operand,
                    uint8_t expected_index) {
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.y = 0x8000u;
    cpu.stack = 0x1ff0u;
    cpu.data_bank = 0x80u;
    cpu.program_bank = 0x80u;
    cpu.accumulator_is_8_bit = 1u;
    const uint16_t handler = opcode == 0x55u ? 0xda82u : 0xda98u;
    const uint32_t table_entry = 0x80e5a4u + (uint32_t)opcode * 2u;
    bus->bytes[0x80e5a4u] = 0x42u;
    bus->bytes[0x80e5a5u] = 0xccu;
    bus->bytes[table_entry] = (uint8_t)handler;
    bus->bytes[table_entry + 1u] = (uint8_t)(handler >> 8);
    bus->bytes[0x808000u] = opcode;
    bus->bytes[0x808001u] = point_operand;
    bus->bytes[0x808002u] = box_operand;
    bus->bytes[0x808003u] = 0x00u;
    bus->bytes[0x00a7u] = 0u;
    const uint32_t destinations[4] = {0x7fd1a3u, 0x7fd1e3u, 0x7fd223u, 0x7fd263u};
    for (unsigned i = 0; i < 4u; ++i) bus->bytes[destinations[i] + expected_index] = 0u;
    const Lufia2ExecutionResult result = Lufia2FieldRunEventScript(memory, &cpu, resolve_variable, (void *)memory);
    const uint8_t expected[4] = {0x11u, 0x22u, 0x33u, 0x44u};
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x80cc49u) {
        fprintf(stderr, "opcode %02x: flow=%u pc=%06x\n", opcode, (unsigned)result.flow, (unsigned)result.pc);
        return 0;
    }
    for (unsigned i = 0; i < 4u; ++i) {
        if (bus->bytes[destinations[i] + expected_index] != expected[i]) {
            fprintf(stderr, "opcode %02x field %u: got %02x expected %02x\n", opcode, i,
                    bus->bytes[destinations[i] + expected_index], expected[i]);
            return 0;
        }
    }
    return 1;
}
int main(void) {
    TestBus bus = {calloc(0x1000000u, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {read_byte, write_byte, &bus, NULL, NULL};
    bus.bytes[0x7fd114u] = 0xe1u;
    bus.bytes[0x7fd115u] = 0xe0u;
    bus.bytes[0x7fd1a3u] = 0x11u;
    bus.bytes[0x7fd1e3u] = 0x22u;
    bus.bytes[0x7fd223u] = 0x33u;
    bus.bytes[0x7fd263u] = 0x44u;
    if (!run_case(&memory, &bus, 0x55u, 0xe1u, 0xe0u, 1u)) return 1;
    if (!run_case(&memory, &bus, 0x69u, 0xa0u, 0xa1u, 1u)) return 1;
    puts("event set-point opcode checks: 2 passed");
    free(bus.bytes);
    return 0;
}
