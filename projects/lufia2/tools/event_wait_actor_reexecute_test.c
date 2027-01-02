#include "field/event_script_internal.h"
#include "lufia2/event_script.h"
#include "lufia2/field.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    SCRIPT = 0x808000u,
    TABLE = 0x80e5a4u,
    LISTED_ACTOR_SLOTS = 0x7fd72cu
};

typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    bus->bytes[address] = value;
}

static void TableHandler(Bus *bus, uint8_t opcode, uint16_t handler) {
    const uint32_t address = TABLE + (uint32_t)opcode * 2u;
    bus->bytes[address] = (uint8_t)handler;
    bus->bytes[address + 1u] = (uint8_t)(handler >> 8u);
}

static int CheckWait(Bus *bus, const Lufia2Memory *memory,
                     uint8_t opcode, uint8_t operand, uint16_t handler,
                     uint8_t actor_slot, uint8_t event_slot,
                     unsigned case_number) {
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    memset(bus->bytes + SCRIPT, 0, 8u);
    memset(bus->bytes + EVENT_SLOT_TIMERS, 0, EVENT_SLOT_COUNT);
    memset(bus->bytes + EVENT_SLOT_POINTERS, 0, EVENT_SLOT_COUNT * 3u);
    memset(bus->bytes + 0x800000u + WRAM_ACTOR_STATE, 0, WRAM_ACTOR_STATE_COUNT);
    bus->bytes[SCRIPT] = opcode;
    bus->bytes[SCRIPT + 1u] = operand;
    bus->bytes[SCRIPT + (opcode == 0x6bu ? 1u : 2u)] = 0x00u;
    bus->bytes[WRAM_FIELD_EVENT_RUNNING_BANK] = 0x80u;
    TableHandler(bus, opcode, handler);
    TableHandler(bus, 0x00u, 0xcc42u);
    bus->bytes[0x800000u + WRAM_ACTOR_STATE + actor_slot] = 0x80u;
    bus->bytes[LISTED_ACTOR_SLOTS + operand] = actor_slot;
    bus->bytes[DP_ACTOR_SLOT] = event_slot;
    bus->bytes[DP_ACTOR_SLOT + 1u] = 0u;
    bus->bytes[DP_SLOT_RECORD_OFFSET] = event_slot;
    bus->bytes[DP_SLOT_RECORD_OFFSET + 1u] = 0u;

    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x80u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.y = 0x8000u;

    const Lufia2ExecutionResult first =
        Lufia2FieldRunEventScript(memory, &cpu, NULL, NULL);
    const uint8_t first_timer = bus->bytes[EVENT_SLOT_TIMERS + event_slot];
    const uint16_t first_pointer = (uint16_t)(bus->bytes[EVENT_SLOT_POINTERS +
        (uint32_t)event_slot * 3u] | ((uint16_t)bus->bytes[EVENT_SLOT_POINTERS +
        (uint32_t)event_slot * 3u + 1u] << 8u));
    const uint8_t first_bank = bus->bytes[EVENT_SLOT_POINTERS +
        (uint32_t)event_slot * 3u + 2u];
    const int yielded = first.flow == LUFIA2_EXECUTION_RETURNED &&
        first.pc == 0x80d335u && first_timer == 0x81u && first_pointer == 0x8000u &&
        first_bank == 0x80u && cpu.stack == 0x1ff0u;

    const Lufia2ExecutionResult repeated = Lufia2FieldEventTimerTick(memory, &cpu);
    const uint8_t repeat_timer = bus->bytes[EVENT_SLOT_TIMERS + event_slot];
    const uint8_t repeat_state = bus->bytes[0x800000u + WRAM_ACTOR_STATE + actor_slot];
    const int busy_repeated = repeated.flow == LUFIA2_EXECUTION_RETURNED &&
        repeated.pc == 0x80cc25u && repeat_timer == 0x81u &&
        bus->bytes[EVENT_SLOT_POINTERS + (uint32_t)event_slot * 3u] == 0x00u &&
        bus->bytes[EVENT_SLOT_POINTERS + (uint32_t)event_slot * 3u + 1u] == 0x80u;

    bus->bytes[0x800000u + WRAM_ACTOR_STATE + actor_slot] = 0x04u;
    const Lufia2ExecutionResult resumed = Lufia2FieldEventTimerTick(memory, &cpu);
    const int resumed_and_ended = resumed.flow == LUFIA2_EXECUTION_RETURNED &&
        resumed.pc == 0x80cc25u && bus->bytes[EVENT_SLOT_TIMERS + event_slot] == 0u &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x80u && cpu.data_bank == 0x80u;
    if (!yielded || !busy_repeated || !resumed_and_ended) {
        fprintf(stderr,
                "FAIL case=%u op=$%02X actor=%u slot=%u first=%u/$%06X timer1=$%02X ptr1=$%04X/$%02X repeat=%u/$%06X timer2=$%02X state2=$%02X actorstate=$%02X list=$%02X resumed=%u/$%06X finaltimer=$%02X S=$%04X\n",
                case_number, opcode, actor_slot, event_slot, first.flow, first.pc,
                first_timer, first_pointer, first_bank, repeated.flow, repeated.pc,
                repeat_timer, repeat_state,
                bus->bytes[0x800000u + WRAM_ACTOR_STATE + actor_slot],
                bus->bytes[LISTED_ACTOR_SLOTS + operand], resumed.flow, resumed.pc,
                bus->bytes[EVENT_SLOT_TIMERS + event_slot], cpu.stack);
        return 0;
    }
    return 1;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    checks += (unsigned)CheckWait(&bus, &memory, 0x5fu, 3u, EVENT_OP_WAIT_FOR_LISTED_ACTOR,
                                  7u, 0u, 1u);
    checks += (unsigned)CheckWait(&bus, &memory, 0x68u, 9u, EVENT_OP_WAIT_FOR_ACTOR,
                                  9u, 0u, 2u);
    checks += (unsigned)CheckWait(&bus, &memory, 0x6bu, 0u, EVENT_OP_WAIT_FOR_LEADER,
                                  0u, 0u, 3u);
    free(bus.bytes);
    if (checks != 3u) return 1;
    printf("event actor-wait re-execution checks: %u passed (listed actor, direct actor, leader; repeated busy poll then idle resume)\n",
           checks);
    return 0;
}
