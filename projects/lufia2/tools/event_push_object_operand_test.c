#include "core/cpu_internal.h"
#include "field/event_script_internal.h"
#include "lufia2/field.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24 };

typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}
static int Run(uint16_t start_y, uint8_t first_bank, uint32_t first_address,
               uint8_t first_operand, uint32_t raw_address, uint8_t raw_byte,
               uint16_t expected_y, uint8_t expected_bank) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = first_bank;
    cpu.stack = 0x1f50u;
    cpu.y = start_y;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write(&bus, EVENT_SCRIPT_BANK, first_bank);
    Write(&bus, first_address, first_operand);
    Write(&bus, raw_address, raw_byte);

    uint32_t handoff = 0u;
    const unsigned flow = Lufia2EventOpPushObject(
        &memory, &cpu, EVENT_OP_PUSH_OBJECT_DOWN, &handoff);
    const int ok = flow == EVENT_OPCODE_HANDOFF && handoff == 0x80dcdau &&
        Read(&bus, EVENT_PUSH_OBJECT_INDEX) == first_operand &&
        Read(&bus, 0x23u) == 4u && Read(&bus, 0x22u) == raw_byte &&
        Read(&bus, EVENT_SCRIPT_BANK) == expected_bank &&
        cpu.data_bank == expected_bank && cpu.y == expected_y &&
        cpu.stack == 0x1f4bu && cpu.program_bank == 0x80u;
    if (!ok) {
        fprintf(stderr,
            "event push operand start=$%02X:%04X flow=%u handoff=$%06X bank=$%02X y=$%04X index=%u raw=%u stack=$%04X\n",
            first_bank, start_y, flow, handoff, Read(&bus, EVENT_SCRIPT_BANK),
            cpu.y, Read(&bus, EVENT_PUSH_OBJECT_INDEX), Read(&bus, 0x22u), cpu.stack);
    }
    free(bus.bytes);
    return ok;
}

int main(void) {
    /* The object selector is the last byte in $90; the raw following operand
       is read from the next bank's $8000 window before the child handoff. */
    const int wrapped = Run(0xffffu, 0x90u, 0x90ffffu, 3u,
                            0x918000u, 8u, 0x8001u, 0x91u);
    const int ordinary = Run(0x9000u, 0x90u, 0x909000u, 4u,
                             0x909001u, 9u, 0x9002u, 0x90u);
    if (!wrapped || !ordinary) {
        fprintf(stderr, "event push operand cursor checks: %u/2 passed\n",
                (unsigned)wrapped + (unsigned)ordinary);
        return 1;
    }
    printf("event push operand cursor checks: 2 passed (ordinary bytes and bank-window rollover, selector/raw operand staging, child handoff state)\n");
    return 0;
}
