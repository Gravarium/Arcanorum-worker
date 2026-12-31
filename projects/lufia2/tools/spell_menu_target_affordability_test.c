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

typedef struct SpellChild {
    const Lufia2Memory *memory;
    uint8_t calls;
    uint8_t expected_calls;
    uint8_t final_target_carry;
    uint8_t malformed;
} SpellChild;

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

static uint8_t SelectSpellData(void *context, Lufia2CpuState *cpu,
                               uint32_t target, uint32_t site,
                               uint8_t frame_size) {
    static const uint32_t targets[] = {
        0x85ccceu, 0x81f414u, 0x81faf5u,
        0x81fac9u, 0x85cd8cu, 0x85d711u
    };
    static const uint32_t sites[] = {
        0x81f354u, 0x81f35cu, 0x81f36cu,
        0x81f39cu, 0x81f3a0u, 0x81f3a4u
    };
    static const uint8_t frames[] = {3u, 3u, 2u, 3u, 3u, 3u};
    SpellChild *child = context;
    const unsigned index = child->calls++;
    if (index >= child->expected_calls || index >= 6u ||
        target != targets[index] || site != sites[index] ||
        frame_size != frames[index]) {
        child->malformed = 1u;
        return 0u;
    }
    cpu->accumulator_is_8_bit = (uint8_t)(index != 0u);
    if (index == 2u) cpu->x = MEMBER_BASE;
    if (index == 5u) cpu->carry = child->final_target_carry;
    if (frame_size == 2u)
        SimulateRtsFrame(child->memory, cpu);
    else
        SimulateRtlFrame(child->memory, cpu);
    return 1u;
}

static int RunCase(const Lufia2Memory *memory, Bus *bus,
                   uint16_t mp, uint8_t cost, uint8_t expected_calls,
                   uint8_t final_target_carry, uint8_t expected_carry,
                   uint8_t expected_a_low,
                   const char *label) {
    Write(bus, 0x7e0000u + WRAM_RECORD_BUFFER + 0x0du, cost);
    Write(bus, 0x7e0000u + WRAM_MENU_SPELL_LIST_ID, 0x21u);
    Write(bus, 0x7e0000u + WRAM_MENU_SPELL_MP_COST, 0x00u);
    Write(bus, 0x7e0000u + WRAM_MENU_EFFECT_TARGET_MASK, 0x05u);
    Write(bus, 0x7e0000u + WRAM_SPELL_RECORD_POINTER, 0x78u);
    Write(bus, 0x7e0000u + WRAM_SPELL_RECORD_POINTER + 1u, 0x56u);
    Write(bus, 0x7e0000u + MEMBER_BASE + 0x13u, (uint8_t)mp);
    Write(bus, 0x7e0000u + MEMBER_BASE + 0x14u, (uint8_t)(mp >> 8));
    Write(bus, 0x7e0000u + WRAM_BATTLE_ACTION_TARGET_REQUEST, 0xaau);
    Write(bus, WRAM_BATTLE_ACTION_WORK + 2u, 0xbbu);

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = 0xabcdu;
    cpu.x = 0x1357u;
    cpu.y = 0x2468u;
    cpu.accumulator_is_8_bit = 1u;
    SpellChild child = {
        .memory = memory,
        .expected_calls = expected_calls,
        .final_target_carry = final_target_carry
    };
    const Lufia2ExecutionResult result = Lufia2CheckMenuSpellTargets(
        memory, &cpu, SelectSpellData, &child);
    const int okay = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x81f3bbu && child.calls == expected_calls &&
        !child.malformed && cpu.carry == expected_carry &&
        (cpu.accumulator & 0xff00u) == 0xab00u &&
        (uint8_t)cpu.accumulator == expected_a_low && cpu.x == 0x1357u &&
        cpu.y == 0x2468u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x81u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit;
    if (!okay)
        fprintf(stderr, "%s: flow=%u pc=$%06X carry=%u A=$%04X X=$%04X Y=$%04X S=$%04X calls=%u malformed=%u req=$%02X action=$%02X result=$%02X\n",
                label, (unsigned)result.flow, result.pc, cpu.carry,
                cpu.accumulator, cpu.x, cpu.y, cpu.stack, child.calls,
                child.malformed,
                Read(bus, 0x7e0000u + WRAM_BATTLE_ACTION_TARGET_REQUEST),
                Read(bus, WRAM_BATTLE_ACTION_WORK + 2u),
                Read(bus, 0x000054u));
    return Check(okay, label);
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    int failures = 0;
    unsigned checks = 0;

    failures |= !RunCase(&memory, &bus, 4u, 5u, 3u, 0u, 1u, 0u,
        "less MP than cost rejects before target processing");
    ++checks;
    failures |= !Check(Read(&bus, 0x7e0000u + WRAM_BATTLE_ACTION_TARGET_REQUEST) ==
        0xaau, "insufficient MP preserves the prior target request");
    ++checks;

    failures |= !RunCase(&memory, &bus, 5u, 5u, 6u, 1u, 0u, 1u,
        "exact MP cost proceeds through target validation");
    ++checks;
    failures |= !Check(Read(&bus, 0x7e0000u + WRAM_BATTLE_ACTION_TARGET_REQUEST) ==
        0x05u && Read(&bus, WRAM_BATTLE_ACTION_WORK + 2u) == 0x05u,
        "affordable target path stages the selected target mask");
    ++checks;

    free(bus.bytes);
    if (failures) {
        fprintf(stderr, "spell target affordability checks: %u completed with failures\n",
                checks);
        return 1;
    }
    printf("spell target affordability checks: %u passed\n", checks);
    return 0;
}
