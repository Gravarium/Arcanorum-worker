#include "lufia2/battle.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    EFFECT_ID = 0x971262u,
    SPECIAL_RESULT = 0x9711ddu,
    RESULT_COUNT = 0x970b5du,
    RESULT_STATE = 0x7ff8a2u,
    MESSAGE_COUNT = 0x971266u,
    PREPARE_EFFECT = 0x81afc4u,
    PLAY_EFFECT = 0x81895eu,
    LOAD_RESULT_MESSAGE = 0x8594e7u,
    DISPLAY_MESSAGE = 0x8595feu,
    PLAY_SOUND = 0x80953bu,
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
    unsigned sound;
    unsigned sprites;
    unsigned frames;
    uint8_t played_effect;
    uint8_t sound_id;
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
    } else if (target == PLAY_SOUND && frame_size == 3u) {
        ++calls->sound;
        calls->sound_id = (uint8_t)cpu->accumulator;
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

static uint16_t Read16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address] |
        ((uint16_t)bus->bytes[address + 1u] << 8));
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address] = (uint8_t)value;
    bus->bytes[address + 1u] = (uint8_t)(value >> 8);
}

static int RunCase(Bus *bus, const Lufia2Memory *memory, uint16_t initial,
                   uint16_t expected) {
    Calls calls = {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u};
    Lufia2CpuState cpu = {0};
    bus->bytes[EFFECT_ID] = 0x72u;
    bus->bytes[SPECIAL_RESULT] = 0u;
    bus->bytes[MESSAGE_COUNT] = 0u;
    bus->bytes[RESULT_STATE] = 0u;
    Write16(bus, RESULT_COUNT, initial);
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x97u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;

    const Lufia2ExecutionResult result = Lufia2BattleRunActionPresentation(
        memory, &cpu, Child, &calls);
    const int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY &&
        result.pc == 0x818855u && calls.prepare == 1u &&
        calls.play_effect == 1u && calls.played_effect == 0x72u &&
        calls.load_message == 1u && calls.message_index == 0xf1e7u &&
        calls.display_message == 1u && calls.sound == 1u &&
        calls.sound_id == 0x31u && calls.sprites == 60u && calls.frames == 60u &&
        bus->bytes[MESSAGE_COUNT] == 1u && bus->bytes[RESULT_STATE] == 2u &&
        Read16(bus, RESULT_COUNT) == expected &&
        cpu.program_bank == 0x81u && cpu.data_bank == 0x97u &&
        cpu.stack == 0x1ff0u && cpu.accumulator_is_8_bit == 1u &&
        cpu.index_is_8_bit == 0u && cpu.direct_page == 0u;
    if (!ok)
        fprintf(stderr, "FAIL count=$%04X -> $%04X expected $%04X; flow=%u pc=$%06X effect=%u/$%02X msg=%u/$%04X sound=%u/$%02X frames=%u/%u result=$%02X stack=$%04X\n",
            initial, Read16(bus, RESULT_COUNT), expected, result.flow, result.pc,
            calls.play_effect, calls.played_effect, calls.load_message,
            calls.message_index, calls.sound, calls.sound_id, calls.sprites,
            calls.frames, bus->bytes[RESULT_STATE], cpu.stack);
    return ok;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes)
        return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    checks += (unsigned)RunCase(&bus, &memory, 0x0000u, 0x0001u);
    checks += (unsigned)RunCase(&bus, &memory, 0xfffeu, 0xffffu);
    checks += (unsigned)RunCase(&bus, &memory, 0xffffu, 0xffffu);
    free(bus.bytes);
    if (checks != 3u) {
        fprintf(stderr, "Capsule $72 result-count checks: %u/3 passed\n", checks);
        return 1;
    }
    puts("Capsule $72 result-count checks: 3 passed (increment, near-limit, saturation)");
    return 0;
}
