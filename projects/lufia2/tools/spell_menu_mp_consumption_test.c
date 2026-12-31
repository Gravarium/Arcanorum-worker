#include "core/cpu_internal.h"
#include "lufia2/item.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, MEMBER_BASE = 0x2400u };

typedef struct Bus {
    uint8_t *bytes;
} Bus;

typedef struct MemberChild {
    const Lufia2Memory *memory;
    uint8_t calls;
    uint8_t malformed;
} MemberChild;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static int Check(int condition, const char *label) {
    if (condition) return 1;
    fprintf(stderr, "FAIL %s\n", label);
    return 0;
}

static uint8_t SelectMember(void *context, Lufia2CpuState *cpu,
                            uint32_t target, uint32_t site, uint8_t frame_size) {
    MemberChild *child = context;
    ++child->calls;
    if (target != 0x81faf5u || site != 0x81f3c7u || frame_size != 2u) {
        child->malformed = 1u;
        return 0u;
    }
    cpu->x = MEMBER_BASE;
    SimulateRtsFrame(child->memory, cpu);
    return 1u;
}

static int RunCase(const Lufia2Memory *memory, Bus *bus,
                   uint16_t mp, uint8_t cost, uint16_t expected,
                   const char *label) {
    Write(bus, 0x7e0000u + WRAM_MENU_SPELL_MP_COST, cost);
    Write(bus, 0x7e0000u + WRAM_MENU_SPELL_MP_COST + 1u, 0xffu);
    Write(bus, 0x7e0000u + WRAM_MENU_SPELL_LIST_ID, 0x2au);
    Write(bus, 0x7e0000u + MEMBER_BASE + 0x13u, (uint8_t)mp);
    Write(bus, 0x7e0000u + MEMBER_BASE + 0x14u, (uint8_t)(mp >> 8));

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = 0xabcdu;
    cpu.x = 0x1357u;
    cpu.y = 0x2468u;
    cpu.accumulator_is_8_bit = 1u;

    MemberChild child = {.memory = memory};
    const Lufia2ExecutionResult result = Lufia2ConsumeMenuSpellMp(
        memory, &cpu, SelectMember, &child);
    const uint16_t actual = Read(bus, 0x7e0000u + MEMBER_BASE + 0x13u) |
        ((uint16_t)Read(bus, 0x7e0000u + MEMBER_BASE + 0x14u) << 8);
    const int okay = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x81f3e3u && actual == expected && child.calls == 1u &&
        !child.malformed && cpu.stack == 0x1ff0u && cpu.data_bank == 0x7eu &&
        cpu.program_bank == 0x81u && cpu.accumulator == 0xabcdu &&
        cpu.x == 0x1357u && cpu.y == 0x2468u &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit;
    if (!okay)
        fprintf(stderr, "%s: flow=%u pc=$%06X MP=$%04X calls=%u stack=$%04X\n",
                label, (unsigned)result.flow, result.pc, actual,
                child.calls, cpu.stack);
    return Check(okay, label);
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    int failures = 0;
    unsigned checks = 0;

    failures |= !RunCase(&memory, &bus, 50u, 17u, 33u,
                         "spell MP subtracts byte cost from selected member");
    ++checks;
    failures |= !RunCase(&memory, &bus, 0u, 1u, 0xffffu,
                         "spell MP arithmetic wraps on underflow without local clamp");
    ++checks;

    Lufia2CpuState invalid = {0};
    invalid.program_bank = 0x81u;
    invalid.data_bank = 0x7eu;
    invalid.stack = 0x1ff0u;
    invalid.accumulator_is_8_bit = 1u;
    invalid.index_is_8_bit = 1u;
    Write(&bus, 0x7e0000u + MEMBER_BASE + 0x13u, 0x44u);
    Write(&bus, 0x7e0000u + WRAM_MENU_SPELL_MP_COST, 9u);
    MemberChild unused_child = {.memory = &memory};
    const Lufia2ExecutionResult invalid_result = Lufia2ConsumeMenuSpellMp(
        &memory, &invalid, SelectMember, &unused_child);
    failures |= !Check(invalid_result.flow == LUFIA2_EXECUTION_BOUNDARY &&
        invalid_result.pc == 0x81f3bcu && unused_child.calls == 0u &&
        Read(&bus, 0x7e0000u + MEMBER_BASE + 0x13u) == 0x44u,
        "invalid index width hands off before changing member MP");
    ++checks;

    free(bus.bytes);
    if (failures) {
        fprintf(stderr, "spell menu MP consumption checks: %u completed with failures\n",
                checks);
        return 1;
    }
    printf("spell menu MP consumption checks: %u passed\n", checks);
    return 0;
}
