#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, CHARACTER_POINTER_TABLE = 0x9685c0u };
typedef struct TestBus { uint8_t *bytes; } TestBus;

static uint8_t Read(void *context, uint32_t address) {
    return ((TestBus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((TestBus *)context)->bytes[address & 0x00ffffffu] = value;
}

static void Write16(TestBus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address & 0x00ffffffu] = (uint8_t)value;
    bus->bytes[(address + 1u) & 0x00ffffffu] = (uint8_t)(value >> 8);
}

static int fail(const char *label, unsigned id, uint32_t got, uint32_t expected) {
    fprintf(stderr, "%s ID=$%02X got=$%06X expected=$%06X\n",
            label, id, got, expected);
    return 1;
}

int main(void) {
    TestBus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;

    for (unsigned id = 0u; id < 256u; ++id) {
        const uint16_t relative = id == 0xffu
            ? 0x7fffu : (uint16_t)(id * 7u);
        Write16(&bus, CHARACTER_POINTER_TABLE + 2u * id, relative);

        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x81u;
        cpu.data_bank = 0x7eu;
        cpu.accumulator = (uint16_t)(0xa500u | id);
        cpu.x = 0x4321u;
        cpu.y = (uint16_t)(0x1200u | (id & 0xffu));
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        cpu.index_is_8_bit = 0u;

        const uint8_t old_db = cpu.data_bank;
        const uint16_t old_y = cpu.y;
        const uint16_t old_stack = cpu.stack;
        const Lufia2ExecutionResult result =
            Lufia2CharacterSpritePointer(&memory, &cpu);
        const uint16_t expected = (uint16_t)(0x85c0u + relative);
        if (result.flow != LUFIA2_EXECUTION_RETURNED ||
            result.pc != 0x81fcffu)
            return fail("return", id, result.pc, 0x81fcffu);
        if (cpu.x != expected)
            return fail("resolved pointer", id, cpu.x, expected);
        if (cpu.y != old_y)
            return fail("preserved Y", id, cpu.y, old_y);
        if (cpu.data_bank != old_db)
            return fail("preserved DB", id, cpu.data_bank, old_db);
        if (cpu.stack != old_stack)
            return fail("preserved stack", id, cpu.stack, old_stack);
        if (!cpu.accumulator_is_8_bit || cpu.index_is_8_bit)
            return fail("preserved M/X", id,
                        (cpu.accumulator_is_8_bit << 1) | cpu.index_is_8_bit, 2u);
        if (cpu.program_bank != 0x81u)
            return fail("preserved program bank", id, cpu.program_bank, 0x81u);
        checks += 7u;
    }

    printf("bank-$96 character pointer checks: %u passed (256 IDs)\n", checks);
    free(bus.bytes);
    return 0;
}
