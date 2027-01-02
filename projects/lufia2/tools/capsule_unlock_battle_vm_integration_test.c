#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include "lufia2/party.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, SCRIPT = 0x968000u, HANDLERS = 0x85b483u };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    unsigned calls;
    uint8_t record_has_ability;
    uint8_t bad;
} ChildState;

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

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8));
}

static uint16_t Read16(Bus *bus, uint32_t address) {
    return (uint16_t)(Read(bus, address) |
        ((uint16_t)Read(bus, address + 1u) << 8));
}

static uint8_t AbilityChild(void *context, Lufia2CpuState *cpu,
                            uint32_t target, uint32_t site,
                            uint8_t frame_size) {
    ChildState *child = context;
    static const uint32_t targets[] = {
        0x82ccfeu, 0x82c4a2u, 0x82c38bu, 0x82c4a2u
    };
    static const uint32_t sites[] = {
        0x82cd45u, 0x82cd48u, 0x82cd56u, 0x82cd6eu
    };
    if (child->calls >= 4u || frame_size != 2u ||
        target != targets[child->calls] || site != sites[child->calls]) {
        child->bad = 1u;
        return 0u;
    }
    ++child->calls;
    Lufia2ExecutionResult result;
    switch (target) {
    case 0x82ccfeu:
        result = Lufia2CapsuleBuildAbilityMask(child->memory, cpu);
        break;
    case 0x82c4a2u:
        result = Lufia2CapsuleSelectAbilityFlags(child->memory, cpu);
        break;
    case 0x82c38bu:
        result = Lufia2CapsuleResolveRecord(child->memory, cpu, NULL, NULL);
        break;
    default:
        child->bad = 1u;
        return 0u;
    }
    if (result.flow != LUFIA2_EXECUTION_RETURNED) child->bad = 1u;
    SimulateRtsFrame(child->memory, cpu);
    return child->bad ? 0u : 1u;
}

static int RunCase(uint8_t record_has_ability, int should_jump) {
    enum { CAPSULE_ID = 2u, FORM = 2u, ABILITY_ID = 3u };
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const uint16_t record_offset = 0x1000u;
    const uint16_t record_pointer = (uint16_t)(0xdcb8u + record_offset);
    const uint32_t record_table_entry = 0x97dcb8u +
        2u * (5u * CAPSULE_ID + FORM - 1u);
    const uint32_t ability_record_byte = 0x970000u + record_pointer +
        18u + ABILITY_ID;
    Write(&bus, 0x7e11a3u, CAPSULE_ID);
    Write(&bus, 0x7e11a4u, FORM);
    Write16(&bus, 0x8ed8c3u + 2u * ABILITY_ID, 1u);
    Write16(&bus, record_table_entry, record_offset);
    Write(&bus, ability_record_byte, record_has_ability);

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x82u;
    cpu.data_bank = 0u;
    cpu.direct_page = 0u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    ChildState child = {&memory, 0u, record_has_ability, 0u};
    cpu.accumulator = ABILITY_ID;
    const Lufia2ExecutionResult unlock = Lufia2CapsuleUnlockAbility(
        &memory, &cpu, AbilityChild, &child);
    const uint16_t flags = Read16(&bus, 0x7e11ceu);
    const uint8_t expected_calls = record_has_ability ? 4u : 3u;
    int ok = unlock.flow == LUFIA2_EXECUTION_RETURNED && !child.bad &&
        child.calls == expected_calls && cpu.carry == !record_has_ability &&
        flags == (record_has_ability ? 0x0008u : 0u) &&
        Read16(&bus, 0x7e09c4u) == record_pointer &&
        cpu.program_bank == 0x82u && cpu.data_bank == 0u &&
        cpu.stack == 0x1ff0u && cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit;
    if (!ok) {
        fprintf(stderr,
            "capsule unlock failed: available=%u flow=%u calls=%u flags=$%04X carry=%u bad=%u ptr=$%04X exp=$%04X PBR/DB=$%02X/$%02X stack=$%04X widths=%u/%u\n",
            record_has_ability, unlock.flow, child.calls, flags,
            cpu.carry, child.bad, Read16(&bus, 0x7e09c4u), record_pointer,
            cpu.program_bank, cpu.data_bank, cpu.stack,
            cpu.accumulator_is_8_bit, cpu.index_is_8_bit);
        free(bus.bytes);
        return 0;
    }

    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    Write16(&bus, 0x0000bbu, 0x8000u);
    Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u);
    Write(&bus, 0x7e0a44u, 0x96u);
    Write16(&bus, HANDLERS, 0xb473u);
    Write16(&bus, HANDLERS + 2u * 0x3fu, 0xb652u);
    Write(&bus, SCRIPT, 0x3fu);
    Write(&bus, SCRIPT + 1u, 1u); /* learned bit zero */
    Write16(&bus, SCRIPT + 2u, 0x0010u);
    Write(&bus, SCRIPT + 4u, 0x00u);
    Write(&bus, SCRIPT + 0x10u, 0x00u);
    const Lufia2ExecutionResult battle = Lufia2BattleScriptWithChildren(
        &memory, &cpu, NULL, NULL);
    const uint16_t expected_cursor = should_jump ? 0x8011u : 0x8005u;
    ok = battle.flow == LUFIA2_EXECUTION_RETURNED &&
        battle.pc == 0x85b482u && Read16(&bus, 0x7e11ceu) == flags &&
        Read16(&bus, 0x7e00bbu) == expected_cursor &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.program_bank == 0x85u &&
        cpu.data_bank == 0x7eu && cpu.stack == 0x1ff0u &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit;
    if (!ok)
        fprintf(stderr,
            "capsule battle bridge failed: available=%u jump=%d flags=$%04X cursor=$%04X expected=$%04X flow=%u\n",
            record_has_ability, should_jump, flags, Read16(&bus, 0x7e00bbu),
            expected_cursor, battle.flow);
    free(bus.bytes);
    return ok;
}

int main(void) {
    const unsigned passed = (unsigned)RunCase(1u, 1) +
        (unsigned)RunCase(0u, 0);
    if (passed != 2u) return 1;
    printf("Capsule unlock-to-battle VM bridge: %u cases passed (learned bit drives opcode $3F)\n",
           passed);
    return 0;
}
