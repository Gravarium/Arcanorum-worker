#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, CONDITION_TABLE = 0x91b8b5,
       FLAG_MASK_TABLE = 0x80be45, CONDITION_EXTENDED = WRAM_FIELD_OBJECT_CONDITION_EXTENDED,
       CONDITION_FLAG = WRAM_FIELD_OBJECT_CONDITION_FLAG };
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static int RunCase(uint8_t tag, uint8_t flag, uint8_t expected_extended,
                   uint16_t expected_flag_byte, uint8_t expected_mask) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    if (!bus.bytes) return 0;
    cpu.program_bank = 0x8eu; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u; cpu.x = 0x0200u;
    bus.bytes[CONDITION_TABLE + 0x0200u] = tag;
    bus.bytes[CONDITION_TABLE + 0x0201u] = flag;
    for (unsigned bit = 0u; bit < 8u; ++bit)
        bus.bytes[FLAG_MASK_TABLE + bit] = (uint8_t)(1u << bit);
    Lufia2ExecutionResult selected = Lufia2FieldSelectObjectCondition(&memory, &cpu);
    const int select_ok = selected.flow == LUFIA2_EXECUTION_RETURNED &&
        selected.pc == 0x8ec34eu && bus.bytes[CONDITION_EXTENDED] == expected_extended &&
        bus.bytes[CONDITION_FLAG] == flag && cpu.x == 0x0200u && cpu.stack == 0x1ff0u;
    Lufia2ExecutionResult resolved = Lufia2FieldResolveObjectCondition(&memory, &cpu);
    const int resolve_ok = resolved.flow == LUFIA2_EXECUTION_RETURNED &&
        resolved.pc == 0x8ec36cu && cpu.x == expected_flag_byte &&
        (uint8_t)cpu.accumulator == expected_mask && cpu.stack == 0x1ff0u &&
        cpu.data_bank == 0x7eu && cpu.accumulator_is_8_bit;
    free(bus.bytes);
    return select_ok && resolve_ok;
}
int main(void) {
    unsigned checks = 0u;
    checks += (unsigned)RunCase(0x05u, 0x29u, 0u, 5u, 0x02u);
    checks += (unsigned)RunCase(0x80u, 0x2bu, 1u, 37u, 0x08u);
    if (checks != 2u) {
        fprintf(stderr, "FAIL field object-condition resolver cases: %u/2 passed\n", checks);
        return 1;
    }
    printf("field object-condition resolver checks: %u passed\n", checks);
    return 0;
}
