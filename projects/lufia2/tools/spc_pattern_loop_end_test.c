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

static void SetPattern(SpcTracks *tracks, uint16_t address) {
    tracks->pattern_hi[0] = (uint8_t)(address >> 8);
    tracks->pattern_lo[0] = (uint8_t)address;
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
    int failures = 0;

    /* $FB body starts at +1; $FC 3 runs the body three times total. */
    SetPattern(tracks, 0x4520u);
    tracks->order_lo[0] = 0x40u;
    tracks->order_hi[0] = 0x44u;
    tracks->transpose[0] = 5u;
    vars->track_flags[0] = SPC_TRACK_ACTIVE;
    vars->track_wait[0] = 0u;
    aram[0x4520u] = 0xfbu;
    aram[0x4521u] = 0xfcu;
    aram[0x4522u] = 3u;
    aram[0x4523u] = 0xf3u;
    aram[0x4524u] = 2u;
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(tracks->loop_pattern_hi[0][0] == 0x45u &&
                       tracks->loop_pattern_lo[0][0] == 0x21u &&
                       tracks->loop_count[0][0] == 0u &&
                       tracks->loop_order_hi[0][0] == 0u,
                       "three-pass loop stores body, consumes repeats and clears level");
    failures |= !Check(tracks->pattern_lo[0] == 0x25u && vars->track_wait[0] == 2u &&
                       tracks->order_lo[0] == 0x40u && tracks->order_hi[0] == 0x44u,
                       "loop exits after FC operand and resumes following command");

    /* $FD enters the next pattern when order-list entry is not $FF. */
    SetPattern(tracks, 0x4520u);
    tracks->order_lo[0] = 0x40u;
    tracks->order_hi[0] = 0x44u;
    vars->track_flags[0] = SPC_TRACK_ACTIVE;
    vars->status |= SPC_STATUS_MUSIC_PLAYING;
    vars->track_wait[0] = 0u;
    aram[0x8du] = 7u;
    aram[0x4520u] = 0xfdu;
    aram[0x4442u] = 1u;
    aram[0x4443u] = 0x30u;
    aram[0x4530u] = 0xf3u;
    aram[0x4531u] = 2u;
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(tracks->order_lo[0] == 0x42u &&
                       tracks->pattern_hi[0] == 0x45u &&
                       tracks->pattern_lo[0] == 0x32u && aram[0x8du] == 8u,
                       "pattern end increments count and enters next order-list pattern");

    /* $FF at the following order entry deactivates the last active track. */
    SetPattern(tracks, 0x4520u);
    tracks->order_lo[0] = 0x40u;
    tracks->order_hi[0] = 0x44u;
    vars->track_flags[0] = SPC_TRACK_ACTIVE;
    vars->status |= SPC_STATUS_MUSIC_PLAYING;
    vars->track_wait[0] = 0u;
    aram[0x4520u] = 0xfdu;
    aram[0x4442u] = 0xffu;
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check((vars->track_flags[0] & SPC_TRACK_ACTIVE) == 0u &&
                       (vars->status & SPC_STATUS_MUSIC_PLAYING) == 0u,
                       "order-list terminator deactivates final track and music status");

    if (failures) {
        fprintf(stderr, "SPC pattern loop/end checks: %u with failures\n", checks);
        return 1;
    }
    printf("SPC pattern loop/end checks: %u passed (finite loop, next pattern, terminator)\n",
           checks);
    return 0;
}
