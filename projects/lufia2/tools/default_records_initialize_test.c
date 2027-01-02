#include "core/cpu_internal.h"
#include "lufia2/party.h"
#include "lufia2/system.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1u << 24,
    DEFAULT_DATA = 0x85b2a1u,
    DEFAULT_MEMBER_DATA = 0x85b2acu,
    DEFAULT_MEMBER_SOURCE_SIZE = 0x1du,
    DEFAULT_MEMBER_NAME_TERMINATOR = 10u,
    RECORD_TABLE = 0x859ebau
};

static const uint16_t kPartyRecords[7] = {
    0x0badu, 0x0c6bu, 0x0d29u, 0x0de7u, 0x0ea5u, 0x0f63u, 0x1021u
};

typedef struct Bus {
    uint8_t *bytes;
    uint16_t wram_port_address;
    uint8_t wram_port_bank;
} Bus;

typedef struct Trace {
    const Lufia2Memory *memory;
    uint32_t targets[32];
    uint32_t sites[32];
    uint16_t member_destinations[7];
    unsigned count;
    unsigned member_calls;
    unsigned pointer_calls;
    unsigned service_calls;
} Trace;

static uint32_t CanonicalAddress(uint32_t address) {
    const uint32_t bank = (address >> 16u) & 0xffu;
    const uint32_t offset = address & 0xffffu;
    if ((bank <= 0x3fu || (bank >= 0x80u && bank <= 0xbfu)) && offset < 0x2000u)
        return 0x7e0000u | offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[CanonicalAddress(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    if ((address & 0x00ffffffu) == 0x00002181u) {
        bus->wram_port_address = (uint16_t)((bus->wram_port_address & 0xff00u) | value);
        return;
    }
    if ((address & 0x00ffffffu) == 0x00002182u) {
        bus->wram_port_address = (uint16_t)((bus->wram_port_address & 0x00ffu) |
                                             ((uint16_t)value << 8u));
        return;
    }
    if ((address & 0x00ffffffu) == 0x00002183u) {
        bus->wram_port_bank = value & 1u;
        return;
    }
    if ((address & 0x00ffffffu) == 0x00002180u) {
        const uint32_t target = (bus->wram_port_bank ? 0x7f0000u : 0x7e0000u) |
                                bus->wram_port_address;
        bus->bytes[target] = value;
        ++bus->wram_port_address;
        return;
    }
    bus->bytes[CanonicalAddress(address)] = value;
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8u));
}

static uint16_t Read16(Bus *bus, uint32_t address) {
    return (uint16_t)(Read(bus, address) | ((uint16_t)Read(bus, address + 1u) << 8u));
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Trace *trace = context;
    Bus *bus = trace->memory->context;
    cpu->program_bank = (uint8_t)(target >> 16u);
    if (trace->count >= sizeof(trace->targets) / sizeof(trace->targets[0]))
        return 0u;
    trace->targets[trace->count] = target;
    trace->sites[trace->count] = site;
    ++trace->count;

    if (target == 0x81f7bdu) {
        ++trace->pointer_calls;
        (void)Lufia2BattleTable9EBA(trace->memory, cpu);
    } else if (target == 0x81ed8eu) {
        if (trace->member_calls < 7u)
            trace->member_destinations[trace->member_calls] = cpu->y;
        ++trace->member_calls;
        (void)Lufia2PartyUnpackMember(trace->memory, cpu);
    } else if (target == 0x81ec56u) {
        fprintf(stderr, "unexpected recursive default initializer callback\n");
        return 0u;
    } else {
        ++trace->service_calls;
    }

    if (frame_size == 2u)
        SimulateRtsFrame(trace->memory, cpu);
    else if (frame_size == 3u)
        SimulateRtlFrame(trace->memory, cpu);
    else
        return 0u;
    (void)bus;
    return 1u;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes)
        return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Trace trace = {.memory = &memory};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    Write(&bus, DEFAULT_DATA, 3u); /* default party count */
    for (unsigned slot = 0u; slot < 4u; ++slot)
        Write(&bus, DEFAULT_DATA + 1u + slot, (uint8_t)slot);
    Write16(&bus, DEFAULT_DATA + 5u, 0x1234u);
    Write16(&bus, DEFAULT_DATA + 7u, 0x5678u);
    Write16(&bus, DEFAULT_DATA + 9u, 0u); /* packed-item terminator */
    for (unsigned member = 0u; member < 7u; ++member)
        Write16(&bus, RECORD_TABLE + 2u * member, kPartyRecords[member]);
    /* The default member sources are inline at $85:B2AC, each 29 bytes. */
    for (unsigned member = 0u; member < 7u; ++member) {
        const uint32_t source = DEFAULT_MEMBER_DATA + member * DEFAULT_MEMBER_SOURCE_SIZE;
        for (unsigned byte = 0u; byte < DEFAULT_MEMBER_SOURCE_SIZE; ++byte)
            Write(&bus, source + byte, 0u);
        Write(&bus, source + DEFAULT_MEMBER_NAME_TERMINATOR, 0xffu);
    }

    const Lufia2ExecutionResult result =
        Lufia2InitializeDefaultRecords(&memory, &cpu, Child, &trace);
    int expected_order = 1;
    for (unsigned i = 0u; i < 4u; ++i)
        if (trace.targets[i] != 0x81f7bdu)
            expected_order = 0;
    for (unsigned i = 4u; i < 11u; ++i)
        if (trace.targets[i] != 0x81ed8eu)
            expected_order = 0;
    if (trace.targets[11] != 0x81f1c5u || trace.targets[12] != 0x82994eu ||
        trace.targets[13] != 0x82c261u)
        expected_order = 0;
    int okay = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x81ed34u &&
        trace.count == 14u && trace.pointer_calls == 4u && trace.member_calls == 7u &&
        trace.service_calls == 3u && expected_order && cpu.stack == 0x1ff0u &&
        cpu.data_bank == 0x7eu &&
        Read(&bus, 0x7e0a7bu) == 0u && Read(&bus, 0x7e0a7cu) == 1u &&
        Read(&bus, 0x7e0a7du) == 2u && Read(&bus, 0x7e0a7eu) == 3u &&
        Read(&bus, 0x7e0a7fu) == 0xffu && Read16(&bus, 0x7e0a80u) == 0x0badu &&
        Read16(&bus, 0x7e0a82u) == 0x0c6bu && Read16(&bus, 0x7e0a84u) == 0x0d29u &&
        Read16(&bus, 0x7e0a86u) == 0x0de7u && Read16(&bus, 0x7e0a88u) == 0x10dfu &&
        Read16(&bus, 0x7e0a8au) == 0x1234u && Read16(&bus, 0x7e0b55u) == 0x5678u;
    for (unsigned member = 0u; member < 7u; ++member)
        if (trace.member_destinations[member] != kPartyRecords[member])
            okay = 0;
    if (!okay) {
        fprintf(stderr, "default init flow=%u pc=$%06x children=%u pointers=%u members=%u services=%u S=$%04x DB=$%02x\n",
                (unsigned)result.flow, result.pc, trace.count, trace.pointer_calls,
                trace.member_calls, trace.service_calls, cpu.stack, cpu.data_bank);
        fprintf(stderr, "saved DB byte=$%02x count=$%02x ids=%02x/%02x/%02x/%02x ctx=$%02x ptrs=$%04x/$%04x/$%04x/$%04x gold=$%04x inv=$%04x\n", Read(&bus, 0x7e1ff0u), Read(&bus, 0x7e0a7au), Read(&bus, 0x7e0a7bu), Read(&bus, 0x7e0a7cu), Read(&bus, 0x7e0a7du), Read(&bus, 0x7e0a7eu), Read(&bus, 0x7e0a7fu), Read16(&bus, 0x7e0a80u), Read16(&bus, 0x7e0a82u), Read16(&bus, 0x7e0a84u), Read16(&bus, 0x7e0a86u), Read16(&bus, 0x7e0a88u), Read16(&bus, 0x7e0b55u));
        free(bus.bytes);
        return 1;
    }
    puts("default records initialization checks: passed (real pointer lookup, seven member unpack calls, WRAM-port clear and three bounded services)");
    free(bus.bytes);
    return 0;
}
