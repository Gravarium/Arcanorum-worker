#include "core/cpu_internal.h"
#include "field/event_script_internal.h"
#include "lufia2/field.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24, RECORD_BASE = 0x7e099eu,
       RECORD_BANK = 0x7e09a0u, TEXT_POINTER = 0x7e09b7u,
       TEXT_BANK = 0x7e09b9u, TEXT_STATE = 0x7e099bu,
       TEXT_CALLER_BANK = 0x7e1254u, TEXT_RETURN_BANK = 0x7e1259u,
       WINDOW_TILE_BASE = 0x7e1255u, SPEAKER_ACTOR = 0x7e09abu,
       SPEAKER_REQUEST = 0x7e09acu, EVENT_REQUEST = 0x7e120au,
       FIELD_FLAGS = 0x7fd0c1u, PRINT_COUNTDOWN = 0x7fd0ffu,
       ACTOR_FLAGS = 0x7e0622u, SCENE_BANK = 0x87u,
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

static int Run(uint8_t requested_key, uint8_t stored_key,
               uint16_t expected_pointer) {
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

    Put16(&bus, RECORD_BASE, 0x8000u);
    Put8(&bus, RECORD_BANK, SCENE_BANK);
    Put16(&bus, ((uint32_t)SCENE_BANK << 16u) + GROUP_POINTER, 0x0020u);
    Put16(&bus, ((uint32_t)SCENE_BANK << 16u) + LIST_POINTER, 0x0040u);
    Put8(&bus, ((uint32_t)SCENE_BANK << 16u) + LIST_BASE, stored_key);
    Put16(&bus, ((uint32_t)SCENE_BANK << 16u) + LIST_BASE + 1u, 0x0060u);
    Put8(&bus, ((uint32_t)SCENE_BANK << 16u) + LIST_BASE + 3u, 0xffu);
    for (unsigned slot = 0u; slot < 40u; ++slot)
        Put8(&bus, ACTOR_FLAGS + slot, (uint8_t)(0x80u | (slot & 0x0eu)));
    Put8(&bus, FIELD_FLAGS, 0x10u);
    Put8(&bus, PRINT_COUNTDOWN, 0x55u);
    cpu.accumulator = requested_key;
    cpu.x = 4u;
    cpu.stack = 0x1ff0u;
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x00u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    const Lufia2ExecutionResult result = Lufia2FieldBeginEventControl(&memory, &cpu);
    int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x83b746u &&
             Read(&bus, EVENT_REQUEST) == requested_key &&
             Read(&bus, TEXT_POINTER) == (uint8_t)expected_pointer &&
             Read(&bus, TEXT_POINTER + 1u) == (uint8_t)(expected_pointer >> 8u) &&
             Read(&bus, TEXT_BANK) == SCENE_BANK && Read(&bus, TEXT_STATE) == 0x80u &&
             Read(&bus, TEXT_CALLER_BANK) == 0u && Read(&bus, TEXT_RETURN_BANK) == 0u &&
             Read(&bus, WINDOW_TILE_BASE) == 0u && Read(&bus, WINDOW_TILE_BASE + 1u) == 0u &&
             Read(&bus, SPEAKER_ACTOR) == 0xffu && Read(&bus, SPEAKER_REQUEST) == 0xffu &&
             Read(&bus, FIELD_FLAGS) == 0xffu && Read(&bus, PRINT_COUNTDOWN) == 0u &&
             cpu.stack == 0x1ff0u && cpu.program_bank == 0x83u && cpu.data_bank == 0x00u &&
             cpu.x == 0x28u;
    for (unsigned slot = 0u; slot < 40u; ++slot) {
        const uint8_t expected = (slot == 0u || slot >= 5u) ?
            (uint8_t)(0x81u | (slot & 0x0eu)) :
            (uint8_t)(0x80u | (slot & 0x0eu));
        if (Read(&bus, ACTOR_FLAGS + slot) != expected) ok = 0;
    }
    if (!ok) {
        fprintf(stderr, "event-control integration key=%02x row=%02x flow=%d pc=%06x pointer=%04x bank=%02x state=%02x flags=%02x stack=%04x PB=%02x DB=%02x X=%04x\n",
                requested_key, stored_key, (int)result.flow, (unsigned)result.pc,
                (uint16_t)(Read(&bus, TEXT_POINTER) |
                           ((uint16_t)Read(&bus, TEXT_POINTER + 1u) << 8u)),
                Read(&bus, TEXT_BANK), Read(&bus, TEXT_STATE), Read(&bus, FIELD_FLAGS),
                cpu.stack, cpu.program_bank, cpu.data_bank, cpu.x);
        fprintf(stderr, "caller=%02x return=%02x tile=%02x/%02x speakers=%02x/%02x countdown=%02x\n",
                Read(&bus, TEXT_CALLER_BANK), Read(&bus, TEXT_RETURN_BANK),
                Read(&bus, WINDOW_TILE_BASE), Read(&bus, WINDOW_TILE_BASE + 1u),
                Read(&bus, SPEAKER_ACTOR), Read(&bus, SPEAKER_REQUEST),
                Read(&bus, PRINT_COUNTDOWN));
        for (unsigned slot = 0u; slot < 40u; ++slot) {
            const uint8_t expected = (slot == 0u || slot >= 5u) ?
                (uint8_t)(0x81u | (slot & 0x0eu)) :
                (uint8_t)(0x80u | (slot & 0x0eu));
            if (Read(&bus, ACTOR_FLAGS + slot) != expected)
                fprintf(stderr, "actor slot %u got=%02x expected=%02x\n", slot,
                        Read(&bus, ACTOR_FLAGS + slot), expected);
        }
    }
    free(bus.bytes);
    return ok;
}

static int RunOpcode(uint8_t requested_key) {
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

    Put16(&bus, RECORD_BASE, 0x8000u);
    Put8(&bus, RECORD_BANK, SCENE_BANK);
    Put16(&bus, ((uint32_t)SCENE_BANK << 16u) + GROUP_POINTER, 0x0020u);
    Put16(&bus, ((uint32_t)SCENE_BANK << 16u) + LIST_POINTER, 0x0040u);
    Put8(&bus, ((uint32_t)SCENE_BANK << 16u) + LIST_BASE, requested_key);
    Put16(&bus, ((uint32_t)SCENE_BANK << 16u) + LIST_BASE + 1u, 0x0060u);
    Put8(&bus, ((uint32_t)SCENE_BANK << 16u) + LIST_BASE + 3u, 0xffu);
    Put8(&bus, 0x859000u, requested_key);
    for (unsigned slot = 0u; slot < 40u; ++slot)
        Put8(&bus, ACTOR_FLAGS + slot, (uint8_t)(0x80u | (slot & 0x0eu)));

    cpu.accumulator = 0u;
    cpu.y = 0x9000u;
    cpu.stack = 0x1ff0u;
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x85u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    uint32_t handoff = 0u;
    const unsigned flow = Lufia2EventControlOpcode(
        &memory, &cpu, EVENT_OP_BEGIN_SCENE_CONTROL, &handoff);
    const int ok = flow == EVENT_OPCODE_NEXT && handoff == 0u &&
        Read(&bus, EVENT_REQUEST) == requested_key &&
        Read(&bus, TEXT_POINTER) == 0x60u &&
        Read(&bus, TEXT_POINTER + 1u) == 0x80u &&
        Read(&bus, TEXT_BANK) == SCENE_BANK &&
        Read(&bus, TEXT_STATE) == 0x80u && cpu.y == 0x9001u &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x80u &&
        cpu.data_bank == 0x85u;
    if (!ok) fprintf(stderr,
        "scene-control opcode key=$%02X: route=%u next=%u handoff=$%06X request=$%02X text=$%02X%02X bank=$%02X state=$%02X Y=$%04X S=$%04X PB/DB=$%02X/$%02X A8/X8=%u/%u checks=%u%u%u%u%u%u%u%u%u%u%u\n",
        requested_key, flow, EVENT_OPCODE_NEXT, handoff, Read(&bus, EVENT_REQUEST),
        Read(&bus, TEXT_POINTER + 1u), Read(&bus, TEXT_POINTER),
        Read(&bus, TEXT_BANK), Read(&bus, TEXT_STATE), cpu.y, cpu.stack,
        cpu.program_bank, cpu.data_bank, cpu.accumulator_is_8_bit,
        cpu.index_is_8_bit, flow == EVENT_OPCODE_NEXT, handoff == 0u,
        Read(&bus, EVENT_REQUEST) == requested_key,
        Read(&bus, TEXT_POINTER) == 0x60u,
        Read(&bus, TEXT_POINTER + 1u) == 0x80u,
        Read(&bus, TEXT_BANK) == SCENE_BANK,
        Read(&bus, TEXT_STATE) == 0x80u, cpu.y == 0x9001u,
        cpu.stack == 0x1ff0u, cpu.program_bank == 0x80u,
        cpu.data_bank == 0x85u);
    free(bus.bytes);
    return ok;
}

int main(void) {
    if (!Run(0x2au, 0x2au, 0x8060u)) return 1;
    if (!Run(0x31u, 0x2au, 0xffffu)) return 1;
    if (!RunOpcode(0x2au)) return 1;
    puts("event-control scene integration checks: 3 passed (text-pointer install, sentinel handoff, $BB operand route, state preparation)");
    return 0;
}
