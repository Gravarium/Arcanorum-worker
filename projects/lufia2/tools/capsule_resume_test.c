#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lufia2/party.h"

typedef struct TestBus { uint8_t *bytes; } TestBus;
static uint8_t read_byte(void *context, uint32_t address) {
    TestBus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}
static void write_byte(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}
static uint8_t return_child(void *context, Lufia2CpuState *cpu,
    uint32_t target, uint32_t site, uint8_t frame_size) {
    (void)context; (void)cpu; (void)target; (void)site; (void)frame_size;
    return 1u;
}
typedef struct CapsuleChildContext { const Lufia2Memory *memory; } CapsuleChildContext;
static uint8_t capsule_child(void *context, Lufia2CpuState *cpu,
    uint32_t target, uint32_t site, uint8_t frame_size) {
    (void)site; (void)frame_size;
    CapsuleChildContext *child = context;
    Lufia2ExecutionResult result;
    switch (target) {
    case 0x82c492u: result = Lufia2CapsuleGetFoodMeterAddress(child->memory, cpu); break;
    case 0x82d150u: return 1u;
    case 0x82ccfeu: result = Lufia2CapsuleBuildAbilityMask(child->memory, cpu); break;
    case 0x82c4a2u: result = Lufia2CapsuleSelectAbilityFlags(child->memory, cpu); break;
    case 0x82c38bu: result = Lufia2CapsuleResolveRecord(child->memory, cpu, NULL, NULL); break;
    default: return 0u;
    }
    return result.flow == LUFIA2_EXECUTION_RETURNED;
}
static int fail(const char *label, unsigned id, unsigned got, unsigned expected) {
    fprintf(stderr, "%s id=%u got=%u expected=%u\n", label, id, got, expected);
    return 1;
}
int main(void) {
    TestBus bus = {calloc(1u, 1u << 24)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {read_byte, write_byte, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x82u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.stack = 0x1ff0u;
    unsigned checks = 0u;
    for (unsigned id = 0u; id < 7u; ++id) {
        bus.bytes[0x11a3u] = (uint8_t)id;
        Lufia2ExecutionResult r = Lufia2CapsuleSavedOffsets(&memory, &cpu, NULL, NULL);
        if (r.flow != LUFIA2_EXECUTION_RETURNED) return fail("offset flow", id, r.flow, LUFIA2_EXECUTION_RETURNED);
        if (bus.bytes[0x09d9u] != id) return fail("saved index", id, bus.bytes[0x09d9u], id);
        unsigned exp = bus.bytes[0x09dbu] | (bus.bytes[0x09dcu] << 8);
        unsigned stats = bus.bytes[0x09ddu] | (bus.bytes[0x09deu] << 8);
        if (exp != 3u * id) return fail("exp offset", id, exp, 3u * id);
        if (stats != 5u * id) return fail("stats offset", id, stats, 5u * id);
        checks += 4u;
    }
    const unsigned id = 3u;
    bus.bytes[0x11a3u] = (uint8_t)id;
    if (Lufia2CapsuleSavedOffsets(&memory, &cpu, NULL, NULL).flow != LUFIA2_EXECUTION_RETURNED) return 3;
    bus.bytes[0x7ff1a3u + id] = 27u;
    bus.bytes[0x7ff1aau + 3u * id] = 0x34u;
    bus.bytes[0x7ff1aau + 3u * id + 1u] = 0x12u;
    bus.bytes[0x7ff1aau + 3u * id + 2u] = 0x00u;
    for (unsigned i = 0u; i < 5u; ++i) bus.bytes[0x7ff180u + 5u * id + i] = (uint8_t)(0xa0u + i);
    for (unsigned i = 0u; i < 10u; ++i) bus.bytes[0x10dfu + i] = 0xffu;
    Lufia2ExecutionResult loaded = Lufia2CapsuleLoadSavedStats(&memory, &cpu, return_child, NULL);
    if (loaded.flow != LUFIA2_EXECUTION_RETURNED) return fail("load flow", id, loaded.flow, LUFIA2_EXECUTION_RETURNED);
    if (bus.bytes[0x10edu] != 27u) return fail("loaded level", id, bus.bytes[0x10edu], 27u);
    if (bus.bytes[0x113eu] != 0x34u || bus.bytes[0x113fu] != 0x12u || bus.bytes[0x1140u] != 0u) return fail("loaded 24-bit exp", id, bus.bytes[0x113eu], 0x34u);
    for (unsigned i = 0u; i < 5u; ++i) if (bus.bytes[0x10dfu + i] != 0xa0u + i) return fail("loaded stat", id, bus.bytes[0x10dfu + i], 0xa0u + i);
    for (unsigned i = 5u; i < 10u; ++i) if (bus.bytes[0x10dfu + i] != 0u) return fail("cleared stat tail", id, bus.bytes[0x10dfu + i], 0u);
    checks += 13u;
    bus.bytes[0x10edu] = 42u;
    bus.bytes[0x113eu] = 0x56u;
    bus.bytes[0x113fu] = 0x34u;
    bus.bytes[0x1140u] = 0x12u;
    for (unsigned i = 0u; i < 5u; ++i) bus.bytes[0x10dfu + i] = (uint8_t)(0x30u + i);
    Lufia2ExecutionResult stored = Lufia2CapsuleStoreSavedStats(&memory, &cpu, return_child, NULL);
    if (stored.flow != LUFIA2_EXECUTION_RETURNED) return fail("store flow", id, stored.flow, LUFIA2_EXECUTION_RETURNED);
    if (bus.bytes[0x7ff1a3u + id] != 42u) return fail("saved level", id, bus.bytes[0x7ff1a3u + id], 42u);
    if (bus.bytes[0x7ff1aau + 3u * id] != 0x56u || bus.bytes[0x7ff1aau + 3u * id + 1u] != 0x34u || bus.bytes[0x7ff1aau + 3u * id + 2u] != 0x12u) return fail("saved 24-bit exp", id, bus.bytes[0x7ff1aau + 3u * id], 0x56u);
    for (unsigned i = 0u; i < 5u; ++i) if (bus.bytes[0x7ff180u + 5u * id + i] != 0x30u + i) return fail("saved stat", id, bus.bytes[0x7ff180u + 5u * id + i], 0x30u + i);
    checks += 8u;
    for (unsigned capsule = 0u; capsule < 7u; ++capsule) {
        bus.bytes[0x11a3u] = (uint8_t)capsule;
        if (Lufia2CapsuleSavedOffsets(&memory, &cpu, NULL, NULL).flow != LUFIA2_EXECUTION_RETURNED)
            return fail("all-id offset flow", capsule, 0u, 1u);
        const unsigned exp_offset = 3u * capsule;
        const unsigned stat_offset = 5u * capsule;
        const uint8_t level = (uint8_t)(31u + capsule);
        const uint8_t exp[3] = {(uint8_t)(0x20u + capsule), (uint8_t)(0x40u + capsule), (uint8_t)(0x60u + capsule)};
        uint8_t stats[5];
        for (unsigned i = 0u; i < 5u; ++i) {
            stats[i] = (uint8_t)(0x80u + capsule * 5u + i);
            bus.bytes[0x7ff180u + stat_offset + i] = stats[i];
        }
        bus.bytes[0x7ff1a3u + capsule] = level;
        for (unsigned i = 0u; i < 3u; ++i)
            bus.bytes[0x7ff1aau + exp_offset + i] = exp[i];
        Lufia2ExecutionResult all_id_load = Lufia2CapsuleLoadSavedStats(
            &memory, &cpu, return_child, NULL);
        if (all_id_load.flow != LUFIA2_EXECUTION_RETURNED)
            return fail("all-id load flow", capsule, all_id_load.flow, LUFIA2_EXECUTION_RETURNED);
        if (bus.bytes[0x10edu] != level)
            return fail("all-id loaded level", capsule, bus.bytes[0x10edu], level);
        for (unsigned i = 0u; i < 3u; ++i)
            if (bus.bytes[0x113eu + i] != exp[i])
                return fail("all-id loaded exp", capsule, bus.bytes[0x113eu + i], exp[i]);
        for (unsigned i = 0u; i < 5u; ++i)
            if (bus.bytes[0x10dfu + i] != stats[i])
                return fail("all-id loaded stat", capsule, bus.bytes[0x10dfu + i], stats[i]);
        bus.bytes[0x10edu] = (uint8_t)(level + 40u);
        bus.bytes[0x113eu] = (uint8_t)(0xa0u + capsule);
        bus.bytes[0x113fu] = (uint8_t)(0xb0u + capsule);
        bus.bytes[0x1140u] = (uint8_t)(0xc0u + capsule);
        for (unsigned i = 0u; i < 5u; ++i)
            bus.bytes[0x10dfu + i] = (uint8_t)(0xd0u + capsule * 5u + i);
        Lufia2ExecutionResult all_id_store = Lufia2CapsuleStoreSavedStats(
            &memory, &cpu, return_child, NULL);
        if (all_id_store.flow != LUFIA2_EXECUTION_RETURNED)
            return fail("all-id store flow", capsule, all_id_store.flow, LUFIA2_EXECUTION_RETURNED);
        if (bus.bytes[0x7ff1a3u + capsule] != (uint8_t)(level + 40u))
            return fail("all-id saved level", capsule, bus.bytes[0x7ff1a3u + capsule], (uint8_t)(level + 40u));
        if (bus.bytes[0x7ff1aau + exp_offset] != (uint8_t)(0xa0u + capsule) ||
            bus.bytes[0x7ff1aau + exp_offset + 1u] != (uint8_t)(0xb0u + capsule) ||
            bus.bytes[0x7ff1aau + exp_offset + 2u] != (uint8_t)(0xc0u + capsule))
            return fail("all-id saved exp", capsule, bus.bytes[0x7ff1aau + exp_offset], (uint8_t)(0xa0u + capsule));
        for (unsigned i = 0u; i < 5u; ++i)
            if (bus.bytes[0x7ff180u + stat_offset + i] != (uint8_t)(0xd0u + capsule * 5u + i))
                return fail("all-id saved stat", capsule, bus.bytes[0x7ff180u + stat_offset + i], (uint8_t)(0xd0u + capsule * 5u + i));
        checks += 12u;
    }
    for (unsigned level = 98u; level <= 255u; level += 157u) {
        bus.bytes[0x10edu] = (uint8_t)level;
        Lufia2ExecutionResult capped = Lufia2CapsuleBuildLevelExperience(&memory, &cpu, return_child, NULL);
        if (capped.flow != LUFIA2_EXECUTION_RETURNED) return fail("cap flow", level, capped.flow, LUFIA2_EXECUTION_RETURNED);
        unsigned value = bus.bytes[0x1141u] | ((unsigned)bus.bytes[0x1142u] << 8) | ((unsigned)bus.bytes[0x1143u] << 16);
        if (value != 9999999u) return fail("cap value", level, value, 9999999u);
        checks += 2u;
    }
    for (unsigned capsule = 0u; capsule < 7u; ++capsule) {
        for (unsigned form = 1u; form <= 4u; ++form) {
            unsigned index = 5u * capsule + form - 1u;
            uint16_t record_offset = (uint16_t)(0x1000u + index * 0x10u);
            uint32_t table_entry = 0x97dcb8u + 2u * index;
            bus.bytes[0x11a3u] = (uint8_t)capsule;
            bus.bytes[0x11a4u] = (uint8_t)form;
            bus.bytes[table_entry] = (uint8_t)record_offset;
            bus.bytes[table_entry + 1u] = (uint8_t)(record_offset >> 8);
            Lufia2ExecutionResult form_index = Lufia2CapsuleFormIndex(&memory, &cpu, NULL, NULL);
            if (form_index.flow != LUFIA2_EXECUTION_RETURNED) return fail("form-index flow", index, form_index.flow, LUFIA2_EXECUTION_RETURNED);
            if ((cpu.accumulator & 0xffu) != index) return fail("form index", index, cpu.accumulator & 0xffu, index);
            Lufia2ExecutionResult resolved = Lufia2CapsuleResolveRecord(&memory, &cpu, NULL, NULL);
            if (resolved.flow != LUFIA2_EXECUTION_RETURNED) return fail("resolve flow", index, resolved.flow, LUFIA2_EXECUTION_RETURNED);
            unsigned got = bus.bytes[0x09c4u] | ((unsigned)bus.bytes[0x09c5u] << 8);
            unsigned expected = (uint16_t)(0xdcb8u + record_offset);
            if (got != expected) return fail("record pointer", index, got, expected);
            checks += 4u;
        }
    }
    const uint16_t source_mask = 0xa581u;
    bus.bytes[0x8ed8c3u + 2u * id] = (uint8_t)source_mask;
    bus.bytes[0x8ed8c3u + 2u * id + 1u] = (uint8_t)(source_mask >> 8);
    for (unsigned form = 1u; form <= 4u; ++form) {
        bus.bytes[0x11a4u] = (uint8_t)form;
        cpu.accumulator = (uint16_t)id;
        Lufia2ExecutionResult mask = Lufia2CapsuleBuildAbilityMask(&memory, &cpu);
        if (mask.flow != LUFIA2_EXECUTION_RETURNED) return fail("mask flow", form, mask.flow, LUFIA2_EXECUTION_RETURNED);
        uint16_t got = (uint16_t)(bus.bytes[0x11u] | ((uint16_t)bus.bytes[0x12u] << 8));
        uint16_t expected = (uint16_t)(source_mask << (3u * (form - 1u)));
        if (got != expected) return fail("ability mask", form, got, expected);
        ++checks;
    }
    const unsigned capsule_id = 2u, form = 2u, ability_id = 3u;
    const unsigned flag_address = 0x11cau + 2u * capsule_id;
    const unsigned record_index = 5u * capsule_id + form - 1u;
    const uint16_t record_offset = 0x1000u;
    const uint16_t record_pointer = (uint16_t)(0xdcb8u + record_offset);
    const unsigned record_byte = 0x970000u + record_pointer + 18u + ability_id;
    const unsigned ability_mask_address = 0x8ed8c3u + 2u * ability_id;
    const unsigned record_table_entry = 0x97dcb8u + 2u * record_index;
    bus.bytes[0x11a3u] = (uint8_t)capsule_id;
    bus.bytes[0x11a4u] = (uint8_t)form;
    bus.bytes[ability_mask_address] = 0x01u;
    bus.bytes[ability_mask_address + 1u] = 0u;
    bus.bytes[record_table_entry] = (uint8_t)record_offset;
    bus.bytes[record_table_entry + 1u] = (uint8_t)(record_offset >> 8);
    bus.bytes[record_byte] = 1u;
    bus.bytes[flag_address] = 0u;
    bus.bytes[flag_address + 1u] = 0u;
    cpu.accumulator = (uint16_t)ability_id;
    CapsuleChildContext child_context = {&memory};
    Lufia2ExecutionResult unlocked = Lufia2CapsuleUnlockAbility(&memory, &cpu, capsule_child, &child_context);
    if (unlocked.flow != LUFIA2_EXECUTION_RETURNED) return fail("unlock flow", ability_id, unlocked.flow, LUFIA2_EXECUTION_RETURNED);
    if (cpu.carry != 0u) return fail("unlock carry", ability_id, cpu.carry, 0u);
    if ((bus.bytes[flag_address] | ((uint16_t)bus.bytes[flag_address + 1u] << 8)) != 8u) return fail("unlocked flag", ability_id, bus.bytes[flag_address], 8u);
    checks += 3u;
    bus.bytes[record_byte] = 0u;
    bus.bytes[flag_address] = 0u;
    bus.bytes[flag_address + 1u] = 0u;
    cpu.accumulator = (uint16_t)ability_id;
    Lufia2ExecutionResult rejected = Lufia2CapsuleUnlockAbility(&memory, &cpu, capsule_child, &child_context);
    if (rejected.flow != LUFIA2_EXECUTION_RETURNED) return fail("rejected unlock flow", ability_id, rejected.flow, LUFIA2_EXECUTION_RETURNED);
    if (cpu.carry != 1u) return fail("rejected unlock carry", ability_id, cpu.carry, 1u);
    if (bus.bytes[flag_address] != 0u || bus.bytes[flag_address + 1u] != 0u) return fail("rejected unlock flag", ability_id, bus.bytes[flag_address], 0u);
    checks += 3u;
    bus.bytes[flag_address] = 8u;
    bus.bytes[flag_address + 1u] = 0u;
    cpu.accumulator = (uint16_t)ability_id;
    Lufia2ExecutionResult already_unlocked = Lufia2CapsuleUnlockAbility(&memory, &cpu, capsule_child, &child_context);
    if (already_unlocked.flow != LUFIA2_EXECUTION_RETURNED) return fail("already-unlocked flow", ability_id, already_unlocked.flow, LUFIA2_EXECUTION_RETURNED);
    if (cpu.carry != 1u) return fail("already-unlocked carry", ability_id, cpu.carry, 1u);
    if (bus.bytes[flag_address] != 8u || bus.bytes[flag_address + 1u] != 0u) return fail("already-unlocked flag", ability_id, bus.bytes[flag_address], 8u);
    checks += 3u;
    cpu.program_bank = 0x82u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.decimal = 0u;
    cpu.direct_page = 0u;
    cpu.stack = 0x1ff0u;
    for (unsigned feed_id = 0u; feed_id < 7u; ++feed_id) {
        bus.bytes[0x11a3u] = (uint8_t)feed_id;
        Lufia2ExecutionResult meter = Lufia2CapsuleGetFoodMeterAddress(&memory, &cpu);
        if (meter.flow != LUFIA2_EXECUTION_RETURNED) return fail("food meter flow", feed_id, meter.flow, LUFIA2_EXECUTION_RETURNED);
        if (cpu.x != 0x11c2u + feed_id) return fail("food meter address", feed_id, cpu.x, 0x11c2u + feed_id);
        checks += 2u;
    }
    const unsigned classify_id = 2u;
    bus.bytes[0x11a3u] = (uint8_t)classify_id;
    bus.bytes[0x0a06u] = 0x35u;
    bus.bytes[0x0a07u] = 0u;
    Lufia2ExecutionResult special_food = Lufia2CapsuleClassifyFood(&memory, &cpu);
    if (special_food.flow != LUFIA2_EXECUTION_RETURNED) return fail("special food flow", classify_id, special_food.flow, LUFIA2_EXECUTION_RETURNED);
    if (cpu.carry != 0u) return fail("special food carry", classify_id, cpu.carry, 0u);
    const uint16_t reversion_item = 0x0123u;
    const unsigned reversion_entry = 0x8ee4a8u + 2u * classify_id;
    bus.bytes[reversion_entry] = (uint8_t)reversion_item;
    bus.bytes[reversion_entry + 1u] = (uint8_t)(reversion_item >> 8);
    bus.bytes[0x0a06u] = (uint8_t)reversion_item;
    bus.bytes[0x0a07u] = (uint8_t)(reversion_item >> 8);
    Lufia2ExecutionResult reversion_food = Lufia2CapsuleClassifyFood(&memory, &cpu);
    if (reversion_food.flow != LUFIA2_EXECUTION_RETURNED) return fail("reversion food flow", classify_id, reversion_food.flow, LUFIA2_EXECUTION_RETURNED);
    if (cpu.carry != 0u) return fail("reversion food carry", classify_id, cpu.carry, 0u);
    bus.bytes[0x0a06u] = (uint8_t)(reversion_item + 1u);
    bus.bytes[0x0a07u] = (uint8_t)((reversion_item + 1u) >> 8);
    Lufia2ExecutionResult ordinary_food = Lufia2CapsuleClassifyFood(&memory, &cpu);
    if (ordinary_food.flow != LUFIA2_EXECUTION_RETURNED) return fail("ordinary food flow", classify_id, ordinary_food.flow, LUFIA2_EXECUTION_RETURNED);
    if (cpu.carry != 1u) return fail("ordinary food carry", classify_id, cpu.carry, 1u);
    checks += 6u;
    bus.bytes[0x11a4u] = 0xa5u;
    for (unsigned form_id = 0u; form_id < 7u; ++form_id) {
        const uint8_t synthetic_state = (uint8_t)(form_id % 5u);
        const uint8_t synthetic_type = (uint8_t)(0x60u + synthetic_state);
        bus.bytes[0x11a3u] = (uint8_t)form_id;
        bus.bytes[0x11bbu + form_id] = synthetic_state;
        bus.bytes[0x8ee485u + synthetic_state] = synthetic_type;
        Lufia2ExecutionResult refreshed = Lufia2CapsuleRefreshSelectedForm(&memory, &cpu);
        if (refreshed.flow != LUFIA2_EXECUTION_RETURNED) return fail("form refresh flow", form_id, refreshed.flow, LUFIA2_EXECUTION_RETURNED);
        if (bus.bytes[0x11a6u + form_id] != synthetic_type) return fail("mapped capsule form", form_id, bus.bytes[0x11a6u + form_id], synthetic_type);
        checks += 2u;
    }
    if (bus.bytes[0x11a4u] != 0xa5u) return fail("selected form isolation", 0u, bus.bytes[0x11a4u], 0xa5u);
    ++checks;
    /* A special-form state keeps bit $08; the refresh routine indexes it raw. */
    const unsigned special_state_id = 4u;
    const uint8_t special_state = 0x09u;
    const uint8_t special_state_type = 0xb9u;
    bus.bytes[0x11a3u] = (uint8_t)special_state_id;
    bus.bytes[0x11bbu + special_state_id] = special_state;
    bus.bytes[0x8ee485u + special_state] = special_state_type;
    Lufia2ExecutionResult special_state_refresh =
        Lufia2CapsuleRefreshSelectedForm(&memory, &cpu);
    if (special_state_refresh.flow != LUFIA2_EXECUTION_RETURNED)
        return fail("special-state form refresh flow", special_state_id,
                    special_state_refresh.flow, LUFIA2_EXECUTION_RETURNED);
    if (bus.bytes[0x11a6u + special_state_id] != special_state_type)
        return fail("special-state raw table index", special_state_id,
                    bus.bytes[0x11a6u + special_state_id], special_state_type);
    if (bus.bytes[0x11a4u] != 0xa5u)
        return fail("special-state selected form isolation", special_state_id,
                    bus.bytes[0x11a4u], 0xa5u);
    checks += 3u;
    for (unsigned feed_id = 0u; feed_id < 7u; ++feed_id) {
        const unsigned meter = 0x11c2u + feed_id;
        bus.bytes[0x11a3u] = (uint8_t)feed_id;
        bus.bytes[0x0004u] = 1u;
        bus.bytes[0x154fu] = 1u;
        bus.bytes[meter] = 0u;
        Lufia2ExecutionResult applied = Lufia2CapsuleApplyFoodUnit(
            &memory, &cpu, capsule_child, &child_context);
        if (applied.flow != LUFIA2_EXECUTION_RETURNED) return fail("food-unit flow", feed_id, applied.flow, LUFIA2_EXECUTION_RETURNED);
        if (bus.bytes[meter] != 1u) return fail("food-unit meter increment", feed_id, bus.bytes[meter], 1u);
        if (bus.bytes[0x154fu] != 0u) return fail("food-unit amount decrement", feed_id, bus.bytes[0x154fu], 0u);
        checks += 3u;
    }
    bus.bytes[0x11a3u] = 2u;
    bus.bytes[0x0004u] = 2u;
    bus.bytes[0x154fu] = 2u;
    bus.bytes[0x11c4u] = 7u;
    Lufia2ExecutionResult even_particle = Lufia2CapsuleApplyFoodUnit(
        &memory, &cpu, capsule_child, &child_context);
    if (even_particle.flow != LUFIA2_EXECUTION_RETURNED) return fail("even-particle flow", 2u, even_particle.flow, LUFIA2_EXECUTION_RETURNED);
    if (bus.bytes[0x11c4u] != 7u || bus.bytes[0x154fu] != 2u) return fail("even-particle no-op", 2u, bus.bytes[0x11c4u], 7u);
    checks += 2u;
    bus.bytes[0x0004u] = 3u;
    bus.bytes[0x11c4u] = 0x20u;
    Lufia2ExecutionResult capped_meter = Lufia2CapsuleApplyFoodUnit(
        &memory, &cpu, capsule_child, &child_context);
    if (capped_meter.flow != LUFIA2_EXECUTION_RETURNED) return fail("capped-meter flow", 2u, capped_meter.flow, LUFIA2_EXECUTION_RETURNED);
    if (bus.bytes[0x11c4u] != 0x20u) return fail("capped-meter saturation", 2u, bus.bytes[0x11c4u], 0x20u);
    if (bus.bytes[0x154fu] != 1u) return fail("capped-meter drains amount", 2u, bus.bytes[0x154fu], 1u);
    checks += 3u;
    bus.bytes[0x0004u] = 1u;
    bus.bytes[0x154fu] = 1u;
    bus.bytes[0x11c4u] = 0x1fu;
    Lufia2ExecutionResult reaches_cap = Lufia2CapsuleApplyFoodUnit(
        &memory, &cpu, capsule_child, &child_context);
    if (reaches_cap.flow != LUFIA2_EXECUTION_RETURNED) return fail("reach-cap flow", 2u, reaches_cap.flow, LUFIA2_EXECUTION_RETURNED);
    if (bus.bytes[0x11c4u] != 0x20u) return fail("reach-cap increment", 2u, bus.bytes[0x11c4u], 0x20u);
    checks += 2u;
    printf("capsule resume harness: %u checks passed\n", checks);
    free(bus.bytes);
    return 0;
}
