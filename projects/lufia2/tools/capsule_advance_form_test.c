#include "core/cpu_internal.h"
#include "lufia2/party.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, CAPSULE_ID = 2u, CHILD_COUNT = 85u,
       FORM_STATE = 0x7e11bdu, FORM_VALUE = 0x7e11a8u,
       FOOD_METER = 0x7e11c4u, FORM_TYPE_TABLE = 0x8ee487u };

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    unsigned calls;
    unsigned animation_steps;
    unsigned stat_refresh_calls;
    uint8_t bad;
} ChildState;
typedef struct ChildSpec {
    uint16_t site;
    uint32_t target;
    uint8_t frame;
} ChildSpec;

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

static const ChildSpec prefix[] = {
    {0xc78eu, 0x82c492u, 2u}, {0xc796u, 0x82d150u, 2u},
    {0xc7a1u, 0x8283ebu, 2u}, {0xc7aau, 0x8283ebu, 2u},
    {0xc7b3u, 0x868b55u, 3u}, {0xc7b9u, 0x8096ccu, 3u},
    {0xc7bdu, 0x809692u, 3u}
};
static const ChildSpec suffix[] = {
    {0xc7ccu, 0x828345u, 2u}, {0xc7d1u, 0x8093feu, 3u},
    {0xc7d5u, 0x82d4eeu, 2u}, {0xc7d8u, 0x82d577u, 2u},
    {0xc7ddu, 0x82cf9du, 2u}, {0xc7e8u, 0x8283ebu, 2u},
    {0xc7f1u, 0x868b55u, 3u}, {0xc7f8u, 0x82c482u, 2u},
    {0xc7feu, 0x82c53au, 2u}, {0xc801u, 0x82c492u, 2u},
    {0xc807u, 0x82c818u, 2u}, {0xc80du, 0x8093feu, 3u},
    {0xc811u, 0x82836au, 2u}, {0xc814u, 0x82d270u, 2u}
};

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    const unsigned call = state->calls;
    const uint16_t offset = (uint16_t)site;
    ChildSpec expected;
    if (call < sizeof(prefix) / sizeof(prefix[0])) {
        expected = prefix[call];
    } else if (call < sizeof(prefix) / sizeof(prefix[0]) + 64u) {
        expected = (ChildSpec){0xc7c4u, 0x868b55u, 3u};
        ++state->animation_steps;
    } else {
        const unsigned i = call - (unsigned)(sizeof(prefix) / sizeof(prefix[0])) - 64u;
        if (i >= sizeof(suffix) / sizeof(suffix[0])) goto bad;
        expected = suffix[i];
    }
    if (offset != expected.site || target != expected.target || frame_size != expected.frame)
        goto bad;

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
        ++state->stat_refresh_calls;
    }
    if (frame_size == 2u)
        SimulateRtsFrame(state->memory, cpu);
    else
        SimulateRtlFrame(state->memory, cpu);
    ++state->calls;
    return 1u;
bad:
    state->bad = 1u;
    return 0u;
}

int main(void) {
    Bus bus = { .bytes = calloc(BUS_SIZE, 1u) };
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    Lufia2CpuState cpu = { 0 };
    ChildState state = { .memory = &memory };
    cpu.program_bank = 0x82u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    Write(&bus, WRAM_CAPSULE_SELECTED_ID, CAPSULE_ID);
    Write(&bus, WRAM_CAPSULE_SELECTED_FORM, 1u);
    Write(&bus, FORM_STATE, 1u);
    Write(&bus, FOOD_METER, 7u);
    Write(&bus, FORM_TYPE_TABLE, 4u); /* form-state 2 maps to synthetic form 4 */
    Write(&bus, FORM_TYPE_TABLE + 1u, 5u);
    Write(&bus, FORM_TYPE_TABLE + 2u, 6u);

    const Lufia2ExecutionResult result =
        Lufia2CapsuleAdvanceForm(&memory, &cpu, Child, &state);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x82c817u &&
        state.calls == CHILD_COUNT && state.animation_steps == 64u &&
        state.stat_refresh_calls == 1u && !state.bad &&
        Read(&bus, WRAM_CAPSULE_SELECTED_FORM) == 2u &&
        Read(&bus, FORM_STATE) == 2u && Read(&bus, FORM_VALUE) == 4u &&
        Read(&bus, FOOD_METER) == 0u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x82u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit && !cpu.decimal &&
        !cpu.direct_page;
    if (!ok) {
        fprintf(stderr, "capsule advance form flow=%u pc=$%06X calls=%u anim=%u stat=%u bad=%u selected=%u state=%u form=%u meter=%u S=$%04X\n",
                (unsigned)result.flow, result.pc, state.calls, state.animation_steps,
                state.stat_refresh_calls, state.bad,
                Read(&bus, WRAM_CAPSULE_SELECTED_FORM), Read(&bus, FORM_STATE),
                Read(&bus, FORM_VALUE), Read(&bus, FOOD_METER), cpu.stack);
    }
    free(bus.bytes);
    if (!ok) return 1;
    puts("capsule form advance: actual 64-step transition updates selected/stored form, mapped form, and clears meter");
    return 0;
}
