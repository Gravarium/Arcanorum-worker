#include "core/cpu_internal.h"
#include "lufia2/item.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    ITEM_ID = 0x000a06u,
    ITEM_RECORD_PTR = 0x000a09u,
    ITEM_NAME = 0x000b77u,
    ITEM_FIELDS = 0x000b84u,
    ITEM_POINTER_TABLE = 0x96cf69u,
    ITEM_NAME_TABLE = 0x9ec7e8u
};

typedef struct Bus { uint8_t *bytes; } Bus;

static uint32_t CanonicalAddress(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if ((bank < 0x40u || (bank >= 0x80u && bank <= 0xbfu)) &&
        offset < 0x2000u)
        return offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[CanonicalAddress(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[CanonicalAddress(address)] = value;
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8));
}

static uint16_t Read16(Bus *bus, uint32_t address) {
    return (uint16_t)(Read(bus, address) |
        ((uint16_t)Read(bus, address + 1u) << 8));
}

static uint8_t NameByte(uint16_t id, uint8_t offset) {
    return (uint8_t)('A' + ((id + offset) % 26u));
}

static uint8_t RecordByte(uint16_t id, uint8_t offset) {
    return (uint8_t)(0x21u + (uint8_t)(id * 13u) + (uint8_t)(offset * 19u));
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned passed = 0u;
    for (uint16_t id = 0u; id < 512u; ++id) {
        const uint16_t record = (uint16_t)(0x8000u + id * 16u);
        const uint16_t relative = (uint16_t)(record - 0xcf69u);
        const uint32_t pointer_entry = ITEM_POINTER_TABLE + 2u * id;
        const uint32_t name_entry = ITEM_NAME_TABLE + 12u * id;
        Write16(&bus, ITEM_ID, id);
        Write16(&bus, pointer_entry, relative);
        for (uint8_t offset = 0u; offset < 12u; ++offset)
            Write(&bus, name_entry + offset,
                offset < 8u ? NameByte(id, offset) : 0x20u);
        for (uint8_t offset = 0u; offset < 9u; ++offset)
            Write(&bus, 0x960000u | (uint32_t)(record + offset),
                  RecordByte(id, offset));
        for (uint8_t offset = 9u; offset < 13u; ++offset)
            Write(&bus, 0x960000u | (uint32_t)(record + offset), 0u);

        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x81u;
        cpu.data_bank = 0u;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        cpu.index_is_8_bit = 0u;
        const Lufia2ExecutionResult result = Lufia2LoadItemRecord(
            &memory, &cpu);
        int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
            result.pc == 0x81f290u && Read16(&bus, ITEM_RECORD_PTR) == record &&
            cpu.program_bank == 0x81u && cpu.data_bank == 0u &&
            cpu.direct_page == 0u && cpu.stack == 0x1ff0u &&
            cpu.accumulator_is_8_bit && !cpu.index_is_8_bit;
        for (uint8_t offset = 0u; offset < 9u; ++offset)
            ok &= Read(&bus, ITEM_FIELDS + offset) == RecordByte(id, offset);
        for (uint8_t offset = 0u; offset < 8u; ++offset)
            ok &= Read(&bus, ITEM_NAME + offset) == NameByte(id, offset);
        for (uint8_t offset = 8u; offset <= 12u; ++offset)
            ok &= Read(&bus, ITEM_NAME + offset) == 0u;
        if (!ok) {
            fprintf(stderr,
                "item record ID=$%03X failed: flow=%u pc=$%06X ptr=$%04X expected=$%04X DB=$%02X stack=$%04X\n",
                id, (unsigned)result.flow, (unsigned)result.pc,
                Read16(&bus, ITEM_RECORD_PTR), record, cpu.data_bank, cpu.stack);
            free(bus.bytes);
            return 1;
        }
        ++passed;
    }
    free(bus.bytes);
    printf("item record ID sweep: %u IDs passed (9 direct bytes, optional fields, 12-byte name trimming, CPU/DB/stack restore)\n",
           passed);
    return passed == 512u ? 0 : 1;
}
