#include "core/cpu_internal.h"
#include "lufia2/field.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1u << 24, RECORD_BASE = 0x7e099eu,
       RECORD_BANK = 0x7e09a0u, SCRIPT_BANK = 0x7e09b9u,
       CURSOR_STATE = 0x7e09b8u, SCENE_BANK = 0x87u,
       SCENE_BASE = 0x8000u, GROUP_OFFSET = 4u,
       GROUP_POINTER = 0x8004u, LIST_POINTER = 0x8020u,
       LIST_BASE = 0x8040u };

typedef struct Bus { uint8_t *bytes; } Bus;

static uint32_t Canonical(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16u);
    const uint16_t offset = (uint16_t)address;
    if ((bank < 0x40u || (bank >= 0x80u && bank <= 0xbfu)) && offset < 0x2000u)
        return 0x7e0000u | offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[Canonical(address)] = value;
}

static void Put8(Bus *bus, uint32_t address, uint8_t value) {
    bus->bytes[Canonical(address)] = value;
}

static void Put16(Bus *bus, uint32_t address, uint16_t value) {
    Put8(bus, address, (uint8_t)value);
    Put8(bus, address + 1u, (uint8_t)(value >> 8u));
}

static int Run(const uint8_t *keys, const uint16_t *offsets, size_t count,
               uint8_t wanted, uint16_t expected_y, uint8_t expected_carry) {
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
    Put16(&bus, RECORD_BASE, SCENE_BASE);
    Put8(&bus, RECORD_BANK, SCENE_BANK);
    Put16(&bus, (uint32_t)SCENE_BANK << 16u | GROUP_POINTER,
          (uint16_t)(LIST_POINTER - SCENE_BASE));
    Put16(&bus, (uint32_t)SCENE_BANK << 16u | LIST_POINTER,
          (uint16_t)(LIST_BASE - SCENE_BASE));
    for (size_t i = 0; i < count; ++i) {
        const uint32_t row = ((uint32_t)SCENE_BANK << 16u) + LIST_BASE + (uint32_t)i * 3u;
        Put8(&bus, row, keys[i]);
        Put16(&bus, row + 1u, offsets[i]);
    }
    Put8(&bus, ((uint32_t)SCENE_BANK << 16u) + LIST_BASE + (uint32_t)count * 3u, 0xffu);
    cpu.accumulator = wanted;
    cpu.x = GROUP_OFFSET;
    cpu.stack = 0x1ff0u;
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x00u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    const Lufia2ExecutionResult result = Lufia2SceneScriptFindRecord(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
                   result.pc == 0x80c194u && cpu.y == expected_y &&
                   cpu.carry == expected_carry && cpu.stack == 0x1ff0u &&
                   cpu.program_bank == 0x80u && cpu.data_bank == 0x00u &&
                   cpu.accumulator_is_8_bit && !cpu.index_is_8_bit &&
                   Read(&bus, SCRIPT_BANK) == SCENE_BANK &&
                   Read(&bus, CURSOR_STATE) == 0x00u;
    if (!ok) {
        fprintf(stderr, "scene record lookup key=%02x returned flow=%d pc=%06x Y=%04x carry=%u stack=%04x PB=%02x DB=%02x script-bank=%02x cursor=%04x\n",
                wanted, (int)result.flow, (unsigned)result.pc, cpu.y, cpu.carry,
                cpu.stack, cpu.program_bank, cpu.data_bank,
                Read(&bus, SCRIPT_BANK),
                (uint16_t)(Read(&bus, CURSOR_STATE) |
                           ((uint16_t)Read(&bus, CURSOR_STATE + 1u) << 8u)));
    }
    free(bus.bytes);
    return ok;
}

static int RunOperandBankWrap(void) {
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
    Put16(&bus, RECORD_BASE, SCENE_BASE);
    Put8(&bus, RECORD_BANK, SCENE_BANK);
    Put16(&bus, (uint32_t)SCENE_BANK << 16u | GROUP_POINTER, 0x7ffcu);
    Put8(&bus, (uint32_t)SCENE_BANK << 16u | 0xfffcu, 0x11u);
    Put16(&bus, (uint32_t)SCENE_BANK << 16u | 0xfffdu, 0u);
    Put8(&bus, (uint32_t)SCENE_BANK << 16u | 0xffffu, 0x22u);
    Put16(&bus, 0x888000u, 0x0040u);
    cpu.accumulator = 0x22u;
    cpu.x = GROUP_OFFSET;
    cpu.stack = 0x1ff0u;
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult result = Lufia2SceneScriptFindRecord(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
                   result.pc == 0x80c194u && cpu.y == 0x8040u && !cpu.carry &&
                   cpu.stack == 0x1ff0u && cpu.program_bank == 0x80u &&
                   cpu.data_bank == 0u && Read(&bus, SCRIPT_BANK) == SCENE_BANK;
    if (!ok)
        fprintf(stderr, "scene record operand-wrap lookup returned flow=%d pc=%06x Y=%04x carry=%u PB=%02x DB=%02x script-bank=%02x\n",
                (int)result.flow, (unsigned)result.pc, cpu.y, cpu.carry,
                cpu.program_bank, cpu.data_bank, Read(&bus, SCRIPT_BANK));
    free(bus.bytes);
    return ok;
}

int main(void) {
    static const uint8_t keys[] = {0x12u, 0x34u};
    static const uint16_t offsets[] = {0x0060u, 0x0080u};
    if (!Run(keys, offsets, 2u, 0x12u, 0x8060u, 0u)) return 1;
    if (!Run(keys, offsets, 2u, 0x34u, 0x8080u, 0u)) return 1;
    if (!Run(keys, offsets, 2u, 0x56u, 0xffffu, 1u)) return 1;
    if (!RunOperandBankWrap()) return 1;
    puts("scene record find checks: 4 passed (first/second keyed target, sentinel miss, $FFFF operand-bank wrap, CPU and bank state)");
    return 0;
}
