#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lufia2/execution.h"
#include "lufia2/system.h"

enum { BUS_SIZE = 0x1000000u, REPLY_PORT = 0x2142u, REPLY_MIRROR_PORT = 0x2143u,
       POLL_LIMIT = 65536u };

typedef enum Behavior {
    ACK_TIMEOUT_FIRST,
    ACK_TIMEOUT_SECOND,
    CLEAR_TIMEOUT_FIRST,
    CLEAR_TIMEOUT_SECOND,
    ACK_AND_CLEAR
} Behavior;

typedef struct TestBus {
    uint8_t *bytes;
    Behavior behavior;
    unsigned reads[2];
    unsigned writes[2];
    uint8_t clearing;
} TestBus;

static uint8_t Read(void *context, uint32_t address) {
    TestBus *bus = (TestBus *)context;
    const uint32_t port = address & 0xffffu;
    if (port == REPLY_PORT || port == REPLY_MIRROR_PORT) {
        const unsigned which = port == REPLY_PORT ? 0u : 1u;
        ++bus->reads[which];
        if (!bus->clearing && bus->behavior == ACK_TIMEOUT_FIRST && which == 0u)
            return 0u;
        if (!bus->clearing && bus->behavior == ACK_TIMEOUT_SECOND && which == 1u)
            return 0u;
        if (bus->clearing && bus->behavior == CLEAR_TIMEOUT_FIRST && which == 0u)
            return 0xcdu;
        if (bus->clearing && bus->behavior == CLEAR_TIMEOUT_SECOND && which == 1u)
            return 0xefu;
    }
    return bus->bytes[address & 0xffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = (TestBus *)context;
    const uint32_t port = address & 0xffffu;
    if (port == REPLY_PORT || port == REPLY_MIRROR_PORT) {
        const unsigned which = port == REPLY_PORT ? 0u : 1u;
        ++bus->writes[which];
        bus->clearing = 1u;
    }
    bus->bytes[address & 0xffffffu] = value;
}

static int RunCase(TestBus *bus, const Lufia2Memory *memory, Behavior behavior) {
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof cpu);
    memset(bus->bytes, 0, BUS_SIZE);
    memset(bus->reads, 0, sizeof bus->reads);
    memset(bus->writes, 0, sizeof bus->writes);
    bus->behavior = behavior;
    bus->clearing = 0u;
    bus->bytes[REPLY_PORT] = 0xcdu;
    bus->bytes[REPLY_MIRROR_PORT] = 0xefu;
    cpu.stack = 0x1ff0u;
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.accumulator_is_8_bit = 0u;

    const Lufia2ExecutionResult result = Lufia2WaitSoundDriverReply(memory, &cpu);
    Lufia2ExecutionFlow expected_flow = LUFIA2_EXECUTION_RETURNED;
    uint32_t expected_pc = 0x809a33u;
    if (behavior == ACK_TIMEOUT_FIRST) {
        expected_flow = LUFIA2_EXECUTION_BOUNDARY;
        expected_pc = 0x809a0fu;
    } else if (behavior == ACK_TIMEOUT_SECOND) {
        expected_flow = LUFIA2_EXECUTION_BOUNDARY;
        expected_pc = 0x809a17u;
    } else if (behavior == CLEAR_TIMEOUT_FIRST) {
        expected_flow = LUFIA2_EXECUTION_BOUNDARY;
        expected_pc = 0x809a26u;
    } else if (behavior == CLEAR_TIMEOUT_SECOND) {
        expected_flow = LUFIA2_EXECUTION_BOUNDARY;
        expected_pc = 0x809a2cu;
    }
    const int timed_out = behavior != ACK_AND_CLEAR;
    unsigned expected_reads_first = 2u, expected_reads_second = 2u;
    if (behavior == ACK_TIMEOUT_FIRST) {
        expected_reads_first = POLL_LIMIT;
        expected_reads_second = 0u;
    } else if (behavior == ACK_TIMEOUT_SECOND) {
        expected_reads_first = 1u;
        expected_reads_second = POLL_LIMIT;
    } else if (behavior == CLEAR_TIMEOUT_FIRST) {
        expected_reads_first = POLL_LIMIT + 1u;
        expected_reads_second = 1u;
    } else if (behavior == CLEAR_TIMEOUT_SECOND) {
        expected_reads_second = POLL_LIMIT + 1u;
    }
    const unsigned expected_writes =
        behavior == ACK_TIMEOUT_FIRST || behavior == ACK_TIMEOUT_SECOND ? 0u : 1u;
    const unsigned expected_stack = timed_out ? 0x1fefu : 0x1ff0u;
    const int ok = result.flow == expected_flow && result.pc == expected_pc &&
        bus->reads[0] == expected_reads_first && bus->reads[1] == expected_reads_second &&
        bus->writes[0] == expected_writes && bus->writes[1] == expected_writes &&
        bus->bytes[REPLY_PORT] == (expected_writes ? 0u : 0xcdu) &&
        bus->bytes[REPLY_MIRROR_PORT] == (expected_writes ? 0u : 0xefu) &&
        cpu.stack == expected_stack && cpu.program_bank == 0x80u;
    if (!ok) {
        fprintf(stderr, "reply case %u failed: flow=%u pc=$%06x reads=%u,%u writes=%u,%u ports=%02x,%02x S=$%04x\n",
                (unsigned)behavior, (unsigned)result.flow, result.pc,
                bus->reads[0], bus->reads[1], bus->writes[0], bus->writes[1],
                bus->bytes[REPLY_PORT], bus->bytes[REPLY_MIRROR_PORT], cpu.stack);
        return 0;
    }
    return 1;
}

int main(void) {
    TestBus bus = {0};
    Lufia2Memory memory;
    bus.bytes = (uint8_t *)calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;
    memory = (Lufia2Memory){Read, Write, &bus, NULL, NULL};
    for (unsigned behavior = ACK_TIMEOUT_FIRST; behavior <= ACK_AND_CLEAR; ++behavior) {
        if (!RunCase(&bus, &memory, (Behavior)behavior)) {
            free(bus.bytes);
            return 1;
        }
    }
    puts("sound reply handshake checks: 5 passed (two ack polls, two clear polls, 65,536-read timeout bounds)");
    free(bus.bytes);
    return 0;
}
