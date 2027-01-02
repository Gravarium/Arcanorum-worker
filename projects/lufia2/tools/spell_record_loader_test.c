#include "core/cpu_internal.h"
#include "lufia2/item.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    SPELL_ID = 0x7e0a0bu,
    SPELL_RECORD_PTR = 0x7e0a0du,
    SPELL_NAME = 0x7e0b77u,
    SPELL_POINTER_TABLE = 0x95fa5bu
};

typedef struct Bus { uint8_t *bytes; } Bus;

static uint32_t CanonicalAddress(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if ((bank < 0x40u || (bank >= 0x80u && bank <= 0xbfu)) &&
        offset < 0x2000u)
        return 0x7e0000u | offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[CanonicalAddress(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[CanonicalAddress(address)] = value;
}

static uint8_t RecordByte(uint8_t id, uint8_t offset) {
    return (uint8_t)(0x31u + (uint8_t)(id * 29u) + (uint8_t)(offset * 17u));
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned passed = 0u;
    for (unsigned id = 0u; id <= 0xffu; ++id) {
        const uint16_t record = (uint16_t)(0x8000u + id * 20u);
        const uint16_t relative = (uint16_t)(record - 0xfa5bu);
        const uint32_t pointer_entry = SPELL_POINTER_TABLE + 2u * id;
        Write(&bus, SPELL_ID, (uint8_t)id);
        Write(&bus, SPELL_ID + 1u, 0u);
        Write(&bus, pointer_entry, (uint8_t)relative);
        Write(&bus, pointer_entry + 1u, (uint8_t)(relative >> 8));
        for (uint8_t offset = 0u; offset < 19u; ++offset)
            Write(&bus, 0x950000u | (uint32_t)(record + offset),
                  RecordByte((uint8_t)id, offset));
        for (uint8_t offset = 0u; offset < 21u; ++offset)
            Write(&bus, SPELL_NAME + offset, 0xccu);

        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x81u;
        cpu.data_bank = 0x7eu;
        cpu.direct_page = 0u;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        cpu.index_is_8_bit = 0u;
        const Lufia2ExecutionResult result = Lufia2LoadSpellRecord(
            &memory, &cpu);

        int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
            result.pc == 0x81f445u &&
            bus.bytes[SPELL_RECORD_PTR] == (uint8_t)record &&
            bus.bytes[SPELL_RECORD_PTR + 1u] == (uint8_t)(record >> 8) &&
            bus.bytes[SPELL_NAME + 8u] == 0u &&
            bus.bytes[SPELL_NAME + 20u] == 0xccu &&
            cpu.program_bank == 0x81u && cpu.data_bank == 0x7eu &&
            cpu.direct_page == 0u && cpu.stack == 0x1ff0u &&
            cpu.accumulator_is_8_bit && !cpu.index_is_8_bit;
        for (uint8_t offset = 0u; offset < 8u; ++offset)
            ok &= bus.bytes[SPELL_NAME + offset] == RecordByte((uint8_t)id, offset);
        for (uint8_t offset = 0u; offset < 11u; ++offset)
            ok &= bus.bytes[SPELL_NAME + 9u + offset] ==
                RecordByte((uint8_t)id, (uint8_t)(offset + 8u));
        if (!ok) {
            fprintf(stderr,
                "spell record ID=$%02X failed: flow=%u pc=$%06X ptr=$%04X expected=$%04X DB=$%02X stack=$%04X\n",
                id, (unsigned)result.flow, (unsigned)result.pc,
                (unsigned)(bus.bytes[SPELL_RECORD_PTR] |
                    ((uint16_t)bus.bytes[SPELL_RECORD_PTR + 1u] << 8)),
                record, cpu.data_bank, cpu.stack);
            free(bus.bytes);
            return 1;
        }
        ++passed;
    }
    free(bus.bytes);
    printf("spell record loader checks: %u IDs passed (256 pointer entries, 19 copied bytes + terminator, CPU/DB/stack restore)\n",
           passed);
    return passed == 256u ? 0 : 1;
}
