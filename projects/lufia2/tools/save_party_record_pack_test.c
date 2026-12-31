#include "core/cpu_internal.h"
#include "lufia2/system.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24, PARTY = 0x7e0badu, OUTPUT = 0x7e3dbcu,
       STAT_CALLS = 8u, CHILDREN = 1u + STAT_CALLS };
static const uint8_t PREFIX_SOURCE_OFFSETS[23] = {
    0x11u, 0x13u, 0x5fu, 0x60u, 0x61u,
    0x66u, 0x68u, 0x6au, 0x6cu, 0x6eu, 0x70u, 0x72u, 0x74u,
    0x76u, 0x78u, 0x7au, 0x7cu, 0x7eu, 0x80u, 0x82u, 0x84u,
    0x94u, 0x95u
};
static const uint8_t HIGH_PAIR_FIELDS[8] = {
    0x12u, 0x14u, 0x26u, 0x28u, 0x75u, 0x77u, 0x7du, 0x7fu
};
static const uint8_t EQUIPMENT_BIT_FIELDS[7] = {
    0x67u, 0x69u, 0x6bu, 0x6du, 0x6fu, 0x71u, 0x73u
};
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct Trace {
    const Lufia2Memory *memory;
    uint32_t targets[CHILDREN];
    uint32_t sites[CHILDREN];
    uint16_t out_x[CHILDREN];
    uint16_t party_ptrs[CHILDREN];
    unsigned count;
    unsigned unwind_at;
} Trace;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Trace *trace = context;
    if (trace->count >= CHILDREN || frame_size != 2u) return 0u;
    const unsigned index = trace->count++;
    trace->targets[index] = target;
    trace->sites[index] = site;
    trace->out_x[index] = cpu->x;
    trace->party_ptrs[index] = (uint16_t)(Read((void *)trace->memory->context, 0x30u) |
        ((uint16_t)Read((void *)trace->memory->context, 0x31u) << 8u));
    if (trace->unwind_at == index + 1u) return 0u;
    if (target == 0x85cbd2u)
        (void)Lufia2SavePackStatBits(trace->memory, cpu);
    else if (target != 0x85cc69u)
        return 0u;
    SimulateRtsFrame(trace->memory, cpu);
    return 1u;
}

static int Run(unsigned unwind_at) {
    static const uint32_t sites[CHILDREN] = {
        0x85ca22u, 0x85cac4u, 0x85cacau, 0x85cad0u, 0x85cad6u,
        0x85cadcu, 0x85cae2u, 0x85cae8u, 0x85caecu
    };
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Trace trace = {.memory = &memory, .unwind_at = unwind_at};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.x = OUTPUT & 0xffffu;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    bus.bytes[0x30u] = (uint8_t)PARTY;
    bus.bytes[0x31u] = (uint8_t)(PARTY >> 8u);
    bus.bytes[0x32u] = 0x7eu;
    for (unsigned i = 0u; i < 0xbeu; ++i)
        bus.bytes[PARTY + i] = (uint8_t)(i * 17u + 0x29u);
    for (unsigned i = 0u; i < sizeof(HIGH_PAIR_FIELDS); ++i)
        bus.bytes[PARTY + HIGH_PAIR_FIELDS[i]] = (uint8_t)(i & 3u);
    uint8_t six_bit_fields[0x24u];
    for (unsigned i = 0u; i < sizeof(six_bit_fields); ++i) {
        six_bit_fields[i] = (uint8_t)((i * 7u + 3u) & 0x3fu);
        bus.bytes[PARTY + 0x96u + i] = six_bit_fields[i];
    }
    const Lufia2ExecutionResult result =
        Lufia2SavePackPartyRecord(&memory, &cpu, Child, &trace);
    const unsigned expected_calls = unwind_at ? unwind_at : CHILDREN;
    int ok = trace.count == expected_calls;
    for (unsigned i = 0u; ok && i < expected_calls; ++i)
        ok &= trace.targets[i] == (i == 0u ? 0x85cc69u : 0x85cbd2u) &&
              trace.sites[i] == sites[i] && trace.out_x[i] == (uint16_t)(OUTPUT +
                  (i == 0u ? 0u : 0x36u)) &&
              trace.party_ptrs[i] == (uint16_t)PARTY;
    if (unwind_at) {
        ok &= result.flow == LUFIA2_EXECUTION_CHILD_UNWOUND &&
              result.pc == sites[unwind_at - 1u];
    } else {
        ok &= result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x85cb7au &&
              cpu.x == (uint16_t)(OUTPUT + 0x3du) && cpu.stack == 0x1ff0u &&
              cpu.data_bank == 0x7eu;
        for (unsigned i = 0u; ok && i < sizeof(PREFIX_SOURCE_OFFSETS); ++i)
            ok &= Read(&bus, OUTPUT + i) ==
                  Read(&bus, PARTY + PREFIX_SOURCE_OFFSETS[i]);
        cpu.x = OUTPUT & 0xffffu;
        const Lufia2ExecutionResult unpacked =
            Lufia2SaveUnpackPartyRecord(&memory, &cpu);
        ok &= unpacked.flow == LUFIA2_EXECUTION_RETURNED &&
              unpacked.pc == 0x85c8ceu;
        for (unsigned i = 0u; ok && i < sizeof(PREFIX_SOURCE_OFFSETS); ++i)
            ok &= Read(&bus, PARTY + PREFIX_SOURCE_OFFSETS[i]) ==
                  (uint8_t)(PREFIX_SOURCE_OFFSETS[i] * 17u + 0x29u);
        for (unsigned i = 0u; ok && i < sizeof(HIGH_PAIR_FIELDS); ++i)
            ok &= Read(&bus, PARTY + HIGH_PAIR_FIELDS[i]) == (uint8_t)(i & 3u);
        for (unsigned i = 0u; ok && i < sizeof(six_bit_fields); ++i)
            ok &= Read(&bus, PARTY + 0x96u + i) == six_bit_fields[i];
        for (unsigned value = 0u; ok && value < 64u; ++value) {
            for (unsigned i = 0u; i < sizeof(six_bit_fields); ++i)
                Write(&bus, PARTY + 0x96u + i, (uint8_t)value);
            Write(&bus, 0x22u, 0u);
            Write(&bus, 0x23u, 0u);
            Write(&bus, 0x24u, 0u);
            trace.count = 0u;
            cpu.x = OUTPUT & 0xffffu;
            const Lufia2ExecutionResult pack_case =
                Lufia2SavePackPartyRecord(&memory, &cpu, Child, &trace);
            cpu.x = OUTPUT & 0xffffu;
            const Lufia2ExecutionResult unpack_case =
                Lufia2SaveUnpackPartyRecord(&memory, &cpu);
            ok &= pack_case.flow == LUFIA2_EXECUTION_RETURNED &&
                  unpack_case.flow == LUFIA2_EXECUTION_RETURNED;
            for (unsigned i = 0u; ok && i < sizeof(six_bit_fields); ++i)
                ok &= Read(&bus, PARTY + 0x96u + i) ==
                      (uint8_t)(value == 0x3fu ? 0xffu : value);
        }
        for (unsigned value = 0u; ok && value < 4u; ++value) {
            for (unsigned i = 0u; i < sizeof(HIGH_PAIR_FIELDS); ++i)
                Write(&bus, PARTY + HIGH_PAIR_FIELDS[i], (uint8_t)value);
            Write(&bus, 0x22u, 0u);
            Write(&bus, 0x23u, 0u);
            Write(&bus, 0x24u, 0u);
            trace.count = 0u;
            cpu.x = OUTPUT & 0xffffu;
            const Lufia2ExecutionResult pack_case =
                Lufia2SavePackPartyRecord(&memory, &cpu, Child, &trace);
            cpu.x = OUTPUT & 0xffffu;
            const Lufia2ExecutionResult unpack_case =
                Lufia2SaveUnpackPartyRecord(&memory, &cpu);
            ok &= pack_case.flow == LUFIA2_EXECUTION_RETURNED &&
                  unpack_case.flow == LUFIA2_EXECUTION_RETURNED;
            for (unsigned i = 0u; ok && i < sizeof(HIGH_PAIR_FIELDS); ++i)
                ok &= Read(&bus, PARTY + HIGH_PAIR_FIELDS[i]) == (uint8_t)value;
        }
        Write(&bus, PARTY + 0x81u, 0u);
        Write(&bus, PARTY + 0x83u, 0u);
        Write(&bus, PARTY + 0x85u, 0u);
        for (unsigned status = 0u; ok && status < 256u; ++status) {
            Write(&bus, PARTY + 0x0fu, (uint8_t)status);
            Write(&bus, 0x22u, 0u);
            Write(&bus, 0x23u, 0u);
            Write(&bus, 0x24u, 0u);
            trace.count = 0u;
            cpu.x = OUTPUT & 0xffffu;
            const Lufia2ExecutionResult pack_case =
                Lufia2SavePackPartyRecord(&memory, &cpu, Child, &trace);
            cpu.x = OUTPUT & 0xffffu;
            const Lufia2ExecutionResult unpack_case =
                Lufia2SaveUnpackPartyRecord(&memory, &cpu);
            ok &= pack_case.flow == LUFIA2_EXECUTION_RETURNED &&
                  unpack_case.flow == LUFIA2_EXECUTION_RETURNED &&
                  Read(&bus, PARTY + 0x0fu) == (uint8_t)(status & 0x05u);
        }
        /* TDC supplies the eighth stat-bit lane; this synthetic caller has D=0. */
        for (unsigned mask = 0u; ok && mask < 2u; ++mask) {
            for (unsigned i = 0u; i < sizeof(EQUIPMENT_BIT_FIELDS); ++i)
                Write(&bus, PARTY + EQUIPMENT_BIT_FIELDS[i],
                      (uint8_t)(((mask >> i) & 1u) << 7u));
            Write(&bus, 0x22u, 0u);
            Write(&bus, 0x23u, 0u);
            Write(&bus, 0x24u, 0u);
            trace.count = 0u;
            cpu.x = OUTPUT & 0xffffu;
            const Lufia2ExecutionResult pack_case =
                Lufia2SavePackPartyRecord(&memory, &cpu, Child, &trace);
            cpu.x = OUTPUT & 0xffffu;
            const Lufia2ExecutionResult unpack_case =
                Lufia2SaveUnpackPartyRecord(&memory, &cpu);
            int mask_ok = pack_case.flow == LUFIA2_EXECUTION_RETURNED &&
                          unpack_case.flow == LUFIA2_EXECUTION_RETURNED;
            for (unsigned i = 0u; mask_ok && i < sizeof(EQUIPMENT_BIT_FIELDS); ++i) {
                uint8_t expected = (uint8_t)(((mask >> i) & 1u) << 7u);
                if (mask == 1u && i == 0u) expected = 0u;
                if (Read(&bus, PARTY + EQUIPMENT_BIT_FIELDS[i]) != expected) {
                    fprintf(stderr,
                            "equipment mask %02x field %02x got=%02x expected=%02x\n",
                            mask, EQUIPMENT_BIT_FIELDS[i],
                            Read(&bus, PARTY + EQUIPMENT_BIT_FIELDS[i]), expected);
                    mask_ok = 0;
                }
            }
            ok &= mask_ok;
        }
    }
    if (!ok)
        fprintf(stderr,
                "party pack unwind=%u flow=%u pc=$%06X calls=%u X=$%04X S=$%04X DB=$%02X\n",
                unwind_at, result.flow, result.pc, trace.count, cpu.x,
                cpu.stack, cpu.data_bank);
    free(bus.bytes);
    return ok;
}

int main(void) {
    unsigned passed = 0u;
    for (unsigned unwind_at = 0u; unwind_at <= CHILDREN; ++unwind_at)
        passed += (unsigned)Run(unwind_at);
    if (passed != CHILDREN + 1u) {
        fprintf(stderr, "party record pack: %u/%u passed\n", passed,
                CHILDREN + 1u);
        return 1;
    }
    puts("party record pack: 10 passed (23 raw prefix bytes, exhaustive 36x six-bit fields, 8x two-bit high-pairs, all 256 status bytes retain bits 0/2, D=0 equipment bit-lane edge, sentinel $3F->$FF, 8 stat-bit children, 61-byte cursor, nine unwind boundaries)");
    return 0;
}
