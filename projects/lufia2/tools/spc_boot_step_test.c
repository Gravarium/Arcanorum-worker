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

    if (failures) return 1;
    printf("SPC boot-step checks: %u passed (%u steps to ready, clear bounds, AA/BB, CC, command address/jump)\n",
           checks, steps);
    return 0;
}
