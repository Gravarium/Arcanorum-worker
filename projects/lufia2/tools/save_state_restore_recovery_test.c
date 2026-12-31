#include "core/cpu_internal.h"
#include "lufia2/item.h"
#include "lufia2/party.h"
#include "lufia2/system.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1u << 24,
    DP_CHECKSUM = 0x22u,
    SAVE_CHECKSUM = 0x7e3ffdu,
    ITEM_ID = 0x7e0a06u,
    ITEM_BUFFER = 0x7e0b77u
};

static const uint16_t kPartyRecords[7] = {
    0x0badu, 0x0c6bu, 0x0d29u, 0x0de7u, 0x0ea5u, 0x0f63u, 0x1021u
};

typedef struct Bus {
    uint8_t *bytes;
    uint8_t multiplier;
    uint8_t multiplicand;
} Bus;
typedef struct Trace {
    const Lufia2Memory *memory;
    uint16_t expected_checksum;
    uint16_t observed_checksum;
    unsigned default_init_calls;
    unsigned default_item_service_calls;
    unsigned default_equipment_service_calls;
    unsigned default_capsule_service_calls;
    int initializing_defaults;
    unsigned checksum_calls;
    unsigned unpack_calls;
    unsigned capsule_calls;
    unsigned capsule_form_calls;
    unsigned capsule_stat_calls;
    uint16_t capsule_dp_after;
    uint8_t capsule_dbr_after;
    uint8_t capsule_context_after_forms;
    uint8_t capsule_context_before_forms;
    uint8_t capsule_context_before_stats;
    uint8_t capsule_context_after_field_restore;
    unsigned mismatch_calls;
    uint8_t mismatch_decoded_level;
    uint32_t mismatch_decoded_experience;
    uint32_t mismatch_decoded_threshold;
    unsigned restore_base_stat_calls;
    unsigned restore_threshold_calls;
    uint8_t restored_levels[7];
    unsigned party_total_calls;
    uint16_t party_total_records[4];
    uint16_t party_total_dp_records[4];
    unsigned equipment_rebuild_calls;
    unsigned equipment_modifier_calls;
    unsigned equipment_item_load_calls;
    uint16_t equipment_item_ids[4];
    unsigned derived_stat_calls;
    uint16_t derived_stat_records[7];
    unsigned child_calls;
} Trace;

static uint32_t CanonicalAddress(uint32_t address) {
    const uint32_t bank = (address >> 16u) & 0xffu;
    const uint32_t offset = address & 0xffffu;
    if ((bank <= 0x3fu || (bank >= 0x80u && bank <= 0xbfu)) && offset < 0x2000u)
        return 0x7e0000u | offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    const uint32_t bank = address >> 16u;
    const uint16_t offset = (uint16_t)address;
    const int io_bank = bank <= 0x3fu || (bank >= 0x80u && bank <= 0xbfu);
    if (io_bank && (offset == 0x4216u || offset == 0x4217u)) {
        const uint16_t product = (uint16_t)bus->multiplier * bus->multiplicand;
        return offset == 0x4216u ? (uint8_t)product : (uint8_t)(product >> 8u);
    }
    return bus->bytes[CanonicalAddress(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    const uint32_t bank = address >> 16u;
    const uint16_t offset = (uint16_t)address;
    const int io_bank = bank <= 0x3fu || (bank >= 0x80u && bank <= 0xbfu);
    if (io_bank && offset == 0x4202u) {
        bus->multiplier = value;
        return;
    }
    if (io_bank && offset == 0x4203u) {
        bus->multiplicand = value;
        return;
    }
    bus->bytes[CanonicalAddress(address)] = value;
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

static uint32_t Read24(Bus *bus, uint32_t address) {
    return (uint32_t)Read(bus, address) |
        ((uint32_t)Read(bus, address + 1u) << 8u) |
        ((uint32_t)Read(bus, address + 2u) << 16u);
}

static void SeedGrowthTables(Bus *bus) {
    for (unsigned byte = 0u; byte < 7u * 0x70u; ++byte)
        Write(bus, 0x97b62cu + byte, 0u);
    for (unsigned member = 0u; member < 7u; ++member) {
        for (unsigned stat = 0u; stat < 7u; ++stat)
            Write16(bus, 0x97b93cu + 0x0eu * member + 2u * stat,
                    (uint16_t)(100u + 10u * member + stat));
        /* The experience routine byte-swaps this stored big-endian step. */
        Write(bus, 0x97b99eu + 2u * member, 0x14u);
        Write(bus, 0x97b99fu + 2u * member, 0u);
    }
}

static void SeedEquipmentItem(Bus *bus, uint16_t item_id) {
    const uint32_t pointer = 0x96cf69u + 2u * item_id;
    const uint32_t record = 0x96d000u + 0x40u * (item_id - 5u);
    const uint32_t name = 0x9ec7e8u + 12u * item_id;
    Write16(bus, pointer, (uint16_t)(record - 0x96cf69u));
    for (unsigned i = 0u; i < 12u; ++i)
        Write(bus, name + i, (uint8_t)('A' + (item_id + i) % 26u));
    for (unsigned i = 0u; i < 9u; ++i)
        Write(bus, record + i, (uint8_t)(item_id + i));
    /* Slots 4..10 map to the seven modifier words read by $82:F846. */
    Write(bus, record + 9u, 0xf0u);
    Write(bus, record + 10u, 0x07u);
    Write(bus, record + 11u, 0u);
    Write(bus, record + 12u, 0u);
    for (unsigned modifier = 0u; modifier < 7u; ++modifier)
        Write16(bus, record + 13u + 2u * modifier,
                (uint16_t)(item_id + 10u * modifier));
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Trace *trace = context;
    cpu->program_bank = (uint8_t)(target >> 16u);
    ++trace->child_calls;
    if (target == 0x81ec56u) {
        ++trace->default_init_calls;
        trace->initializing_defaults = 1;
        (void)Lufia2InitializeDefaultRecords(trace->memory, cpu, Child, context);
        trace->initializing_defaults = 0;
    } else if (target == 0x81f7bdu) {
        (void)Lufia2BattleTable9EBA(trace->memory, cpu);
    } else if (target == 0x81ed8eu) {
        (void)Lufia2PartyUnpackMember(trace->memory, cpu);
    } else if (target == 0x85de6cu) {
        ++trace->checksum_calls;
        (void)Lufia2SaveRecordChecksum(trace->memory, cpu);
        trace->observed_checksum = Read16((Bus *)trace->memory->context, DP_CHECKSUM);
    } else if (target == 0x85c754u) {
        ++trace->unpack_calls;
        (void)Lufia2SaveUnpackPartyRecord(trace->memory, cpu);
    } else if (target == 0x85c8cfu) {
        ++trace->capsule_calls;
        trace->capsule_context_after_field_restore = Read((void *)trace->memory->context,
                                                           0x7e0a7fu);
        (void)Lufia2SaveUnpackCapsuleRecord(trace->memory, cpu);
    } else if (target == 0x85c932u) {
        ++trace->mismatch_calls;
        if (cpu->y == 0x0de7u) {
            const uint32_t record = 0x7e0000u + cpu->y;
            trace->mismatch_decoded_level = Read((Bus *)trace->memory->context,
                                                   record + 0x0eu);
            trace->mismatch_decoded_experience = Read24(
                (Bus *)trace->memory->context, record + 0x5fu);
            trace->mismatch_decoded_threshold = Read24(
                (Bus *)trace->memory->context, record + 0x62u);
        }
        (void)Lufia2SaveFlagPartyLevelMismatch(trace->memory, cpu);
    } else if (target == 0x85cbdcu) {
        (void)Lufia2SaveRestorePartyBaseStats(trace->memory, cpu, Child, context);
    } else if (target == 0x81f87fu) {
        if (trace->restore_base_stat_calls < 7u)
            trace->restored_levels[trace->restore_base_stat_calls] =
                Read((Bus *)trace->memory->context, 0x0009feu);
        ++trace->restore_base_stat_calls;
        (void)Lufia2PartyBaseStats(trace->memory, cpu);
    } else if (target == 0x81f9e9u) {
        ++trace->restore_threshold_calls;
        (void)Lufia2PartyExperienceForLevel(trace->memory, cpu);
    } else if (target == 0x81f789u) {
        Write((void *)trace->memory->context, 0x7e0a7bu, 0u);
        Write((void *)trace->memory->context, 0x7e0a7cu, 0xffu);
        Write((void *)trace->memory->context, 0x7e0a7du, 1u);
        Write((void *)trace->memory->context, 0x7e0a7eu, 0xffu);
        (void)Lufia2PartyPointersFar(trace->memory, cpu);
    } else if (target == 0x82994eu) {
        if (trace->initializing_defaults) {
            ++trace->default_equipment_service_calls;
            (void)Lufia2PartyRebuildAllEquipmentStats(trace->memory, cpu, Child, context);
        } else {
            ++trace->equipment_rebuild_calls;
            (void)Lufia2PartyRebuildAllEquipmentStats(trace->memory, cpu, Child, context);
        }
    } else if (target == 0x82c515u) {
        ++trace->capsule_form_calls;
        trace->capsule_context_before_forms = Read((void *)trace->memory->context,
                                                    0x7e0a7fu);
        (void)Lufia2CapsuleSetForms(trace->memory, cpu);
        trace->capsule_context_after_forms = Read((void *)trace->memory->context,
                                                   0x7e0a7fu);
    } else if (target == 0x82c261u) {
        if (trace->initializing_defaults) {
            ++trace->default_capsule_service_calls;
            (void)Lufia2CapsuleLoadStats(trace->memory, cpu);
        } else {
            ++trace->capsule_stat_calls;
            trace->capsule_context_before_stats = Read((void *)trace->memory->context,
                                                        0x820a7fu);
            (void)Lufia2CapsuleLoadStats(trace->memory, cpu);
            trace->capsule_dp_after = (uint16_t)(Read((void *)trace->memory->context,
                    0x0000c1u) |
                ((uint16_t)Read((void *)trace->memory->context, 0x0000c2u) << 8u));
            trace->capsule_dbr_after = cpu->data_bank;
        }
    } else if (target == 0x82f846u) {
        if (!trace->initializing_defaults)
            ++trace->equipment_modifier_calls;
        (void)Lufia2PartyRebuildEquipmentModifiers(trace->memory, cpu, Child, context);
    } else if (target == 0x82f6a4u) {
        (void)Lufia2PartyClearSecondaryModifiers(trace->memory, cpu);
    } else if (target == 0x82f703u) {
        (void)Lufia2PartySelectEquipmentSlot(trace->memory, cpu);
    } else if (target == 0x82f710u) {
        (void)Lufia2PartyLoadEquipmentItem(trace->memory, cpu, Child, context);
    } else if (target == 0x82f722u) {
        (void)Lufia2PartyAccumulateEquipmentModifiers(trace->memory, cpu);
    } else if (target == 0x81f1c5u) {
        if (trace->initializing_defaults) {
            ++trace->default_item_service_calls;
            (void)Lufia2LoadItemRecord(trace->memory, cpu);
        } else {
            if (trace->equipment_item_load_calls < 4u)
                trace->equipment_item_ids[trace->equipment_item_load_calls] =
                    Read16((Bus *)trace->memory->context, ITEM_ID);
            ++trace->equipment_item_load_calls;
            (void)Lufia2LoadItemRecord(trace->memory, cpu);
        }
    } else if (target == 0x81f4d5u) {
        if (!trace->initializing_defaults) {
            if (trace->derived_stat_calls < 7u)
                trace->derived_stat_records[trace->derived_stat_calls] = cpu->x;
            ++trace->derived_stat_calls;
        }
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

static int RunCase(int mismatch, int checksum_valid, uint8_t capsule_context) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes)
        return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    SeedGrowthTables(&bus);
    for (unsigned member = 0u; member < 7u; ++member)
        Write16(&bus, 0x859ebau + 2u * member, kPartyRecords[member]);
    Write(&bus, 0x85b2a1u, 3u);
    for (unsigned slot = 0u; slot < 4u; ++slot)
        Write(&bus, 0x85b2a2u + slot, (uint8_t)slot);
    Write16(&bus, 0x85b2a6u, 0x1234u);
    Write16(&bus, 0x85b2a8u, 0x5678u);
    Write16(&bus, 0x85b2aau, 0u);
    for (unsigned member = 0u; member < 7u; ++member) {
        const uint32_t source = 0x85b2acu + member * 0x1du;
        for (unsigned byte = 0u; byte < 0x1du; ++byte)
            Write(&bus, source + byte, 0u);
        Write(&bus, source + 10u, 0xffu);
    }

    for (unsigned member = 0u; member < 7u; ++member) {
        const uint32_t record = 0x7e0000u + kPartyRecords[member];
        if (mismatch && member == 0u)
            Write16(&bus, record + 0x66u, 5u);
        if (mismatch && member == 1u)
            Write16(&bus, record + 0x68u, 9u);
    }
    SeedEquipmentItem(&bus, 5u);
    SeedEquipmentItem(&bus, 9u);
    Write16(&bus, 0x7e1021u + 0x51u, 50u);
    Write16(&bus, 0x7e1021u + 0x74u, 4u);
    Write16(&bus, 0x7e0badu + 0x25u, 0xa0a0u);
    Write16(&bus, 0x7e0c6bu + 0x25u, 0xb0b0u);
    Write(&bus, 0x7e3bcdu, capsule_context); /* second header span writes byte 5 to $0A7F */
    Write(&bus, 0x7ff1a3u, 1u);
    if (mismatch) {
        const uint32_t first_packed_member = 0x7e3dbcu;
        const uint32_t second_packed_member = first_packed_member + 0x3du;
        const uint32_t packed_member = first_packed_member + 3u * 0x3du;
        Write(&bus, first_packed_member + 5u, 5u);
        Write(&bus, second_packed_member + 5u, 9u);
        Write(&bus, packed_member + 2u, 0u);
        Write(&bus, packed_member + 3u, 0u);
        Write(&bus, packed_member + 4u, 1u); /* saved experience = $010000 */
        Write(&bus, packed_member + 53u, 40u); /* packed level = 20 after LSR */
    }
    Write24(&bus, 0x00002au, 0x7e3bc8u);
    Write16(&bus, 0x000026u, 0x0435u);

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Lufia2CpuState checksum_cpu = cpu;
    const Lufia2ExecutionResult checksum_result =
        Lufia2SaveRecordChecksum(&memory, &checksum_cpu);
    if (checksum_result.flow != LUFIA2_EXECUTION_RETURNED) {
        free(bus.bytes);
        return 0;
    }
    const uint16_t stored_checksum = Read16(&bus, DP_CHECKSUM);
    const uint16_t saved_checksum = checksum_valid
        ? stored_checksum : (uint16_t)(stored_checksum ^ 1u);
    Write(&bus, SAVE_CHECKSUM, (uint8_t)saved_checksum);
    Write(&bus, SAVE_CHECKSUM + 1u, (uint8_t)(saved_checksum >> 8u));
    Trace trace = {
        .memory = &memory,
        .expected_checksum = stored_checksum
    };
    const Lufia2ExecutionResult result =
        Lufia2SaveRestoreState(&memory, &cpu, Child, &trace);

    const int expected_restore = checksum_valid;
    const int expected_fallback = checksum_valid && mismatch;
    const int okay = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85c753u &&
        trace.default_init_calls == (unsigned)(1 + expected_fallback) &&
        trace.default_item_service_calls == (unsigned)(1 + expected_fallback) &&
        trace.default_equipment_service_calls == (unsigned)(1 + expected_fallback) &&
        trace.default_capsule_service_calls == (unsigned)(1 + expected_fallback) &&
        trace.checksum_calls == 1u &&
        trace.observed_checksum == trace.expected_checksum &&
        trace.unpack_calls == (expected_restore ? 7u : 0u) &&
        trace.capsule_calls == (expected_restore ? 1u : 0u) &&
        trace.capsule_form_calls == (expected_restore ? 1u : 0u) &&
        trace.capsule_stat_calls == (expected_restore ? 1u : 0u) &&
        trace.mismatch_calls == (expected_restore ? 7u : 0u) &&
        trace.restore_base_stat_calls == (expected_restore ? 7u : 0u) &&
        trace.restore_threshold_calls == (expected_restore ? 7u : 0u) &&
        trace.party_total_calls == (expected_restore ? 2u : 0u) &&
        trace.equipment_rebuild_calls == (expected_restore ? 1u : 0u) &&
        trace.equipment_modifier_calls == (expected_restore ? 7u : 0u) &&
        trace.equipment_item_load_calls == (expected_restore && mismatch ? 2u : 0u) &&
        trace.derived_stat_calls == (expected_restore ? 7u : 0u) &&
        (!expected_restore ||
         (trace.capsule_context_after_field_restore == capsule_context &&
          trace.capsule_context_before_forms == capsule_context &&
          trace.capsule_context_before_stats == capsule_context &&
          trace.capsule_dp_after == (capsule_context == 7u ? 0x10dfu : 0x1021u) &&
          trace.capsule_dbr_after == 0x82u &&
          trace.party_total_records[0] == 0x0c6bu &&
          trace.party_total_records[1] == 0x0badu &&
          trace.party_total_dp_records[0] == (capsule_context == 7u ? 0x10dfu : 0x1021u) &&
          trace.party_total_dp_records[1] == (capsule_context == 7u ? 0x10dfu : 0x1021u) &&
          (!mismatch ||
           (trace.equipment_item_ids[0] == 5u && trace.equipment_item_ids[1] == 9u &&
            trace.mismatch_decoded_level == 20u &&
            trace.mismatch_decoded_experience == 0x010000u &&
            trace.mismatch_decoded_threshold == 0x000194u &&
            trace.restored_levels[3] == 20u &&
            (expected_fallback ||
             (Read16(&bus, 0x7e0badu + 0x86u) == 5u &&
              Read16(&bus, 0x7e0badu + 0x88u) == 15u &&
              Read16(&bus, 0x7e0c6bu + 0x86u) == 9u &&
              Read16(&bus, 0x7e0c6bu + 0x88u) == 19u &&
              Read16(&bus, 0x7e0de7u + 0x51u) == 0x0082u &&
              Read24(&bus, 0x7e0de7u + 0x5fu) == 0x010000u)))) &&
          trace.derived_stat_records[0] == 0x0badu &&
          trace.derived_stat_records[1] == 0x0c6bu &&
          trace.derived_stat_records[2] == 0x0d29u &&
          trace.derived_stat_records[3] == 0x0de7u &&
          trace.derived_stat_records[4] == 0x0ea5u &&
          trace.derived_stat_records[5] == 0x0f63u &&
          trace.derived_stat_records[6] == 0x1021u &&
          Read(&bus, 0x7e0a7au) == (expected_fallback ? 3u : 2u) &&
          Read16(&bus, 0x7e0a80u) == 0x0badu &&
          Read16(&bus, 0x7e0a82u) == (expected_fallback ? 0x0c6bu : 0u) &&
          Read16(&bus, 0x7e0a84u) == (expected_fallback ? 0x0d29u : 0x0c6bu) &&
          Read16(&bus, 0x7e0a86u) == (expected_fallback ? 0x0de7u : 0u) &&
          (!expected_fallback ||
           (Read(&bus, 0x7e0a7bu) == 0u && Read(&bus, 0x7e0a7cu) == 1u &&
            Read(&bus, 0x7e0a7du) == 2u && Read(&bus, 0x7e0a7eu) == 3u &&
            Read16(&bus, 0x7e0badu + 0x66u) == 0u &&
            Read16(&bus, 0x7e0c6bu + 0x68u) == 0u &&
            Read24(&bus, 0x7e0de7u + 0x5fu) == 0u)))) &&
        cpu.stack == 0x1ff0u &&
        cpu.data_bank == 0x7eu;
    if (!okay)
        fprintf(stderr,
                "restore mismatch=%d checksum_valid=%d context=%u flow=%u pc=$%06x defaults=%u checksum=%u unpack=%u capsule=%u restoredctx=%u forms=%u capstats=%u beforeform=%u formctx=%u statctx=%u capdp=$%04x capDB=$%02x mismatch_checks=%u party_totals=%u rebuild=%u modifiers=%u derived=%u children=%u S=$%04x DB=$%02x dp=$%04x/$%04x totals=$%04x/$%04x\n",
                mismatch, checksum_valid, capsule_context, (unsigned)result.flow, result.pc,
                trace.default_init_calls, trace.checksum_calls, trace.unpack_calls,
                trace.capsule_calls, trace.capsule_context_after_field_restore,
                trace.capsule_form_calls, trace.capsule_stat_calls,
                trace.capsule_context_before_forms, trace.capsule_context_after_forms,
                trace.capsule_context_before_stats,
                trace.capsule_dp_after, trace.capsule_dbr_after,
                trace.mismatch_calls, trace.party_total_calls,
                trace.equipment_rebuild_calls, trace.equipment_modifier_calls,
                trace.derived_stat_calls,
                trace.child_calls,
                cpu.stack, cpu.data_bank,
                trace.party_total_dp_records[0], trace.party_total_dp_records[1],
                Read16(&bus, 0x7e1021u + 0x25u), Read16(&bus, 0x7e10dfu + 0x25u));
    if (!okay)
        fprintf(stderr, "active pointers=%02x%02x,%02x%02x,%02x%02x,%02x%02x IDs=%02x,%02x,%02x,%02x statY=%04x,%04x\n",
                Read(&bus, 0x7e0a87u), Read(&bus, 0x7e0a86u),
                Read(&bus, 0x7e0a85u), Read(&bus, 0x7e0a84u),
                Read(&bus, 0x7e0a83u), Read(&bus, 0x7e0a82u),
                Read(&bus, 0x7e0a81u), Read(&bus, 0x7e0a80u),
                Read(&bus, 0x7e0a7bu), Read(&bus, 0x7e0a7cu),
                Read(&bus, 0x7e0a7du), Read(&bus, 0x7e0a7eu),
                trace.party_total_records[0], trace.party_total_records[1]);
    if (!okay)
        fprintf(stderr, "base/threshold children=%u/%u levels=%u,%u,%u,%u,%u,%u,%u decoded=%u exp=$%06x threshold=$%06x base=$%04x finalexp=$%06x\n",
                trace.restore_base_stat_calls, trace.restore_threshold_calls,
                trace.restored_levels[0], trace.restored_levels[1], trace.restored_levels[2],
                trace.restored_levels[3], trace.restored_levels[4], trace.restored_levels[5],
                trace.restored_levels[6], trace.mismatch_decoded_level,
                trace.mismatch_decoded_experience, trace.mismatch_decoded_threshold,
                Read16(&bus, 0x7e0de7u + 0x51u), Read24(&bus, 0x7e0de7u + 0x62u));
    free(bus.bytes);
    return okay;
}

int main(void) {
    if (!RunCase(0, 1, 6u) || !RunCase(0, 1, 7u) ||
        !RunCase(1, 1, 6u) || !RunCase(1, 0, 6u))
        return 1;
    puts("save restore recovery checks: 4 passed (real party unpack and base-stat restore, decoded threshold mismatch, four-slot pointer scan, Capsule gate, checksum-fail early return)");
    return 0;
}
