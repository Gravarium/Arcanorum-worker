#include "lufia2/field.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    OBJECT_BITS = 0x7fd095u,
    BIT_MASK_TABLE = 0x80be45u,
    OBJECT_ID_DP = 0x55u
};

typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static int CheckCall(const char *label, Lufia2ExecutionResult got, uint32_t pc) {
    if (got.flow != LUFIA2_EXECUTION_RETURNED || got.pc != pc) {
        fprintf(stderr, "%s: flow=%u pc=$%06X expected=$%06X\n", label,
                (unsigned)got.flow, (unsigned)got.pc, (unsigned)pc);
        return 0;
    }
    return 1;
}

static Lufia2ExecutionResult CallBitOp(
    const Lufia2Memory *memory, uint8_t id, Lufia2ExecutionResult (*op)(
        const Lufia2Memory *, Lufia2CpuState *), Lufia2CpuState *cpu) {
    memset(cpu, 0, sizeof(*cpu));
    cpu->accumulator = id;
    cpu->stack = 0x1ff0u;
    cpu->data_bank = 0x7eu;
    cpu->program_bank = 0x83u;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
    return op(memory, cpu);
}

int main(void) {
    Bus bus = { calloc(BUS_SIZE, 1u) };
    if (!bus.bytes) return 2;
    Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    Lufia2CpuState cpu;
    unsigned checks = 0u;

    for (unsigned bit = 0u; bit < 8u; ++bit)
        bus.bytes[BIT_MASK_TABLE + bit] = (uint8_t)(1u << bit);

    bus.bytes[OBJECT_BITS + 7u] = 0x35u;
    bus.bytes[OBJECT_BITS + 8u] = 0u;
    bus.bytes[OBJECT_BITS + 9u] = 0xacu;
    if (!CheckCall("set ID 71", CallBitOp(&memory, 71u,
            Lufia2FieldObjectBitSet, &cpu), 0x838ae4u)) return 1;
    if (bus.bytes[OBJECT_BITS + 8u] != 0x80u ||
        bus.bytes[OBJECT_BITS + 7u] != 0x35u ||
        bus.bytes[OBJECT_BITS + 9u] != 0xacu) {
        fprintf(stderr, "ID 71 did not set bit 7 in pool byte 8 only\n");
        return 1;
    }
    ++checks;
    if (!CheckCall("test ID 71", CallBitOp(&memory, 71u,
            Lufia2FieldObjectBitTest, &cpu), 0x838ad4u) ||
        (cpu.accumulator & 0xffu) != 0x80u) {
        fprintf(stderr, "ID 71 test did not return the set mask\n");
        return 1;
    }
    ++checks;
    if (!CheckCall("clear ID 71", CallBitOp(&memory, 71u,
            Lufia2FieldObjectBitClear, &cpu), 0x838af6u) ||
        bus.bytes[OBJECT_BITS + 8u] != 0u) {
        fprintf(stderr, "ID 71 clear did not clear bit 7\n");
        return 1;
    }
    ++checks;

    if (!CheckCall("set ID 72", CallBitOp(&memory, 72u,
            Lufia2FieldObjectBitSet, &cpu), 0x838ae4u) ||
        bus.bytes[OBJECT_BITS + 9u] != 0xadu) {
        fprintf(stderr, "ID 72 did not address the byte after the 9-byte pool\n");
        return 1;
    }
    ++checks;

    memset(bus.bytes + OBJECT_BITS, 0xcc, 9u);
    memset(&cpu, 0, sizeof(cpu));
    cpu.direct_page = 0x005au;
    cpu.stack = 0x1ff0u;
    cpu.data_bank = 0x7eu;
    cpu.program_bank = 0x83u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    if (!CheckCall("reset object animation", Lufia2FieldResetObjectAnimation(
            &memory, &cpu), 0x83b52du)) return 1;
    for (unsigned byte = 0u; byte < 8u; ++byte) {
        if (bus.bytes[OBJECT_BITS + byte] != 0x5au) {
            fprintf(stderr, "reset wrote pool byte %u as $%02X, expected $5A\n",
                    byte, bus.bytes[OBJECT_BITS + byte]);
            return 1;
        }
    }
    if (bus.bytes[OBJECT_BITS + 8u] != 0xccu) {
        fprintf(stderr, "reset changed pool byte 8 ($%02X)\n",
                bus.bytes[OBJECT_BITS + 8u]);
        return 1;
    }
    ++checks;
    printf("object bit pool boundary checks: %u passed\n", checks);
    free(bus.bytes);
    return 0;
}
