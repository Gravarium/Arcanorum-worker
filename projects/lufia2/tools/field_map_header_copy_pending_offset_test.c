#include "core/cpu_internal.h"
#include "core/snes_registers.h"
#include "lufia2/actor.h"
#include "lufia2/field.h"
#include "lufia2/system.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, HEADER_BANK = 0x90u, HEADER_POINTER = 0x8000u,
       EVENT_SLOT_TIMER = 0x7fd18cu, EVENT_SLOT_POINTERS = 0x7fd134u };
typedef struct Bus { uint8_t *bytes; uint8_t multiply_a; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    uint32_t targets[4];
    uint32_t sites[4];
    uint8_t frames[4];
    unsigned calls;
    uint8_t failed;
    uint8_t event_started;
    uint8_t timer_ticked;
    uint8_t timer_wait_repeated;
    uint8_t timer_wait_resumed;
    Lufia2ExecutionResult event_result;
    Lufia2ExecutionResult timer_result;
} ChildState;
typedef struct PendingChildState {
    const Lufia2Memory *memory;
    unsigned calls;
    uint8_t failed;
} PendingChildState;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    if ((address >> 16) == 0x83u && (address & 0xffffu) < 0x2000u)
        address = 0x7e0000u | (address & 0xffffu);
    return bus->bytes[address];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    if ((address >> 16) == 0x83u && (address & 0xffffu) < 0x2000u)
        address = 0x7e0000u | (address & 0xffffu);
    bus->bytes[address] = value;
    if (address == SNES_WRMPYA) {
        bus->multiply_a = value;
    } else if (address == SNES_WRMPYB) {
        const uint16_t product = (uint16_t)bus->multiply_a * value;
        bus->bytes[SNES_RDMPYL] = (uint8_t)product;
        bus->bytes[SNES_RDMPYL + 1u] = (uint8_t)(product >> 8);
    }
}

static uint16_t Read16(const Bus *bus, uint32_t address) {
    address &= 0x00ffffffu;
    return (uint16_t)(bus->bytes[address] |
        ((uint16_t)bus->bytes[(address + 1u) & 0x00ffffffu] << 8));
}

static uint8_t PendingChild(void *context, Lufia2CpuState *cpu,
                            uint32_t target, uint32_t site, uint8_t frame_size) {
    PendingChildState *state = context;
    static const uint32_t targets[] = {0x83fb51u, 0x80e722u, 0x80cbaeu};
    static const uint32_t sites[] = {0x80eabfu, 0x80eadcu, 0x80eae0u};
    if (state->calls >= 3u || target != targets[state->calls] ||
        site != sites[state->calls] || frame_size != 3u) {
        state->failed = 1u;
        return 0u;
    }
    const uint8_t return_bank = cpu->program_bank;
    if (state->calls == 0u) {
        cpu->program_bank = 0x83u;
        const Lufia2ExecutionResult probe =
            Lufia2FieldProbeObjectState(state->memory, cpu);
        if (probe.flow != LUFIA2_EXECUTION_RETURNED || probe.pc != 0x83fb5eu) {
            state->failed = 1u;
            return 0u;
        }
    }
    cpu->program_bank = return_bank;
    SimulateRtlFrame(state->memory, cpu);
    ++state->calls;
    return 1u;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    static const uint32_t targets[] = {
        0x83057du, 0x80e844u, 0x80e722u, 0x80cbaeu
    };
    static const uint32_t sites[] = {
        0x83b618u, 0x83b659u, 0x83b663u, 0x83b667u
    };
    static const uint8_t frames[] = {2u, 3u, 3u, 3u};
    if (state->calls >= 4u || target != targets[state->calls] ||
        site != sites[state->calls] || frame_size != frames[state->calls]) {
        state->failed = 1u;
        return 0u;
    }
    state->targets[state->calls] = target;
    state->sites[state->calls] = site;
    state->frames[state->calls] = frame_size;
    const uint8_t return_bank = cpu->program_bank;

    if (state->calls == 0u) {
        const Lufia2ExecutionResult copy = Lufia2RamBlockMove(state->memory, cpu);
        if (copy.flow != LUFIA2_EXECUTION_RETURNED || copy.pc != 0x830580u) {
            state->failed = 1u;
            return 0u;
        }
        cpu->program_bank = return_bank;
        SimulateRtsFrame(state->memory, cpu);
    } else if (state->calls == 1u) {
        cpu->program_bank = 0x80u;
        const Lufia2ExecutionResult events =
            Lufia2FieldInitializeMapEvents(state->memory, cpu);
        if (events.flow != LUFIA2_EXECUTION_RETURNED || events.pc != 0x80e897u) {
            state->failed = 1u;
            return 0u;
        }
        cpu->program_bank = return_bank;
        SimulateRtlFrame(state->memory, cpu);
    } else if (state->calls == 2u) {
        cpu->program_bank = 0x80u;
        state->event_result = Lufia2FieldStartEvent(state->memory, cpu);
        state->event_started = state->event_result.flow == LUFIA2_EXECUTION_RETURNED &&
            state->event_result.pc == 0x80e78cu;
        if (!state->event_started) {
            state->failed = 1u;
            return 0u;
        }
        cpu->program_bank = return_bank;
        SimulateRtlFrame(state->memory, cpu);
    } else if (state->calls == 3u) {
        cpu->program_bank = 0x80u;
        state->timer_result = Lufia2FieldEventTimerTick(state->memory, cpu);
        state->timer_ticked = state->timer_result.flow == LUFIA2_EXECUTION_RETURNED &&
            state->timer_result.pc == 0x80cc25u &&
            Read(state->memory->context, EVENT_SLOT_TIMER) == 0x82u &&
            Read16((const Bus *)state->memory->context, EVENT_SLOT_POINTERS) == 0x9436u &&
            Read(state->memory->context, EVENT_SLOT_POINTERS + 2u) == 0x92u;
        if (!state->timer_ticked) {
            fprintf(stderr, "startup event WAIT tick: flow=%u pc=$%06X timer=$%02X ptr=$%04X/$%02X\n",
                state->timer_result.flow, state->timer_result.pc,
                Read(state->memory->context, EVENT_SLOT_TIMER),
                Read16((const Bus *)state->memory->context, EVENT_SLOT_POINTERS),
                Read(state->memory->context, EVENT_SLOT_POINTERS + 2u));
            state->failed = 1u;
            return 0u;
        }
        const Lufia2ExecutionResult repeated =
            Lufia2FieldEventTimerTick(state->memory, cpu);
        state->timer_wait_repeated = repeated.flow == LUFIA2_EXECUTION_RETURNED &&
            repeated.pc == 0x80cc25u &&
            Read(state->memory->context, EVENT_SLOT_TIMER) == 0x81u;
        const Lufia2ExecutionResult resumed =
            Lufia2FieldEventTimerTick(state->memory, cpu);
        state->timer_wait_resumed = resumed.flow == LUFIA2_EXECUTION_RETURNED &&
            resumed.pc == 0x80cc25u &&
            Read(state->memory->context, EVENT_SLOT_TIMER) == 0u;
        if (!state->timer_wait_repeated || !state->timer_wait_resumed) {
            state->failed = 1u;
            return 0u;
        }
        cpu->program_bank = return_bank;
        SimulateRtlFrame(state->memory, cpu);
    } else {
        cpu->program_bank = return_bank;
        SimulateRtlFrame(state->memory, cpu);
    }
    ++state->calls;
    return 1u;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u), .multiply_a = 0u};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write(&bus, 0x7e0000u | WRAM_FIELD_MAP_ID, 1u);
    Write(&bus, 0x00cffcbfu, (uint8_t)HEADER_POINTER);
    Write(&bus, 0x00cffcc0u, (uint8_t)(HEADER_POINTER >> 8));
    Write(&bus, 0x00cffcc1u, HEADER_BANK);
    Write(&bus, 0x7e057du, 0x54u);
    Write(&bus, 0x7e0580u, 0x60u);

    /* Map 1 -> script base $92:9234; header startup selects event $0F. */
    Write(&bus, 0x8f8003u, 0x34u);
    Write(&bus, 0x8f8004u, 0x12u);
    Write(&bus, 0x8f8005u, 0x03u);
    Write(&bus, 0x929234u, 0x00u);
    Write(&bus, 0x929235u, 0x01u);
    Write(&bus, 0x929334u, 0x0fu);
    Write(&bus, 0x929335u, 0x00u);
    Write(&bus, 0x929336u, 0x02u);
    Write(&bus, 0x929434u, 0x11u); /* WAIT 2, END */
    Write(&bus, 0x929435u, 0x02u);
    Write(&bus, 0x929436u, 0x00u);
    Write(&bus, 0x80e5a4u, 0x42u); /* END dispatch target $80:CC42 */
    Write(&bus, 0x80e5a5u, 0xccu);
    Write(&bus, 0x80e5c6u, 0x19u); /* WAIT dispatch target $80:D319 */
    Write(&bus, 0x80e5c7u, 0xd3u);

    /* Header length is 0x60 bytes; F016 and F028 carry independent offsets. */
    for (uint16_t offset = 0u; offset < 0x60u; ++offset)
        Write(&bus, ((uint32_t)HEADER_BANK << 16) | HEADER_POINTER | offset, 0u);
    Write(&bus, ((uint32_t)HEADER_BANK << 16) | HEADER_POINTER, 0x5fu);
    Write(&bus, ((uint32_t)HEADER_BANK << 16) | HEADER_POINTER | 0x16u, 0x30u);
    Write(&bus, ((uint32_t)HEADER_BANK << 16) | HEADER_POINTER | 0x28u, 0x50u);
    Write(&bus, ((uint32_t)HEADER_BANK << 16) | HEADER_POINTER | 0x29u, 0x00u);
    Write(&bus, ((uint32_t)HEADER_BANK << 16) | HEADER_POINTER | 0x30u, 0xffu);
    Write(&bus, ((uint32_t)HEADER_BANK << 16) | HEADER_POINTER | 0x50u, 2u);
    Write(&bus, ((uint32_t)HEADER_BANK << 16) | HEADER_POINTER | 0x51u, 4u);
    Write(&bus, ((uint32_t)HEADER_BANK << 16) | HEADER_POINTER | 0x52u, 5u);
    Write(&bus, ((uint32_t)HEADER_BANK << 16) | HEADER_POINTER | 0x53u, 0xffu);
    ChildState child = {.memory = &memory};
    const Lufia2ExecutionResult header_result =
        Lufia2FieldLoadMapHeader(&memory, &cpu, Child, &child);

    Write(&bus, WRAM_FIELD_SECTION_WIDTH, 16u);
    Write(&bus, WRAM_FIELD_LAYER_TABLE_OFFSET, 0u);
    Write(&bus, WRAM_FIELD_LAYER_TABLE_OFFSET + 1u, 0u);
    Write(&bus, WRAM_FIELD_LAYER_CELL_BASE, 0u);
    Write(&bus, WRAM_FIELD_LAYER_CELL_BASE + 1u, 0u);
    Write(&bus, WRAM_FIELD_METATILE_ATTRIBUTE_BASE, 0x00u);
    Write(&bus, WRAM_FIELD_METATILE_ATTRIBUTE_BASE + 1u, 0xd0u);
    const uint16_t cell_offset = (uint16_t)((5u * 16u + 4u) * 2u);
    Write(&bus, 0x7f0000u + cell_offset, 0x23u);
    Write(&bus, 0x7f0000u + cell_offset + 1u, 0x01u);
    Write(&bus, 0x7fd123u, 0x21u);
    PendingChildState pending_child = {.memory = &memory};
    const Lufia2ExecutionResult pending_result =
        Lufia2FieldInitializePendingObjects(&memory, &cpu, PendingChild,
                                            &pending_child);

    int ok = header_result.flow == LUFIA2_EXECUTION_RETURNED &&
        header_result.pc == 0x83b66du &&
        !child.failed && child.calls == 4u && child.targets[0] == 0x83057du &&
        child.targets[1] == 0x80e844u && child.targets[2] == 0x80e722u &&
        child.targets[3] == 0x80cbaeu && child.sites[0] == 0x83b618u &&
        child.sites[1] == 0x83b659u && child.sites[2] == 0x83b663u &&
        child.sites[3] == 0x83b667u && child.frames[0] == 2u &&
        child.frames[1] == 3u && child.frames[2] == 3u && child.frames[3] == 3u &&
        child.event_started && child.timer_ticked && child.timer_wait_repeated &&
        child.timer_wait_resumed && child.timer_result.pc == 0x80cc25u &&
        Read(&bus, EVENT_SLOT_TIMER) == 0u &&
        Read16(&bus, EVENT_SLOT_POINTERS) == 0x9436u &&
        Read(&bus, EVENT_SLOT_POINTERS + 2u) == 0x92u &&
        Read(&bus, 0x7ef028u) == 0x50u && Read(&bus, 0x7ef029u) == 0x00u &&
        Read(&bus, 0x7ef030u) == 0xffu &&
        pending_result.flow == LUFIA2_EXECUTION_RETURNED &&
        pending_result.pc == 0x80eae6u && !pending_child.failed &&
        pending_child.calls == 3u &&
        Read(&bus, WRAM_FIELD_PENDING_RECORD_X + 2u) == 4u &&
        Read(&bus, WRAM_FIELD_PENDING_RECORD_Y + 2u) == 5u &&
        Read(&bus, WRAM_FIELD_PENDING_RECORD_FLAGS + 2u) == 0x80u &&
        Read(&bus, WRAM_FIELD_PENDING_OBJECT_RECORD + 2u) == 0x21u &&
        cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x83u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit;
    if (!ok) {
        fprintf(stderr,
            "header-pending integration: header=%u/$%06X pending=%u/$%06X header calls=%u pending calls=%u offset=$%02X%02X key=$%02X stack=$%04X PB=$%02X DB=$%02X\n",
            header_result.flow, header_result.pc, pending_result.flow,
            pending_result.pc, child.calls, pending_child.calls,
            Read(&bus, 0x7ef029u), Read(&bus, 0x7ef028u),
            Read(&bus, WRAM_FIELD_PENDING_OBJECT_RECORD + 2u), cpu.stack,
            cpu.program_bank, cpu.data_bank);
        free(bus.bytes);
        return 1;
    }
    printf("map header integration: 1 case passed (header/map base, startup event $0F, actual timer/VM WAIT-resume-END, pending-list copy and map-cell probe)\n");
    free(bus.bytes);
    return 0;
}
