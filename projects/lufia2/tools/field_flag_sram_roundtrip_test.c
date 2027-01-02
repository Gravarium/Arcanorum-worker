#include "core/cpu_internal.h"
#include "lufia2/party.h"
#include "lufia2/system.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1u << 24,
    SRAM_BASE = 0x700000u,
    FILE_BYTES = 0x0800u,
    FILE_INDEX = 2u,
    FILE_BASE = SRAM_BASE + FILE_INDEX * FILE_BYTES,
    RECORD_DATA = 0x7e3bc8u,
    RECORD_TAIL = 0x0411u,
    RECORD_TAIL_BYTES = 36u,
    SAVE_BUFFER = 0x7e3800u,
    PAYLOAD_START = 4u,
    FLAG_SPAN = 0x22cu,
    FLAG_BASE = 0x7e077eu,
    RANDOM_SEED_WORK = 0x7e0558u
};

typedef struct Bus {
    uint8_t *bytes;
    uint8_t multiply_a;
    uint8_t multiply_high;
} Bus;
typedef struct Trace {
    const Lufia2Memory *memory;
    unsigned random_calls;
    unsigned resolver_calls;
    unsigned seed_resets;
    unsigned checksum_calls;
    unsigned capture_calls;
    unsigned pack_calls;
    unsigned pack_record_calls;
    uint8_t seed_input;
    uint8_t malformed;
} Trace;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    if ((address & 0xffffu) == 0x4217u) return bus->multiply_high;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    if ((address & 0xffffu) == 0x4202u) {
        bus->multiply_a = value;
    } else if ((address & 0xffffu) == 0x4203u) {
        bus->multiply_high = (uint8_t)(((uint16_t)bus->multiply_a * value) >> 8u);
    }
    bus->bytes[address & 0x00ffffffu] = value;
}

static uint8_t SaveIoChild(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Trace *trace = context;
    (void)site;
    if (target == 0x8091d3u) {
        ++trace->resolver_calls;
        const Lufia2ExecutionResult resolved =
            Lufia2ResolveSaveFileAddress(trace->memory, cpu);
        if (resolved.flow != LUFIA2_EXECUTION_RETURNED)
            trace->malformed = 1u;
    } else if (target == 0x808299u) {
        ++trace->random_calls;
        Lufia2RandomScale(trace->memory, cpu);
    } else if (target == 0x8082e7u) {
        ++trace->seed_resets;
        trace->seed_input = Read((void *)trace->memory->context,
                                 RANDOM_SEED_WORK);
        const Lufia2ExecutionResult seeded =
            Lufia2SeedRandom(trace->memory, cpu);
        if (seeded.flow != LUFIA2_EXECUTION_RETURNED || seeded.pc != 0x80832cu)
            trace->malformed = 1u;
        trace->random_calls = 0u;
    } else if (target == 0x8090fcu) {
        ++trace->checksum_calls;
        const Lufia2ExecutionResult checksum =
            Lufia2SaveFileChecksum(trace->memory, cpu, SaveIoChild, trace);
        if (checksum.flow != LUFIA2_EXECUTION_RETURNED)
            trace->malformed = 1u;
    } else {
        trace->malformed = 1u;
    }
    if (frame_size == 2u)
        SimulateRtsFrame(trace->memory, cpu);
    else if (frame_size == 3u)
        SimulateRtlFrame(trace->memory, cpu);
    else
        trace->malformed = 1u;
    return trace->malformed ? 0u : 1u;
}

static uint8_t PackPartyChild(void *context, Lufia2CpuState *cpu,
                              uint32_t target, uint32_t site,
                              uint8_t frame_size);
static uint8_t PartyStatsChild(void *context, Lufia2CpuState *cpu,
                               uint32_t target, uint32_t site,
                               uint8_t frame_size);

static uint8_t PackChild(void *context, Lufia2CpuState *cpu, uint32_t target,
                         uint32_t site, uint8_t frame_size) {
    Trace *trace = context;
    (void)site;
    if (frame_size == 2u && target == 0x85ca22u) {
        ++trace->pack_record_calls;
        const Lufia2ExecutionResult packed =
            Lufia2SavePackPartyRecord(trace->memory, cpu, PackPartyChild, trace);
        if (packed.flow != LUFIA2_EXECUTION_RETURNED || packed.pc != 0x85cb7au)
            trace->malformed = 1u;
    } else if (frame_size == 2u && target == 0x85cb7bu) {
        ++trace->pack_record_calls;
        const Lufia2ExecutionResult packed =
            Lufia2SavePackCapsuleRecord(trace->memory, cpu);
        if (packed.flow != LUFIA2_EXECUTION_RETURNED || packed.pc != 0x85cbd1u)
            trace->malformed = 1u;
    } else if (frame_size == 3u && target == 0x85de6cu) {
        ++trace->pack_record_calls;
        const Lufia2ExecutionResult checksum =
            Lufia2SaveRecordChecksum(trace->memory, cpu);
        if (checksum.flow != LUFIA2_EXECUTION_RETURNED || checksum.pc != 0x85de8du)
            trace->malformed = 1u;
    } else {
        trace->malformed = 1u;
    }
    if (frame_size == 2u) SimulateRtsFrame(trace->memory, cpu);
    else if (frame_size == 3u) SimulateRtlFrame(trace->memory, cpu);
    else trace->malformed = 1u;
    return trace->malformed ? 0u : 1u;
}

static uint8_t PackPartyChild(void *context, Lufia2CpuState *cpu,
                              uint32_t target, uint32_t site,
                              uint8_t frame_size) {
    Trace *trace = context;
    (void)site;
    if (frame_size != 2u) {
        trace->malformed = 1u;
    } else if (target == 0x85cbd2u) {
        const Lufia2ExecutionResult packed = Lufia2SavePackStatBits(
            trace->memory, cpu);
        if (packed.flow != LUFIA2_EXECUTION_RETURNED)
            trace->malformed = 1u;
    } else if (target == 0x85cc69u) {
        const Lufia2ExecutionResult derived = Lufia2SaveDerivePartyStatBonuses(
            trace->memory, cpu, PartyStatsChild, trace);
        if (derived.flow != LUFIA2_EXECUTION_RETURNED || derived.pc != 0x85cccdu)
            trace->malformed = 1u;
    } else {
        trace->malformed = 1u;
    }
    SimulateRtsFrame(trace->memory, cpu);
    return trace->malformed ? 0u : 1u;
}

static uint8_t PartyStatsChild(void *context, Lufia2CpuState *cpu,
                               uint32_t target, uint32_t site,
                               uint8_t frame_size) {
    Trace *trace = context;
    (void)site;
    if (frame_size != 3u || target != 0x81f87fu) {
        trace->malformed = 1u;
    } else {
        const Lufia2ExecutionResult base =
            Lufia2PartyBaseStats(trace->memory, cpu);
        if (base.flow != LUFIA2_EXECUTION_RETURNED || base.pc != 0x81f978u)
            trace->malformed = 1u;
    }
    SimulateRtlFrame(trace->memory, cpu);
    return trace->malformed ? 0u : 1u;
}

static uint8_t OuterChild(void *context, Lufia2CpuState *cpu, uint32_t target,
                          uint32_t site, uint8_t frame_size) {
    Trace *trace = context;
    (void)site;
    if (target == 0x8eba0du && frame_size == 3u) {
        ++trace->capture_calls;
        cpu->program_bank = 0x8eu;
        const Lufia2ExecutionResult captured =
            Lufia2CaptureFieldSaveState(trace->memory, cpu);
        if (captured.flow != LUFIA2_EXECUTION_RETURNED ||
            captured.pc != 0x8eba80u)
            trace->malformed = 1u;
        cpu->program_bank = 0x80u;
        SimulateRtlFrame(trace->memory, cpu);
    } else if (target == 0x85c954u && frame_size == 3u) {
        ++trace->pack_calls;
        cpu->program_bank = 0x85u;
        const Lufia2ExecutionResult packed =
            Lufia2SavePackState(trace->memory, cpu, PackChild, trace);
        if (packed.flow != LUFIA2_EXECUTION_RETURNED ||
            packed.pc != 0x85ca21u)
            trace->malformed = 1u;
        cpu->program_bank = 0x80u;
        SimulateRtlFrame(trace->memory, cpu);
    } else if (target == 0x809184u && frame_size == 2u) {
        cpu->program_bank = 0x80u;
        const Lufia2ExecutionResult written =
            Lufia2WriteGameFile(trace->memory, cpu, SaveIoChild, trace);
        if (written.flow != LUFIA2_EXECUTION_RETURNED ||
            written.pc != 0x8091d2u)
            trace->malformed = 1u;
        SimulateRtsFrame(trace->memory, cpu);
    } else {
        trace->malformed = 1u;
    }
    return trace->malformed ? 0u : 1u;
}

static void InitCpu(Lufia2CpuState *cpu, uint8_t bank, uint8_t db,
                    uint8_t accumulator) {
    memset(cpu, 0, sizeof(*cpu));
    cpu->program_bank = bank;
    cpu->data_bank = db;
    cpu->stack = 0x1ff0u;
    cpu->accumulator = accumulator;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    uint8_t expected_payload[FILE_BYTES - PAYLOAD_START];
    uint8_t expected_field[FLAG_SPAN];

    for (unsigned i = 0u; i < FLAG_SPAN; ++i)
        bus.bytes[FLAG_BASE + i] = (uint8_t)(i * 43u + 0x17u);
    /* A high event flag exercises the last byte and its high bit. */
    bus.bytes[FLAG_BASE + 0x1fu] |= 0x80u;
    bus.bytes[0x7e05bdu] = 0x34u;
    bus.bytes[0x7e05beu] = 0x56u;
    bus.bytes[0x7e05bfu] = 0x78u;
    bus.bytes[0x7ff8a0u] = 0x9au;
    bus.bytes[0x7e05acu] = 0x42u;
    bus.bytes[0x7e05aau] = 0x24u;
    bus.bytes[0x700000u] = 0x0bu;
    for (unsigned i = 0u; i < RECORD_TAIL_BYTES; ++i)
        bus.bytes[RECORD_DATA + RECORD_TAIL + i] = (uint8_t)(i * 19u + 0x53u);

    Lufia2CpuState cpu;
    Trace trace = {.memory = &memory};
    InitCpu(&cpu, 0x80u, 0x7eu, FILE_INDEX);
    const Lufia2ExecutionResult write_result =
        Lufia2SaveGameFile(&memory, &cpu, OuterChild, NULL, &trace);
    int opaque_tail_preserved = 1;
    for (unsigned i = 0u; i < RECORD_TAIL_BYTES; ++i)
        opaque_tail_preserved &= bus.bytes[RECORD_DATA + RECORD_TAIL + i] ==
            (uint8_t)(i * 19u + 0x53u);
    memcpy(expected_field, &bus.bytes[SAVE_BUFFER + 0x12u], FLAG_SPAN);
    for (unsigned i = PAYLOAD_START; i < FILE_BYTES; ++i)
        expected_payload[i - PAYLOAD_START] = bus.bytes[SAVE_BUFFER + i];
    const int write_ok = write_result.flow == LUFIA2_EXECUTION_RETURNED &&
        write_result.pc == 0x8090e4u && !trace.malformed &&
        trace.capture_calls == 1u && trace.pack_calls == 1u &&
        trace.pack_record_calls == 9u &&
        opaque_tail_preserved &&
        trace.seed_resets == 1u && trace.checksum_calls == 1u &&
        trace.random_calls == FILE_BYTES - PAYLOAD_START &&
        bus.bytes[FILE_BASE] == 0x0bu;
    if (!write_ok) {
        fprintf(stderr, "write failed: flow=%u pc=$%06X draws=%u resets=%u checksum=%u bad=%u\n",
                write_result.flow, write_result.pc, trace.random_calls,
                trace.seed_resets, trace.checksum_calls, trace.malformed);
        free(bus.bytes);
        return 1;
    }

    memset(&bus.bytes[SAVE_BUFFER], 0xa5u, FILE_BYTES);
    trace.random_calls = trace.resolver_calls = trace.seed_resets = 0u;
    trace.checksum_calls = 0u;
    trace.malformed = 0u;
    InitCpu(&cpu, 0x80u, 0x7eu, FILE_INDEX);
    const Lufia2ExecutionResult read_result =
            Lufia2ReadGameFile(&memory, &cpu, SaveIoChild, NULL, &trace);
    int ok = read_result.flow == LUFIA2_EXECUTION_RETURNED &&
        read_result.pc == 0x809183u && !trace.malformed &&
        trace.seed_resets == 1u && trace.random_calls == FILE_BYTES - PAYLOAD_START &&
        trace.seed_input == bus.bytes[FILE_BASE + 1u] &&
        memcmp(&bus.bytes[SAVE_BUFFER + PAYLOAD_START], expected_payload,
               sizeof(expected_payload)) == 0 &&
        memcmp(&bus.bytes[SAVE_BUFFER + 0x12u], expected_field,
               sizeof(expected_field)) == 0;
    memset(&bus.bytes[FLAG_BASE], 0xa5u, FLAG_SPAN);
    InitCpu(&cpu, 0x8eu, 0x7eu, 0x5au);
    const Lufia2ExecutionResult restore_result =
        Lufia2RestoreSavedFieldState(&memory, &cpu);
    ok &= restore_result.flow == LUFIA2_EXECUTION_RETURNED &&
        restore_result.pc == 0x8eba0cu &&
        memcmp(&bus.bytes[FLAG_BASE], expected_field,
               sizeof(expected_field)) == 0;
    trace.random_calls = trace.resolver_calls = trace.seed_resets = 0u;
    trace.checksum_calls = trace.capture_calls = trace.pack_calls = 0u;
    trace.pack_record_calls = 0u;
    trace.malformed = 0u;
    InitCpu(&cpu, 0x80u, 0x7eu, FILE_INDEX);
    const Lufia2ExecutionResult second_save =
        Lufia2SaveGameFile(&memory, &cpu, OuterChild, NULL, &trace);
    int second_tail_preserved = 1;
    for (unsigned i = 0u; i < RECORD_TAIL_BYTES; ++i)
        second_tail_preserved &= bus.bytes[RECORD_DATA + RECORD_TAIL + i] ==
            (uint8_t)(i * 19u + 0x53u);
    ok &= second_save.flow == LUFIA2_EXECUTION_RETURNED &&
        second_save.pc == 0x8090e4u && !trace.malformed &&
        second_tail_preserved && trace.capture_calls == 1u &&
        trace.pack_calls == 1u && trace.pack_record_calls == 9u;
    if (!ok) {
        unsigned payload_mismatches = 0u;
        unsigned first_payload_mismatch = FILE_BYTES;
        for (unsigned i = PAYLOAD_START; i < FILE_BYTES; ++i) {
            if (bus.bytes[SAVE_BUFFER + i] != expected_payload[i - PAYLOAD_START]) {
                if (first_payload_mismatch == FILE_BYTES) first_payload_mismatch = i;
                ++payload_mismatches;
            }
        }
        fprintf(stderr, "save/load/restore failed: read-flow=%u read-pc=$%06X restore-flow=%u restore-pc=$%06X draws=%u resets=%u bad=%u\n",
                read_result.flow, read_result.pc, restore_result.flow,
                restore_result.pc, trace.random_calls, trace.seed_resets,
                trace.malformed);
        fprintf(stderr, "payload mismatches=%u first-offset=$%04X saved=$%02X loaded=$%02X field-match=%u\n",
                payload_mismatches, first_payload_mismatch,
                first_payload_mismatch == FILE_BYTES ? 0u :
                    expected_payload[first_payload_mismatch - PAYLOAD_START],
                first_payload_mismatch == FILE_BYTES ? 0u :
                    bus.bytes[SAVE_BUFFER + first_payload_mismatch],
                memcmp(&bus.bytes[FLAG_BASE], expected_field,
                       sizeof(expected_field)) == 0);
    }
    free(bus.bytes);
    if (!ok) return 1;
    puts("event-flag SRAM roundtrip: actual save, record packers, RNG, SRAM transforms and field restore preserve payload (synthetic tables and MMIO model)");
    return 0;
}
