#include "field/event_script_internal.h"
#include "lufia2/field.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, OBJECT_BITS = 0x7fd095u, SLOT_X = 0x7fd17cu };

typedef struct Bus {
    uint8_t *bytes;
    uint8_t multiply_a;
    uint16_t multiply_result;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    if ((address & 0xffffu) == 0x4216u)
        return (uint8_t)bus->multiply_result;
    if ((address & 0xffffu) == 0x4217u)
        return (uint8_t)(bus->multiply_result >> 8u);
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    bus->bytes[address] = value;
    if ((address & 0xffffu) == 0x4202u)
        bus->multiply_a = value;
    else if ((address & 0xffffu) == 0x4203u)
        bus->multiply_result = (uint16_t)bus->multiply_a * value;
}

static int Run(Bus *bus, const Lufia2Memory *memory,
               uint8_t operand, uint8_t selector, uint8_t mask) {
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.y = 0x8000u;
    cpu.stack = 0x1ff0u;
    cpu.data_bank = 0x80u;
    cpu.program_bank = 0x80u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    bus->bytes[0x808000u] = operand;
    bus->bytes[0x7fd197u] = 0x80u;
    bus->bytes[0x80be45u + (selector & 7u)] = mask;
    bus->bytes[SLOT_X] = selector;
    bus->bytes[OBJECT_BITS + 8u] = 0u;
    bus->bytes[0x00a7u] = 0u;
    bus->bytes[0x00a8u] = 0u;

    uint32_t handoff = 0u;
    const unsigned flow = Lufia2EventOpObjectBit(
        memory, &cpu, EVENT_OP_OBJECT_BIT_ON, &handoff);
    const uint8_t actual = bus->bytes[OBJECT_BITS + 8u];
    if (flow != EVENT_OPCODE_NEXT || actual != mask) {
        fprintf(stderr,
                "FAIL operand=$%02X selector=$%02X flow=%u handoff=$%06X byte8=$%02X expected=$%02X\n",
                operand, selector, flow, handoff,
                actual, mask);
        return 0;
    }
    return 1;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u), 0u, 0u};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    if (!Run(&bus, &memory, 0xffu, 0x40u, 0x01u)) {
        free(bus.bytes);
        return 1;
    }
    ++checks;
    if (!Run(&bus, &memory, 0xffu, 0x47u, 0x80u)) {
        free(bus.bytes);
        return 1;
    }
    ++checks;
    printf("event object-bit slot-X alias checks: %u passed (real opcode, variable resolver, bit setter)\n",
           checks);
    free(bus.bytes);
    return 0;
}
