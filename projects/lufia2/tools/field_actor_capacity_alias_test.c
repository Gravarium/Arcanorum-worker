#include "lufia2/session_actors.h"
#include "lufia2/field.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, BANK = 0x7e };
enum {
    SESSION_ID = 0x081e,
    SESSION_SPRITE = 0x08de,
    RESERVED_SPRITE = 0x091d,
    ACTOR_SPRITE = 0x05d2,
    ACTOR_ID = 0x05fa,
    ACTOR_STATE = 0x0622,
    ACTOR_STATE_OVERFLOW = 0x064a,
    ACTOR_TILE_X = 0x06ba,
    ACTOR_TILE_Y = 0x06e2,
    ACTOR_FLAGS = 0x0736,
    SCENE_POSITION_X = 0x120a,
    SCENE_POSITION_Y = 0x120b,
    DP_ACTOR_SLOT = 0x00a7
};

typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static int CheckByte(const Bus *bus, const char *label,
                     uint32_t address, uint8_t expected) {
    const uint8_t got = bus->bytes[address];
    if (got != expected) {
        fprintf(stderr, "%s at $%06X: got $%02X, expected $%02X\n",
                label, address, got, expected);
        return 0;
    }
    return 1;
}

int main(void) {
    Bus bus = { calloc(BUS_SIZE, 1u) };
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    unsigned checks = 0u;

    bus.bytes[(BANK << 16) | SESSION_ID] = 0xc5u;
    bus.bytes[(BANK << 16) | SESSION_SPRITE] = 0x31u;
    bus.bytes[(BANK << 16) | ACTOR_ID] = 0x22u;
    bus.bytes[(BANK << 16) | ACTOR_STATE] = 0x44u;
    (void)Lufia2FieldRestoreSessionActor(&memory, BANK, 0u, 40u);
    if (!CheckByte(&bus, "source identity masked", (BANK << 16) | SESSION_ID, 0x45u) ||
        !CheckByte(&bus, "sprite aliases actor ID slot 0", (BANK << 16) | ACTOR_ID, 0x31u) ||
        !CheckByte(&bus, "identity aliases actor state slot 0", (BANK << 16) | ACTOR_STATE, 0x45u))
        return 1;
    checks += 3u;

    bus.bytes[(BANK << 16) | RESERVED_SPRITE] = 0x72u;
    bus.bytes[(BANK << 16) | ACTOR_ID] = 0x22u;
    bus.bytes[(BANK << 16) | ACTOR_STATE] = 0x44u;
    bus.bytes[(BANK << 16) | ACTOR_STATE_OVERFLOW] = 0xffu;
    (void)Lufia2FieldRestoreReservedActor(&memory, BANK, 40u);
    if (!CheckByte(&bus, "reserved sprite overwrites reserved ID at boundary",
                   (BANK << 16) | ACTOR_ID, 0x72u) ||
        !CheckByte(&bus, "reserved ID store aliases actor state slot 0",
                   (BANK << 16) | ACTOR_STATE, 0xfdu) ||
        !CheckByte(&bus, "reserved state store reaches object state slot 0",
                   (BANK << 16) | ACTOR_STATE_OVERFLOW, 0xfbu))
        return 1;
    checks += 3u;

    bus.bytes[(BANK << 16) | (ACTOR_FLAGS + 40u)] = 0xacu;
    bus.bytes[(BANK << 16) | ACTOR_STATE_OVERFLOW] = 0xffu;
    bus.bytes[(BANK << 16) | (ACTOR_TILE_X + 40u)] = 0xacu;
    bus.bytes[(BANK << 16) | (ACTOR_TILE_Y + 40u)] = 0xacu;
    bus.bytes[(BANK << 16) | SCENE_POSITION_X] = 0x37u;
    bus.bytes[(BANK << 16) | SCENE_POSITION_Y] = 0x49u;
    bus.bytes[DP_ACTOR_SLOT] = 40u;
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.program_bank = 0x80u;
    cpu.data_bank = BANK;
    cpu.accumulator_is_8_bit = 1u;
    if (Lufia2SceneApplyActorCell(&memory, &cpu).flow != LUFIA2_EXECUTION_RETURNED ||
        !CheckByte(&bus, "actor flags overflow destination", (BANK << 16) | (ACTOR_FLAGS + 40u), 0u) ||
        !CheckByte(&bus, "actor state overflow destination", (BANK << 16) | ACTOR_STATE_OVERFLOW, 0xfbu) ||
        !CheckByte(&bus, "actor tile X overflow destination", (BANK << 16) | (ACTOR_TILE_X + 40u), 0x37u) ||
        !CheckByte(&bus, "actor tile Y overflow destination", (BANK << 16) | (ACTOR_TILE_Y + 40u), 0x49u))
        return 1;
    checks += 5u;

    for (uint16_t slot = 0u; slot < 64u; ++slot) {
        const uint8_t identity = (uint8_t)(0x80u | slot);
        const uint8_t sprite = (uint8_t)(0x20u + slot);
        bus.bytes[(BANK << 16) | (SESSION_ID + slot)] = identity;
        bus.bytes[(BANK << 16) | (SESSION_SPRITE + slot)] = sprite;
        const uint8_t restored = Lufia2FieldRestoreSessionActor(
            &memory, BANK, slot, slot);
        if (restored != (identity & 0x7fu) ||
            !CheckByte(&bus, "swept source identity mask",
                       (BANK << 16) | (SESSION_ID + slot), identity & 0x7fu) ||
            !CheckByte(&bus, "swept destination sprite",
                       (BANK << 16) | (ACTOR_SPRITE + slot), sprite) ||
            !CheckByte(&bus, "swept destination identity",
                       (BANK << 16) | (ACTOR_ID + slot), identity & 0x7fu))
            return 1;
        checks += 4u;
    }

    for (uint16_t slot = 0u; slot < 64u; ++slot) {
        const uint8_t sprite = (uint8_t)(0x40u + slot);
        const uint8_t tile_x = (uint8_t)(0x80u + slot);
        const uint8_t tile_y = (uint8_t)(0xc0u + slot);
        bus.bytes[(BANK << 16) | RESERVED_SPRITE] = sprite;
        bus.bytes[(BANK << 16) | 0x08ddu] = tile_x;
        bus.bytes[(BANK << 16) | 0x085du] = tile_y;
        bus.bytes[(BANK << 16) | (ACTOR_STATE + slot)] = 0xffu;
        const uint8_t restored = Lufia2FieldRestoreReservedActor(
            &memory, BANK, slot);
        if (restored != 0xfbu ||
            !CheckByte(&bus, "swept reserved identity",
                       (BANK << 16) | (ACTOR_ID + slot), 0xfdu) ||
            !CheckByte(&bus, "swept reserved sprite",
                       (BANK << 16) | (ACTOR_SPRITE + slot), sprite) ||
            !CheckByte(&bus, "swept reserved tile X",
                       (BANK << 16) | (ACTOR_TILE_X + slot), tile_x) ||
            !CheckByte(&bus, "swept reserved tile Y",
                       (BANK << 16) | (ACTOR_TILE_Y + slot), tile_y) ||
            !CheckByte(&bus, "swept reserved state mask",
                       (BANK << 16) | (ACTOR_STATE + slot), 0xfbu))
            return 1;
        checks += 6u;
    }

    printf("field actor capacity alias checks: %u passed\n", checks);
    free(bus.bytes);
    return 0;
}
