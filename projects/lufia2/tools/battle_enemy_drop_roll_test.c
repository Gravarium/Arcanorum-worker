#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include "system/wram.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    RESOURCE_TABLE = 0x9685c0u,
    ENEMY_ID = WRAM_PARTY_STAT_MEMBER_INDEX,
    DROP_CHANCE = WRAM_PARTY_STAT_MEMBER_INDEX + 1u,
    DROP_RECORD = WRAM_BATTLE_ACTION_BIAS,
    DROPPED_ITEM = WRAM_PARTY_STAT_LEVEL,
    ENEMY_INDEX = 7u,
    ENEMY_RECORD_OFFSET = 0x0100u,
    EXTENSION_OFFSET = 33u,
    RECORD = RESOURCE_TABLE + ENEMY_RECORD_OFFSET + EXTENSION_OFFSET
};
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct Randoms {
    const Lufia2Memory *memory;
    const uint8_t *rolls;
    unsigned roll_count;
    unsigned calls;
    uint8_t failed;
} Randoms;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8u));
}
static uint16_t Read16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address & 0x00ffffffu] |
        ((uint16_t)bus->bytes[(address + 1u) & 0x00ffffffu] << 8u));
}
static uint8_t RandomChild(void *context, Lufia2CpuState *cpu, uint32_t target,
                           uint32_t site, uint8_t frame_size) {
    Randoms *randoms = context;
    static const uint32_t sites[] = {0x81fb51u, 0x81fb5cu};
    const uint16_t bounds[] = {100u, 4u};
    const unsigned call = randoms->calls;
    if (call >= randoms->roll_count || call >= 2u || target != 0x808299u ||
        site != sites[call] || frame_size != 3u ||
        (cpu->accumulator & 0xffu) != bounds[call]) {
        randoms->failed = 1u;
        return 0u;
    }
    cpu->accumulator = (uint16_t)((cpu->accumulator & 0xff00u) |
                                  randoms->rolls[call]);
    SimulateRtlFrame(randoms->memory, cpu);
    ++randoms->calls;
    return 1u;
}

static int RunCase(const char *label, uint8_t first_tag, uint16_t first_record,
                   uint8_t second_tag, uint16_t second_record,
                   const uint8_t *rolls, unsigned roll_count,
                   uint16_t expected_drop) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write(&bus, 0x7e0000u | ENEMY_ID, ENEMY_INDEX);
    Write16(&bus, RESOURCE_TABLE + ENEMY_INDEX * 2u, ENEMY_RECORD_OFFSET);
    Write(&bus, RECORD, first_tag);
    Write16(&bus, RECORD + 1u, first_record);
    Write(&bus, RECORD + 3u, second_tag);
    Write16(&bus, RECORD + 4u, second_record);
    Write(&bus, RECORD + 6u, 0u);
    Randoms randoms = {.memory = &memory, .rolls = rolls, .roll_count = roll_count};
    const Lufia2ExecutionResult result = Lufia2BattleRollEnemyItemDrop(
        &memory, &cpu, RandomChild, &randoms);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x81fb78u && !randoms.failed &&
        randoms.calls == roll_count && Read16(&bus, 0x7e0000u | DROPPED_ITEM) == expected_drop &&
        cpu.program_bank == 0x81u && cpu.data_bank == 0x7eu &&
        cpu.stack == 0x1ff0u && cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit && !cpu.direct_page && !cpu.decimal;
    if (!ok) {
        fprintf(stderr,
            "FAIL %s: flow=%u pc=$%06X rolls=%u/%u failed=%u drop=$%04X expected=$%04X PB=$%02X DB=$%02X S=$%04X\n",
            label, result.flow, result.pc, randoms.calls, roll_count,
            randoms.failed, Read16(&bus, 0x7e0000u | DROPPED_ITEM), expected_drop,
            cpu.program_bank, cpu.data_bank, cpu.stack);
        fprintf(stderr, "fixture: id=$%02X pointer=$%04X X=$%04X record bytes=%02X %02X %02X %02X %02X %02X %02X drop-record=$%04X chance=$%02X\n",
            Read(&bus, 0x7e0000u | ENEMY_ID),
            Read16(&bus, RESOURCE_TABLE + ENEMY_INDEX * 2u), cpu.x,
            Read(&bus, RECORD), Read(&bus, RECORD + 1u), Read(&bus, RECORD + 2u),
            Read(&bus, RECORD + 3u), Read(&bus, RECORD + 4u), Read(&bus, RECORD + 5u),
            Read(&bus, RECORD + 6u), Read16(&bus, 0x7e0000u | DROP_RECORD),
            Read(&bus, 0x7e0000u | DROP_CHANCE));
    }
    free(bus.bytes);
    return ok;
}

int main(void) {
    static const uint8_t success_rolls[] = {87u, 1u};
    static const uint8_t chance_fail_rolls[] = {88u};
    static const uint8_t second_fail_rolls[] = {87u, 0u};
    unsigned passed = 0u;
    passed += (unsigned)RunCase("tag scan and two successful rolls", 2u, 0x2211u,
        3u, 0xb155u, success_rolls, 2u, 0x0355u);
    passed += (unsigned)RunCase("chance boundary rejects equality", 3u, 0xb155u,
        0u, 0u, chance_fail_rolls, 1u, 0u);
    passed += (unsigned)RunCase("second roll rejects non-one", 3u, 0xb155u,
        0u, 0u, second_fail_rolls, 2u, 0u);
    passed += (unsigned)RunCase("zero drop record consumes no RNG", 1u, 0u,
        0u, 0u, NULL, 0u, 0u);
    passed += (unsigned)RunCase("initial terminator consumes no RNG", 0u, 0u,
        0u, 0u, NULL, 0u, 0u);
    if (passed != 5u) {
        fprintf(stderr, "enemy drop record checks: %u/5 passed\n", passed);
        return 1;
    }
    puts("enemy drop record checks: 5 passed (tag scan, chance equality, second roll, zero record and terminator)");
    return 0;
}
