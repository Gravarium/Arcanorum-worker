#include "lufia2/ancient_cave.h"
#include "lufia2/execution.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1u << 24,
    CAVE_FLOOR_ADDRESS = 0x7fe696u,
    RANDOM_TABLE = 0x800521u,
    RANDOM_INDEX = 0x800559u,
    NMI_FRAME_COUNTER = 0x000040u,
    FIELD_MAP_ID = 0x7e05acu,
    FIELD_DESTINATION_X = 0x7e05b0u,
    FIELD_DESTINATION_Y = 0x7e05b1u,
    FIELD_DESTINATION_PARAMETERS = 0x7e05b2u,
    FIELD_MAP_FLAGS = 0x7e05b6u
};

typedef struct TestBus {
    uint8_t *bytes;
    uint16_t dividend;
    uint16_t quotient;
    uint8_t divisor;
} TestBus;

typedef struct ChildTrace {
    unsigned calls;
    uint32_t target;
    uint32_t site;
    uint8_t frame_size;
} ChildTrace;

static uint32_t CanonicalAddress(uint32_t address) {
    address &= 0x00ffffffu;
    const uint32_t bank = address >> 16u;
    const uint32_t offset = address & 0xffffu;
    if ((bank <= 0x3fu || (bank >= 0x80u && bank <= 0xbfu)) && offset < 0x2000u)
        return 0x7e0000u | offset;
    return address;
}

static uint8_t Read(void *context, uint32_t address) {
    TestBus *bus = context;
    address &= 0x00ffffffu;
    if (address == 0x004214u)
        return (uint8_t)bus->quotient;
    if (address == 0x004215u)
        return (uint8_t)(bus->quotient >> 8u);
    return bus->bytes[CanonicalAddress(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    address &= 0x00ffffffu;
    if (address == 0x004204u) {
        bus->dividend = (uint16_t)((bus->dividend & 0xff00u) | value);
        return;
    }
    if (address == 0x004205u) {
        bus->dividend = (uint16_t)((bus->dividend & 0x00ffu) | ((uint16_t)value << 8u));
        return;
    }
    if (address == 0x004206u) {
        bus->divisor = value;
        bus->quotient = value == 0u ? 0xffffu : (uint16_t)(bus->dividend / value);
        return;
    }
    bus->bytes[CanonicalAddress(address)] = value;
}

static void Write16(TestBus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8u));
}

static uint8_t UnexpectedChild(void *context, Lufia2CpuState *cpu,
                               uint32_t target, uint32_t site,
                               uint8_t frame_size) {
    ChildTrace *trace = context;
    (void)cpu;
    ++trace->calls;
    trace->target = target;
    trace->site = site;
    trace->frame_size = frame_size;
    return 0u;
}

int main(void) {
    TestBus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes)
        return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;

    for (unsigned frame = 0u; frame < 256u; ++frame) {
        memset(bus.bytes, 0, BUS_SIZE);
        bus.dividend = 0u;
        bus.quotient = 0u;
        bus.divisor = 0u;
        Write(&bus, CAVE_FLOOR_ADDRESS, 99u);
        Write(&bus, NMI_FRAME_COUNTER, (uint8_t)frame);
        Write(&bus, RANDOM_INDEX, 54u);
        for (unsigned i = 0u; i < 55u; ++i)
            Write(&bus, RANDOM_TABLE + i, (uint8_t)(i * 17u + frame));
        Write(&bus, FIELD_MAP_FLAGS, 0x21u);

        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x83u;
        cpu.data_bank = 0x7eu;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        ChildTrace trace = {0};
        const Lufia2ExecutionResult result = Lufia2AncientCaveGenerateFloor(
            &memory, &cpu, UnexpectedChild, &trace);
        const unsigned draws = (frame & 0x1fu) + 1u;
        const uint8_t expected_index = (uint8_t)((54u + draws) % 55u);
        if (result.flow != LUFIA2_EXECUTION_RETURNED ||
            result.pc != 0x839ea1u || trace.calls != 0u ||
            Read(&bus, RANDOM_INDEX) != expected_index ||
            Read(&bus, CAVE_FLOOR_ADDRESS) != 99u ||
            Read(&bus, FIELD_DESTINATION_X) != 0x0bu ||
            Read(&bus, FIELD_DESTINATION_Y) != 0x2eu ||
            Read(&bus, FIELD_DESTINATION_PARAMETERS) != 0x40u ||
            Read(&bus, FIELD_MAP_ID) != 0xf1u ||
            Read(&bus, FIELD_MAP_FLAGS) != 0x20u ||
            cpu.stack != 0x1ff0u || cpu.data_bank != 0x7eu) {
            fprintf(stderr,
                    "floor-99 prelude mismatch frame=$%02x draws=%u index=$%02x expected=$%02x floor=%u dest=%02x/%02x/%02x low=%02x/%02x/%02x map=%02x flags=%02x flow=%u pc=$%06x children=%u DB=$%02x S=$%04x\n",
                    frame, draws, Read(&bus, RANDOM_INDEX), expected_index,
                    Read(&bus, CAVE_FLOOR_ADDRESS), Read(&bus, FIELD_DESTINATION_X),
                    Read(&bus, FIELD_DESTINATION_Y),
                    Read(&bus, FIELD_DESTINATION_PARAMETERS), Read(&bus, 0x05b0u),
                    Read(&bus, 0x05b1u), Read(&bus, 0x05b2u), Read(&bus, FIELD_MAP_ID),
                    Read(&bus, FIELD_MAP_FLAGS), (unsigned)result.flow, result.pc, trace.calls,
                    cpu.data_bank, cpu.stack);
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }

    /* Entry clears the 16-bit floor field to zero. The generator's 8-bit
       DEC wraps to $FF, so its divide-by-ten table index becomes 25. */
    memset(bus.bytes, 0, BUS_SIZE);
    bus.dividend = 0u;
    bus.quotient = 0u;
    bus.divisor = 0u;
    Write(&bus, CAVE_FLOOR_ADDRESS, 0u);
    Write(&bus, CAVE_FLOOR_ADDRESS + 1u, 0u);
    Write(&bus, NMI_FRAME_COUNTER, 0u);
    Write(&bus, RANDOM_INDEX, 0u);
    for (unsigned i = 0u; i < 55u; ++i)
        Write(&bus, RANDOM_TABLE + i, (uint8_t)(0x40u + i));
    Write(&bus, 0x839f4fu + 25u, 0xa5u);
    Write(&bus, 0x839f65u + 0x4au, 0u);
    Write(&bus, 0x7e099du, 0u);

    Lufia2CpuState floor_zero_cpu = {0};
    floor_zero_cpu.program_bank = 0x83u;
    floor_zero_cpu.data_bank = 0x7eu;
    floor_zero_cpu.stack = 0x1ff0u;
    floor_zero_cpu.accumulator_is_8_bit = 1u;
    ChildTrace floor_zero_trace = {0};
    const Lufia2ExecutionResult floor_zero_result = Lufia2AncientCaveGenerateFloor(
        &memory, &floor_zero_cpu, UnexpectedChild, &floor_zero_trace);
    if (floor_zero_result.flow != LUFIA2_EXECUTION_CHILD_UNWOUND ||
        floor_zero_result.pc != 0x839f2eu || floor_zero_trace.calls != 1u ||
        floor_zero_trace.target != 0x83b5d3u || floor_zero_trace.site != 0x839f2eu ||
        bus.dividend != 0x00ffu || bus.divisor != 10u || bus.quotient != 25u ||
        Read(&bus, 0x7fe697u) != 0xa5u || Read(&bus, RANDOM_INDEX) != 1u ||
        Read(&bus, CAVE_FLOOR_ADDRESS) != 0u || floor_zero_cpu.stack != 0x1fedu ||
        floor_zero_cpu.data_bank != 0x7eu) {
        fprintf(stderr,
                "floor-zero path mismatch floor=%u dividend=$%04x quotient=%u theme=$%02x rng=%u child=$%06x pc=$%06x DB=$%02x S=$%04x\n",
                Read(&bus, CAVE_FLOOR_ADDRESS), bus.dividend, bus.quotient,
                Read(&bus, 0x7fe697u), Read(&bus, RANDOM_INDEX),
                floor_zero_trace.target, floor_zero_result.pc,
                floor_zero_cpu.data_bank, floor_zero_cpu.stack);
        free(bus.bytes);
        return 1;
    }
    ++checks;

    for (unsigned frame = 0u; frame < 256u; ++frame) {
        memset(bus.bytes, 0, BUS_SIZE);
        bus.dividend = 0u;
        bus.quotient = 0u;
        bus.divisor = 0u;
        Write(&bus, CAVE_FLOOR_ADDRESS, 1u);
        Write(&bus, NMI_FRAME_COUNTER, (uint8_t)frame);
        Write(&bus, RANDOM_INDEX, 54u);
        for (unsigned i = 0u; i < 55u; ++i)
            Write(&bus, RANDOM_TABLE + i, (uint8_t)(i * 13u + frame));

        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x83u;
        cpu.data_bank = 0x7eu;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        ChildTrace trace = {0};
        const Lufia2ExecutionResult result = Lufia2AncientCaveGenerateFloor(
            &memory, &cpu, UnexpectedChild, &trace);
        const unsigned draws = (frame & 0x1fu) + 1u;
        const uint8_t expected_index = (uint8_t)((54u + draws) % 55u);
        if (result.flow != LUFIA2_EXECUTION_CHILD_UNWOUND ||
            result.pc != 0x839f2eu || trace.calls != 1u ||
            trace.target != 0x83b5d3u || trace.site != 0x839f2eu ||
            trace.frame_size != 3u || Read(&bus, RANDOM_INDEX) != expected_index ||
            Read(&bus, CAVE_FLOOR_ADDRESS) != 1u || cpu.data_bank != 0x7eu) {
            fprintf(stderr,
                    "ordinary floor prelude mismatch frame=$%02x draws=%u index=$%02x expected=$%02x flow=%u pc=$%06x child=%u target=$%06x site=$%06x frame-size=%u DB=$%02x\n",
                    frame, draws, Read(&bus, RANDOM_INDEX), expected_index,
                    (unsigned)result.flow, result.pc, trace.calls, trace.target,
                    trace.site, trace.frame_size, cpu.data_bank);
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }

    for (unsigned floor = 1u; floor < 99u; ++floor) {
        memset(bus.bytes, 0, BUS_SIZE);
        bus.dividend = 0u;
        bus.quotient = 0u;
        bus.divisor = 0u;
        Write(&bus, CAVE_FLOOR_ADDRESS, (uint8_t)floor);
        Write(&bus, NMI_FRAME_COUNTER, 0x1fu);
        Write(&bus, RANDOM_INDEX, 54u);
        for (unsigned i = 0u; i < 55u; ++i)
            Write(&bus, RANDOM_TABLE + i, (uint8_t)(i * 7u + floor));
        const unsigned band = (floor - 1u) / 10u;
        for (unsigned row = 0u; row < 10u; ++row)
            Write(&bus, 0x839f4fu + row, (uint8_t)(0x30u + row));

        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x83u;
        cpu.data_bank = 0x7eu;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        ChildTrace trace = {0};
        const Lufia2ExecutionResult result = Lufia2AncientCaveGenerateFloor(
            &memory, &cpu, UnexpectedChild, &trace);
        if (result.flow != LUFIA2_EXECUTION_CHILD_UNWOUND ||
            result.pc != 0x839f2eu || trace.calls != 1u ||
            trace.target != 0x83b5d3u || trace.site != 0x839f2eu ||
            trace.frame_size != 3u || Read(&bus, RANDOM_INDEX) != 31u ||
            Read(&bus, 0x7fe697u) != (uint8_t)(0x30u + band) ||
            bus.dividend != (uint16_t)(floor - 1u) || bus.divisor != 0x0au ||
            Read(&bus, CAVE_FLOOR_ADDRESS) != (uint8_t)floor ||
            cpu.data_bank != 0x7eu) {
            fprintf(stderr,
                    "floor band mismatch floor=%u expected-band=%u got=$%02x rng-index=$%02x flow=%u pc=$%06x child=$%06x DB=$%02x\n",
                    floor, band, Read(&bus, 0x7fe697u), Read(&bus, RANDOM_INDEX),
                    (unsigned)result.flow, result.pc, trace.target, cpu.data_bank);
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }

    for (unsigned band = 0u; band < 10u; ++band) {
        memset(bus.bytes, 0, BUS_SIZE);
        bus.dividend = 0u;
        bus.quotient = 0u;
        bus.divisor = 0u;
        const unsigned floor = 1u + 10u * band;
        Write(&bus, CAVE_FLOOR_ADDRESS, (uint8_t)floor);
        Write(&bus, NMI_FRAME_COUNTER, 0x1fu);
        Write(&bus, RANDOM_INDEX, 54u);
        Write(&bus, 0x7e099du, 0u);
        for (unsigned i = 0u; i < 55u; ++i)
            Write(&bus, RANDOM_TABLE + i, (uint8_t)(i * 11u + band));
        for (unsigned row = 0u; row < 10u; ++row) {
            Write(&bus, 0x839f4fu + row, (uint8_t)(0x30u + row));
            Write(&bus, 0x839f65u + 2u * row, 0u);
            Write(&bus, 0x839f66u + 2u * row, 0u);
        }
        Write16(&bus, 0x839f65u + 2u * (0x30u + band),
                (uint16_t)(band + 1u));

        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x83u;
        cpu.data_bank = 0x7eu;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        ChildTrace trace = {0};
        const Lufia2ExecutionResult result = Lufia2AncientCaveGenerateFloor(
            &memory, &cpu, UnexpectedChild, &trace);
        if (result.flow != LUFIA2_EXECUTION_CHILD_UNWOUND ||
            result.pc != 0x839f2au || trace.calls != 1u ||
            trace.target != 0x8093feu || trace.site != 0x839f2au ||
            trace.frame_size != 3u || Read(&bus, RANDOM_INDEX) != 31u ||
            Read(&bus, 0x7fe697u) != (uint8_t)(0x30u + band) ||
            bus.dividend != (uint16_t)(floor - 1u) || bus.divisor != 0x0au ||
            Read(&bus, CAVE_FLOOR_ADDRESS) != (uint8_t)floor ||
            cpu.data_bank != 0x7eu) {
            fprintf(stderr,
                    "music-child band mismatch band=%u floor=%u selected=$%02x child=$%06x site=$%06x frame-size=%u rng-index=$%02x flow=%u pc=$%06x DB=$%02x\n",
                    band, floor, Read(&bus, 0x7fe697u), trace.target,
                    trace.site, trace.frame_size, Read(&bus, RANDOM_INDEX),
                    (unsigned)result.flow, result.pc, cpu.data_bank);
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }

    printf("Ancient Cave floor-entry prelude: %u cases passed (floor-99, floor-0 wrap/index, floor-1 across all frame bytes, floors 1-98 band selection, session/music child handoffs, 1-32 RNG draws, index wrap/refill)\n",
           checks);
    free(bus.bytes);
    return 0;
}
