#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, PARTY_COUNT_ADDRESS = 0x85153c,
       TURN_QUEUE = 0x851b8c };
typedef struct Bus {
    uint8_t *bytes;
    uint32_t party_count_reads;
    uint32_t queue_writes;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    if (address == PARTY_COUNT_ADDRESS)
        ++bus->party_count_reads;
    return bus->bytes[address];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    bus->bytes[address] = value;
    if (address >= TURN_QUEUE && address < TURN_QUEUE + 12u * 3u)
        ++bus->queue_writes;
}

static int CheckCount(Bus *bus, Lufia2Memory *memory, uint8_t count,
                      uint32_t expected_reads, uint16_t expected_x) {
    Lufia2CpuState cpu = {0};
    bus->bytes[PARTY_COUNT_ADDRESS] = count;
    bus->party_count_reads = 0u;
    bus->queue_writes = 0u;
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x85u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult result =
        Lufia2BattleQueuePartyTurns(memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x8592cdu ||
        cpu.stack != 0x1ff0u || cpu.data_bank != 0x85u ||
        cpu.x != expected_x || bus->party_count_reads != expected_reads ||
        bus->queue_writes != 0u) {
        fprintf(stderr,
                "party count %u mismatch: flow=%d pc=%06x X=%04x count-reads=%u queue-writes=%u stack=%04x\n",
                count, (int)result.flow, result.pc, cpu.x,
                bus->party_count_reads, bus->queue_writes, cpu.stack);
        return 0;
    }
    return 1;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u), 0u, 0u};
    if (!bus.bytes)
        return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    if (!CheckCount(&bus, &memory, 1u, 1u, 1u) ||
        !CheckCount(&bus, &memory, 0u, 256u, 0x0100u)) {
        free(bus.bytes);
        return 1;
    }
    free(bus.bytes);
    puts("battle party turn-count boundary: 2 passed (count 1 visits one slot; count 0 wraps through 256)");
    return 0;
}
