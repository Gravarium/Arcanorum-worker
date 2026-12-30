#include "lufia2/session_actors.h"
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
    ACTOR_STATE_OVERFLOW = 0x064a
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

    printf("field actor capacity alias checks: %u passed\n", checks);
    free(bus.bytes);
    return 0;
}
