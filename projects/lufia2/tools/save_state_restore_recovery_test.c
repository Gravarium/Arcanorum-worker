#include "core/cpu_internal.h"
#include "lufia2/party.h"
#include "lufia2/system.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24, DP_CHECKSUM = 0x22u, SAVE_CHECKSUM = 0x7e3ffdu };

static const uint16_t kPartyRecords[7] = {
    0x0badu, 0x0c6bu, 0x0d29u, 0x0de7u, 0x0ea5u, 0x0f63u, 0x1021u
};

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct Trace {
    const Lufia2Memory *memory;
    uint16_t checksum;
    unsigned default_init_calls;
    unsigned checksum_calls;
    unsigned unpack_calls;
    unsigned capsule_calls;
    unsigned mismatch_calls;
    unsigned party_total_calls;
    uint16_t party_total_records[4];
    uint16_t party_total_dp_records[4];
    unsigned equipment_rebuild_calls;
    unsigned equipment_modifier_calls;
    unsigned derived_stat_calls;
    uint16_t derived_stat_records[7];
    unsigned child_calls;
} Trace;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static void Write24(Bus *bus, uint32_t address, uint32_t value) {
    for (unsigned byte = 0u; byte < 3u; ++byte)
        Write(bus, address + byte, (uint8_t)(value >> (8u * byte)));
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8u));
}

static uint16_t Read16(Bus *bus, uint32_t address) {
    return (uint16_t)(Read(bus, address) | ((uint16_t)Read(bus, address + 1u) << 8u));
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Trace *trace = context;
    ++trace->child_calls;
    if (target == 0x81ec56u) {
        ++trace->default_init_calls;
    } else if (target == 0x85de6cu) {
        ++trace->checksum_calls;
        Write((void *)trace->memory->context, DP_CHECKSUM,
              (uint8_t)trace->checksum);
        Write((void *)trace->memory->context, DP_CHECKSUM + 1u,
              (uint8_t)(trace->checksum >> 8u));
    } else if (target == 0x85c754u) {
        ++trace->unpack_calls;
    } else if (target == 0x85c8cfu) {
        ++trace->capsule_calls;
    } else if (target == 0x85c932u) {
        ++trace->mismatch_calls;
        (void)Lufia2SaveFlagPartyLevelMismatch(trace->memory, cpu);
    } else if (target == 0x81f789u) {
        Write((void *)trace->memory->context, 0x7e0a7bu, 1u);
        Write((void *)trace->memory->context, 0x7e0a7cu, 0xffu);
        Write((void *)trace->memory->context, 0x7e0a7du, 2u);
        Write((void *)trace->memory->context, 0x7e0a7eu, 0xffu);
        (void)Lufia2PartyPointersFar(trace->memory, cpu);
    } else if (target == 0x82994eu) {
        ++trace->equipment_rebuild_calls;
        (void)Lufia2PartyRebuildAllEquipmentStats(trace->memory, cpu, Child, context);
    } else if (target == 0x82f846u) {
        ++trace->equipment_modifier_calls;
    } else if (target == 0x81f4d5u) {
        if (trace->derived_stat_calls < 7u)
            trace->derived_stat_records[trace->derived_stat_calls] = cpu->x;
        ++trace->derived_stat_calls;
        (void)Lufia2PartyDerivedStats(trace->memory, cpu);
    } else if (target == 0x81f4e9u) {
        if (trace->party_total_calls < 4u) {
            trace->party_total_records[trace->party_total_calls] = cpu->y;
            trace->party_total_dp_records[trace->party_total_calls] =
                (uint16_t)(Read((void *)trace->memory->context, 0x0000c1u) |
                    ((uint16_t)Read((void *)trace->memory->context, 0x0000c2u) << 8u));
        }
        ++trace->party_total_calls;
        (void)Lufia2PartyStatTotalsFar(trace->memory, cpu);
    }

    if (frame_size == 2u)
        SimulateRtsFrame(trace->memory, cpu);
    else if (frame_size == 3u)
        SimulateRtlFrame(trace->memory, cpu);
    else {
        fprintf(stderr, "unexpected child frame %u at $%06x\n", frame_size, site);
        return 0u;
    }
    return 1u;
}

static int RunCase(int mismatch, int checksum_valid) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes)
        return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const uint16_t stored_checksum = 0x6a31u;
    Write(&bus, SAVE_CHECKSUM, (uint8_t)stored_checksum);
    Write(&bus, SAVE_CHECKSUM + 1u, (uint8_t)(stored_checksum >> 8u));
    Write(&bus, 0x859ebcu, 0xadu);
    Write(&bus, 0x859ebdu, 0x0bu);   /* ID 1 -> record $0BAD */
    Write(&bus, 0x859ebeu, 0x6bu);
    Write(&bus, 0x859ebfu, 0x0cu);   /* ID 2 -> record $0C6B */

    for (unsigned member = 0u; member < 7u; ++member) {
        const uint32_t record = 0x7e0000u + kPartyRecords[member];
        const int flagged = mismatch && member == 3u;
        Write24(&bus, record + 0x5fu, flagged ? 0x010000u : 0u);
        Write24(&bus, record + 0x62u, flagged ? 0x010000u : 1u);
        Write(&bus, record + 0x0eu, flagged ? 20u : 1u);
    }
    Write16(&bus, 0x7e1021u + 0x51u, 50u);
    Write16(&bus, 0x7e1021u + 0x74u, 4u);
    Write16(&bus, 0x7e0badu + 0x25u, 0xa0a0u);
    Write16(&bus, 0x7e0c6bu + 0x25u, 0xb0b0u);

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Trace trace = {
        .memory = &memory,
        .checksum = checksum_valid ? stored_checksum : 0x6a32u
    };
    const Lufia2ExecutionResult result =
        Lufia2SaveRestoreState(&memory, &cpu, Child, &trace);

    const int expected_restore = checksum_valid;
    const int expected_fallback = checksum_valid && mismatch;
    const int okay = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85c753u &&
        trace.default_init_calls == (unsigned)(1 + expected_fallback) &&
        trace.checksum_calls == 1u &&
        trace.unpack_calls == (expected_restore ? 7u : 0u) &&
        trace.capsule_calls == (expected_restore ? 1u : 0u) &&
        trace.mismatch_calls == (expected_restore ? 7u : 0u) &&
        trace.party_total_calls == (expected_restore ? 2u : 0u) &&
        trace.equipment_rebuild_calls == (expected_restore ? 1u : 0u) &&
        trace.equipment_modifier_calls == (expected_restore ? 7u : 0u) &&
        trace.derived_stat_calls == (expected_restore ? 7u : 0u) &&
        (!expected_restore ||
         (trace.party_total_records[0] == 0x0c6bu &&
          trace.party_total_records[1] == 0x0badu &&
          trace.party_total_dp_records[0] == 0x1021u &&
          trace.party_total_dp_records[1] == 0x1021u &&
          trace.derived_stat_records[0] == 0x0badu &&
          trace.derived_stat_records[1] == 0x0c6bu &&
          trace.derived_stat_records[2] == 0x0d29u &&
          trace.derived_stat_records[3] == 0x0de7u &&
          trace.derived_stat_records[4] == 0x0ea5u &&
          trace.derived_stat_records[5] == 0x0f63u &&
          trace.derived_stat_records[6] == 0x1021u &&
          Read16(&bus, 0x7e1021u + 0x25u) == 54u &&
          Read(&bus, 0x7e0a7au) == 2u &&
          Read16(&bus, 0x7e0a80u) == 0x0badu &&
          Read16(&bus, 0x7e0a82u) == 0u &&
          Read16(&bus, 0x7e0a84u) == 0x0c6bu &&
          Read16(&bus, 0x7e0a86u) == 0u)) &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x7eu;
    if (!okay)
        fprintf(stderr,
                "restore mismatch=%d checksum_valid=%d flow=%u pc=$%06x defaults=%u checksum=%u unpack=%u capsule=%u mismatch_checks=%u party_totals=%u rebuild=%u modifiers=%u derived=%u children=%u S=$%04x DB=$%02x\n",
                mismatch, checksum_valid, (unsigned)result.flow, result.pc,
                trace.default_init_calls, trace.checksum_calls, trace.unpack_calls,
                trace.capsule_calls, trace.mismatch_calls, trace.party_total_calls,
                trace.equipment_rebuild_calls, trace.equipment_modifier_calls,
                trace.derived_stat_calls,
                trace.child_calls,
                cpu.stack, cpu.data_bank);
    if (!okay)
        fprintf(stderr, "active pointers=%02x%02x,%02x%02x,%02x%02x,%02x%02x IDs=%02x,%02x,%02x,%02x statY=%04x,%04x\n",
                Read(&bus, 0x7e0a87u), Read(&bus, 0x7e0a86u),
                Read(&bus, 0x7e0a85u), Read(&bus, 0x7e0a84u),
                Read(&bus, 0x7e0a83u), Read(&bus, 0x7e0a82u),
                Read(&bus, 0x7e0a81u), Read(&bus, 0x7e0a80u),
                Read(&bus, 0x7e0a7bu), Read(&bus, 0x7e0a7cu),
                Read(&bus, 0x7e0a7du), Read(&bus, 0x7e0a7eu),
                trace.party_total_records[0], trace.party_total_records[1]);
    free(bus.bytes);
    return okay;
}

int main(void) {
    if (!RunCase(0, 1) || !RunCase(1, 1) || !RunCase(1, 0))
        return 1;
    puts("save restore recovery checks: 3 passed (four-slot pointer scan, DP $C1 stat target, mismatch fallback, checksum-fail early return)");
    return 0;
}
