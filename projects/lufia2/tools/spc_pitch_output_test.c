#include "spc/spc_driver_internal.h"
#include "spc/spc_ram.h"

#include <stdint.h>
#include <stdio.h>

typedef struct Hardware {
    uint8_t ports[4];
    uint8_t dsp[128];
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
    (void)context; (void)cycles;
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

static uint16_t OutputPitch(const SpcVariables *vars) {
    return (uint16_t)(vars->track_output_pitch_lo[0] |
                      (vars->track_output_pitch_hi[0] << 8));
}

static void SetInputPitch(SpcVariables *vars, uint16_t pitch) {
    vars->track_pitch_lo[0] = (uint8_t)pitch;
    vars->track_pitch_hi[0] = (uint8_t)(pitch >> 8);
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
    SpcTracks *tracks = &ram->layout.tracks;
    vars->track_flags[0] = SPC_TRACK_ACTIVE;
    int failures = 0;

    SetInputPitch(vars, 0x123fu);
    tracks->pitch_scale[0] = 0x80u;
    tracks->vibrato_amount[0] = 0u;
    SpcWritePitches(&driver);
    failures |= !Check(OutputPitch(vars) == 0x1230u &&
                       state.dsp[2] == 0x30u && state.dsp[3] == 0x12u,
                       "scale $80 preserves pitch except low-nibble clear and writes DSP");

    tracks->pitch_scale[0] = 0u;
    SpcWritePitches(&driver);
    failures |= !Check(OutputPitch(vars) == 0x2470u,
                       "scale zero doubles the 16-bit input then clears low nibble");

    SetInputPitch(vars, 0x1234u);
    tracks->pitch_scale[0] = 0x40u;
    SpcWritePitches(&driver);
    failures |= !Check(OutputPitch(vars) == 0x0910u,
                       "fractional scale uses split byte products and truncation");

    SetInputPitch(vars, 0x1000u);
    tracks->pitch_scale[0] = 0x80u;
    tracks->vibrato_amount[0] = 0x80u;
    tracks->vibrato_value[0] = 0x20u;
    SpcWritePitches(&driver);
    failures |= !Check(OutputPitch(vars) == 0x1200u,
                       "positive sign-magnitude vibrato adds its scaled delta");
    tracks->vibrato_value[0] = 0xa0u;
    SpcWritePitches(&driver);
    failures |= !Check(OutputPitch(vars) == 0x0e00u,
                       "negative sign-magnitude vibrato subtracts the same delta");

    if (failures) {
        fprintf(stderr, "SPC pitch-output checks: %u with failures\n", checks);
        return 1;
    }
    printf("SPC pitch-output checks: %u passed (scale, vibrato, DSP registers)\n", checks);
    return 0;
}
