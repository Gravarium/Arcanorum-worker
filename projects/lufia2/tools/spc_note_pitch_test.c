#include "spc/spc_driver_internal.h"
#include "spc/spc_ram.h"

#include <stdint.h>
#include <stdio.h>

typedef struct Hardware { uint8_t ports[4]; } Hardware;
static uint8_t ReadPort(void *context, unsigned port) {
    return ((Hardware *)context)->ports[port & 3u];
}
static void WritePort(void *context, unsigned port, uint8_t value) {
    ((Hardware *)context)->ports[port & 3u] = value;
}
static uint8_t ReadDsp(void *context, uint8_t reg) {
    (void)context; (void)reg; return 0u;
}
static void WriteDsp(void *context, uint8_t reg, uint8_t value) {
    (void)context; (void)reg; (void)value;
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
    return (uint16_t)(vars->track_pitch_lo[0] | (vars->track_pitch_hi[0] << 8));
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
    /* Synthetic base pitch 0x2080 for semitone 2; tune bytes $01/$00 preserve the computed pitch. */
    aram[0x4364u] = 0x80u;
    aram[0x4370u] = 0x20u;
    tracks->tune_lo[0] = 1u;
    tracks->tune_hi[0] = 0u;
    int failures = 0;

    tracks->note[0] = 86u; /* octave 7, semitone 2 */
    SpcSetNotePitch(&driver, 0);
    failures |= !Check(OutputPitch(vars) == 0x1040u,
                       "octave seven halves synthetic octave-eight base once");

    tracks->note[0] = 98u; /* octave 8, semitone 2 */
    SpcSetNotePitch(&driver, 0);
    failures |= !Check(OutputPitch(vars) == 0u,
                       "octave-eight source path shifts until the nonzero base reaches zero");

    /* A zero high table byte bypasses the octave-halving loop. */
    aram[0x4362u] = 0xa0u;
    aram[0x436eu] = 0u;
    tracks->note[0] = 0u;
    SpcSetNotePitch(&driver, 0);
    failures |= !Check(OutputPitch(vars) == 0x00a0u,
                       "zero high table byte leaves the low-byte pitch unhalved");

    if (failures) {
        fprintf(stderr, "SPC note-pitch checks: %u with failures\n", checks);
        return 1;
    }
    printf("SPC note-pitch checks: %u passed (table select, octave shift, tuning)\n",
           checks);
    return 0;
}
