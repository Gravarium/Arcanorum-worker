#include "core/cpu_internal.h"
#include "lufia2/battle.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, INITIAL_MASK = 0x7ff4d8u, SOURCE = 0x7f2000u,
       WORKING = 0x7f3000u, SOURCE_PTR = 0xb5u, WORKING_PTR = 0xb8u,
       TARGET_COUNT = 0x09f3u, ACTION_TARGET_COUNT = 0x0a05u,
       WORK_MARKER = 0x7ff450u };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct Context {
    const Lufia2Memory *memory;
    Bus *bus;
    uint8_t mask;
    unsigned calls;
    unsigned selected;
    unsigned target_index;
} Context;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8));
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Context *ctx = context;
    unsigned slot = ctx->target_index;
    while (slot < 6u && (ctx->mask & (1u << slot)) == 0u) ++slot;
    const uint8_t marker = slot < 6u ? (uint8_t)(1u << slot) : 0u;
    ctx->target_index = slot;
    if ((ctx->mask & marker) == 0u ||
        ctx->bus->bytes[WORK_MARKER] != marker ||
        ctx->bus->bytes[TARGET_COUNT] != ctx->selected ||
        ctx->bus->bytes[ACTION_TARGET_COUNT] != ctx->selected) {
        fprintf(stderr, "target mask=$%02X child slot=%u selected=%u marker=$%02X got=$%04X\n",
            ctx->mask, slot, ctx->selected, marker, ctx->bus->bytes[WORK_MARKER]);
        return 0u;
    }
    if (ctx->calls % 3u == 0u) {
        if (target != 0x85d025u || site != 0x85cf2eu) return 0u;
    } else if (ctx->calls % 3u == 1u) {
        if (target != 0x85d0cdu || site != 0x85cf37u) return 0u;
        cpu->carry = false;
    } else {
        if (target != 0x85d94fu || site != 0x85cf56u) return 0u;
        cpu->carry = false;
        ctx->target_index = slot + 1u;
    }
    ++ctx->calls;
    if (frame_size == 3u) SimulateRtlFrame(ctx->memory, cpu);
    else SimulateRtsFrame(ctx->memory, cpu);
    return 1u;
}

static unsigned PopCount6(uint8_t mask) {
    unsigned count = 0u;
    for (unsigned bit = 0u; bit < 6u; ++bit)
        count += (mask >> bit) & 1u;
    return count;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    for (unsigned raw_mask = 0u; raw_mask < 64u; ++raw_mask) {
        const uint8_t mask = (uint8_t)raw_mask;
        const unsigned selected = PopCount6(mask);
        for (unsigned i = 0u; i < 136u; ++i) {
            bus.bytes[SOURCE + i] = (uint8_t)(i * 13u + raw_mask * 7u);
            bus.bytes[WORKING + i] = 0xccu;
        }
        bus.bytes[SOURCE + 12u] = 0u; /* no multi-target scaling */
        bus.bytes[SOURCE + 13u] = 0u;
        bus.bytes[SOURCE_PTR] = 0x00u;
        bus.bytes[SOURCE_PTR + 1u] = 0x20u;
        bus.bytes[SOURCE_PTR + 2u] = 0x7fu;
        bus.bytes[WORKING_PTR] = 0x00u;
        bus.bytes[WORKING_PTR + 1u] = 0x30u;
        bus.bytes[WORKING_PTR + 2u] = 0x7fu;
        Write16(&bus, INITIAL_MASK, mask);

        Context context = {&memory, &bus, mask, 0u, selected, 0u};
        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x85u;
        cpu.data_bank = 0u;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        const Lufia2ExecutionResult result = Lufia2BattlePrepareTargetedAction(
            &memory, &cpu, Child, &context);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x85cf67u ||
            context.calls != selected * 3u ||
            bus.bytes[TARGET_COUNT] != selected ||
            bus.bytes[ACTION_TARGET_COUNT] != selected || cpu.stack != 0x1ff0u ||
            cpu.program_bank != 0x85u || cpu.data_bank != 0u ||
            !cpu.accumulator_is_8_bit || cpu.index_is_8_bit || cpu.direct_page) {
            fprintf(stderr, "target mask=$%02X result=%u/$%06X selected=%u calls=%u count=%u/%u\n",
                mask, result.flow, result.pc, selected, context.calls,
                bus.bytes[TARGET_COUNT], bus.bytes[ACTION_TARGET_COUNT]);
            free(bus.bytes);
            return 1;
        }
        int last_selected = -1;
        for (unsigned bit = 0u; bit < 6u; ++bit)
            if (mask & (1u << bit)) last_selected = (int)bit;
        if (last_selected >= 0 && bus.bytes[WORK_MARKER] != (uint8_t)(1u << (unsigned)last_selected)) {
            fprintf(stderr, "target mask=$%02X last marker got=$%02X expected=$%02X\n",
                mask, bus.bytes[WORK_MARKER], (uint8_t)(1u << (unsigned)last_selected));
            free(bus.bytes);
            return 1;
        }
        for (unsigned i = 0u; i < 136u; ++i) {
            const uint8_t expected = selected == 0u ? 0xccu : bus.bytes[SOURCE + i];
            if (bus.bytes[WORKING + i] != expected) {
                fprintf(stderr, "target mask=$%02X work offset=$%02X got=$%02X expected=$%02X\n",
                    mask, i, bus.bytes[WORKING + i], expected);
                free(bus.bytes);
                return 1;
            }
        }
        ++checks;
    }
    free(bus.bytes);
    printf("battle targeted-action mask sweep: %u masks passed (all 64 six-bit masks, target counts, ordered child triplets, 136-byte copy and last marker)\n", checks);
    return 0;
}
