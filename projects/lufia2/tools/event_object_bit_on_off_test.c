#include "field/event_script_internal.h"
#include "lufia2/field.h"
#include "lufia2/system.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    OBJECT_BITS = 0x7fd095u,
    MASK_TABLE = 0x80be45u,
    SCRIPT_BYTE = 0x808000u,
    BRIGHTNESS = 0x800000u + WRAM_BRIGHTNESS
};

typedef struct Bus {
    uint8_t *bytes;
    uint8_t multiply_a;
    uint16_t multiply_result;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    if ((address & 0xffffu) == 0x4216u)
        return (uint8_t)bus->multiply_result;
    if ((address & 0xffffu) == 0x4217u)
        return (uint8_t)(bus->multiply_result >> 8u);
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    bus->bytes[address] = value;
    if ((address & 0xffffu) == 0x4202u)
        bus->multiply_a = value;
    else if ((address & 0xffffu) == 0x4203u)
        bus->multiply_result = (uint16_t)bus->multiply_a * value;
}

static int Check(Bus *bus, const Lufia2Memory *memory,
                 uint16_t handler, uint8_t operand, uint8_t selector,
                 uint8_t initial, uint8_t expected,
                 uint8_t brightness, uint8_t slot_bits) {
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.y = 0x8000u;
    cpu.stack = 0x1ff0u;
    cpu.data_bank = 0x80u;
    cpu.program_bank = 0x80u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    memset(bus->bytes + OBJECT_BITS, 0x5au, 9u);
    bus->bytes[OBJECT_BITS + (selector >> 3u)] = initial;
    bus->bytes[SCRIPT_BYTE] = operand;
    bus->bytes[BRIGHTNESS] = brightness;
    bus->bytes[DP_ACTOR_SLOT] = 3u;
    bus->bytes[DP_ACTOR_SLOT + 1u] = 0u;
    bus->bytes[EVENT_SLOT_BITS + 3u] = slot_bits;
    if (operand >= 0xfbu)
        bus->bytes[WRAM_FIELD_EVENT_SLOT_VARIABLES +
                   (unsigned)(operand - 0xfbu) * EVENT_SLOT_VARIABLE_STRIDE + 3u] =
            selector;
    for (unsigned bit = 0u; bit < 8u; ++bit)
        bus->bytes[MASK_TABLE + bit] = (uint8_t)(1u << bit);

    uint32_t handoff = 0u;
    const unsigned flow = Lufia2EventOpObjectBit(memory, &cpu, handler, &handoff);
    const unsigned byte_index = selector >> 3u;
    if (flow != EVENT_OPCODE_NEXT || handoff != 0u ||
        bus->bytes[OBJECT_BITS + byte_index] != expected ||
        cpu.y != 0x8001u || cpu.stack != 0x1ff0u ||
        cpu.program_bank != 0x80u || cpu.data_bank != 0x80u) {
        fprintf(stderr,
                "FAIL handler=$%04X selector=$%02X initial=$%02X flow=%u handoff=$%06X target=$%02X expected=$%02X Y=$%04X stack=$%04X DB=$%02X PB=$%02X\n",
                handler, selector, initial, flow, handoff,
                bus->bytes[OBJECT_BITS + byte_index], expected,
                cpu.y, cpu.stack, cpu.data_bank, cpu.program_bank);
        return 0;
    }
    for (unsigned index = 0u; index < 9u; ++index) {
        if (index != byte_index && bus->bytes[OBJECT_BITS + index] != 0x5au) {
            fprintf(stderr, "FAIL selector=$%02X changed adjacent pool byte %u\n",
                    selector, index);
            return 0;
        }
    }
    return 1;
}

static int CheckSetAnimationQueue(Bus *bus, const Lufia2Memory *memory,
                                  uint8_t already_queued) {
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.y = 0x8000u;
    cpu.stack = 0x1ff0u;
    cpu.data_bank = 0x80u;
    cpu.program_bank = 0x80u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    memset(bus->bytes + OBJECT_BITS, 0x5au, 9u);
    bus->bytes[OBJECT_BITS + (21u >> 3u)] = 0x01u;
    bus->bytes[SCRIPT_BYTE] = 0xd5u;
    bus->bytes[BRIGHTNESS] = 0u;
    bus->bytes[WRAM_BRIGHTNESS] = 0u;
    memset(bus->bytes + WRAM_FIELD_ANIMATION_SLOT_STATE, 0u,
           WRAM_FIELD_ANIMATION_SLOT_STATE_COUNT);
    memset(bus->bytes + WRAM_FIELD_ANIMATION_SLOT_OBJECT, 0xccu,
           WRAM_FIELD_ANIMATION_SLOT_OBJECT_COUNT);
    if (already_queued) {
        bus->bytes[WRAM_FIELD_ANIMATION_SLOT_STATE] = 0x90u;
        bus->bytes[WRAM_FIELD_ANIMATION_SLOT_OBJECT] = 21u;
    }

    uint32_t handoff = 0u;
    const unsigned flow = Lufia2EventOpObjectBit(
        memory, &cpu, EVENT_OP_OBJECT_BIT_SET, &handoff);
    if (flow != EVENT_OPCODE_NEXT || handoff != 0u ||
        cpu.y != 0x8001u || cpu.stack != 0x1ff0u ||
        cpu.program_bank != 0x80u || cpu.data_bank != 0x80u ||
        bus->bytes[OBJECT_BITS + (21u >> 3u)] != 0x01u ||
        bus->bytes[WRAM_FIELD_ANIMATION_SLOT_STATE] != 0x90u ||
        bus->bytes[WRAM_FIELD_ANIMATION_SLOT_OBJECT] != 21u ||
        bus->bytes[WRAM_FIELD_ANIMATION_SLOT_STATE + 1u] != 0u) {
        fprintf(stderr,
                "FAIL animation queue existing=%u flow=%u handoff=$%06X state=$%02X object=$%02X pool=$%02X\n",
                already_queued, flow, handoff,
                bus->bytes[WRAM_FIELD_ANIMATION_SLOT_STATE],
                bus->bytes[WRAM_FIELD_ANIMATION_SLOT_OBJECT],
                bus->bytes[OBJECT_BITS + (21u >> 3u)]);
        return 0;
    }
    return 1;
}

static int CheckClearPlacement(Bus *bus, const Lufia2Memory *memory,
                               uint8_t actor_x, uint8_t actor_y,
                               uint8_t placement_column,
                               uint8_t placement_row,
                               uint8_t shape_rows,
                               uint8_t expect_queue) {
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.y = 0x8000u;
    cpu.stack = 0x1ff0u;
    cpu.data_bank = 0x80u;
    cpu.program_bank = 0x80u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    memset(bus->bytes + OBJECT_BITS, 0x5au, 9u);
    bus->bytes[OBJECT_BITS + (21u >> 3u)] = 0x21u;
    bus->bytes[SCRIPT_BYTE] = 0xd5u;
    bus->bytes[BRIGHTNESS] = 0u;
    bus->bytes[WRAM_BRIGHTNESS] = 0u;
    bus->bytes[0x8006bau] = actor_x;
    bus->bytes[0x8006e2u] = actor_y;

    bus->bytes[0x7ef002u] = 0x00u;
    bus->bytes[0x7ef003u] = 0x02u;
    bus->bytes[0x7ef004u] = 0x00u;
    bus->bytes[0x7ef005u] = 0x03u;
    bus->bytes[0x7ef200u] = 21u;
    bus->bytes[0x7ef201u] = placement_column;
    bus->bytes[0x7ef202u] = placement_row;
    bus->bytes[0x7ef20du] = 7u;
    bus->bytes[0x7ef300u] = 7u;
    bus->bytes[0x7ef305u] = shape_rows;

    memset(bus->bytes + WRAM_FIELD_ANIMATION_SLOT_STATE, 0u,
           WRAM_FIELD_ANIMATION_SLOT_STATE_COUNT);
    memset(bus->bytes + WRAM_FIELD_ANIMATION_SLOT_OBJECT, 0xccu,
           WRAM_FIELD_ANIMATION_SLOT_OBJECT_COUNT);
    for (unsigned bit = 0u; bit < 8u; ++bit)
        bus->bytes[MASK_TABLE + bit] = (uint8_t)(1u << bit);

    uint32_t handoff = 0u;
    const unsigned flow = Lufia2EventOpObjectBit(
        memory, &cpu, EVENT_OP_OBJECT_BIT_CLEAR, &handoff);
    const uint8_t animation_state =
        bus->bytes[WRAM_FIELD_ANIMATION_SLOT_STATE];
    const uint8_t animation_object =
        bus->bytes[WRAM_FIELD_ANIMATION_SLOT_OBJECT];
    const uint8_t expected_state = expect_queue ? 0xd0u : 0u;
    const uint8_t expected_object = expect_queue ? 21u : 0xccu;
    if (flow != EVENT_OPCODE_NEXT || handoff != 0u ||
        cpu.y != 0x8001u || cpu.stack != 0x1ff0u ||
        cpu.program_bank != 0x80u || cpu.data_bank != 0x80u ||
        bus->bytes[OBJECT_BITS + (21u >> 3u)] != 0x21u ||
        animation_state != expected_state || animation_object != expected_object ||
        bus->bytes[WRAM_FIELD_ANIMATION_SLOT_STATE + 1u] != 0u) {
        fprintf(stderr,
                "FAIL clear placement actor=(%u,%u) placement=(%u,%u) rows=%u expected_queue=%u flow=%u handoff=$%06X anim=($%02X,$%02X) object_bits=$%02X\n",
                actor_x, actor_y, placement_column, placement_row, shape_rows,
                expect_queue, flow, handoff, animation_state, animation_object,
                bus->bytes[OBJECT_BITS + (21u >> 3u)]);
        return 0;
    }
    return 1;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u), 0u, 0u};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const struct {
        uint16_t handler;
        uint8_t operand;
        uint8_t selector;
        uint8_t initial;
        uint8_t expected;
        uint8_t brightness;
        uint8_t slot_bits;
    } cases[] = {
        {EVENT_OP_OBJECT_BIT_ON, 0xc0u, 0u, 0x80u, 0x81u, 0u, 0u},
        {EVENT_OP_OBJECT_BIT_ON, 0xd5u, 21u, 0x01u, 0x21u, 0u, 0u},
        {EVENT_OP_OBJECT_BIT_OFF, 0xd5u, 21u, 0x21u, 0x01u, 0u, 0u},
        {EVENT_OP_OBJECT_BIT_ON, 0xfau, 58u, 0x41u, 0x45u, 0u, 0u},
        {EVENT_OP_OBJECT_BIT_OFF, 0xfau, 58u, 0xffu, 0xfbu, 0u, 0u},
        {EVENT_OP_OBJECT_BIT_SET, 0xd5u, 21u, 0x01u, 0x21u, 0x80u, 0u},
        {EVENT_OP_OBJECT_BIT_SET, 0xd5u, 21u, 0x21u, 0x21u, 0x80u, 0u},
        {EVENT_OP_OBJECT_BIT_CLEAR, 0xd5u, 21u, 0x21u, 0x01u, 0x80u, 0u},
        {EVENT_OP_OBJECT_BIT_CLEAR, 0xd5u, 21u, 0x01u, 0x01u, 0x80u, 0u},
        {EVENT_OP_OBJECT_BIT_BY_RESULT, 0xd5u, 21u, 0x01u, 0x21u, 0x80u, 0x80u},
        {EVENT_OP_OBJECT_BIT_BY_RESULT, 0xd5u, 21u, 0x21u, 0x21u, 0x80u, 0x80u},
        {EVENT_OP_OBJECT_BIT_BY_RESULT, 0xd5u, 21u, 0x21u, 0x01u, 0x80u, 0x00u},
        {EVENT_OP_OBJECT_BIT_BY_RESULT, 0xd5u, 21u, 0x01u, 0x01u, 0x80u, 0x00u},
        {EVENT_OP_OBJECT_BIT_ON, 0xfbu, 0u, 0x80u, 0x81u, 0u, 0u},
        {EVENT_OP_OBJECT_BIT_ON, 0xfcu, 7u, 0x01u, 0x81u, 0u, 0u},
        {EVENT_OP_OBJECT_BIT_ON, 0xfdu, 16u, 0x00u, 0x01u, 0u, 0u},
        {EVENT_OP_OBJECT_BIT_ON, 0xfeu, 58u, 0x41u, 0x45u, 0u, 0u},
        {EVENT_OP_OBJECT_BIT_OFF, 0xfeu, 58u, 0xffu, 0xfbu, 0u, 0u},
        {EVENT_OP_OBJECT_BIT_ON, 0xffu, 64u, 0x80u, 0x81u, 0u, 0u},
        {EVENT_OP_OBJECT_BIT_OFF, 0xffu, 71u, 0xffu, 0x7fu, 0u, 0u}
    };
    unsigned checks = 0u;
    for (unsigned i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        if (!Check(&bus, &memory, cases[i].handler, cases[i].operand,
                   cases[i].selector,
                   cases[i].initial, cases[i].expected,
                   cases[i].brightness, cases[i].slot_bits)) {
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }
    for (uint8_t existing = 0u; existing < 2u; ++existing) {
        if (!CheckSetAnimationQueue(&bus, &memory, existing)) {
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }
    if (!CheckClearPlacement(&bus, &memory, 5u, 10u, 5u, 10u, 2u, 0u) ||
        !CheckClearPlacement(&bus, &memory, 5u, 12u, 5u, 10u, 2u, 1u) ||
        !CheckClearPlacement(&bus, &memory, 6u, 10u, 5u, 10u, 2u, 1u)) {
        free(bus.bytes);
        return 1;
    }
    checks += 3u;
    printf("event object-bit handler checks: %u passed (A0/A1 direct, 02/03 conditional/queue, 28 slot-bit selection, FB-FF variable selectors, placement/shape row gate, adjacent bytes, return state)\n",
           checks);
    free(bus.bytes);
    return 0;
}
