#include "core/cpu_internal.h"
#include "lufia2/nmi_pad_steps.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, PAD_REGISTER = 0x804218, HELD_DP = 0x46,
       PRESSED_DP = 0x4a, REPEAT_COUNTDOWN = 0x80055a,
       LAST_BUTTONS = 0x80055e, REPEAT_MASK = 0x800562 };
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address] = (uint8_t)value;
    bus->bytes[address + 1u] = (uint8_t)(value >> 8);
}
static uint16_t Read16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address] | ((uint16_t)bus->bytes[address + 1u] << 8));
}
static int Check(uint16_t index, uint16_t buttons, uint16_t previous,
                 uint16_t countdown, uint16_t mask, uint16_t pending,
                 uint16_t expected_pending, uint16_t expected_countdown,
                 uint16_t expected_a, uint8_t expected_carry,
                 uint32_t expected_pc) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    Lufia2Memory memory;
    Lufia2CpuState cpu = {0};
    if (!bus.bytes) return 0;
    memory = (Lufia2Memory){Read, Write, &bus, NULL, NULL};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x80u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 0u;
    cpu.index_is_8_bit = 0u;
    cpu.x = index;
    Write16(&bus, PAD_REGISTER + index, buttons);
    Write16(&bus, LAST_BUTTONS + index, previous);
    Write16(&bus, REPEAT_COUNTDOWN + index, countdown);
    Write16(&bus, REPEAT_MASK, mask);
    Write16(&bus, PRESSED_DP + index, pending);
    const Lufia2ExecutionResult result = Lufia2NmiReadPadStep(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY && result.pc == expected_pc &&
        cpu.accumulator == expected_a && cpu.carry == expected_carry &&
        Read16(&bus, HELD_DP + index) == buttons &&
        Read16(&bus, LAST_BUTTONS + index) == (buttons == previous ? previous : buttons) &&
        Read16(&bus, REPEAT_COUNTDOWN + index) == expected_countdown &&
        Read16(&bus, PRESSED_DP + index) == expected_pending;
    if (!ok) {
        fprintf(stderr, "pad %u buttons=%04x previous=%04x count=%04x: A=%04x C=%u count'=%04x pending'=%04x pc=%06x\n",
                index, buttons, previous, countdown, cpu.accumulator, cpu.carry,
                Read16(&bus, REPEAT_COUNTDOWN + index), Read16(&bus, PRESSED_DP + index),
                (unsigned)result.pc);
    }
    free(bus.bytes);
    return ok;
}
int main(void) {
    unsigned checks = 0u;
    checks += (unsigned)Check(0u, 0x0001u, 0x0000u, 7u, 0x0001u, 0x0000u,
                              0xfffeu, 0x0010u, 0x0010u, 1u, 0x8087a5u);
    checks += (unsigned)Check(0u, 0x0001u, 0x0001u, 2u, 0x0001u, 0x1234u,
                              0x1234u, 0x0001u, 0x0001u, 1u, 0x8087a5u);
    checks += (unsigned)Check(0u, 0x0001u, 0x0001u, 1u, 0x0001u, 0x0000u,
                              0x0001u, 0x0004u, 0x0004u, 1u, 0x8087a5u);
    checks += (unsigned)Check(0u, 0x0000u, 0x0001u, 9u, 0x0001u, 0x1234u,
                              0xffffu, 0x0010u, 0x0010u, 0u, 0x8087a5u);
    checks += (unsigned)Check(2u, 0x0020u, 0x0000u, 3u, 0x0020u, 0x0000u,
                              0xffdfu, 0x0010u, 0x0010u, 1u, 0x808770u);
    if (checks != 5u) {
        fprintf(stderr, "NMI pad repeat checks: %u/5 passed\n", checks);
        return 1;
    }
    printf("NMI pad repeat checks: %u passed\n", checks);
    return 0;
}
