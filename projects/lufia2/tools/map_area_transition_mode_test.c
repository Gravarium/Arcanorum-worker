#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, RECORD = 0x7ef006u };

typedef struct TestBus {
    uint8_t *bytes;
    uint32_t targets[4];
    uint8_t accumulators[4];
    unsigned calls;
} TestBus;

static uint8_t read_byte(void *context, uint32_t address) {
    address &= 0x00ffffffu;
    if (address <= 0x1fffu)
        address |= 0x7e0000u;
    return ((TestBus *)context)->bytes[address];
}

static void write_byte(void *context, uint32_t address, uint8_t value) {
    address &= 0x00ffffffu;
    if (address <= 0x1fffu)
        address |= 0x7e0000u;
    ((TestBus *)context)->bytes[address] = value;
}

static uint8_t child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    TestBus *bus = context;
    (void)site;
    if (bus->calls >= 4u)
        return 0u;
    bus->targets[bus->calls] = target;
    bus->accumulators[bus->calls] = (uint8_t)cpu->accumulator;
    ++bus->calls;
    cpu->stack = (uint16_t)(cpu->stack + frame_size);
    return 1u;
}

static void set_record(TestBus *bus, uint8_t parameters, uint8_t x,
                       uint8_t y, uint8_t map_override) {
    bus->bytes[RECORD + 5u] = parameters;
    bus->bytes[RECORD + 6u] = x;
    bus->bytes[RECORD + 7u] = y;
    bus->bytes[RECORD + 8u] = map_override;
}

static int run_case(const char *label, uint8_t map_id, uint8_t field_flags,
                    uint8_t parameters, uint8_t override, uint8_t dynamic,
                    unsigned expected_calls, uint32_t target0,
                    uint8_t accumulator0, uint8_t destination_map,
                    uint8_t reload_flags, uint8_t expected_parameters) {
    TestBus bus = {0};
    bus.bytes = calloc(BUS_SIZE, 1u);
    if (!bus.bytes)
        return 0;
    bus.bytes[0x7e0000u + WRAM_FIELD_MAP_ID] = map_id;
    bus.bytes[0x7e0000u + WRAM_FIELD_FLAGS] = field_flags;
    bus.bytes[0x7e0000u + WRAM_UNK_7E066A] = dynamic;
    bus.bytes[0x7e0000u + WRAM_ACTOR_FACING] = 1u;
    bus.bytes[0x83c1a5u + 1u] = 3u;
    set_record(&bus, parameters, 0x34u, 0x56u, override);

    Lufia2Memory memory = {read_byte, write_byte, &bus, NULL, NULL};
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.x = 6u;
    cpu.accumulator_is_8_bit = 1u;

    const Lufia2ExecutionResult result =
        Lufia2FieldApplyAreaTransition(&memory, &cpu, child, &bus);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x83b82eu && bus.calls == expected_calls &&
        (!expected_calls || (bus.targets[0] == target0 &&
                            bus.accumulators[0] == accumulator0)) &&
        bus.bytes[0x7e0000u + WRAM_FIELD_TRANSITION_SOURCE_MAP] == map_id &&
        bus.bytes[0x7e0000u + WRAM_FIELD_DESTINATION_MAP] == destination_map &&
        bus.bytes[0x7e0000u + WRAM_FIELD_DESTINATION_X] == 0x34u &&
        bus.bytes[0x7e0000u + WRAM_FIELD_DESTINATION_Y] == 0x56u &&
        bus.bytes[0x7e0000u + WRAM_FIELD_DESTINATION_PARAMETERS] == expected_parameters &&
        bus.bytes[0x7e0000u + WRAM_FIELD_RELOAD_FLAGS] == reload_flags &&
        (bus.bytes[0x7e0000u + WRAM_FIELD_FLAGS] & 0x80u) != 0u &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x7eu;
    if (!ok) {
        fprintf(stderr,
                "FAIL %s flow=%u pc=$%06X calls=%u map=$%02X params=$%02X reload=$%02X S=$%04X\n",
                label, (unsigned)result.flow, result.pc, bus.calls,
                bus.bytes[0x7e0000u + WRAM_FIELD_DESTINATION_MAP],
                bus.bytes[0x7e0000u + WRAM_FIELD_DESTINATION_PARAMETERS],
                bus.bytes[0x7e0000u + WRAM_FIELD_RELOAD_FLAGS], cpu.stack);
    }
    free(bus.bytes);
    return ok;
}

int main(void) {
    unsigned checks = 0u;
    checks += (unsigned)run_case("ordinary mode", 2u, 0u, 0x02u, 0xffu,
                                 0x07u, 0u, 0u, 0u, 2u, 6u, 0x02u);
    checks += (unsigned)run_case("dynamic parameter", 3u, 0u, 0xf3u, 0xffu,
                                 0x02u, 0u, 0u, 0u, 3u, 6u, 0x23u);
    checks += (unsigned)run_case("map override", 4u, 0u, 0x04u, 9u,
                                 0x00u, 0u, 0u, 0u, 9u, 2u, 0x04u);
    checks += (unsigned)run_case("mode zero deferred sound", 4u, 0x08u,
                                 0x00u, 0xffu, 0x00u, 1u, 0x848766u,
                                 0x18u, 4u, 6u, 0x00u);
    checks += (unsigned)run_case("mode zero map-zero gate", 0u, 0x08u,
                                 0x00u, 0xffu, 0x00u, 0u, 0u,
                                 0u, 0u, 6u, 0x00u);
    checks += (unsigned)run_case("mode zero map-zero clear-flag gate", 0u, 0u,
                                 0x00u, 0xffu, 0x00u, 0u, 0u,
                                 0u, 0u, 6u, 0x00u);
    checks += (unsigned)run_case("mode seven menu-selection refresh", 4u, 0u,
                                 0x07u, 0xffu, 0x00u, 1u, 0x83b82fu,
                                 0x07u, 4u, 6u, 0x07u);
    checks += (unsigned)run_case("map F0 reload flag", 0xf0u, 0u, 0x02u,
                                 0xffu, 0x00u, 0u, 0u, 0u, 0xf0u,
                                 2u, 0x02u);
    checks += (unsigned)run_case("Cave F0 destination from nonzero source", 0x42u, 0u,
                                 0x02u, 0xf0u, 0x00u, 0u, 0u, 0u, 0xf0u,
                                 2u, 0x02u);
    checks += (unsigned)run_case("Cave F0 destination from zero source", 0x00u, 0u,
                                 0x02u, 0xf0u, 0x00u, 0u, 0u, 0u, 0xf0u,
                                 2u, 0x02u);
    for (unsigned mode = 0u; mode < 16u; ++mode) {
        char label[32];
        const unsigned expected_calls = mode == 1u ? 3u : mode == 7u ? 1u : 0u;
        const uint32_t target = mode == 1u ? 0x83ab4fu :
                                mode == 7u ? 0x83b82fu : 0u;
        const uint8_t first_a = mode == 1u || mode == 7u ? (uint8_t)mode : 0u;
        (void)snprintf(label, sizeof(label), "mode-nibble-%X", mode);
        checks += (unsigned)run_case(label, 4u, 0u, (uint8_t)mode, 0xffu,
                                     0u, expected_calls, target, first_a,
                                     4u, 6u, (uint8_t)mode);
    }
    for (unsigned dynamic = 0u; dynamic < 256u; ++dynamic) {
        for (unsigned mode = 0u; mode < 16u; ++mode) {
            char label[48];
            const unsigned expected_calls = mode == 1u ? 3u : mode == 7u ? 1u : 0u;
            const uint32_t target = mode == 1u ? 0x83ab4fu :
                                    mode == 7u ? 0x83b82fu : 0u;
            const uint8_t first_a = mode == 1u || mode == 7u ? (uint8_t)mode : 0u;
            const uint8_t expected_parameters =
                (uint8_t)(((dynamic & 0x0fu) << 4u) | mode);
            (void)snprintf(label, sizeof(label), "dynamic-%02X-mode-%X", dynamic, mode);
            checks += (unsigned)run_case(label, 4u, 0u,
                                         (uint8_t)(0xf0u | mode), 0xffu,
                                         (uint8_t)dynamic, expected_calls,
                                         target, first_a, 4u, 6u,
                                         expected_parameters);
        }
    }
    for (unsigned map_id = 0u; map_id < 256u; ++map_id) {
        char label[40];
        const uint8_t reload = map_id == 0xf0u ? 2u : 6u;
        (void)snprintf(label, sizeof(label), "map-id-%02X-no-override", map_id);
        checks += (unsigned)run_case(label, (uint8_t)map_id, 0u, 0x02u,
                                     0xffu, 0u, 0u, 0u, 0u,
                                     (uint8_t)map_id, reload, 0x02u);
    }
    for (unsigned map_override = 0u; map_override < 0xffu; ++map_override) {
        char label[40];
        (void)snprintf(label, sizeof(label), "map-override-%02X", map_override);
        checks += (unsigned)run_case(label, 0x42u, 0u, 0x02u,
                                     (uint8_t)map_override, 0u, 0u, 0u, 0u,
                                     (uint8_t)map_override, 2u, 0x02u);
    }
    if (checks != 4633u) {
        fprintf(stderr, "area transition modes: %u/4633 passed\n", checks);
        return 1;
    }
    puts("area-transition mode checks: 4633 passed (dynamic bytes/modes, Cave F0 from zero/nonzero sources, all map IDs and all non-sentinel overrides)");
    return 0;
}
