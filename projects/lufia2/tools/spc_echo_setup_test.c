#include "spc/spc_driver_internal.h"
#include "spc/spc_ram.h"

#include <stdint.h>
#include <stdio.h>

typedef struct Hardware {
    uint8_t ports[4];
    uint8_t dsp[128];
    uint64_t delayed_cycles;
} Hardware;
static uint8_t ReadPort(void *context, unsigned port) {
    return ((Hardware *)context)->ports[port & 3u];
}
static void WritePort(void *context, unsigned port, uint8_t value) {
    ((Hardware *)context)->ports[port & 3u] = value;
}
static uint8_t ReadDsp(void *context, uint8_t reg) {
    return ((Hardware *)context)->dsp[reg & 0x7fu];
}
static void WriteDsp(void *context, uint8_t reg, uint8_t value) {
    ((Hardware *)context)->dsp[reg & 0x7fu] = value;
}
static void Delay(void *context, unsigned cycles) {
    ((Hardware *)context)->delayed_cycles += cycles;
}
static void WriteControl(void *context, uint8_t value) {
    (void)context; (void)value;
}
static void WriteTimerTarget(void *context, unsigned timer, uint8_t value) {
    (void)context; (void)timer; (void)value;
}
static uint8_t ReadTimer(void *context, unsigned timer) {
    (void)context; (void)timer; return 0u;
}

static unsigned checks;
static int Check(int condition, const char *label) {
    ++checks;
    if (condition) return 1;
    fprintf(stderr, "FAIL %s\n", label);
    return 0;
}

int main(void) {
    static uint8_t aram[0x10000];
    Hardware state = {0};
    const Lufia2SpcHardware hardware = {
        &state, ReadPort, WritePort, ReadDsp, WriteDsp, Delay,
        WriteControl, WriteTimerTarget, ReadTimer
    };
    Lufia2SpcDriver driver;
    Lufia2SpcDriverStart(&driver, aram, &hardware);
    SpcRam *ram = (SpcRam *)aram;
    SpcVariables *vars = &ram->layout.vars;
    SpcSettings *settings = &ram->layout.settings;
    int failures = 0;

    settings->dsp_flags = 0x15u;
    settings->echo_delay = 0u;
    SpcSetupEcho(&driver);
    failures |= !Check(state.dsp[0x4du] == 0u && state.dsp[0x3cu] == 0u &&
                       state.dsp[0x2cu] == 0u && state.dsp[0x7du] == 0u &&
                       state.dsp[0x6du] == 0u && state.dsp[0x6cu] == 0x35u,
                       "zero delay disables echo and selects buffer page zero");
    failures |= !Check(state.delayed_cycles == 0u && settings->dsp_flags == 0x15u,
                       "zero delay skips buffer clearing and keeps noise-clock bits");

    for (unsigned address = 0xf800u; address < 0x10000u; ++address)
        aram[address] = 0xa5u;
    settings->echo_delay = 1u;
    settings->dsp_flags = 0x1bu;
    state.delayed_cycles = 0u;
    SpcSetupEcho(&driver);
    int all_cleared = 1;
    for (unsigned address = 0xf800u; address < 0x10000u; ++address)
        all_cleared &= aram[address] == 0u;
    failures |= !Check(state.dsp[0x7du] == 1u && state.dsp[0x6du] == 0xf8u &&
                       all_cleared,
                       "delay one reserves and clears eight pages at $F800-$FFFF");
    failures |= !Check(state.delayed_cycles == 8u * 3340u &&
                       settings->dsp_flags == 0x1bu && state.dsp[0x6cu] == 0x1bu,
                       "echo writes resume after per-page clear delay");

    vars->music_echo_voices = 0xffu;
    vars->effect_echo_voices = 0x82u;
    vars->music_owned_voices = 0x35u;
    SpcWriteEchoEnable(&driver);
    failures |= !Check(state.dsp[0x4du] == 0xb7u,
                       "echo-enable mask limits music voices but always includes effects");

    if (failures) {
        fprintf(stderr, "SPC echo-setup checks: %u with failures\n", checks);
        return 1;
    }
    printf("SPC echo-setup checks: %u passed (disabled, one-page buffer, ownership mask)\n",
           checks);
    return 0;
}
