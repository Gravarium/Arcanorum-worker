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

int main(void) {
    static uint8_t aram[0x10000];
    Hardware state = {{0}};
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
    tracks->transpose[0] = 3u;
    vars->track_flags[0] = SPC_TRACK_ACTIVE;
    vars->track_wait[0] = 1u;
    aram[pattern] = 12u;
    aram[pattern + 1u] = 5u;
    aram[pattern + 2u] = 0u; /* gate zero: update note state without key-on */
    aram[pattern + 3u] = 9u;

    SpcMusicTick(&driver);
    int failures = 0;
    failures |= !Check(tracks->note[0] == 15u && tracks->length[0] == 5u &&
                       tracks->gate_time[0] == 0u && tracks->velocity[0] == 9u,
                       "long note decodes note, duration, gate and velocity");
    failures |= !Check(tracks->pattern_hi[0] == 0x45u &&
                       tracks->pattern_lo[0] == 0x24u && vars->track_wait[0] == 5u,
                       "long note advances four bytes and schedules its duration");

    tracks->pattern_lo[0] = 0x24u;
    vars->track_wait[0] = 1u;
    aram[pattern + 4u] = 0x80u; /* short note reuses previous timing fields */
    SpcMusicTick(&driver);
    failures |= !Check(tracks->note[0] == 3u && tracks->length[0] == 5u &&
                       tracks->gate_time[0] == 0u && tracks->velocity[0] == 9u,
                       "short note applies transpose and reuses prior timing");
    failures |= !Check(tracks->pattern_lo[0] == 0x25u && vars->track_wait[0] == 5u,
                       "short note advances one byte and schedules reused duration");
    failures |= !Check(vars->pending_key_on == 0u,
                       "zero gate fixture queues no key-on");

    vars->music_voice_enable = 1u;
    vars->track_flags[0] = SPC_TRACK_ACTIVE;
    tracks->tune_lo[0] = 1u;
    tracks->tune_hi[0] = 0u;
    aram[0x436au] = 0x80u; /* semitone 8 pitch low after transpose */
    aram[0x4376u] = 0x20u; /* semitone 8 pitch high */
    tracks->pattern_lo[0] = 0x25u;
    aram[pattern + 5u] = 5u;
    aram[pattern + 6u] = 7u;
    aram[pattern + 7u] = 3u;
    aram[pattern + 8u] = 0x40u;
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(tracks->note[0] == 8u && vars->pending_key_on == 1u &&
                       vars->track_wait[0] == 7u && vars->track_gate[0] == 3u,
                       "positive gate queues first note and starts duration/gate countdowns");

    vars->pending_key_on = 0u;
    tracks->pattern_lo[0] = 0x29u;
    aram[pattern + 9u] = 0x85u; /* tie: same pitch, prior gate still open */
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(tracks->note[0] == 8u && vars->pending_key_on == 0u &&
                       tracks->length[0] == 7u && tracks->gate_time[0] == 3u,
                       "same-pitch short note reuses timing and suppresses tied key-on");

    tracks->pattern_lo[0] = 0x2au;
    aram[pattern + 10u] = 0x86u; /* changed pitch: prior note must key off/on */
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(tracks->note[0] == 9u && vars->pending_key_on == 1u &&
                       vars->track_wait[0] == 7u && vars->track_gate[0] == 3u,
                       "different-pitch short note reuses timing and queues a new key-on");

    vars->pending_key_on = 0u;
    vars->track_flags[0] = SPC_TRACK_ACTIVE | SPC_TRACK_MUTED_BY_EFFECT;
    tracks->pattern_lo[0] = 0x2bu;
    aram[pattern + 11u] = 7u;
    aram[pattern + 12u] = 4u;
    aram[pattern + 13u] = 5u;
    aram[pattern + 14u] = 0x20u;
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(vars->pending_key_on == 0u && vars->track_wait[0] == 4u &&
                       vars->track_gate[0] == 5u,
                       "effect-muted track stores timing but does not queue a key-on");

    if (failures) {
        fprintf(stderr, "SPC pattern-note checks: %u with failures\n", checks);
        return 1;
    }
    printf("SPC pattern-note checks: %u passed (long/short note, transpose, cursor, wait)\n",
           checks);
    return 0;
}
