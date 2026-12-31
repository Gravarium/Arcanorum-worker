#include "core/cpu_internal.h"
#include "lufia2/item.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24, RECORD_POINTER = 0x7e0a09u,
       ITEM_ID = 0x7e0a06u, TARGET_MASK = 0x7e0a04u,
       TARGET_REQUEST = 0x7e0a5du, ACTION_TARGET = 0x7ff450u,
       MESSAGE_POINTER = 0x7e0a42u, MESSAGE_BANK = 0x7e0a44u,
       RECORD_SCRIPT = 0x7e0b8du };

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    uint32_t targets[5];
    uint32_t sites[5];
    unsigned calls;
    uint8_t final_carry;
    uint8_t malformed;
    uint16_t script_y;
} ChildState;

static const uint32_t expected_targets[5] = {
    0x85ccceu, 0x81f1c5u, 0x81fac9u, 0x85cd8cu, 0x85d711u
};
static const uint32_t expected_sites[5] = {
    0x81eff6u, 0x81effau, 0x81f011u, 0x81f015u, 0x81f019u
};

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static uint16_t Read16(Bus *bus, uint32_t address) {
    return (uint16_t)(Read(bus, address) | ((uint16_t)Read(bus, address + 1u) << 8u));
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8u));
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *child = context;
    const unsigned index = child->calls++;
    if (index >= 5u || target != expected_targets[index] ||
        site != expected_sites[index] || frame_size != 3u) {
        child->malformed = 1u;
        return 0u;
    }
    cpu->accumulator_is_8_bit = (uint8_t)(index >= 2u);
    cpu->index_is_8_bit = 0u;
    if (index == 2u)
        child->script_y = cpu->y;
    if (index == 4u)
        cpu->carry = child->final_carry;
    SimulateRtlFrame(child->memory, cpu);
    return 1u;
}

static int Run(uint8_t target_result, uint8_t expected_carry,
               uint8_t expected_a, const char *label) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Write16(&bus, ITEM_ID, 0x0123u);
    Write16(&bus, RECORD_POINTER, 0x4567u);
    Write16(&bus, RECORD_SCRIPT, 0x9abcu);
    Write(&bus, TARGET_MASK, 0x05u);
    Write(&bus, TARGET_REQUEST, 0xaau);
    Write(&bus, ACTION_TARGET, 0xbbu);

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = 0xa55au;
    cpu.x = 0x3210u;
    cpu.y = 0x7654u;
    cpu.accumulator_is_8_bit = 1u;
    ChildState child = {.memory = &memory, .final_carry = target_result};

    const Lufia2ExecutionResult result = Lufia2CheckMenuItemTargets(
        &memory, &cpu, Child, &child);
    const int okay = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x81f033u && child.calls == 5u && !child.malformed &&
        child.script_y == 0x9abcu && cpu.carry == expected_carry &&
        (uint8_t)cpu.accumulator == expected_a &&
        cpu.x == 0x3210u && cpu.y == 0x7654u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x81u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit &&
        Read16(&bus, ITEM_ID) == 0x0123u &&
        Read16(&bus, MESSAGE_POINTER) == 0x4567u &&
        Read(&bus, MESSAGE_BANK) == 0x96u &&
        Read(&bus, TARGET_REQUEST) == 0x05u &&
        Read(&bus, ACTION_TARGET) == 0x05u && Read(&bus, 0x0054u) == target_result;
    if (!okay) {
        fprintf(stderr, "%s flow=%u pc=%06x carry=%u A=%04x X=%04x Y=%04x S=%04x calls=%u malformed=%u script=%04x target=%02x request=%02x\n",
                label, (unsigned)result.flow, (unsigned)result.pc, cpu.carry,
                cpu.accumulator, cpu.x, cpu.y, cpu.stack, child.calls,
                child.malformed, child.script_y, Read(&bus, ACTION_TARGET),
                Read(&bus, TARGET_REQUEST));
        fprintf(stderr, "item=%04x ptr=%04x name=%04x bank=%02x result=%02x\n",
                Read16(&bus, ITEM_ID), Read16(&bus, RECORD_POINTER),
                Read16(&bus, MESSAGE_POINTER), Read(&bus, MESSAGE_BANK),
                Read(&bus, 0x0054u));
    }
    free(bus.bytes);
    return okay;
}

int main(void) {
    if (!Run(0u, 1u, 0u, "no eligible target")) return 1;
    if (!Run(1u, 0u, 1u, "eligible target")) return 1;
    puts("menu item target checks: 2 passed (five-child sequence, mask staging, target result/carry, CPU restoration)");
    return 0;
}
