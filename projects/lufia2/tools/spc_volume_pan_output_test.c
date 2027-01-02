#include "spc/spc_driver_internal.h"
#include "spc/spc_ram.h"

#include <stdint.h>
#include <stdio.h>

typedef struct Hardware { uint8_t ports[4]; uint8_t dsp[128]; } Hardware;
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
    ram->layout.settings.music_volume = 0x80u;
    tracks->velocity[0] = 0x40u;
    tracks->volume[0] = 0x30u;
    int failures = 0;
    SpcUpdateTrackVolume(&driver, 0);
    failures |= !Check(tracks->mixed_volume[0] == 24u,
                       "music mixed volume scales oddified velocity and track volume by group");

    ram->layout.settings.effect_volume = 0x40u;
    tracks->velocity[8] = 0xffu;
    tracks->volume[8] = 0xffu;
    SpcUpdateTrackVolume(&driver, 8);
    failures |= !Check(tracks->mixed_volume[8] == 62u,
                       "effect track uses effect group volume and byte-oddified maxima");

    tracks->velocity[1] = 0x80u;
    tracks->volume[1] = 0x80u;
    ram->layout.settings.music_volume = 0xffu;
    SpcUpdateTrackVolume(&driver, 1);
    failures |= !Check(tracks->mixed_volume[1] == 0u,
                       "oddified raw volume bytes wrap at eight bits before products");

    /* Exhaust velocity and group bytes through the actual mixed-volume writer. */
    tracks->volume[2] = 0xffu;
    for (unsigned raw_velocity = 0; raw_velocity < 256u; ++raw_velocity) {
        tracks->velocity[2] = (uint8_t)raw_velocity;
        const uint8_t odd_velocity = (uint8_t)((raw_velocity << 1) | 1u);
        for (unsigned group = 0; group < 256u; ++group) {
            ram->layout.settings.music_volume = (uint8_t)group;
            SpcUpdateTrackVolume(&driver, 2);
            const uint8_t scaled_velocity =
                (uint8_t)(((uint16_t)odd_velocity * group) >> 8);
            const uint8_t expected = (uint8_t)((0xffu * scaled_velocity) >> 8);
            failures |= !Check(tracks->mixed_volume[2] == expected,
                               "all raw velocity/group byte pairs match mixed-volume scaling");
        }
    }
    tracks->velocity[2] = 0x7fu;
    ram->layout.settings.music_volume = 0xd3u;
    const uint8_t scaled_velocity =
        (uint8_t)(((uint16_t)0xffu * 0xd3u) >> 8);
    for (unsigned raw_volume = 0; raw_volume < 256u; ++raw_volume) {
        tracks->volume[2] = (uint8_t)raw_volume;
        SpcUpdateTrackVolume(&driver, 2);
        const uint8_t odd_volume = (uint8_t)((raw_volume << 1) | 1u);
        const uint8_t expected = (uint8_t)(((uint16_t)odd_volume * scaled_velocity) >> 8);
        failures |= !Check(tracks->mixed_volume[2] == expected,
                           "all raw track-volume bytes match final mixed-volume scaling");
    }

    /* Exercise every byte-valued pan position through the real DSP writer. */
    vars->track_flags[8] = SPC_TRACK_ACTIVE;
    tracks->vibrato_amount[8] = 0u;
    tracks->tremolo_value[8] = 0u;
    ram->layout.settings.music_fade = 0xffu;
    static const uint8_t pan_levels[] = {0u, 1u, 0x7fu, 0x80u, 0xffu};
    for (unsigned level_index = 0; level_index < sizeof(pan_levels); ++level_index) {
        const uint8_t level = pan_levels[level_index];
        tracks->mixed_volume[8] = level;
        for (unsigned raw_pan = 0; raw_pan < 256u; ++raw_pan) {
            const uint8_t pan = (uint8_t)raw_pan;
            tracks->pan[8] = pan;
            SpcWriteVolumes(&driver);

            uint8_t expected_left;
            uint8_t expected_right;
            if (pan == 0x40u) {
                expected_left = (uint8_t)(level >> 1);
                expected_right = expected_left;
            } else {
                const uint8_t doubled_pan = (uint8_t)(pan << 1);
                expected_right = (uint8_t)(((uint16_t)doubled_pan * level) >> 8);
                const uint8_t borrow = (pan & 0x80u) ? 0u : 1u;
                expected_left = (uint8_t)(level - expected_right - (1u - borrow));
            }
            failures |= !Check(state.dsp[0] == expected_left &&
                               state.dsp[1] == expected_right,
                               "all byte pan values match left/right byte arithmetic");
        }
    }
    vars->track_flags[8] = 0u;

    tracks->mixed_volume[0] = 128u;
    tracks->pan[0] = 0x40u;
    ram->layout.settings.music_fade = 0xffu;

    SpcWriteVolumes(&driver);
    failures |= !Check(state.dsp[0] == 63u && state.dsp[1] == 63u,
                       "center pan halves faded track level to both DSP channels");

    tracks->pan[0] = 0x20u;
    SpcWriteVolumes(&driver);
    failures |= !Check(state.dsp[0] == 96u && state.dsp[1] == 31u,
                       "left-biased pan uses byte-scaled right and complement left");

    tracks->pan[0] = 0x7fu;
    SpcWriteVolumes(&driver);
    failures |= !Check(state.dsp[0] == 1u && state.dsp[1] == 126u,
                       "right-biased pan preserves the source's byte rounding");

    vars->output_options = SPC_OUTPUT_MONO;
    vars->track_flags[0] |= SPC_TRACK_INVERT_LEFT | SPC_TRACK_INVERT_RIGHT;
    tracks->pan[0] = 0x20u;
    SpcWriteVolumes(&driver);
    failures |= !Check(state.dsp[0] == 63u && state.dsp[1] == 63u,
                       "mono mode centers channels and skips stereo inversion");

    vars->output_options = 0u;
    vars->track_flags[0] = SPC_TRACK_ACTIVE;
    tracks->pan[0] = 0x40u;
    tracks->mixed_volume[0] = 128u;
    vars->echo_phase_flags = SPC_ECHO_INVERT_LEFT;
    ram->layout.settings.music_fade = 0x80u;
    ram->layout.settings.echo_volume_right = 128u;
    ram->layout.settings.echo_volume_left = 64u;
    SpcWriteVolumes(&driver);
    failures |= !Check(state.dsp[0] == 32u && state.dsp[1] == 32u &&
                       state.dsp[0x3cu] == 64u && state.dsp[0x2cu] == 224u,
                       "stereo echo inversion negates only selected echo channel after fade");

    vars->track_flags[0] |= SPC_TRACK_INVERT_LEFT | SPC_TRACK_INVERT_RIGHT;
    vars->echo_phase_flags = SPC_ECHO_INVERT_LEFT | SPC_ECHO_INVERT_RIGHT;
    SpcWriteVolumes(&driver);
    failures |= !Check(state.dsp[0] == 224u && state.dsp[1] == 224u &&
                       state.dsp[0x3cu] == 192u && state.dsp[0x2cu] == 224u,
                       "stereo track and echo inversion use byte two's-complement on both channels");

    vars->track_flags[0] = SPC_TRACK_ACTIVE | SPC_TRACK_MUTED_BY_EFFECT;
    vars->echo_phase_flags = 0u;
    state.dsp[0] = 0x55u;
    state.dsp[1] = 0x66u;
    SpcWriteVolumes(&driver);
    failures |= !Check(state.dsp[0] == 0x55u && state.dsp[1] == 0x66u,
                       "effect-muted active track skips per-voice DSP volume writes");

    vars->track_flags[0] = 0u;
    vars->track_flags[8] = SPC_TRACK_ACTIVE;
    tracks->pan[8] = 0x40u;
    tracks->mixed_volume[8] = 128u;
    SpcWriteVolumes(&driver);
    failures |= !Check(state.dsp[0] == 64u && state.dsp[1] == 64u,
                       "effect track bypasses music fade when sharing DSP voice zero");

    vars->track_flags[0] = SPC_TRACK_ACTIVE;
    vars->track_flags[8] = 0u;
    tracks->pan[0] = 0x40u;
    tracks->mixed_volume[0] = 64u;
    ram->layout.settings.music_fade = 0xffu;
    tracks->vibrato_amount[0] = 0x40u;
    tracks->tremolo_value[0] = 0x40u;
    SpcWriteVolumes(&driver);
    failures |= !Check(state.dsp[0] == 39u && state.dsp[1] == 39u,
                       "positive tremolo raises centered volume by scaled sign-magnitude offset");

    tracks->tremolo_value[0] = 0xc0u;
    SpcWriteVolumes(&driver);
    failures |= !Check(state.dsp[0] == 24u && state.dsp[1] == 24u,
                       "negative tremolo subtracts scaled offset before center pan");

    tracks->mixed_volume[0] = 121u;
    tracks->tremolo_value[0] = 0x40u;
    SpcWriteVolumes(&driver);
    failures |= !Check(state.dsp[0] == 63u && state.dsp[1] == 63u,
                       "positive tremolo clamps raised level to $7F before pan");

    tracks->mixed_volume[0] = 255u;
    SpcWriteVolumes(&driver);
    failures |= !Check(state.dsp[0] == 30u && state.dsp[1] == 30u,
                       "positive tremolo byte addition wraps before sign-bit clamp test");

    vars->track_flags[0] = SPC_TRACK_ACTIVE | SPC_TRACK_MUTED_BY_EFFECT;
    vars->track_flags[8] = SPC_TRACK_ACTIVE;
    tracks->pan[8] = 0x40u;
    tracks->mixed_volume[8] = 128u;
    ram->layout.settings.music_fade = 0u;
    SpcWriteVolumes(&driver);
    failures |= !Check(state.dsp[0] == 64u && state.dsp[1] == 64u,
                       "effect takeover supplies volume on the muted music DSP voice");

    vars->track_flags[0] = SPC_TRACK_ACTIVE;
    vars->track_flags[8] = 0u;
    tracks->mixed_volume[0] = 100u;
    tracks->vibrato_amount[0] = 0u;
    tracks->tremolo_value[0] = 0u;
    ram->layout.settings.music_fade = 0x80u;
    SpcWriteVolumes(&driver);
    failures |= !Check(state.dsp[0] == 25u && state.dsp[1] == 25u,
                       "music volume retakes shared DSP voice with music fade restored");

    if (failures) {
        fprintf(stderr, "SPC volume-pan checks: %u with failures\n", checks);
        return 1;
    }
    printf("SPC volume-pan checks: %u passed (scaling, exhaustive pan, fade, mono, inversion)\n", checks);
    return 0;
}
