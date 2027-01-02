#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "lufia2/music_samples.h"

enum {
    CACHE = 0x7e2000u,
    CACHE_COUNT = 32u,
    ADDRESS_MASK = 0x00ffffffu
};

typedef struct TestBus { uint8_t *bytes; } TestBus;

static uint8_t read_byte(void *context, uint32_t address) {
    TestBus *bus = context;
    return bus->bytes[address & ADDRESS_MASK];
}

static void write_byte(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    bus->bytes[address & ADDRESS_MASK] = value;
}

static int check(const char *label, unsigned index, unsigned got,
                 unsigned expected) {
    if (got == expected) return 0;
    fprintf(stderr, "%s index=%u got=%u expected=%u\n",
            label, index, got, expected);
    return 1;
}

int main(void) {
    TestBus bus = {calloc(1u, 1u << 24)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {read_byte, write_byte, &bus, NULL, NULL};
    unsigned checks = 0u;
    bus.bytes[CACHE - 1u] = 0x31u;
    bus.bytes[CACHE + CACHE_COUNT] = 0x42u;

    if (check("clear returns wrapped slot", 0u,
              Lufia2MusicClearSampleSlots(&memory, CACHE_COUNT - 1u),
              0xffffu)) return 1;
    ++checks;
    for (unsigned slot = 0u; slot < CACHE_COUNT; ++slot) {
        if (check("clear marks cache slot empty", slot,
                  bus.bytes[CACHE + slot], 0xffu)) return 1;
        ++checks;
    }
    if (check("clear leaves preceding byte", 0u,
              bus.bytes[CACHE - 1u], 0x31u)) return 1;
    if (check("clear leaves following byte", 0u,
              bus.bytes[CACHE + CACHE_COUNT], 0x42u)) return 1;
    checks += 2u;

    bus.bytes[CACHE + 31u] = 0x44u;
    bus.bytes[CACHE + 8u] = 0x44u;
    bus.bytes[CACHE] = 0x22u;
    Lufia2MusicSampleSearch result =
        Lufia2MusicFindSample(&memory, CACHE_COUNT - 1u, 0x44u);
    if (!result.found || result.slot != 31u || result.value != 0x44u)
        return check("duplicate prefers highest slot", 0u,
                     result.slot, 31u);
    ++checks;
    result = Lufia2MusicFindSample(&memory, CACHE_COUNT - 1u, 0x22u);
    if (!result.found || result.slot != 0u || result.value != 0x22u)
        return check("slot zero is searchable", 0u, result.slot, 0u);
    ++checks;
    result = Lufia2MusicFindSample(&memory, CACHE_COUNT - 1u, 0x33u);
    if (result.found || result.slot != 0xffffu || result.value != 0x22u)
        return check("miss exits below slot zero", 0u,
                     result.slot, 0xffffu);
    ++checks;
    result = Lufia2MusicFindSample(&memory, CACHE_COUNT - 1u, 0xffu);
    if (!result.found || result.slot != 30u || result.value != 0xffu)
        return check("empty marker can compare equal", 0u,
                     result.slot, 30u);
    ++checks;

    for (unsigned last_slot = 0u; last_slot < CACHE_COUNT; ++last_slot) {
        for (unsigned slot = 0u; slot < CACHE_COUNT; ++slot)
            bus.bytes[CACHE + slot] = 0u;
        bus.bytes[CACHE - 1u] = 0x31u;
        bus.bytes[CACHE + CACHE_COUNT] = 0x42u;
        if (check("clear sweep return", last_slot,
                  Lufia2MusicClearSampleSlots(&memory, (uint16_t)last_slot),
                  0xffffu)) return 1;
        ++checks;
        for (unsigned slot = 0u; slot < CACHE_COUNT; ++slot) {
            const unsigned expected = slot <= last_slot ? 0xffu : 0u;
            if (check("clear sweep slot", slot,
                      bus.bytes[CACHE + slot], expected)) return 1;
            ++checks;
        }
        if (check("clear sweep left sentinel", last_slot,
                  bus.bytes[CACHE - 1u], 0x31u) ||
            check("clear sweep right sentinel", last_slot,
                  bus.bytes[CACHE + CACHE_COUNT], 0x42u)) return 1;
        checks += 2u;
    }

    for (unsigned slot = 0u; slot < CACHE_COUNT; ++slot)
        bus.bytes[CACHE + slot] = (uint8_t)(slot * 7u);
    for (unsigned last_slot = 0u; last_slot < CACHE_COUNT; ++last_slot) {
        for (unsigned sample = 0u; sample <= 0xffu; ++sample) {
            uint16_t expected_slot = 0xffffu;
            for (unsigned candidate = last_slot + 1u; candidate > 0u; --candidate) {
                const unsigned index = candidate - 1u;
                if (bus.bytes[CACHE + index] == (uint8_t)sample) {
                    expected_slot = (uint16_t)index;
                    break;
                }
            }
            result = Lufia2MusicFindSample(
                &memory, (uint16_t)last_slot, (uint8_t)sample);
            if (result.found != (expected_slot != 0xffffu) ||
                result.slot != expected_slot ||
                result.value != bus.bytes[CACHE +
                    (expected_slot == 0xffffu ? 0u : expected_slot)])
                return check("lookup byte-domain sweep", last_slot * 256u + sample,
                             result.slot, expected_slot);
            ++checks;
        }
    }

    printf("music sample cache test: %u checks passed\n", checks);
    free(bus.bytes);
    return 0;
}
