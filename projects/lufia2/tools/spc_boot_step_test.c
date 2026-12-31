#include "snes/apu.h"
#include "snes/spc.h"

#include <stdio.h>
#include <string.h>

#include "../upstream/Lufia2SNESRecomp/src/lufia2_spc_boot.c"

uint8_t apu_cpuRead(Apu *apu, uint16_t address) {
    if (address >= 0x00f4u && address <= 0x00f7u)
        return apu->inPorts[address - 0x00f4u];
    return apu->ram[address];
}

void apu_cpuWrite(Apu *apu, uint16_t address, uint8_t value) {
    if (address >= 0x00f4u && address <= 0x00f7u) {
        apu->outPorts[address - 0x00f4u] = value;
        return;
    }
    apu->ram[address] = value;
}

static unsigned checks;

static int Check(int condition, const char *label) {
    ++checks;
    if (condition) return 1;
    fprintf(stderr, "FAIL %s\n", label);
    return 0;
}

int main(void) {
    Apu apu;
    Spc spc;
    memset(&apu, 0, sizeof(apu));
    memset(&spc, 0, sizeof(spc));
    apu.spc = &spc;
    apu.romReadable = true;
    spc.pc = LUFIA2_SPC_BOOT_ENTRY;
    memset(apu.ram, 0xa5, sizeof(apu.ram));

    unsigned failures = 0;
    const uint16_t initial_pc = spc.pc;
    apu.romReadable = false;
    failures += !Check(Lufia2SpcBootStep(&apu) == 0 && spc.pc == initial_pc,
                       "unreadable boot ROM holds boot state");
    apu.romReadable = true;
    spc.stopped = true;
    failures += !Check(Lufia2SpcBootStep(&apu) == 0 && spc.pc == initial_pc,
                       "stopped SPC does not advance boot loader");
    spc.stopped = false;

    unsigned steps = 0;
    while (spc.pc != 0xffc9u && steps < 2048u) {
        if (Lufia2SpcBootStep(&apu) == 0u) break;
        ++steps;
    }
    int zero_page_clear = spc.pc == 0xffc9u && spc.sp == 0xefu;
    for (unsigned address = 1u; address <= 0xefu; ++address)
        zero_page_clear &= apu.ram[address] == 0u;
    zero_page_clear &= apu.ram[0] == 0xa5u;
    for (unsigned address = 0xf0u; address <= 0xffu; ++address)
        zero_page_clear &= apu.ram[address] == 0xa5u;
    failures += !Check(zero_page_clear,
                       "stack setup clears $01-$EF and preserves $00/$F0-$FF");

    (void)Lufia2SpcBootStep(&apu);
    (void)Lufia2SpcBootStep(&apu);
    failures += !Check(apu.outPorts[0] == 0xaau && apu.outPorts[1] == 0xbbu,
                       "boot loader publishes AA/BB ready signature");

    apu.inPorts[0] = 0xccu;
    while (spc.pc != 0xffefu && steps < 2056u) {
        if (Lufia2SpcBootStep(&apu) == 0u) break;
        ++steps;
    }
    failures += !Check(spc.pc == 0xffefu, "CC request reaches command address read");

    apu.inPorts[2] = 0x34u;
    apu.inPorts[3] = 0x12u;
    (void)Lufia2SpcBootStep(&apu);
    (void)Lufia2SpcBootStep(&apu);
    apu.inPorts[0] = 0u;
    apu.inPorts[1] = 0u;
    (void)Lufia2SpcBootStep(&apu);
    (void)Lufia2SpcBootStep(&apu);
    (void)Lufia2SpcBootStep(&apu);
    (void)Lufia2SpcBootStep(&apu);
    (void)Lufia2SpcBootStep(&apu);
    (void)Lufia2SpcBootStep(&apu);
    failures += !Check(spc.pc == 0x1234u && apu.ram[0] == 0x34u && apu.ram[1] == 0x12u,
                       "zero-kind command acknowledges and jumps to uploaded entry");
    failures += !Check(apu.outPorts[0] == 0u,
                       "command kind is acknowledged on the SPC output port");

    Apu block_apu;
    Spc block_spc;
    memset(&block_apu, 0, sizeof(block_apu));
    memset(&block_spc, 0, sizeof(block_spc));
    block_apu.spc = &block_spc;
    block_apu.romReadable = true;
    block_spc.pc = LUFIA2_SPC_BOOT_ENTRY;
    memset(block_apu.ram, 0x5a, sizeof(block_apu.ram));
    unsigned block_steps = 0;
    while (block_spc.pc != 0xffc9u && block_steps < 2048u) {
        if (!Lufia2SpcBootStep(&block_apu)) break;
        ++block_steps;
    }
    (void)Lufia2SpcBootStep(&block_apu);
    (void)Lufia2SpcBootStep(&block_apu);
    block_apu.inPorts[0] = 0xccu;
    while (block_spc.pc != 0xffefu && block_steps < 2056u) {
        if (!Lufia2SpcBootStep(&block_apu)) break;
        ++block_steps;
    }
    block_apu.inPorts[2] = 0x00u;
    block_apu.inPorts[3] = 0x20u;
    (void)Lufia2SpcBootStep(&block_apu);
    (void)Lufia2SpcBootStep(&block_apu);
    block_apu.inPorts[0] = 0u;
    block_apu.inPorts[1] = 1u;
    (void)Lufia2SpcBootStep(&block_apu);
    (void)Lufia2SpcBootStep(&block_apu);
    (void)Lufia2SpcBootStep(&block_apu);
    (void)Lufia2SpcBootStep(&block_apu);
    (void)Lufia2SpcBootStep(&block_apu);
    failures += !Check(block_spc.pc == 0xffd6u,
                       "nonzero command kind enters indexed data-block receive");

    block_apu.inPorts[0] = 0u;
    block_apu.inPorts[1] = 0xa1u;
    for (unsigned i = 0; i < 9u; ++i) (void)Lufia2SpcBootStep(&block_apu);
    failures += !Check(block_apu.ram[0x2000u] == 0xa1u &&
                       block_apu.outPorts[0] == 0u && block_spc.y == 1u,
                       "first indexed block byte is stored and acknowledged");

    block_apu.inPorts[0] = 1u;
    block_apu.inPorts[1] = 0xb2u;
    for (unsigned i = 0; i < 7u; ++i) (void)Lufia2SpcBootStep(&block_apu);
    failures += !Check(block_apu.ram[0x2001u] == 0xb2u &&
                       block_apu.outPorts[0] == 1u && block_spc.y == 2u,
                       "next indexed block byte advances destination and sequence");

    unsigned payload_bytes = 2u;
    int payload_ok = block_spc.pc == 0xffdau;
    while (block_spc.pc != 0xffebu && payload_bytes < 0x6000u) {
        const uint8_t index = block_spc.y;
        const uint8_t value = (uint8_t)(payload_bytes * 37u + 0x53u);
        const uint16_t address = (uint16_t)(block_apu.ram[0] |
                                             (uint16_t)block_apu.ram[1] << 8) + index;
        block_apu.inPorts[0] = index;
        block_apu.inPorts[1] = value;
        for (unsigned i = 0; i < 7u; ++i)
            (void)Lufia2SpcBootStep(&block_apu);
        payload_ok &= block_apu.ram[address] == value && block_apu.outPorts[0] == index;
        ++payload_bytes;
        if (block_spc.pc == 0xffe7u) {
            (void)Lufia2SpcBootStep(&block_apu);
            (void)Lufia2SpcBootStep(&block_apu);
        }
        payload_ok &= block_spc.pc == 0xffdau || block_spc.pc == 0xffebu;
    }
    failures += !Check(payload_ok && payload_bytes == 0x6000u &&
                       block_spc.pc == 0xffebu && block_apu.ram[0x7fffu] != 0x5au &&
                       block_apu.ram[0x8000u] == 0x5au,
                       "all 96 pages store indexed bytes and stop at the $80 page boundary");

    block_apu.inPorts[0] = 0x80u;
    (void)Lufia2SpcBootStep(&block_apu);
    (void)Lufia2SpcBootStep(&block_apu);
    failures += !Check(block_spc.pc == 0xffefu,
                       "$80 index sentinel exits block receive into next command");

    if (failures) return 1;
    printf("SPC boot-step checks: %u passed (%u startup steps, %u payload bytes, clear bounds, ready/request/jump/end marker)\n",
           checks, steps, payload_bytes);
    return 0;
}
