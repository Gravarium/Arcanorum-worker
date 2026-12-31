#include "spc/spc_driver_internal.h"
#include "spc/spc_ram.h"

#include <stdint.h>
#include <stdio.h>

typedef struct Hardware {
    uint8_t ports[4];
    uint8_t timer_targets[4];
    uint8_t controls[4];
    unsigned control_count;
} Hardware;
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
    Hardware *hardware = context;
    if (hardware->control_count < sizeof(hardware->controls))
        hardware->controls[hardware->control_count] = value;
    ++hardware->control_count;
}
static void WriteTimerTarget(void *context, unsigned timer, uint8_t value) {
    Hardware *hardware = context;
    if (timer < sizeof(hardware->timer_targets))
        hardware->timer_targets[timer] = value;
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
    SpcTracks *tracks = &ram->layout.tracks;
    const uint16_t pattern = 0x4520u;
    tracks->pattern_hi[0] = (uint8_t)(pattern >> 8);
    tracks->pattern_lo[0] = (uint8_t)pattern;
    aram[pattern] = 0xf1u; /* volume: wait 0, value $44 */
    aram[pattern + 1u] = 0u;
    aram[pattern + 2u] = 0x44u;
    aram[pattern + 3u] = 0xf2u; /* pan: wait 0, value $66 */
    aram[pattern + 4u] = 0u;
    aram[pattern + 5u] = 0x66u;
    aram[pattern + 6u] = 0xf3u; /* wait: one tick */
    aram[pattern + 7u] = 1u;

    SpcProcessTrackEvents(&driver, 0);
    int failures = 0;
    failures |= !Check(tracks->volume[0] == 0x44u && tracks->pan[0] == 0x66u,
                       "zero-wait volume and pan commands apply in order");
    failures |= !Check(tracks->pattern_hi[0] == 0x45u &&
                       tracks->pattern_lo[0] == 0x28u,
                       "parser advances over both three-byte commands and wait");
    failures |= !Check(vars->track_wait[0] == 1u,
                       "wait command stores its one-tick delay");

    tracks->pattern_lo[0] = 0x28u;
    vars->track_wait[0] = 0u;
    aram[pattern + 8u] = 0xf3u;
    aram[pattern + 9u] = 0u;
    aram[pattern + 10u] = 0xf3u;
    aram[pattern + 11u] = 3u;
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(tracks->pattern_lo[0] == 0x2cu && vars->track_wait[0] == 3u,
                       "zero wait chains into the next wait command");

    tracks->pattern_lo[0] = 0x2cu;
    vars->track_wait[0] = 0u;
    tracks->vibrato_phase[0] = 9u;
    tracks->tremolo_phase[0] = 7u;
    tracks->vibrato_amount[0] = 0u;
    aram[pattern + 12u] = 0xf0u; /* vibrato: immediate, amount $22 */
    aram[pattern + 13u] = 0u;
    aram[pattern + 14u] = 0x22u;
    aram[pattern + 15u] = 0xf4u; /* tempo: immediate, target $99 */
    aram[pattern + 16u] = 0u;
    aram[pattern + 17u] = 0x99u;
    aram[pattern + 18u] = 0xf6u; /* pitch scale: wait 2, value $A0 */
    aram[pattern + 19u] = 2u;
    aram[pattern + 20u] = 0xa0u;
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(tracks->vibrato_amount[0] == 0x22u &&
                       tracks->vibrato_phase[0] == 0u &&
                       tracks->tremolo_phase[0] == 0u &&
                       tracks->pitch_scale[0] == 0xa0u &&
                       tracks->pattern_lo[0] == 0x35u && vars->track_wait[0] == 2u,
                       "vibrato and pitch-scale commands update track state and cursor");
    failures |= !Check(state.timer_targets[SPC_TIMER_TEMPO] == 0x99u &&
                       state.timer_targets[SPC_TIMER_EFFECTS] == 0x7du &&
                       state.control_count == 2u && state.controls[0] == 0u &&
                       state.controls[1] == 3u,
                       "tempo command reloads tempo/effect timers and reenables them");

    if (failures) {
        fprintf(stderr, "SPC pattern-command checks: %u with failures\n", checks);
        return 1;
    }
    printf("SPC pattern-command checks: %u passed (volume, pan, wait, vibrato, tempo, scale)\n",
           checks);
    return 0;
}
