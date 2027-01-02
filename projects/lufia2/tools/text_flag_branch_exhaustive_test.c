#include "core/cpu_internal.h"
#include "system/wram.h"
#include "text/text_internal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/text/text_engine.c"

enum {
    BUS_SIZE = 1 << 24,
    SCRIPT_BANK = 0x87u,
    SCRIPT_POINTER = 0x9000u,
    SCRIPT_BASE = 0x099eu,
    SCRIPT_BASE_BANK = 0x09a0u,
    SCENE_SCRIPT_BANK = 0x09b9u,
    EVENT_MASKS = 0x80be45u,
    EVENT_SCRIPT_FLAG = 0x0054u,
    EVENT_SCRIPT_FLAG_BYTE = 0x0056u,
    EVENT_SCRIPT_FLAG_MASK = 0x0057u
};

typedef struct Bus { uint8_t *bytes; } Bus;

static uint32_t Canonical(uint32_t address) {
    address &= 0x00ffffffu;
    const uint8_t bank = (uint8_t)(address >> 16u);
    const uint16_t offset = (uint16_t)address;
    if (((bank < 0x40u) || (bank >= 0x80u && bank < 0xc0u)) && offset < 0x2000u)
        return 0x7e0000u | offset;
    return address;
}

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[Canonical(address)] = value;
}

static void Put16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8u));
}

static uint16_t Read16(Bus *bus, uint32_t address) {
    return (uint16_t)(Read(bus, address) |
        ((uint16_t)Read(bus, address + 1u) << 8u));
}

static int RunCase(Bus *bus, const Lufia2Memory *memory,
                   uint8_t flag, uint8_t is_set) {
    for (unsigned byte = 0u; byte < 32u; ++byte)
        Write(bus, WRAM_EVENT_FLAGS + byte, 0u);
    const uint8_t byte_index = (uint8_t)(flag >> 3u);
    const uint8_t mask = (uint8_t)(1u << (flag & 7u));
    Write(bus, EVENT_MASKS + (flag & 7u), mask);
    if (is_set)
        Write(bus, WRAM_EVENT_FLAGS + byte_index, mask);

    Write(bus, ((uint32_t)SCRIPT_BANK << 16u) | SCRIPT_POINTER, flag);
    Put16(bus, ((uint32_t)SCRIPT_BANK << 16u) | (SCRIPT_POINTER + 1u), 0x0050u);
    Write(bus, SCENE_SCRIPT_BANK, SCRIPT_BANK);
    Put16(bus, SCRIPT_BASE, 0xa000u);
    Write(bus, SCRIPT_BASE_BANK, 0x88u);
    Put16(bus, TEXT_SCRIPT_POINTER, 0xdeadu);
    Write(bus, TEXT_SCRIPT_BANK, 0xddu);

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = SCRIPT_BANK;
    cpu.stack = 0x1ff0u;
    cpu.y = SCRIPT_POINTER;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const unsigned flow = TextOpGotoIfFlag(memory, &cpu);

    const uint16_t expected_y = is_set ? 0xa050u : 0x9003u;
    /* The enclosing text loop publishes Y to TEXT_SCRIPT_POINTER on its next head. */
    const uint16_t expected_pointer = 0xdeadu;
    const uint8_t expected_bank = is_set ? 0x88u : 0xddu;
    const uint8_t expected_flag_byte = is_set ? mask : 0u;
    const int ok = flow == TEXT_OPCODE_NEXT && cpu.y == expected_y &&
        Read16(bus, TEXT_SCRIPT_POINTER) == expected_pointer &&
        Read(bus, TEXT_SCRIPT_BANK) == expected_bank &&
        Read(bus, WRAM_EVENT_FLAGS + byte_index) == expected_flag_byte &&
        Read(bus, EVENT_SCRIPT_FLAG) == flag &&
        Read(bus, EVENT_SCRIPT_FLAG_BYTE) == byte_index &&
        Read(bus, EVENT_SCRIPT_FLAG_MASK) == mask &&
        cpu.program_bank == 0x80u && cpu.data_bank == SCRIPT_BANK &&
        cpu.stack == 0x1ff0u && cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit && !cpu.direct_page && !cpu.decimal;
    if (!ok) {
        fprintf(stderr,
                "flag branch failed: flag=$%02X set=%u flow=%u Y=$%04X ptr=$%04X bank=$%02X byte=$%02X mask=$%02X S=$%04X\n",
                flag, is_set, flow, cpu.y, Read16(bus, TEXT_SCRIPT_POINTER),
                Read(bus, TEXT_SCRIPT_BANK),
                Read(bus, WRAM_EVENT_FLAGS + byte_index),
                Read(bus, EVENT_SCRIPT_FLAG_MASK), cpu.stack);
    }
    return ok;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned passed = 0u;
    for (unsigned flag = 0u; flag < 256u; ++flag) {
        passed += (unsigned)RunCase(&bus, &memory, (uint8_t)flag, 0u);
        passed += (unsigned)RunCase(&bus, &memory, (uint8_t)flag, 1u);
    }
    free(bus.bytes);
    if (passed != 512u) {
        fprintf(stderr, "text flag branch exhaustive: %u/512 passed\n", passed);
        return 1;
    }
    printf("text flag branch exhaustive: 512 actual-source cases passed (all 256 flags set/unset, true-goto and false-skip paths)\n");
    return 0;
}
