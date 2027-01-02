#include "core/cpu_internal.h"
#include "core/joypad.h"
#include "lufia2/field.h"
#include "system/dp_scratch.h"
#include "system/wram.h"
#include "text/text_internal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, ACTOR_SLOT = 8u, TYPING_SOUND = 0x1260u,
       PROMPT_ELAPSED = 0x1266u, SCRIPT_BASE = 0x099eu,
       SCRIPT_BASE_BANK = 0x09a0u };

typedef struct Bus {
    uint8_t *bytes;
    const Lufia2Memory *memory;
    unsigned calls;
    uint8_t failed;
} Bus;

enum { SCENE_BANK = 0x87u, SCENE_BASE = 0x8000u,
       SCENE_GROUP_LIST_POINTER = 0x8006u, SCENE_LIST = 0x8020u };

static uint32_t Canonical(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16u);
    const uint16_t offset = (uint16_t)address;
    if ((bank < 0x40u || (bank >= 0x80u && bank <= 0xbfu)) && offset < 0x2000u)
        return 0x7e0000u | offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[Canonical(address)] = value;
}

static void Put16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8u));
}

static uint8_t VariantLookup(void *context, Lufia2CpuState *cpu,
                             uint32_t target, uint32_t site, uint8_t frame_size) {
    Bus *bus = context;
    if (target != 0x80bf92u || site != 0x80c1e6u || frame_size != 3u ||
        cpu->accumulator != 0x23u) {
        bus->failed = 1u;
        return 0u;
    }
    cpu->carry = 0u;
    SimulateRtlFrame(bus->memory, cpu);
    return 1u;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Bus *bus = context;
    static const uint32_t targets[] = {
        0x83ab4fu, 0x80bfe7u, 0x80ad39u, 0x83bb76u, 0x80c1dfu
    };
    static const uint32_t sites[] = {
        0x83bb10u, 0x83bb1fu, 0x83bb65u, 0x83bb69u, 0x83bb6du
    };
    if (bus->calls >= 5u || target != targets[bus->calls] ||
        site != sites[bus->calls] ||
        frame_size != (bus->calls == 3u ? 2u : 3u)) {
        bus->failed = 1u;
        return 0u;
    }
    ++bus->calls;
    if (target == 0x80bfe7u) {
        cpu->program_bank = 0x80u;
        const Lufia2ExecutionResult selected =
            Lufia2SceneScriptSelectRecord(bus->memory, cpu);
        if (selected.flow != LUFIA2_EXECUTION_RETURNED ||
            selected.pc != 0x80bff9u) {
            bus->failed = 1u;
            return 0u;
        }
    }
    if (target == 0x83bb76u) {
        const Lufia2ExecutionResult prepared =
            Lufia2FieldPrepareEventControl(bus->memory, cpu);
        if (prepared.flow != LUFIA2_EXECUTION_RETURNED ||
            prepared.pc != 0x83bb92u) {
            bus->failed = 1u;
            return 0u;
        }
        SimulateRtsFrame(bus->memory, cpu);
        return 1u;
    }
    if (target == 0x80c1dfu) {
        cpu->program_bank = 0x80u;
        const Lufia2ExecutionResult nested = Lufia2FieldSelectInteractionVariant(
            bus->memory, cpu, VariantLookup, bus);
        if (nested.flow != LUFIA2_EXECUTION_RETURNED || nested.pc != 0x80c1fcu) {
            bus->failed = 1u;
            return 0u;
        }
    }
    SimulateRtlFrame(bus->memory, cpu);
    cpu->program_bank = (uint8_t)(site >> 16u);
    return 1u;
}

static uint8_t FieldTimerChild(void *context, Lufia2CpuState *cpu,
                               uint32_t target, uint32_t site,
                               uint8_t frame_size) {
    Bus *bus = context;
    static const uint32_t targets[] = {0x848000u, 0x80c21au};
    static const uint32_t sites[] = {0x809c72u, 0x809c76u};
    static const uint8_t frames[] = {3u, 2u};
    if (bus->calls < 5u || bus->calls >= 7u ||
        target != targets[bus->calls - 5u] ||
        site != sites[bus->calls - 5u] ||
        frame_size != frames[bus->calls - 5u]) {
        bus->failed = 1u;
        return 0u;
    }
    ++bus->calls;
    if (frame_size == 3u)
        SimulateRtlFrame(bus->memory, cpu);
    else
        SimulateRtsFrame(bus->memory, cpu);
    cpu->program_bank = (uint8_t)(site >> 16u);
    return 1u;
}

int main(void) {
    Bus bus = {0};
    bus.bytes = calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    bus.memory = &memory;
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.x = ACTOR_SLOT;
    Write(&bus, 0x7e0000u | (WRAM_ACTOR_ID + ACTOR_SLOT), 0x23u);
    Write(&bus, 0x7e0000u | (WRAM_ACTOR_TILE_X + ACTOR_SLOT), 6u);
    Write(&bus, 0x7e0000u | (WRAM_ACTOR_TILE_Y + ACTOR_SLOT), 5u);
    Write(&bus, 0x7e0000u | (WRAM_ACTOR_TILE_X), 5u);
    Write(&bus, 0x7e0000u | (WRAM_ACTOR_TILE_Y), 5u);
    Write(&bus, 0x7e0000u | (WRAM_UNK_7E1291 + ACTOR_SLOT), 0xa0u);
    Write(&bus, DP_ACTOR_SLOT, ACTOR_SLOT);
    Put16(&bus, 0x7e0000u | WRAM_SCENE_RECORD_BASE, SCENE_BASE);
    Write(&bus, 0x7e0000u | WRAM_SCENE_RECORD_BANK, SCENE_BANK);
    Put16(&bus, ((uint32_t)SCENE_BANK << 16u) | SCENE_GROUP_LIST_POINTER,
          (uint16_t)(SCENE_LIST - SCENE_BASE));
    Write(&bus, ((uint32_t)SCENE_BANK << 16u) | SCENE_LIST, 0x23u);
    Put16(&bus, ((uint32_t)SCENE_BANK << 16u) | (SCENE_LIST + 1u), 0x0100u);
    Write(&bus, ((uint32_t)SCENE_BANK << 16u) | (SCENE_LIST + 3u), 0xffu);
    Write(&bus, ((uint32_t)SCENE_BANK << 16u) | 0x8100u, 0x0bu); /* CHOICE */
    Put16(&bus, 0x80ca2au, 0x9f37u); /* actual CHOICE handler */
    Put16(&bus, 0x80ca16u, 0x9db3u); /* actual WAIT_FOR_BUTTON handler */
    Put16(&bus, 0x80ca48u, 0xa392u); /* actual SET_FLAG handler */
    Put16(&bus, 0x80ca3eu, 0xa288u); /* actual GOTO_IF_FLAG handler */
    for (unsigned bit = 0u; bit < 8u; ++bit)
        Write(&bus, 0x80be45u + bit, (uint8_t)(1u << bit));

    const Lufia2ExecutionResult result = Lufia2FieldTryActorInteraction(
        &memory, &cpu, Child, &bus);
    const int interaction_ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x83bb72u && !cpu.carry && bus.calls == 5u && !bus.failed &&
        Read(&bus, 0x7e0000u | WRAM_FIELD_INTERACTION_ACTOR_ID) == 0x23u &&
        Read(&bus, 0x7e0000u | WRAM_FIELD_INTERACTION_FACING_ACTOR_ID) == 0x23u &&
        Read(&bus, 0x7e0000u | WRAM_UNK_7E09B7) == 0x00u &&
        Read(&bus, 0x7e0000u | (WRAM_UNK_7E09B7 + 1u)) == 0x81u &&
        Read(&bus, 0x7e0000u | WRAM_SCENE_SCRIPT_BANK) == SCENE_BANK &&
        Read(&bus, 0x7e0000u | (WRAM_ACTOR_STATE + ACTOR_SLOT)) == 1u &&
        Read(&bus, 0x7e0000u | (WRAM_ACTOR_FACING + ACTOR_SLOT)) == 2u &&
        Read(&bus, 0x7e0000u | (WRAM_UNK_7E066A + ACTOR_SLOT)) == 2u &&
        Read(&bus, 0x7e0000u | TYPING_SOUND) == 0x4au &&
        Read(&bus, 0x7e0000u | WRAM_TEXT_STATE) == 0x80u &&
        Read(&bus, 0x7e0000u | WRAM_UNK_7E09B7) == 0x00u &&
        Read(&bus, 0x7e0000u | (WRAM_UNK_7E09B7 + 1u)) == 0x81u &&
        Read(&bus, 0x7e0000u | TEXT_CALLER_BANK) == 0u &&
        Read(&bus, 0x7e0000u | TEXT_RETURN_BANK) == 0u &&
        Read(&bus, 0x7e0000u | TEXT_WINDOW_TILE_BASE) == 0u &&
        Read(&bus, 0x7e0000u | (TEXT_WINDOW_TILE_BASE + 1u)) == 0u &&
        Read(&bus, WRAM_FIELD_CONTROL_CHANGE_PENDING) == 0xffu &&
        Read(&bus, TEXT_PRINT_COUNTDOWN) == 0u &&
        cpu.program_bank == 0x83u && cpu.data_bank == 0x7eu &&
        cpu.stack == 0x1ff0u && cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit && !cpu.direct_page && !cpu.decimal;
    if (interaction_ok)
        cpu.program_bank = 0x80u; /* the next field-loop call is in bank $80 */
    Write(&bus, TEXT_WINDOW_STATE, 0x02u); /* choice already shown */
    Write(&bus, TEXT_CHOICE_INDEX, 1u);
    Put16(&bus, TEXT_CHOICE_TABLE, 0x9000u);
    Write(&bus, TEXT_CHOICE_TABLE_BANK, SCENE_BANK);
    Write(&bus, TEXT_CHOICE_COUNT, 2u);
    Put16(&bus, ((uint32_t)SCENE_BANK << 16u) | 0x9002u, 0x0030u);
    Put16(&bus, SCRIPT_BASE, 0x8100u);
    Write(&bus, SCRIPT_BASE_BANK, SCENE_BANK);
    Write(&bus, ((uint32_t)SCENE_BANK << 16u) | 0x8130u, 0x1au); /* SET_FLAG */
    Write(&bus, ((uint32_t)SCENE_BANK << 16u) | 0x8131u, 0x0bu); /* flag 11 */
    Write(&bus, ((uint32_t)SCENE_BANK << 16u) | 0x8132u, 0x15u); /* GOTO_IF_FLAG */
    Write(&bus, ((uint32_t)SCENE_BANK << 16u) | 0x8133u, 0x0bu); /* flag 11 */
    Put16(&bus, ((uint32_t)SCENE_BANK << 16u) | 0x8134u, 0x0050u);
    Write(&bus, ((uint32_t)SCENE_BANK << 16u) | 0x8136u, 0xffu); /* fallthrough sentinel */
    Write(&bus, ((uint32_t)SCENE_BANK << 16u) | 0x8150u, 0x01u); /* WAIT */
    Write(&bus, 0x7e0000u + DP_BUTTONS_HELD + JOYPAD_LOW_BYTE, JOY_LOW_A);
    Write(&bus, 0x7e0000u + DP_BUTTONS_PRESSED + JOYPAD_LOW_BYTE, JOY_LOW_A);
    const Lufia2ExecutionResult field_tick = interaction_ok
        ? Lufia2FieldEventTickWithServices(&memory, &cpu, FieldTimerChild, &bus)
        : ExecutionHandoff(&cpu, 0u);
    const int tick_ok = interaction_ok &&
        field_tick.flow == LUFIA2_EXECUTION_RETURNED &&
        field_tick.pc == 0x809db2u && bus.calls == 7u && !bus.failed &&
        Read(&bus, 0x7e0000u | WRAM_TEXT_STATE) == 0x82u &&
        Read(&bus, 0x7e0000u | WRAM_UNK_7E09B7) == 0x51u &&
        Read(&bus, 0x7e0000u | (WRAM_UNK_7E09B7 + 1u)) == 0x81u &&
        Read(&bus, 0x7e0000u | WRAM_SCENE_SCRIPT_BANK) == SCENE_BANK &&
        Read(&bus, 0x7e0000u | TEXT_CHOICE_INDEX) == 1u &&
        Read(&bus, 0x7e0000u | (WRAM_EVENT_FLAGS + 1u)) == 0x08u &&
        Read(&bus, 0x7e0000u | PROMPT_ELAPSED) == 0u &&
        cpu.program_bank == 0x80u && cpu.data_bank == 0x7eu &&
        cpu.stack == 0x1ff0u && cpu.accumulator_is_8_bit &&
        !cpu.direct_page && !cpu.decimal;
    const int ok = interaction_ok && tick_ok;
    if (!ok) {
        fprintf(stderr, "field actor-to-text pipeline: interaction=%u flow=%u pc=$%06X tick=%u/$%06X carry=%u calls=%u failed=%u state=$%02X ptr=$%02X%02X PB=$%02X DB=$%02X S=$%04X\n",
                interaction_ok, result.flow, result.pc, field_tick.flow,
                field_tick.pc, cpu.carry, bus.calls, bus.failed,
                Read(&bus, 0x7e0000u | WRAM_TEXT_STATE),
                Read(&bus, 0x7e0000u | (WRAM_UNK_7E09B7 + 1u)),
                Read(&bus, 0x7e0000u | WRAM_UNK_7E09B7), cpu.program_bank,
                cpu.data_bank, cpu.stack);
        free(bus.bytes);
        return 1;
    }
    puts("field actor-to-text pipeline: NPC Scene choice sets synthetic event flag 11, executes WAIT_FOR_BUTTON, and restores the caller frame");
    free(bus.bytes);
    return 0;
}
