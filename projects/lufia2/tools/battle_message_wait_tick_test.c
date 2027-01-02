#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, WAIT_COUNTER = 0x7e1264u,
       TIMER_REQUESTS = 0x0000dbu, MESSAGE_LEAD = 0x7e1268u,
       MESSAGE_STATE_0 = 0x7e1b27u, MESSAGE_STATE_1 = 0x7e1b28u };

typedef struct Bus { uint8_t *bytes; } Bus;

static uint32_t CanonicalAddress(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if ((bank < 0x40u || (bank >= 0x80u && bank <= 0xbfu)) &&
        offset < 0x2000u)
        return 0x7e0000u | offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[CanonicalAddress(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[CanonicalAddress(address)] = value;
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8));
}

static uint16_t Read16(Bus *bus, uint32_t address) {
    return (uint16_t)(Read(bus, address) |
        ((uint16_t)Read(bus, address + 1u) << 8));
}

static int RunCase(uint16_t initial_wait, uint32_t expected_pc,
                   uint16_t expected_wait, uint16_t expected_position_0,
                   uint16_t expected_position_1, uint16_t expected_position_2,
                   uint8_t expected_timer_requests, uint8_t expected_lead,
                   uint8_t expected_state_0, uint8_t expected_state_1) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    Write16(&bus, WAIT_COUNTER, initial_wait);
    Write(&bus, TIMER_REQUESTS, 0x05u);
    Write(&bus, MESSAGE_LEAD, 0x55u);
    Write(&bus, MESSAGE_STATE_0, 0xaau);
    Write(&bus, MESSAGE_STATE_1, 0xccu);
    Write16(&bus, 0x7e1258u, 0x0100u);
    Write16(&bus, 0x7e125au, 0x0200u);
    Write16(&bus, 0x7e125cu, 0x0300u);

    const Lufia2ExecutionResult result =
        Lufia2BattleTickMessageEffect(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == expected_pc && Read16(&bus, WAIT_COUNTER) == expected_wait &&
        Read16(&bus, 0x7e1258u) == expected_position_0 &&
        Read16(&bus, 0x7e125au) == expected_position_1 &&
        Read16(&bus, 0x7e125cu) == expected_position_2 &&
        Read(&bus, TIMER_REQUESTS) == expected_timer_requests &&
        Read(&bus, MESSAGE_LEAD) == expected_lead &&
        Read(&bus, MESSAGE_STATE_0) == expected_state_0 &&
        Read(&bus, MESSAGE_STATE_1) == expected_state_1 &&
        cpu.data_bank == 0x7eu && cpu.accumulator_is_8_bit == 1u &&
        cpu.index_is_8_bit == 0u && cpu.stack == 0x1ff0u;
    if (!ok) {
        fprintf(stderr,
            "message wait tick failed: pc=$%06X wait=%u positions=$%04X/$%04X/$%04X timer=$%02X lead=$%02X state=$%02X/$%02X\n",
            result.pc, Read16(&bus, WAIT_COUNTER), Read16(&bus, 0x7e1258u),
            Read16(&bus, 0x7e125au), Read16(&bus, 0x7e125cu),
            Read(&bus, TIMER_REQUESTS), Read(&bus, MESSAGE_LEAD),
            Read(&bus, MESSAGE_STATE_0), Read(&bus, MESSAGE_STATE_1));
    }
    free(bus.bytes);
    return ok;
}

int main(void) {
    static const struct {
        uint16_t wait;
        uint32_t pc;
        uint16_t remaining;
        uint16_t position_0;
        uint16_t position_1;
        uint16_t position_2;
        uint8_t requests;
        uint8_t lead;
        uint8_t state_0;
        uint8_t state_1;
    } cases[] = {
        {0u, 0x85ab5au, 0u, 0x0100u, 0x0200u, 0x0300u, 0x05u, 0x55u, 0xaau, 1u},
        {2u, 0x85ab5au, 1u, 0x0100u, 0x0200u, 0x0300u, 0x05u, 0x55u, 0xaau, 1u},
        {1u, 0x85ab52u, 0u, 0xffffu, 0xffffu, 0xffffu, 0x01u, 0u, 0u, 0xccu},
    };
    unsigned passed = 0u;
    for (unsigned index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index) {
        passed += (unsigned)RunCase(cases[index].wait, cases[index].pc,
            cases[index].remaining, cases[index].position_0,
            cases[index].position_1, cases[index].position_2,
            cases[index].requests, cases[index].lead, cases[index].state_0,
            cases[index].state_1);
    }
    if (passed != sizeof(cases) / sizeof(cases[0])) {
        fprintf(stderr, "battle message wait tick checks: %u/%zu passed\n",
                passed, sizeof(cases) / sizeof(cases[0]));
        return 1;
    }
    printf("battle message wait tick checks: %u passed (zero, decrement, expiry)\n",
           passed);
    return 0;
}
