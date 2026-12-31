#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "lufia2/sound_progress.h"

typedef struct Bus {
    uint8_t *bytes;
} Bus;

static uint8_t ReadByte(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0xFFFFFFu];
}

static void WriteByte(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0xFFFFFFu] = value;
}

static unsigned checks;

static void Check(int condition) {
    assert(condition);
    ++checks;
}

int main(void) {
    Bus bus = {calloc(1u, 1u << 24)};
    if (!bus.bytes)
        return 2;
    Lufia2Memory memory = {ReadByte, WriteByte, &bus, NULL, NULL};
    const uint16_t direct_page = 0x0200u;

    Lufia2SoundHeaderProgress header = Lufia2SoundAdvanceHeader(
        &memory, direct_page, 0x8000u, 1u);
    Check(header.source == 0x8001u && header.remaining == 0u);
    header = Lufia2SoundAdvanceHeader(&memory, direct_page, 0xfffeu, 4u);
    Check(header.source == 0xffffu && header.remaining == 3u);
    bus.bytes[direct_page + 0x5fu] = 0x90u;
    header = Lufia2SoundAdvanceHeader(&memory, direct_page, 0xffffu, 7u);
    Check(header.source == 0x8000u && header.remaining == 6u);
    Check(bus.bytes[direct_page + 0x5fu] == 0x91u);
    bus.bytes[direct_page + 0x5fu] = 0xffu;
    header = Lufia2SoundAdvanceHeader(&memory, direct_page, 0xffffu, 0u);
    Check(header.source == 0x8000u && header.remaining == 0xffffu);
    Check(bus.bytes[direct_page + 0x5fu] == 0x00u);

    bus.bytes[direct_page + 0x62u] = 0xfeu;
    Lufia2SoundPayloadProgress payload =
        Lufia2SoundAdvancePayload(&memory, direct_page, 3u);
    Check(payload.remaining == 1u && payload.more);
    Check(bus.bytes[direct_page + 0x62u] == 0x00u);
    payload = Lufia2SoundAdvancePayload(&memory, direct_page, 2u);
    Check(payload.remaining == 0u && !payload.more);
    payload = Lufia2SoundAdvancePayload(&memory, direct_page, 1u);
    Check(payload.remaining == 0xffffu && !payload.more);
    payload = Lufia2SoundAdvancePayload(&memory, direct_page, 0u);
    Check(payload.remaining == 0xfffeu && !payload.more);
    payload = Lufia2SoundAdvancePayload(&memory, direct_page, 0xffffu);
    Check(payload.remaining == 0xfffdu && payload.more);

    /* Exhaust the complete 16-bit remaining-count and 8-bit sequence domains. */
    for (uint32_t remaining = 0u; remaining <= UINT16_MAX; ++remaining) {
        const uint8_t sequence = (uint8_t)remaining;
        bus.bytes[direct_page + 0x62u] = sequence;
        payload = Lufia2SoundAdvancePayload(
            &memory, direct_page, (uint16_t)remaining);
        Check(payload.remaining == (uint16_t)(remaining - 2u) &&
              payload.more == (remaining >= 3u) &&
              bus.bytes[direct_page + 0x62u] == (uint8_t)(sequence + 2u));
    }

    printf("SPC progress harness: %u checks passed (exhaustive 16-bit remainder and 8-bit sequence domains)\n", checks);
    free(bus.bytes);
    return 0;
}
