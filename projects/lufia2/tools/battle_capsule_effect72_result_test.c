#include "lufia2/battle.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    EFFECT_ID = 0x971262u,
    SPECIAL_RESULT = 0x9711ddu,
    MESSAGE_COUNT = 0x971266u,
    PREPARE_EFFECT = 0x81afc4u,
    PLAY_EFFECT = 0x81895eu,
    LOAD_RESULT_MESSAGE = 0x8594e7u,
    DISPLAY_MESSAGE = 0x8595feu,
    SPRITES = 0x858a2fu,
    FRAME_INPUT = 0x85ec81u,
};

typedef struct Bus {
    uint8_t *bytes;
} Bus;

typedef struct Calls {
    unsigned prepare;
    unsigned play_effect;
    unsigned load_message;
    unsigned display_message;
    unsigned sprites;
    unsigned frames;
    uint8_t played_effect;
    uint16_t message_index;
} Calls;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Calls *calls = context;
    (void)site;
    if (target == PREPARE_EFFECT && frame_size == 2u) {
        ++calls->prepare;
        cpu->stack = (uint16_t)(cpu->stack + 2u);
    } else if (target == PLAY_EFFECT && frame_size == 3u) {
        ++calls->play_effect;
        calls->played_effect = (uint8_t)cpu->accumulator;
        cpu->stack = (uint16_t)(cpu->stack + 3u);
    } else if (target == LOAD_RESULT_MESSAGE && frame_size == 3u) {
        ++calls->load_message;
        calls->message_index = cpu->x;
        cpu->stack = (uint16_t)(cpu->stack + 3u);
    } else if (target == DISPLAY_MESSAGE && frame_size == 3u) {
        ++calls->display_message;
        cpu->stack = (uint16_t)(cpu->stack + 3u);
    } else if (target == SPRITES && frame_size == 3u) {
        ++calls->sprites;
        cpu->stack = (uint16_t)(cpu->stack + 3u);
    } else if (target == FRAME_INPUT && frame_size == 3u) {
        ++calls->frames;
        cpu->stack = (uint16_t)(cpu->stack + 3u);
    } else {
        return 0u;
    }
    return 1u;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes)
        return 2;
    Calls calls = {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u};
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    bus.bytes[EFFECT_ID] = 0x72u;
    bus.bytes[SPECIAL_RESULT] = 0xffu;
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x97u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;

    const Lufia2ExecutionResult result = Lufia2BattleRunActionPresentation(
        &memory, &cpu, Child, &calls);
    const uint8_t message_count = bus.bytes[MESSAGE_COUNT];
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x81b0f7u && calls.prepare == 1u &&
        calls.play_effect == 1u && calls.played_effect == 0x72u &&
        calls.load_message == 1u && calls.message_index == 0xf1f0u &&
        calls.display_message == 1u && message_count == 1u &&
        calls.sprites == 30u && calls.frames == 30u &&
        cpu.program_bank == 0x81u && cpu.data_bank == 0x97u &&
        cpu.stack == 0x1ff0u && cpu.accumulator_is_8_bit == 1u &&
        cpu.index_is_8_bit == 0u && cpu.direct_page == 0u;
    if (!ok) {
        fprintf(stderr, "Capsule $72 presentation: flow=%u pc=$%06X prepare=%u effect=%u/$%02X message=%u/$%04X display=%u frames=%u/%u count=%u stack=$%04X\n",
            result.flow, result.pc, calls.prepare, calls.play_effect,
            calls.played_effect, calls.load_message, calls.message_index,
            calls.display_message, calls.sprites, calls.frames,
            message_count, cpu.stack);
        free(bus.bytes);
        return 1;
    }
    free(bus.bytes);
    puts("Capsule $72 presentation checks: passed (special-result message, 30-frame wait)");
    return 0;
}
