#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../upstream/Lufia2SNESRecomp/src/decomp_bridge/actor_bridge.c"

Snes *g_snes;

static unsigned dispatch_calls;
static uint32_t dispatch_target;
static uint32_t dispatch_site;
static uint16_t dispatch_entry_s;
static uint8_t dispatch_hrv;

uint8_t cpu_read8(CpuState *cpu, uint8_t bank, uint16_t address) {
    (void)cpu;
    (void)bank;
    (void)address;
    return 0u;
}

void cpu_write8(CpuState *cpu, uint8_t bank, uint16_t address, uint8_t value) {
    (void)cpu;
    (void)bank;
    (void)address;
    (void)value;
}

int cpu_dispatch_has_entry(CpuState *cpu, uint32_t pc24) {
    (void)cpu;
    (void)pc24;
    return 0;
}

void Lufia2DecompMenuDispatch(CpuState *cpu, uint32_t pc) { (void)cpu; (void)pc; }
void Lufia2DecompPartyStatsDerived(CpuState *cpu, uint32_t pc) { (void)cpu; (void)pc; }
void Lufia2DecompPartyStatTotals(CpuState *cpu, uint32_t pc) { (void)cpu; (void)pc; }
void Lufia2DecompItemReceived(CpuState *cpu, uint32_t pc) { (void)cpu; (void)pc; }
void Lufia2DecompCaveExitBegin(CpuState *cpu, uint32_t pc) { (void)cpu; (void)pc; }
void Lufia2DecompCaveExitRestored(CpuState *cpu, uint32_t pc) { (void)cpu; (void)pc; }
void Lufia2DecompCaveDefeatBegin(CpuState *cpu, uint32_t pc) { (void)cpu; (void)pc; }
void Lufia2DecompCaveDefeatReset(CpuState *cpu, uint32_t pc) { (void)cpu; (void)pc; }

RecompReturn cpu_dispatch_pc_from(CpuState *cpu, uint32_t pc24,
                                  uint16_t entry_s, uint32_t source_pc24) {
    (void)cpu;
    (void)pc24;
    (void)entry_s;
    (void)source_pc24;
    return RECOMP_RETURN_NORMAL;
}

RecompReturn interp_tier_dispatch_rewritten_return(
    CpuState *cpu, uint32_t target_pc24, uint32_t site_pc24) {
    (void)cpu;
    (void)target_pc24;
    (void)site_pc24;
    return RECOMP_RETURN_NORMAL;
}

RecompReturn interp_tier_dispatch_tail(CpuState *cpu, uint32_t target_pc24,
                                       uint32_t site_pc24, uint16_t entry_s,
                                       uint8_t hrv) {
    (void)cpu;
    dispatch_calls++;
    dispatch_target = target_pc24;
    dispatch_site = site_pc24;
    dispatch_entry_s = entry_s;
    dispatch_hrv = hrv;
    return RECOMP_RETURN_SKIP_2;
}

int main(void) {
    CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.PB = 0x83u;
    cpu.S = 0x1ff0u;
    cpu.host_return_valid = 3u;
    cpu.m_flag = 1u;
    cpu.x_flag = 0u;
    cpu.emulation = 0u;
    cpu._flag_D = 0u;
    cpu.D = 0u;
    cpu.A = 0x1200u;

    const RecompReturn result = Lufia2DecompBridge_83ABE9(&cpu);
    if (result != RECOMP_RETURN_SKIP_2 || dispatch_calls != 1u ||
        dispatch_target != 0x83abe9u || dispatch_site != 0x83abe9u ||
        dispatch_entry_s != 0x1ff0u || dispatch_hrv != 3u ||
        cpu.S != 0x1ff0u || cpu.PB != 0x83u) {
        fprintf(stderr, "FAIL sprite X16 fallback: result=%u calls=%u "
                "target=%06x site=%06x entryS=%04x hrv=%u S=%04x PB=%02x\n",
                (unsigned)result, dispatch_calls, dispatch_target, dispatch_site,
                dispatch_entry_s, dispatch_hrv, cpu.S, cpu.PB);
        return 1;
    }
    puts("sprite bridge fallback checks: 1 passed (X16 routes to $83:ABE9 with frame context)");
    return 0;
}
