#include "core/cpu_internal.h"
#include "lufia2/battle.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1u << 24, SLOT_BASE = 0x7ff60cu,
       POPUP_COUNT = 0x7e4f0au, POPUP_RECORD = 0x7e4f0bu };

typedef struct Bus {
    uint8_t *bytes;
    uint8_t multiplicand;
    uint8_t multiplier;
    uint16_t product;
    uint16_t dividend;
    uint8_t divisor;
    uint16_t quotient;
    uint16_t remainder;
    uint8_t multiply_active;
} Bus;

static uint32_t Canonical(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16u);
    const uint16_t offset = (uint16_t)address;
    if ((bank < 0x40u || (bank >= 0x80u && bank <= 0xbfu)) && offset < 0x2000u)
        return 0x7e0000u | offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    const uint32_t canonical = Canonical(address);
    if (canonical == 0x004214u) return (uint8_t)bus->quotient;
    if (canonical == 0x004215u) return (uint8_t)(bus->quotient >> 8u);
    if (canonical == 0x004216u)
        return (uint8_t)(bus->multiply_active ? bus->product : bus->remainder);
    if (canonical == 0x004217u)
        return (uint8_t)((bus->multiply_active ? bus->product : bus->remainder) >> 8u);
    return bus->bytes[canonical];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    const uint32_t canonical = Canonical(address);
    switch (canonical) {
    case 0x004202u: bus->multiplicand = value; return;
    case 0x004203u:
        bus->multiplier = value;
        bus->product = (uint16_t)bus->multiplicand * value;
        bus->multiply_active = 1u;
        return;
    case 0x004204u:
        bus->dividend = (uint16_t)((bus->dividend & 0xff00u) | value);
        return;
    case 0x004205u:
        bus->dividend = (uint16_t)((bus->dividend & 0x00ffu) | ((uint16_t)value << 8u));
        return;
    case 0x004206u:
        bus->divisor = value;
        bus->multiply_active = 0u;
        bus->quotient = value ? (uint16_t)(bus->dividend / value) : 0xffffu;
        bus->remainder = value ? (uint16_t)(bus->dividend % value) : bus->dividend;
        return;
    default: bus->bytes[canonical] = value; return;
    }
}

static int Run(uint8_t type, uint8_t mode, uint8_t target, uint16_t value,
               uint8_t expected_count) {
    Bus bus = {0};
    Lufia2CpuState cpu = {0};
    Lufia2Memory memory;
    bus.bytes = calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 0;
    memory.read_byte = Read;
    memory.write_byte = Write;
    memory.context = &bus;
    memory.checkpoint = NULL;
    memory.checkpoint_context = NULL;
    bus.bytes[SLOT_BASE] = type;
    bus.bytes[SLOT_BASE + 2u] = target;
    bus.bytes[SLOT_BASE + 4u] = (uint8_t)value;
    bus.bytes[SLOT_BASE + 5u] = (uint8_t)(value >> 8u);
    cpu.accumulator = mode;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x00u;
    cpu.stack = 0x1ff0u;

    const Lufia2ExecutionResult result = Lufia2BattlePopups(&memory, &cpu);
    const uint8_t count = Read(&bus, POPUP_COUNT);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
                   result.pc == 0x81c3edu && count == expected_count &&
                   cpu.stack == 0x1ff0u && cpu.program_bank == 0x81u &&
                   cpu.data_bank == 0x00u && cpu.accumulator_is_8_bit &&
                   !cpu.index_is_8_bit;
    if (!ok) {
        fprintf(stderr, "popup case type=%02x mode=%02x returned flow=%d pc=%06x count=%u stack=%04x PB=%02x DB=%02x A8=%u X8=%u\n",
                type, mode, (int)result.flow, (unsigned)result.pc, count,
                cpu.stack, cpu.program_bank, cpu.data_bank,
                cpu.accumulator_is_8_bit, cpu.index_is_8_bit);
    }
    if (ok && expected_count == 1u) {
        const uint8_t x = Read(&bus, POPUP_RECORD);
        const uint8_t y = Read(&bus, POPUP_RECORD + 1u);
        if (x != 0x10u || y != 0x10u) {
            fprintf(stderr, "unexpected popup location %02x,%02x type=%02x mode=%02x\n", x, y, type, mode);
            free(bus.bytes);
            return 0;
        }
    }
    free(bus.bytes);
    return ok;
}

int main(void) {
    unsigned checks = 0u;
    if (!Run(0x03u, 0x01u, 0x80u, 0x1234u, 1u)) return 1;
    ++checks;
    if (!Run(0x03u, 0x04u, 0x80u, 0x1234u, 0u)) return 1;
    ++checks;
    if (!Run(0x02u, 0x01u, 0x80u, 0x1234u, 0u)) return 1;
    ++checks;
    if (!Run(0x80u, 0x01u, 0x80u, 0x1234u, 0u)) return 1;
    ++checks;
    printf("battle popup queue-record checks: %u passed (source resolver, mode filter, record handoff)\n", checks);
    return 0;
}
