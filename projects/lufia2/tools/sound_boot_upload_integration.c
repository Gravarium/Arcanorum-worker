#include "core/cpu_internal.h"
#include "lufia2/system.h"
#include "snes/apu.h"
#include "snes/spc.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, SOURCE = 0x90c000u,
       TRANSFER_LENGTH = 0x3000u, DESTINATION = 0x5030u };

typedef struct Bus {
    uint8_t *bytes;
    Apu apu;
    Spc spc;
    unsigned spc_steps;
    unsigned port_reads;
    unsigned port_writes;
} Bus;

#include "../upstream/Lufia2SNESRecomp/src/lufia2_spc_boot.c"

static int PortIndex(uint32_t address, unsigned *port) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if ((bank < 0x40u || (bank >= 0x80u && bank <= 0xbfu)) &&
        offset >= 0x2140u && offset <= 0x2143u) {
        *port = (unsigned)(offset - 0x2140u);
        return 1;
    }
    return 0;
}

static uint8_t ReadMemory(void *context, uint32_t address) {
    Bus *bus = context;
    unsigned port;
    if (PortIndex(address, &port)) {
        ++bus->port_reads;
        if (Lufia2SpcBootStep(&bus->apu)) ++bus->spc_steps;
        return bus->apu.outPorts[port];
    }
    return bus->bytes[address & 0x00ffffffu];
}

static void WriteMemory(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    unsigned port;
    if (PortIndex(address, &port)) {
        ++bus->port_writes;
        bus->apu.inPorts[port] = value;
        return;
    }
    bus->bytes[address & 0x00ffffffu] = value;
}

static uint8_t ApuRead(Apu *apu, uint16_t address) {
    if (address >= 0x00f4u && address <= 0x00f7u)
        return apu->inPorts[address - 0x00f4u];
    return apu->ram[address];
}

static void ApuWrite(Apu *apu, uint16_t address, uint8_t value) {
    if (address >= 0x00f4u && address <= 0x00f7u) {
        apu->outPorts[address - 0x00f4u] = value;
        return;
    }
    apu->ram[address] = value;
}

uint8_t apu_cpuRead(Apu *apu, uint16_t address) {
    return ApuRead(apu, address);
}

void apu_cpuWrite(Apu *apu, uint16_t address, uint8_t value) {
    ApuWrite(apu, address, value);
}

int main(void) {
    Bus bus = {0};
    bus.bytes = calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;
    bus.apu.spc = &bus.spc;
    bus.apu.romReadable = true;
    bus.spc.pc = LUFIA2_SPC_BOOT_ENTRY;
    memset(bus.apu.ram, 0, sizeof(bus.apu.ram));
    while (bus.spc.pc != 0xffcfu && bus.spc_steps < 2048u) {
        if (!Lufia2SpcBootStep(&bus.apu)) break;
        ++bus.spc_steps;
    }

    /* Source header: count=$3000, target=$5030. Payload and terminator follow. */
    bus.bytes[SOURCE + 0u] = 0x00u;
    bus.bytes[SOURCE + 1u] = 0x30u;
    bus.bytes[SOURCE + 2u] = 0x30u;
    bus.bytes[SOURCE + 3u] = 0x50u;
    for (unsigned i = 0; i < TRANSFER_LENGTH; ++i)
        bus.bytes[SOURCE + 4u + i] = (uint8_t)(i * 13u + 0x37u);
    const unsigned terminator = 4u + TRANSFER_LENGTH;
    bus.bytes[SOURCE + terminator + 0u] = 0x00u;
    bus.bytes[SOURCE + terminator + 1u] = 0x00u;
    bus.bytes[SOURCE + terminator + 2u] = 0x30u;
    bus.bytes[SOURCE + terminator + 3u] = 0x50u;
    bus.bytes[0x005du] = 0x00u;
    bus.bytes[0x005eu] = 0xc0u;
    bus.bytes[0x005fu] = 0x90u;

    const Lufia2Memory memory = {ReadMemory, WriteMemory, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 1u;
    const Lufia2ExecutionResult result = Lufia2UploadBootSoundBlocks(&memory, &cpu);
    for (unsigned i = 0; i < 16u && bus.spc.pc != DESTINATION; ++i)
        if (!Lufia2SpcBootStep(&bus.apu)) break;

    int payload_ok = 1;
    for (unsigned i = 0; i < TRANSFER_LENGTH; ++i) {
        if (bus.apu.ram[DESTINATION + i] != bus.bytes[SOURCE + 4u + i]) {
            payload_ok = 0;
            break;
        }
    }
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x809c71u && bus.spc.pc == DESTINATION && payload_ok &&
        bus.apu.ram[DESTINATION + TRANSFER_LENGTH - 1u] ==
            bus.bytes[SOURCE + 4u + TRANSFER_LENGTH - 1u] &&
        cpu.stack == 0x1ff0u && bus.port_reads > TRANSFER_LENGTH &&
        bus.port_writes > TRANSFER_LENGTH;
    if (!ok) fprintf(stderr,
        "boot upload integration failed: flow=%u result=$%06X SPC=$%04X payload=%d stack=$%04X reads=%u writes=%u steps=%u\n",
        result.flow, result.pc, bus.spc.pc, payload_ok, cpu.stack,
        bus.port_reads, bus.port_writes, bus.spc_steps);
    free(bus.bytes);
    if (!ok) return 1;
    printf("host/SPC boot upload integration: passed (%u source bytes, %u ARAM bytes, 96 page handshakes, terminator jump to $%04X)\n",
           TRANSFER_LENGTH + 8u, TRANSFER_LENGTH, DESTINATION);
    return 0;
}
