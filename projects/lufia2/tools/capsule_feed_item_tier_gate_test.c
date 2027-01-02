#include "core/cpu_internal.h"
#include "lufia2/item.h"
#include "lufia2/party.h"
#include "system/wram.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, CAPSULE_ID = 2u, ITEM_ID = 0x40u,
       ITEM_FIELDS = WRAM_RECORD_BUFFER + 0x0du,
       ITEM_VALUE = WRAM_RECORD_BUFFER + 0x12u,
       INVENTORY_SLOT = 3u, INVENTORY_SLOT_OFFSET = INVENTORY_SLOT * 2u,
       INITIAL_ITEM_QUANTITY = 2u, ITEM_POINTER_TABLE = 0x96cf69u,
       ITEM_NAME_TABLE = 0x9ec7e8u, ITEM_RECORD_ADDRESS = 0x96d000u,
       ITEM_RECORD_OFFSET = 0xd000u };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    unsigned consume;
    unsigned packed_count;
    unsigned describe;
    unsigned cache_toggle;
    unsigned form_advance;
    unsigned cursor_reset;
    unsigned finish_menu;
    unsigned record_load;
    unsigned selected_item;
       unsigned advance_calls;
       unsigned advance_animation_steps;
       unsigned advance_stat_refresh;
       unsigned special_apply;
    uint8_t bad;
} ChildState;

static uint32_t Address(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if ((bank < 0x40u || (bank >= 0x80u && bank <= 0xbfu)) && offset < 0x2000u)
        return 0x7e0000u | offset;
    return address & 0x00ffffffu;
}
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[Address(address)];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[Address(address)] = value;
}
static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8));
}
typedef struct AdvanceChildSpec {
    uint16_t site;
    uint32_t target;
    uint8_t frame_size;
} AdvanceChildSpec;
static const AdvanceChildSpec advance_prefix[] = {
    {0xc78eu, 0x82c492u, 2u}, {0xc796u, 0x82d150u, 2u},
    {0xc7a1u, 0x8283ebu, 2u}, {0xc7aau, 0x8283ebu, 2u},
    {0xc7b3u, 0x868b55u, 3u}, {0xc7b9u, 0x8096ccu, 3u},
    {0xc7bdu, 0x809692u, 3u}
};
static const AdvanceChildSpec advance_suffix[] = {
    {0xc7ccu, 0x828345u, 2u}, {0xc7d1u, 0x8093feu, 3u},
    {0xc7d5u, 0x82d4eeu, 2u}, {0xc7d8u, 0x82d577u, 2u},
    {0xc7ddu, 0x82cf9du, 2u}, {0xc7e8u, 0x8283ebu, 2u},
    {0xc7f1u, 0x868b55u, 3u}, {0xc7f8u, 0x82c482u, 2u},
    {0xc7feu, 0x82c53au, 2u}, {0xc801u, 0x82c492u, 2u},
    {0xc807u, 0x82c818u, 2u}, {0xc80du, 0x8093feu, 3u},
    {0xc811u, 0x82836au, 2u}, {0xc814u, 0x82d270u, 2u}
};
static uint8_t AdvanceChild(void *context, Lufia2CpuState *cpu, uint32_t target,
                            uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    const unsigned call = state->advance_calls;
    AdvanceChildSpec expected;
    if (call < sizeof(advance_prefix) / sizeof(advance_prefix[0])) {
        expected = advance_prefix[call];
    } else if (call < sizeof(advance_prefix) / sizeof(advance_prefix[0]) + 64u) {
        expected = (AdvanceChildSpec){0xc7c4u, 0x868b55u, 3u};
        ++state->advance_animation_steps;
    } else {
        const unsigned index = call - (unsigned)(sizeof(advance_prefix) / sizeof(advance_prefix[0])) - 64u;
        if (index >= sizeof(advance_suffix) / sizeof(advance_suffix[0])) goto bad;
        expected = advance_suffix[index];
    }
    if ((uint16_t)site != expected.site || target != expected.target ||
        frame_size != expected.frame_size) goto bad;
    Lufia2ExecutionResult result;
    if (target == 0x82c492u) {
        result = Lufia2CapsuleGetFoodMeterAddress(state->memory, cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED) goto bad;
    } else if (target == 0x82c482u) {
        result = Lufia2CapsuleGetStatusAddress(state->memory, cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED) goto bad;
    } else if (target == 0x82c53au) {
        result = Lufia2CapsuleRefreshSelectedForm(state->memory, cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED) goto bad;
    } else if (target == 0x82d270u) {
        ++state->advance_stat_refresh;
    }
    if (frame_size == 2u) SimulateRtsFrame(state->memory, cpu);
    else SimulateRtlFrame(state->memory, cpu);
    ++state->advance_calls;
    return 1u;
bad:
    state->bad = 1u;
    return 0u;
}
static uint16_t Read16(Bus *bus, uint32_t address) {
    return (uint16_t)(Read(bus, address) | ((uint16_t)Read(bus, address + 1u) << 8));
}
static uint8_t Ret(void *context, Lufia2CpuState *cpu, uint32_t target,
                   uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    Lufia2ExecutionResult result;
    switch (target) {
    case 0x82fbeeu:
        if (site != 0x82c687u || frame_size != 2u) goto bad;
        result = Lufia2InventoryReadSelectedItem(state->memory, cpu, Ret, state);
        if (result.flow != LUFIA2_EXECUTION_RETURNED) goto bad;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x81f1c5u:
        if (site != 0x82fbfeu || frame_size != 3u) goto bad;
        state->selected_item = Read16((Bus *)state->memory->context, 0x7e0a06u);
        result = Lufia2LoadItemRecord(state->memory, cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED) goto bad;
        ++state->record_load;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    case 0x82cc3cu:
        if (site != 0x82c695u || frame_size != 2u) goto bad;
        result = Lufia2CapsuleCheckMenuForm(state->memory, cpu, Ret, state);
        if (result.flow != LUFIA2_EXECUTION_RETURNED) goto bad;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x82cc58u:
        if (site != 0x82c69au || frame_size != 2u) goto bad;
        result = Lufia2CapsuleApplySpecialFood(state->memory, cpu, Ret, state);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82ccf7u)
            goto bad;
        ++state->special_apply;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x82c482u:
        if ((site != 0x82cc3cu && site != 0x82cc6du &&
             site != 0x82cc90u && site != 0x82ccb1u) || frame_size != 2u) goto bad;
        result = Lufia2CapsuleGetStatusAddress(state->memory, cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED) goto bad;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x80953bu:
        if ((site != 0x82c6a4u && site != 0x82ccd4u) || frame_size != 3u) goto bad;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    case 0x82fad0u:
        if ((site != 0x82c6b0u && site != 0x82cccdu) || frame_size != 2u ||
            cpu->accumulator != 1u || cpu->x != INVENTORY_SLOT_OFFSET) goto bad;
        result = Lufia2ItemSubtractSlotQuantity(state->memory, cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED) goto bad;
        ++state->consume;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x82c647u:
        if (site != 0x82c6b5u || frame_size != 2u) goto bad;
        result = Lufia2CapsuleClassifyFood(state->memory, cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED) goto bad;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x82fc97u:
        if (site != 0x82c6d0u || frame_size != 2u || cpu->x != ITEM_ID ||
            cpu->accumulator != 1u) goto bad;
        ++state->packed_count;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x82c4f4u:
        if ((site != 0x82c6f4u && site != 0x82c702u && site != 0x82c714u) ||
            frame_size != 2u) goto bad;
        result = Lufia2CapsuleGetFormAddress(state->memory, cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED) goto bad;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x82cbd2u:
        if (site != 0x82c6ffu || frame_size != 2u) goto bad;
        ++state->describe;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x82c784u:
        if ((site != 0x82c758u && site != 0x82c747u) || frame_size != 2u) goto bad;
        ++state->cache_toggle;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x82c492u:
        if (site != 0x82c75bu || frame_size != 2u) goto bad;
        result = Lufia2CapsuleGetFoodMeterAddress(state->memory, cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED) goto bad;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x82c78eu:
        if (site != 0x82c765u || frame_size != 2u) goto bad;
        result = Lufia2CapsuleAdvanceForm(state->memory, cpu, AdvanceChild, state);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82c817u ||
            state->advance_calls != 85u || state->advance_animation_steps != 64u ||
            state->advance_stat_refresh != 1u) goto bad;
        ++state->form_advance;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x82d13au:
        if (site != 0x82c768u || frame_size != 2u) goto bad;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x82c5a2u:
        if (site != 0x82c76bu || frame_size != 2u) goto bad;
        ++state->cursor_reset;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x82c672u:
        if (site != 0x82c74au || frame_size != 2u) goto bad;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x829330u:
        if (site != 0x82c753u || frame_size != 2u) goto bad;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x829353u:
        if ((site != 0x82ccdau && site != 0x82cce5u && site != 0x82ccedu) ||
            frame_size != 2u) goto bad;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x8093feu:
        if ((site != 0x82ccdfu && site != 0x82ccf3u) || frame_size != 3u) goto bad;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    case 0x82c818u:
        if (site != 0x82cce8u || frame_size != 2u) goto bad;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x8297e3u:
        if (site != 0x82ccfau || frame_size != 2u) goto bad;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x868b55u:
        if (site != 0x82c76eu || frame_size != 3u) goto bad;
        ++state->finish_menu;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    case 0x8283ebu:
        if (site != 0x82c77au || frame_size != 2u) goto bad;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x82ac84u:
        if (site != 0x82c77fu || frame_size != 2u) goto bad;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    default:
        goto bad;
    }
bad:
    state->bad = 1u;
    return 0u;
}

typedef struct Fixture {
    uint16_t value;
    uint8_t initial_tier;
    uint8_t form;
    uint8_t item_counter_gate;
    uint8_t meter;
    uint8_t expected_tier;
    uint8_t accepted;
    uint8_t advance;
    uint8_t counter_increment;
    uint8_t cache_toggle;
    uint8_t reduction_amount;
} Fixture;

static void PrepareItemRecord(Bus *bus, const Fixture *fixture) {
    static const uint8_t name[12] = {
        'F', 'E', 'E', 'D', ' ', 'T', 'E', 'S', 'T', ' ', ' ', ' '
    };
    const uint32_t pointer = ITEM_POINTER_TABLE + 2u * ITEM_ID;
    const uint32_t name_address = ITEM_NAME_TABLE + 12u * ITEM_ID;
    const uint16_t record_pointer = (uint16_t)(ITEM_RECORD_OFFSET - 0xcf69u);
    Write16(bus, pointer, record_pointer);
    for (unsigned i = 0u; i < sizeof(name); ++i)
        Write(bus, name_address + i, name[i]);
    Write(bus, ITEM_RECORD_ADDRESS, 0u);
    Write(bus, ITEM_RECORD_ADDRESS + 1u,
          fixture->item_counter_gate ? 0x80u : 0u);
    Write16(bus, ITEM_RECORD_ADDRESS + 5u, fixture->value);
}

static int RunCase(const Fixture *fixture) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Write(&bus, 0x7e11a3u, CAPSULE_ID);
    Write(&bus, 0x7e11a4u, fixture->form);
    Write(&bus, 0x7e11bbu + CAPSULE_ID, fixture->form);
    Write(&bus, 0x7e11a6u + CAPSULE_ID, fixture->initial_tier);
    Write(&bus, 0x7e11c2u + CAPSULE_ID, fixture->meter);
    Write(&bus, 0x7e11bbu + CAPSULE_ID, fixture->form);
    Write(&bus, 0x8ee487u, 4u); /* form-state 2 maps to synthetic form 4 */
    Write(&bus, 0x8ee488u, 5u);
    Write(&bus, 0x8ee489u, 6u);
    Write(&bus, 0x7e14afu, INVENTORY_SLOT_OFFSET);
    Write16(&bus, 0x7e0a06u, ITEM_ID);
    Write16(&bus, 0x7e0000u + WRAM_INVENTORY_PACKED_ITEMS + INVENTORY_SLOT_OFFSET,
            (uint16_t)(ITEM_ID | (INITIAL_ITEM_QUANTITY << 9u)));
    PrepareItemRecord(&bus, fixture);
    Write16(&bus, 0x8ee4acu, 0x44u);
    static const uint16_t thresholds[] = {
        100u, 200u, 300u, 500u, 1000u, 2000u, 4000u, 8000u,
        12000u, 20000u, 30000u, 40000u, 50000u, 0xfffeu, 0xffffu
    };
    for (unsigned i = 0u; i < sizeof(thresholds) / sizeof(thresholds[0]); ++i)
        Write16(&bus, 0x8ee466u + 2u * i, thresholds[i]);
    if (fixture->initial_tier != 0u && fixture->value < 0x00c8u) {
        const unsigned reduced_tier = fixture->initial_tier - 1u;
        const unsigned amount_index = 4u * (fixture->form - 1u) + (reduced_tier >> 2u);
        Write(&bus, 0x8ee48au + amount_index, fixture->reduction_amount);
    }

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x82u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    ChildState child = {.memory = &memory};
    const Lufia2ExecutionResult result = Lufia2CapsuleFeedItem(
        &memory, &cpu, Ret, &child);
    const unsigned form_after = Read(&bus, 0x7e11a6u + CAPSULE_ID);
    const unsigned packed_inventory_after = Read16(&bus,
        0x7e0000u + WRAM_INVENTORY_PACKED_ITEMS + INVENTORY_SLOT_OFFSET);
    const unsigned expected_advances = fixture->advance ? 1u : 0u;
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && !child.bad &&
        child.consume == 1u && child.packed_count == fixture->counter_increment &&
        child.record_load == 1u && child.selected_item == ITEM_ID &&
        child.describe == fixture->accepted && child.cache_toggle == fixture->cache_toggle &&
        child.form_advance == expected_advances &&
        child.cursor_reset == 1u && child.finish_menu == 1u &&
        form_after == (fixture->advance ? 4u : fixture->expected_tier) &&
        (!fixture->advance || (Read(&bus, 0x7e11a4u) == 2u &&
          Read(&bus, 0x7e11bdu) == 2u && Read(&bus, 0x7e11a8u) == 4u &&
          Read(&bus, 0x7e11c4u) == 0u)) && cpu.stack == 0x1ff0u &&
        packed_inventory_after == (ITEM_ID | ((INITIAL_ITEM_QUANTITY - 1u) << 9u)) &&
        cpu.program_bank == 0x82u && !cpu.carry;
    if (!ok)
        fprintf(stderr,
            "feed tier failed: value=%u form=%u tier=%u→%u expected=%u meter=%u flow=%u remove=%u count=%u describe=%u cache=%u advance=%u cursor=%u finish=%u bad=%u stack=$%04X\n",
            fixture->value, fixture->form, fixture->initial_tier, form_after,
            fixture->expected_tier, fixture->meter, result.flow, child.consume,
            child.packed_count, child.describe, child.cache_toggle, child.form_advance,
            child.cursor_reset, child.finish_menu, child.bad, cpu.stack);
    free(bus.bytes);
    return ok;
}

static int RunEmptySelectedSlot(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Write(&bus, 0x7e14afu, INVENTORY_SLOT_OFFSET);
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x82u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    ChildState child = {.memory = &memory};
    const Lufia2ExecutionResult result = Lufia2CapsuleFeedItem(
        &memory, &cpu, Ret, &child);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && !child.bad &&
        cpu.carry && child.record_load == 0u && child.consume == 0u &&
        child.finish_menu == 0u && cpu.stack == 0x1ff0u;
    if (!ok)
        fprintf(stderr, "empty selected capsule-feed slot failed: flow=%u carry=%u load=%u consume=%u finish=%u bad=%u stack=$%04X\n",
            result.flow, cpu.carry, child.record_load, child.consume,
            child.finish_menu, child.bad, cpu.stack);
    free(bus.bytes);
    return ok;
}

static int RunSpecialFeedItem(uint8_t reverting) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const uint32_t packed = 0x7e0000u + WRAM_INVENTORY_PACKED_ITEMS + INVENTORY_SLOT_OFFSET;
    Write(&bus, 0x7e11a3u, CAPSULE_ID);
    Write(&bus, 0x7e11a4u, 2u);
    Write(&bus, 0x7e11bbu + CAPSULE_ID, reverting ? 0x0du : 1u);
    Write(&bus, 0x7e14afu, INVENTORY_SLOT_OFFSET);
    Write16(&bus, packed, ITEM_ID | (INITIAL_ITEM_QUANTITY << 9u));
    Write16(&bus, 0x8ee49au + 2u * CAPSULE_ID, reverting ? 0x222u : ITEM_ID);
    Write16(&bus, 0x8ee4a8u + 2u * CAPSULE_ID, reverting ? ITEM_ID : 0x222u);
    Write(&bus, 0x8ee4b6u + 2u * CAPSULE_ID, reverting ? 3u : 2u);
    Fixture fixture = {0u, 0u, 2u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u};
    PrepareItemRecord(&bus, &fixture);
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x82u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    ChildState child = {.memory = &memory};
    const Lufia2ExecutionResult result = Lufia2CapsuleFeedItem(
        &memory, &cpu, Ret, &child);
    const uint16_t inventory_after = Read16(&bus, packed);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && !child.bad &&
        child.special_apply == 1u && child.consume == 1u &&
        child.finish_menu == 1u && inventory_after == (ITEM_ID | ((INITIAL_ITEM_QUANTITY - 1u) << 9u)) &&
        Read(&bus, 0x7e11bbu + CAPSULE_ID) == (reverting ? 5u : 9u) &&
        Read(&bus, 0x7e11a4u) == (reverting ? 3u : 5u) && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x82u;
    if (!ok)
        fprintf(stderr, "special FeedItem integration failed: flow=%u apply=%u consume=%u state=%u form=%u item=$%04X cursor=%u finish=%u bad=%u stack=$%04X\n",
            result.flow, child.special_apply, child.consume,
            Read(&bus, 0x7e11bbu + CAPSULE_ID), Read(&bus, 0x7e11a4u),
            inventory_after, child.cursor_reset, child.finish_menu, child.bad, cpu.stack);
    free(bus.bytes);
    return ok;
}

int main(void) {
    static const Fixture fixtures[] = {
        {199u, 0u, 1u, 0u, 16u, 0u, 0u, 0u, 1u, 0u, 0u},
        {200u, 0u, 1u, 0u, 32u, 1u, 1u, 1u, 1u, 1u, 0u},
        {201u, 0u, 1u, 1u, 31u, 2u, 1u, 0u, 0u, 1u, 0u},
        {200u, 1u, 1u, 1u, 10u, 1u, 1u, 0u, 0u, 1u, 0u},
        {199u, 5u, 2u, 1u, 10u, 4u, 0u, 0u, 0u, 1u, 1u},
        {199u, 5u, 2u, 1u, 10u, 5u, 0u, 0u, 0u, 0u, 0u},
        {199u, 4u, 2u, 1u, 10u, 3u, 0u, 0u, 0u, 1u, 1u},
        {65533u, 0u, 1u, 1u, 0u, 13u, 1u, 0u, 0u, 1u, 0u},
        {65534u, 0u, 1u, 1u, 0u, 13u, 1u, 0u, 0u, 1u, 0u},
        {65535u, 0u, 1u, 1u, 0u, 14u, 1u, 0u, 0u, 1u, 0u}
    };
    for (unsigned i = 0u; i < sizeof(fixtures) / sizeof(fixtures[0]); ++i)
        if (!RunCase(&fixtures[i])) return 1;
    if (!RunEmptySelectedSlot()) return 1;
    if (!RunSpecialFeedItem(0u) || !RunSpecialFeedItem(1u)) return 1;
    printf("Capsule FeedItem: %zu ordinary tier cases, empty-slot route, and evolution/reversion special-food integrations passed\n",
        sizeof(fixtures) / sizeof(fixtures[0]));
    return 0;
}
