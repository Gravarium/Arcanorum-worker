#include "core/cpu_internal.h"
#include "core/snes_registers.h"
#include "lufia2/field.h"
#include "lufia2/nmi_upload_checks.h"
#include "lufia2/system.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, ACTOR_SLOT_COUNT = 36u };

typedef struct Bus { uint8_t *bytes; } Bus;

static uint32_t Canonical(uint32_t address) {
    address &= 0x00ffffffu;
    const uint8_t bank = (uint8_t)(address >> 16u);
    if ((bank < 0x40u || (bank >= 0x80u && bank <= 0xbfu)) &&
        (uint16_t)address < 0x2000u)
        return 0x7e0000u | (uint16_t)address;
    return address;
}

static uint8_t Read(void *context, uint32_t address) {
    const Bus *bus = context;
    return bus->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[Canonical(address)] = value;
}

static void SetByte(Bus *bus, uint32_t address, uint8_t value) {
    bus->bytes[Canonical(address)] = value;
}

static uint8_t GetByte(const Bus *bus, uint32_t address) {
    return bus->bytes[Canonical(address)];
}

static int RunCase(Bus *bus, const Lufia2Memory *memory, uint8_t suppress) {
    memset(bus->bytes, 0, BUS_SIZE);
    for (unsigned slot = 0u; slot < ACTOR_SLOT_COUNT; ++slot)
        SetByte(bus, 0x7e0000u | (uint16_t)(WRAM_ACTOR_STATE + slot * 2u), 0x04u);
    SetByte(bus, 0x7fd0b0u, 0xffu); /* No previous OAM extent to clear. */
    SetByte(bus, 0x7e0072u, suppress ? 0x01u : 0x00u);

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.accumulator_is_8_bit = 1u;
    cpu.stack = 0x1ff0u;
    Lufia2ExecutionResult sprites = Lufia2FieldActorSprites(memory, &cpu);
    const uint8_t expected_flag = suppress ? 0x01u : 0x80u;
    if (sprites.flow != LUFIA2_EXECUTION_RETURNED ||
        GetByte(bus, 0x7e0072u) != expected_flag) {
        fprintf(stderr, "sprite path suppress=%u flow=%u DP72=%02X\n",
            suppress, (unsigned)sprites.flow, GetByte(bus, 0x7e0072u));
        return 0;
    }

    cpu.program_bank = 0x80u;
    cpu.data_bank = 0u;
    cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult gate = Lufia2NmiCheckUploadRequest(
        memory, &cpu, 0x808706u);
    const uint32_t expected_resume = suppress ? 0x808736u : 0x80870cu;
    const uint8_t expected_request = suppress ? 0u : 0x80u;
    if (gate.flow != LUFIA2_EXECUTION_BOUNDARY || gate.pc != expected_resume ||
        cpu.resume_pc != expected_resume || (uint8_t)cpu.accumulator != expected_request) {
        fprintf(stderr, "NMI request gate suppress=%u flow=%u pc=%06X A=%02X\n",
            suppress, (unsigned)gate.flow, gate.pc, (uint8_t)cpu.accumulator);
        return 0;
    }

    cpu.resume_pc = 0u;
    const Lufia2ExecutionResult upload = Lufia2NmiSpritesPaletteAndPads(memory, &cpu);
    const uint8_t expected_dma = suppress ? 0u : 0x40u;
    const uint8_t expected_after_ack = suppress ? 0x01u : 0u;
    const int ok = upload.flow == LUFIA2_EXECUTION_RETURNED &&
        GetByte(bus, 0x7e0072u) == expected_after_ack &&
        GetByte(bus, SNES_MDMAEN) == expected_dma &&
        GetByte(bus, SNES_DMAP(6u)) == 0u &&
        GetByte(bus, SNES_A1TL(6u)) == 0u &&
        GetByte(bus, SNES_A1TL(6u) + 1u) == (suppress ? 0u : 0x01u) &&
        GetByte(bus, SNES_A1B(6u)) == 0u &&
        GetByte(bus, SNES_BBAD(6u)) == (suppress ? 0u : 0x04u) &&
        GetByte(bus, SNES_DASL(6u)) == (suppress ? 0u : 0x20u) &&
        GetByte(bus, SNES_DASL(6u) + 1u) == (suppress ? 0u : 0x02u) &&
        cpu.stack == 0x1ff0u;
    if (!ok) fprintf(stderr,
        "NMI DMA suppress=%u flow=%u request=%02X DMA=%02X stack=%04X\n",
        suppress, (unsigned)upload.flow, GetByte(bus, 0x7e0072u),
        GetByte(bus, SNES_MDMAEN), cpu.stack);
    return ok;
}

int main(void) {
    Bus bus = {(uint8_t *)calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const int requested = RunCase(&bus, &memory, 0u);
    const int suppressed = RunCase(&bus, &memory, 1u);
    free(bus.bytes);
    if (!requested || !suppressed) return 1;
    puts("field sprite to NMI OAM request: two composed source paths passed");
    return 0;
}
