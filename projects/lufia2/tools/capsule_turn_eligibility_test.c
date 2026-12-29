#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    DB = 0x97,
    CAPSULE_PTR = 0x0a6c,
    CAPSULE_STATUS = 0x10ee,
    TURN_QUEUE = 0x1b8c
};

typedef struct Bus {
    uint8_t *bytes;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static void Check(int condition, const char *label, unsigned *checks) {
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", label);
        exit(1);
    }
    ++*checks;
}

int main(void) {
    Bus bus = { calloc(BUS_SIZE, 1u) };
    unsigned checks = 0;
    uint8_t queue_before[36];
    Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    Lufia2CpuState cpu = { 0 };

    if (bus.bytes == NULL) {
        return 2;
    }

    cpu.data_bank = DB;
    cpu.program_bank = 0x81u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    memset(bus.bytes + ((uint32_t)DB << 16) + TURN_QUEUE,
           0x5au, sizeof queue_before);
    memcpy(queue_before,
           bus.bytes + ((uint32_t)DB << 16) + TURN_QUEUE,
           sizeof queue_before);

    /* A null capsule pointer returns before status, RNG, and queue work. */
    (void)Lufia2BattleQueueCapsuleTurn(&memory, &cpu);
    Check(memcmp(queue_before,
                 bus.bytes + ((uint32_t)DB << 16) + TURN_QUEUE,
                 sizeof queue_before) == 0,
          "null pointer leaves queue untouched", &checks);

    /* Every status byte intersecting mask $2C must reject before queue work. */
    bus.bytes[((uint32_t)DB << 16) + CAPSULE_PTR] = 0xdfu;
    bus.bytes[((uint32_t)DB << 16) + CAPSULE_PTR + 1u] = 0x10u;
    for (unsigned status = 0u; status <= 0xffu; ++status) {
        if ((status & 0x2cu) == 0u) {
            continue;
        }
        bus.bytes[((uint32_t)DB << 16) + CAPSULE_STATUS] = (uint8_t)status;
        memset(bus.bytes + ((uint32_t)DB << 16) + TURN_QUEUE,
               0x5au, sizeof queue_before);
        (void)Lufia2BattleQueueCapsuleTurn(&memory, &cpu);
        Check(memcmp(queue_before,
                     bus.bytes + ((uint32_t)DB << 16) + TURN_QUEUE,
                     sizeof queue_before) == 0,
              "masked status leaves queue untouched", &checks);
    }

    printf("capsule turn eligibility checks: %u passed\n", checks);
    free(bus.bytes);
    return 0;
}
