#include "lufia2/event_script.h"
#include "lufia2/field.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1u << 24,
    SCRIPT_BANK = 0x90u,
    SCRIPT_START = 0x9000u,
    OPCODE_TABLE = 0x80e5a4u,
    HANDLER_85 = 0xdaf2u,
    HANDLER_END = 0xcc42u,
    SLOT_X = 0x7fd17cu,
    SLOT_Y = 0x7fd184u,
    SLOT_VARIABLES = 0x7fd15cu,
    SLOT_BITS = 0x7fd14cu,
    POINT_X = 0x7fd1a3u,
    POINT_Y = 0x7fd1e3u,
    VALUE_GLOBALS = 0x7fd114u,
    DP_ACTOR_SLOT = 0x7e00a7u,
    STAIR_RESET = 0x7fd0bfu,
    POSITION_X = 0x7e05bdu,
    POSITION_Y = 0x7e05beu,
    POSITION_BYTE = 0x7e05bfu
};

typedef struct TestBus {
    uint8_t *bytes;
    uint8_t multiply_a;
    uint16_t multiply_result;
} TestBus;

static uint32_t CanonicalAddress(uint32_t address) {
    address &= 0x00ffffffu;
    const uint32_t bank = address >> 16u;
    const uint32_t offset = address & 0xffffu;
    if ((bank <= 0x3fu || (bank >= 0x80u && bank <= 0xbfu)) &&
        offset < 0x2000u)
        return 0x7e0000u | offset;
    return address;
}

static uint8_t ReadByte(void *context, uint32_t address) {
    TestBus *bus = context;
    if ((address & 0xffffu) == 0x4216u)
        return (uint8_t)bus->multiply_result;
    if ((address & 0xffffu) == 0x4217u)
        return (uint8_t)(bus->multiply_result >> 8u);
    return bus->bytes[CanonicalAddress(address)];
}

static void WriteByte(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    const uint32_t canonical = CanonicalAddress(address);
    bus->bytes[canonical] = value;
    if ((address & 0xffffu) == 0x4202u) {
        bus->multiply_a = value;
    } else if ((address & 0xffffu) == 0x4203u) {
        bus->multiply_result = (uint16_t)bus->multiply_a * value;
    }
}

static void WriteWord(TestBus *bus, uint32_t address, uint16_t value) {
    bus->bytes[CanonicalAddress(address)] = (uint8_t)value;
    bus->bytes[CanonicalAddress(address + 1u)] = (uint8_t)(value >> 8u);
}

static int RunCase(TestBus *bus, const Lufia2Memory *memory,
                   uint8_t x, uint8_t y, uint8_t trailing) {
    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | SCRIPT_START] = 0x85u;
    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | (SCRIPT_START + 1u)] = 0xfbu;
    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | (SCRIPT_START + 2u)] = trailing;
    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | (SCRIPT_START + 3u)] = 0u;
    bus->bytes[OPCODE_TABLE + 2u * 0x85u] = (uint8_t)HANDLER_85;
    bus->bytes[OPCODE_TABLE + 2u * 0x85u + 1u] = (uint8_t)(HANDLER_85 >> 8u);
    WriteWord(bus, OPCODE_TABLE, HANDLER_END);
    bus->bytes[SLOT_X] = x;
    bus->bytes[SLOT_Y] = y;
    bus->bytes[SLOT_VARIABLES] = 0x44u;
    bus->bytes[SLOT_BITS] = 0x5au;
    bus->bytes[POSITION_X - 1u] = 0x39u;
    bus->bytes[POSITION_BYTE + 1u] = 0xa7u;
    bus->bytes[STAIR_RESET] = 0x12u;
    bus->bytes[DP_ACTOR_SLOT] = 0u;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = SCRIPT_BANK;
    cpu.stack = 0x1ff0u;
    cpu.y = SCRIPT_START;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result =
        Lufia2FieldRunEventScript(memory, &cpu, NULL, NULL);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x80cc49u ||
        result.dispatches != 2u || cpu.y != SCRIPT_START + 4u ||
        cpu.stack != 0x1ff0u || bus->bytes[POSITION_X] != x ||
        bus->bytes[POSITION_Y] != y || bus->bytes[POSITION_BYTE] != trailing ||
        bus->bytes[STAIR_RESET] != 0xffu ||
        bus->bytes[SLOT_VARIABLES] != 0x44u || bus->bytes[SLOT_BITS] != 0x5au ||
        bus->bytes[POSITION_X - 1u] != 0x39u ||
        bus->bytes[POSITION_BYTE + 1u] != 0xa7u) {
        fprintf(stderr,
                "$85 X/Y/data=$%02X/$%02X/$%02X -> $%02X/$%02X/$%02X stair=$%02X flow=%u pc=$%06X Y=$%04X\n",
                x, y, trailing, bus->bytes[POSITION_X], bus->bytes[POSITION_Y],
                bus->bytes[POSITION_BYTE], bus->bytes[STAIR_RESET],
                (unsigned)result.flow, result.pc, cpu.y);
        fprintf(stderr,
                "dispatch=%u stack=$%04X slotvar=$%02X bits=$%02X sentinels=$%02X/$%02X\n",
                result.dispatches, cpu.stack, bus->bytes[SLOT_VARIABLES],
                bus->bytes[SLOT_BITS], bus->bytes[POSITION_X - 1u],
                bus->bytes[POSITION_BYTE + 1u]);
        return 0;
    }
    return 1;
}

static int RunPointCase(TestBus *bus, const Lufia2Memory *memory,
                        uint8_t point, uint8_t operand, uint8_t x,
                        uint8_t y, uint8_t trailing) {
    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | SCRIPT_START] = 0x85u;
    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | (SCRIPT_START + 1u)] =
        operand;
    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | (SCRIPT_START + 2u)] = trailing;
    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | (SCRIPT_START + 3u)] = 0u;
    bus->bytes[OPCODE_TABLE + 2u * 0x85u] = (uint8_t)HANDLER_85;
    bus->bytes[OPCODE_TABLE + 2u * 0x85u + 1u] = (uint8_t)(HANDLER_85 >> 8u);
    WriteWord(bus, OPCODE_TABLE, HANDLER_END);
    bus->bytes[POINT_X + point] = x;
    bus->bytes[POINT_Y + point] = y;
    bus->bytes[VALUE_GLOBALS] = (uint8_t)(0xe0u + point);
    bus->bytes[SLOT_VARIABLES] = 0x44u;
    bus->bytes[SLOT_BITS] = 0x5au;
    bus->bytes[STAIR_RESET] = 0x12u;
    bus->bytes[DP_ACTOR_SLOT] = 0u;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = SCRIPT_BANK;
    cpu.stack = 0x1ff0u;
    cpu.y = SCRIPT_START;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result =
        Lufia2FieldRunEventScript(memory, &cpu, NULL, NULL);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x80cc49u ||
        result.dispatches != 2u || cpu.y != SCRIPT_START + 4u ||
        cpu.stack != 0x1ff0u || bus->bytes[POSITION_X] != x ||
        bus->bytes[POSITION_Y] != y || bus->bytes[POSITION_BYTE] != trailing ||
        bus->bytes[STAIR_RESET] != 0xffu ||
        bus->bytes[SLOT_VARIABLES] != 0x44u || bus->bytes[SLOT_BITS] != 0x5au) {
        fprintf(stderr,
                "$85 point %u ($%02X,$%02X,$%02X) -> ($%02X,$%02X,$%02X), flow=%u pc=$%06X Y=$%04X\n",
                point, x, y, trailing, bus->bytes[POSITION_X],
                bus->bytes[POSITION_Y], bus->bytes[POSITION_BYTE],
                (unsigned)result.flow, result.pc, cpu.y);
        return 0;
    }
    return 1;
}

static int RunActorCase(TestBus *bus, const Lufia2Memory *memory,
                        uint8_t actor_id, uint8_t operand, uint8_t x,
                        uint8_t y, uint8_t trailing) {
    const uint16_t list = 0x0100u;
    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | SCRIPT_START] = 0x85u;
    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | (SCRIPT_START + 1u)] =
        operand;
    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | (SCRIPT_START + 2u)] = trailing;
    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | (SCRIPT_START + 3u)] = 0u;
    bus->bytes[OPCODE_TABLE + 2u * 0x85u] = (uint8_t)HANDLER_85;
    bus->bytes[OPCODE_TABLE + 2u * 0x85u + 1u] = (uint8_t)(HANDLER_85 >> 8u);
    WriteWord(bus, OPCODE_TABLE, HANDLER_END);
    WriteWord(bus, 0x7ef022u, list);
    const uint8_t actor_selector = actor_id < 128u
        ? (uint8_t)(0x20u + actor_id)
        : actor_id < 160u ? (uint8_t)(0xa0u + actor_id - 128u)
                          : (uint8_t)(0xc0u + actor_id - 160u);
    bus->bytes[VALUE_GLOBALS] = operand == 0xa0u ? actor_selector : 0u;
    if (operand == 0xa0u && actor_selector >= 0xa0u && actor_selector <= 0xbfu)
        bus->bytes[VALUE_GLOBALS + actor_selector - 0xa0u] = actor_selector;
    for (unsigned id = 0u; id < 192u; ++id) {
        const uint16_t record = (uint16_t)(list + id * 3u);
        bus->bytes[0x7ef000u + record] = (uint8_t)id;
        bus->bytes[0x7ef000u + record + 1u] =
            id == actor_id ? x : (uint8_t)(id * 11u + 3u);
        bus->bytes[0x7ef000u + record + 2u] =
            id == actor_id ? y : (uint8_t)(id * 17u + 5u);
    }
    bus->bytes[STAIR_RESET] = 0x12u;
    bus->bytes[DP_ACTOR_SLOT] = 0u;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = SCRIPT_BANK;
    cpu.stack = 0x1ff0u;
    cpu.y = SCRIPT_START;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result =
        Lufia2FieldRunEventScript(memory, &cpu, NULL, NULL);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x80cc49u ||
        result.dispatches != 2u || cpu.y != SCRIPT_START + 4u ||
        cpu.stack != 0x1ff0u || bus->bytes[POSITION_X] != x ||
        bus->bytes[POSITION_Y] != y || bus->bytes[POSITION_BYTE] != trailing ||
        bus->bytes[STAIR_RESET] != 0xffu) {
        fprintf(stderr,
                "$85 actor %u position ($%02X,$%02X,$%02X) -> ($%02X,$%02X,$%02X), flow=%u pc=$%06X Y=$%04X\n",
                actor_id, x, y, trailing, bus->bytes[POSITION_X], bus->bytes[POSITION_Y],
                bus->bytes[POSITION_BYTE], (unsigned)result.flow,
                result.pc, cpu.y);
        return 0;
    }
    return 1;
}

static int RunSlotLocalCase(TestBus *bus, const Lufia2Memory *memory,
                            uint8_t selector, uint8_t local_value,
                            uint8_t global_value, uint8_t resolved,
                            uint8_t x, uint8_t y) {
    const uint8_t point = (uint8_t)(resolved - 0xe0u);
    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | SCRIPT_START] = 0x85u;
    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | (SCRIPT_START + 1u)] = selector;
    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | (SCRIPT_START + 2u)] = 0x6du;
    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | (SCRIPT_START + 3u)] = 0u;
    bus->bytes[OPCODE_TABLE + 2u * 0x85u] = (uint8_t)HANDLER_85;
    bus->bytes[OPCODE_TABLE + 2u * 0x85u + 1u] = (uint8_t)(HANDLER_85 >> 8u);
    WriteWord(bus, OPCODE_TABLE, HANDLER_END);
    const uint32_t variable_base =
        SLOT_VARIABLES + (uint32_t)(selector - 0xfbu) * 8u;
    for (unsigned slot = 0u; slot < 8u; ++slot)
        bus->bytes[variable_base + slot] = local_value;
    if (local_value >= 0xa0u && local_value <= 0xbfu)
        bus->bytes[VALUE_GLOBALS + local_value - 0xa0u] = global_value;
    bus->bytes[POINT_X + point] = x;
    bus->bytes[POINT_Y + point] = y;
    bus->bytes[SLOT_BITS] = 0x5au;
    bus->bytes[STAIR_RESET] = 0x12u;
    bus->bytes[DP_ACTOR_SLOT] = 0u;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = SCRIPT_BANK;
    cpu.stack = 0x1ff0u;
    cpu.y = SCRIPT_START;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result =
        Lufia2FieldRunEventScript(memory, &cpu, NULL, NULL);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x80cc49u ||
        result.dispatches != 2u || cpu.y != SCRIPT_START + 4u ||
        cpu.stack != 0x1ff0u || bus->bytes[POSITION_X] != x ||
        bus->bytes[POSITION_Y] != y || bus->bytes[POSITION_BYTE] != 0x6du ||
        bus->bytes[STAIR_RESET] != 0xffu || bus->bytes[SLOT_BITS] != 0x5au) {
        fprintf(stderr,
                "$85 slot selector $%02X->$%02X point=%u wrote $%02X/$%02X expected $%02X/$%02X flow=%u pc=$%06X\n",
                selector, resolved, point, bus->bytes[POSITION_X],
                bus->bytes[POSITION_Y], x, y,
                (unsigned)result.flow, result.pc);
        return 0;
    }
    return 1;
}


int main(void) {
    TestBus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {ReadByte, WriteByte, &bus, NULL, NULL};
    unsigned checks = 0u;
    for (unsigned trailing = 0u; trailing <= 0xffu; ++trailing) {
        if (!RunCase(&bus, &memory, 0x23u, 0xd4u, (uint8_t)trailing)) {
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }
    static const uint8_t coordinates[] = {0x00u, 0x01u, 0x7fu, 0x80u, 0xffu};
    for (unsigned xi = 0u; xi < sizeof(coordinates); ++xi) {
        for (unsigned yi = 0u; yi < sizeof(coordinates); ++yi) {
            if (!RunCase(&bus, &memory, coordinates[xi], coordinates[yi], 0x5au)) {
                free(bus.bytes);
                return 1;
            }
            ++checks;
        }
    }
    for (unsigned point = 0u; point < 27u; ++point) {
        const uint8_t x = (uint8_t)(point * 37u + 0x81u);
        const uint8_t y = (uint8_t)(point * 53u + 0x7fu);
        const uint8_t trailing = (uint8_t)(point * 19u + 0xa5u);
        if (!RunPointCase(&bus, &memory, (uint8_t)point,
                          (uint8_t)(0xe0u + point), x, y, trailing) ||
            !RunPointCase(&bus, &memory, (uint8_t)point, 0xa0u,
                          x, y, trailing)) {
            free(bus.bytes);
            return 1;
        }
        checks += 2u;
    }
    for (unsigned actor_id = 0u; actor_id < 192u; ++actor_id) {
        const uint8_t x = (uint8_t)(actor_id * 37u + 0x81u);
        const uint8_t y = (uint8_t)(actor_id * 53u + 0x7fu);
        const uint8_t trailing = (uint8_t)(actor_id * 19u + 0xa5u);
        const uint8_t actor_operand = actor_id < 128u
            ? (uint8_t)(0x20u + actor_id)
            : actor_id < 160u ? 0u : (uint8_t)(0xc0u + actor_id - 160u);
        if (((actor_id < 128u || actor_id >= 160u) &&
             !RunActorCase(&bus, &memory, (uint8_t)actor_id,
                           actor_operand, x, y, trailing)) ||
            !RunActorCase(&bus, &memory, (uint8_t)actor_id, 0xa0u,
                          x, y, trailing)) {
            free(bus.bytes);
            return 1;
        }
        checks += actor_id < 128u || actor_id >= 160u ? 2u : 1u;
    }
    if (!RunSlotLocalCase(&bus, &memory, 0xfcu, 0xe5u, 0u, 0xe5u,
                          0x31u, 0x42u) ||
        !RunSlotLocalCase(&bus, &memory, 0xfdu, 0xa3u, 0xe5u, 0xe5u,
                          0x56u, 0x78u) ||
        !RunSlotLocalCase(&bus, &memory, 0xfeu, 0xbfu, 0xe8u, 0xe8u,
                          0x9au, 0xbcu) ||
        !RunSlotLocalCase(&bus, &memory, 0xffu, 0xe8u, 0u, 0xe8u,
                          0xdeu, 0xf0u)) {
        free(bus.bytes);
        return 1;
    }
    checks += 4u;
    printf("event $85 state-write checks: %u passed (current-slot, point, and actor positions)\n",
           checks);
    free(bus.bytes);
    return 0;
}
