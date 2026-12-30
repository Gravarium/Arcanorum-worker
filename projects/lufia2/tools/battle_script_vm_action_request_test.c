#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, SCRIPT_ADDRESS = 0x968000u,
       HANDLER_TABLE = 0x85b483u, ACTION_CODE = 0x7ff454u,
       ACTION_ARGUMENT = 0x7ff456u };
typedef struct Bus { uint8_t *bytes; } Bus;

static uint32_t CanonicalAddress(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if ((bank < 0x40u || (bank >= 0x80u && bank <= 0xbfu)) &&
        offset < 0x2000u)
        return 0x7e0000u | offset;
    return address & 0x00ffffffu;
}
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[CanonicalAddress(address)];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[CanonicalAddress(address)] = value;
}
static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8));
}
static uint16_t Read16(Bus *bus, uint32_t address) {
    return (uint16_t)(Read(bus, address) |
        ((uint16_t)Read(bus, address + 1u) << 8));
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 1;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    /* Caller supplies the VM cursor/bank and jump origin in DP/WRAM. */
    Write16(&bus, 0x0000bbu, 0x8000u);
    Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u);
    Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, 0x28u); /* action code 1, argument 0 */
    Write(&bus, SCRIPT_ADDRESS + 1u, 0x00u); /* end */
    Write16(&bus, HANDLER_TABLE, 0xb473u); /* opcode $00 */
    Write16(&bus, HANDLER_TABLE + 2u * 0x28u, 0xba64u); /* opcode $28 */
    Write16(&bus, ACTION_CODE, 0xaaaau);
    Write16(&bus, ACTION_ARGUMENT, 0xbbbbu);

    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read16(&bus, ACTION_CODE) == 1u &&
        Read16(&bus, ACTION_ARGUMENT) == 0u && Read(&bus, 0x7e0a5bu) == 0u &&
        Read16(&bus, 0x7e00bbu) == 0x8002u && Read(&bus, 0x7e00bdu) == 0x96u &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x85u &&
        cpu.data_bank == 0x7eu && cpu.accumulator_is_8_bit == 1u &&
        cpu.index_is_8_bit == 0u;
    if (!ok) {
        fprintf(stderr, "battle VM action request failed: flow=%u pc=$%06X action=$%04X arg=$%04X cursor=$%04X/$%02X stack=$%04X\n",
                result.flow, result.pc, Read16(&bus, ACTION_CODE),
                Read16(&bus, ACTION_ARGUMENT), Read16(&bus, 0x7e00bbu),
                Read(&bus, 0x7e00bdu), cpu.stack);
    } else {
        puts("battle VM action request: opcode $28 reached action code 1 / argument 0 and returned cleanly");
    }
    free(bus.bytes);
    return ok ? 0 : 1;
}
