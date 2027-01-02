#include "core/cpu_internal.h"
#include "lufia2/menu.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, HELD_DP = 0x46, PENDING_DP = 0x4a,
       MENU_OUTPUT_A = 0x8014ab, MENU_OUTPUT_B = 0x8014ac };
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static int Check(uint8_t held_a, uint8_t held_b, uint8_t pending_a, uint8_t pending_b,
                 uint8_t expected_a, uint8_t expected_b,
                 uint8_t expected_pending_a, uint8_t expected_pending_b,
                 uint8_t expected_carry, uint32_t expected_pc) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    Lufia2Memory memory;
    Lufia2CpuState cpu = {0};
    if (!bus.bytes) return 0;
    memory = (Lufia2Memory){Read, Write, &bus, NULL, NULL};
    cpu.program_bank = 0x82u;
    cpu.data_bank = 0x80u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    bus.bytes[HELD_DP] = held_a;
    bus.bytes[HELD_DP + 1u] = held_b;
    bus.bytes[PENDING_DP] = pending_a;
    bus.bytes[PENDING_DP + 1u] = pending_b;
    const Lufia2ExecutionResult result = Lufia2MenuButtons(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == expected_pc &&
        cpu.carry == expected_carry && bus.bytes[MENU_OUTPUT_A] == expected_a &&
        bus.bytes[MENU_OUTPUT_B] == expected_b &&
        bus.bytes[PENDING_DP] == expected_pending_a &&
        bus.bytes[PENDING_DP + 1u] == expected_pending_b;
    if (!ok) {
        fprintf(stderr, "menu held=%02x/%02x pending=%02x/%02x output=%02x/%02x remain=%02x/%02x pc=%06x\n",
                held_a, held_b, pending_a, pending_b, bus.bytes[MENU_OUTPUT_A],
                bus.bytes[MENU_OUTPUT_B], bus.bytes[PENDING_DP], bus.bytes[PENDING_DP + 1u],
                (unsigned)result.pc);
    }
    free(bus.bytes);
    return ok;
}
int main(void) {
    unsigned checks = 0u;
    checks += (unsigned)Check(0x80u, 0x00u, 0x80u, 0x00u, 0x80u, 0x00u,
                              0x00u, 0x00u, 0u, 0x828c42u);
    checks += (unsigned)Check(0x00u, 0x00u, 0x80u, 0x00u, 0x00u, 0x00u,
                              0x80u, 0x00u, 1u, 0x828c40u);
    checks += (unsigned)Check(0xc0u, 0x20u, 0xc0u, 0x20u, 0xc0u, 0x20u,
                              0x00u, 0x00u, 0u, 0x828c42u);
    checks += (unsigned)Check(0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u,
                              0x00u, 0x00u, 1u, 0x828c40u);
    if (checks != 4u) {
        fprintf(stderr, "menu NMI input bridge checks: %u/4 passed\n", checks);
        return 1;
    }
    printf("menu NMI input bridge checks: %u passed\n", checks);
    return 0;
}
