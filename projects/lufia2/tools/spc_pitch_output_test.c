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

    /* Exhaust the 16-bit pitch domain at the scale transition/boundary values. */
    static const uint8_t pitch_scales[] = {0u, 1u, 0x7fu, 0x80u, 0x81u, 0xffu};
    tracks->vibrato_amount[0] = 0u;
    for (unsigned scale_index = 0;
         scale_index < sizeof(pitch_scales) / sizeof(pitch_scales[0]);
         ++scale_index) {
        const uint8_t scale = pitch_scales[scale_index];
        tracks->pitch_scale[0] = scale;
        for (unsigned raw_pitch = 0; raw_pitch < 65536u; ++raw_pitch) {
            SetInputPitch(vars, (uint16_t)raw_pitch);
            SpcWritePitches(&driver);
            uint16_t expected;
            if (scale == 0u) {
                expected = (uint16_t)((uint16_t)(raw_pitch << 1) & 0xfff0u);
            } else if (scale == 0x80u) {
                expected = (uint16_t)(raw_pitch & 0xfff0u);
            } else {
                expected = (uint16_t)(((uint32_t)raw_pitch * scale) >> 7);
                expected &= 0xfff0u;
            }
            failures |= !Check(OutputPitch(vars) == expected,
                               "all 16-bit pitches match selected scale boundaries");
        }
    }

    static const uint16_t pitch_edges[] = {
        0x0000u, 0x0001u, 0x000fu, 0x0010u,
        0x7fffu, 0x8000u, 0xfff0u, 0xffffu
    };
    for (unsigned scale = 0; scale < 256u; ++scale) {
        tracks->pitch_scale[0] = (uint8_t)scale;
        for (unsigned edge = 0; edge < sizeof(pitch_edges) / sizeof(pitch_edges[0]); ++edge) {
            const uint16_t pitch = pitch_edges[edge];
            SetInputPitch(vars, pitch);
            SpcWritePitches(&driver);
            uint16_t expected;
            if (scale == 0u) {
                expected = (uint16_t)(pitch << 1);
            } else if (scale == 0x80u) {
                expected = (uint16_t)(pitch & 0xfff0u);
            } else {
                expected = (uint16_t)(((uint32_t)pitch * scale) >> 7);
            }
            expected &= 0xfff0u;
            failures |= !Check(OutputPitch(vars) == expected,
                               "all scale bytes match pitch boundary and wrap cases");
        }
    }

    /* Exhaust every vibrato amount/value pair at pitch under/overflow edges. */
    static const uint16_t vibrato_pitches[] = {
        0x0000u, 0x0100u, 0x7ff0u, 0xfff0u, 0xffffu
    };
    tracks->pitch_scale[0] = 0x80u;
    for (unsigned pitch_index = 0;
         pitch_index < sizeof(vibrato_pitches) / sizeof(vibrato_pitches[0]);
         ++pitch_index) {
        const uint16_t pitch = (uint16_t)(vibrato_pitches[pitch_index] & 0xfff0u);
        SetInputPitch(vars, vibrato_pitches[pitch_index]);
        for (unsigned raw_vibrato = 0; raw_vibrato < 256u; ++raw_vibrato) {
            tracks->vibrato_value[0] = (uint8_t)raw_vibrato;
            const uint8_t doubled_vibrato = (uint8_t)(raw_vibrato << 1);
            for (unsigned amount = 0; amount < 256u; ++amount) {
                tracks->vibrato_amount[0] = (uint8_t)amount;
                SpcWritePitches(&driver);
                const uint8_t depth = (uint8_t)(((uint16_t)doubled_vibrato * amount) >> 8);
                const uint8_t low_part = (uint8_t)(((uint16_t)depth * (pitch & 0xffu)) >> 8);
                const uint16_t delta = (uint16_t)(depth * (pitch >> 8) + low_part);
                const uint16_t expected = (raw_vibrato & 0x80u)
                    ? (uint16_t)(pitch - delta)
                    : (uint16_t)(pitch + delta);
                failures |= !Check(OutputPitch(vars) == expected,
                                   "all vibrato byte pairs match pitch edge arithmetic");
            }
        }
    }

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

    SetInputPitch(vars, 0xfff0u);
    tracks->pitch_scale[0] = 0x80u;
    tracks->vibrato_amount[0] = 0x80u;
    tracks->vibrato_value[0] = 0x20u;
    SpcWritePitches(&driver);
    failures |= !Check(OutputPitch(vars) == 0x1feeu,
                       "positive vibrato addition wraps in the 16-bit pitch domain");

    for (unsigned track = 0; track < SPC_TRACK_COUNT; ++track) {
        tracks->vibrato_amount[track] = 0u;
        tracks->tremolo_depth[track] = 0u;
    }
    for (unsigned i = 0; i < 128u; ++i)
        aram[0x437au + i] = (uint8_t)(i * 37u + 0x53u);
    tracks->vibrato_amount[0] = 1u;
    tracks->vibrato_depth[0] = 0xd7u;
    for (unsigned phase = 0; phase < 256u; ++phase) {
        for (unsigned speed = 0; speed < 256u; ++speed) {
            for (unsigned carry = 0; carry < 2u; ++carry) {
                tracks->vibrato_phase[0] = (uint8_t)phase;
                tracks->vibrato_speed[0] = (uint8_t)speed;
                tracks->vibrato_carry[0] = (uint8_t)carry;
                SpcUpdateModulation(&driver);
                const uint8_t sum = (uint8_t)(carry + speed);
                const uint8_t next_phase = (uint8_t)(phase + (sum >> 1));
                const uint8_t sine = aram[0x437au + (next_phase & 0x7fu)];
                const uint8_t magnitude = (uint8_t)(((uint16_t)sine * 0xd7u) >> 8);
                const uint8_t expected_value = (next_phase & 0x80u)
                    ? (uint8_t)(magnitude | 0x80u) : magnitude;
                failures |= !Check(tracks->vibrato_phase[0] == next_phase &&
                                   tracks->vibrato_carry[0] == (sum & 1u) &&
                                   tracks->vibrato_value[0] == expected_value,
                                   "all oscillator phase/speed/carry states follow byte arithmetic");
            }
        }
    }

    tracks->vibrato_speed[0] = 0u;
    tracks->vibrato_carry[0] = 0u;
    for (unsigned phase = 0; phase < 256u; ++phase) {
        for (unsigned depth = 0; depth < 256u; ++depth) {
            tracks->vibrato_phase[0] = (uint8_t)phase;
            tracks->vibrato_depth[0] = (uint8_t)depth;
            SpcUpdateModulation(&driver);
            const uint8_t sine = aram[0x437au + (phase & 0x7fu)];
            const uint8_t magnitude = (uint8_t)(((uint16_t)sine * depth) >> 8);
            const uint8_t expected_value = (phase & 0x80u)
                ? (uint8_t)(magnitude | 0x80u) : magnitude;
            failures |= !Check(tracks->vibrato_value[0] == expected_value,
                               "all oscillator phase/depth states match sine scaling");
        }
    }

    tracks->vibrato_amount[0] = 0x80u;
    tracks->vibrato_phase[0] = 0x7fu;
    tracks->vibrato_carry[0] = 1u;
    tracks->vibrato_speed[0] = 3u;
    tracks->vibrato_depth[0] = 0x80u;
    tracks->tremolo_phase[0] = 0xffu;
    tracks->tremolo_carry[0] = 1u;
    tracks->tremolo_speed[0] = 1u;
    tracks->tremolo_depth[0] = 0x80u;
    aram[0x437au] = 0x80u;
    aram[0x437bu] = 0xc0u;
    SpcUpdateModulation(&driver);
    failures |= !Check(tracks->vibrato_phase[0] == 0x81u &&
                       tracks->vibrato_carry[0] == 0u &&
                       tracks->vibrato_value[0] == 0xe0u,
                       "vibrato oscillator carries speed, crosses sign phase and scales sine byte");
    failures |= !Check(tracks->tremolo_phase[0] == 0u &&
                       tracks->tremolo_carry[0] == 0u &&
                       tracks->tremolo_value[0] == 0x40u,
                       "tremolo oscillator wraps phase at byte boundary and scales independently");

    tracks->tremolo_phase[0] = 0x33u;
    tracks->tremolo_carry[0] = 1u;
    tracks->tremolo_value[0] = 0x44u;
    tracks->tremolo_depth[0] = 0u;
    SpcUpdateModulation(&driver);
    failures |= !Check(tracks->tremolo_phase[0] == 0x33u &&
                       tracks->tremolo_carry[0] == 1u &&
                       tracks->tremolo_value[0] == 0x44u,
                       "zero tremolo depth suppresses tremolo oscillator step");

    tracks->vibrato_phase[0] = 0x22u;
    tracks->vibrato_carry[0] = 1u;
    tracks->vibrato_value[0] = 0x55u;
    tracks->tremolo_phase[0] = 0x66u;
    tracks->tremolo_carry[0] = 1u;
    tracks->tremolo_value[0] = 0x77u;
    tracks->vibrato_amount[0] = 0u;
    SpcUpdateModulation(&driver);
    failures |= !Check(tracks->vibrato_phase[0] == 0x22u &&
                       tracks->vibrato_carry[0] == 1u &&
                       tracks->vibrato_value[0] == 0x55u &&
                       tracks->tremolo_phase[0] == 0x66u &&
                       tracks->tremolo_carry[0] == 1u &&
                       tracks->tremolo_value[0] == 0x77u,
                       "zero vibrato amount suppresses both oscillator state updates");

    vars->track_flags[0] = SPC_TRACK_ACTIVE | SPC_TRACK_MUTED_BY_EFFECT;
    vars->track_flags[8] = SPC_TRACK_ACTIVE;
    SetInputPitch(vars, 0x1110u);
    vars->track_pitch_lo[8] = 0x30u;
    vars->track_pitch_hi[8] = 0x22u;
    tracks->pitch_scale[0] = 0x80u;
    tracks->pitch_scale[8] = 0x80u;
    tracks->vibrato_amount[0] = 0u;
    tracks->vibrato_amount[8] = 0u;
    vars->track_output_pitch_lo[0] = 0x77u;
    vars->track_output_pitch_hi[0] = 0x66u;
    SpcWritePitches(&driver);
    failures |= !Check(vars->track_output_pitch_lo[0] == 0x77u &&
                       vars->track_output_pitch_hi[0] == 0x66u &&
                       vars->track_output_pitch_lo[8] == 0x30u &&
                       vars->track_output_pitch_hi[8] == 0x22u &&
                       state.dsp[2] == 0x30u && state.dsp[3] == 0x22u,
                       "effect takeover writes effect-track pitch to muted music DSP voice");

    vars->track_flags[0] = SPC_TRACK_ACTIVE;
    SetInputPitch(vars, 0x3450u);
    SpcWritePitches(&driver);
    failures |= !Check(state.dsp[2] == 0x50u && state.dsp[3] == 0x34u &&
                       vars->track_output_pitch_lo[8] == 0x30u &&
                       vars->track_output_pitch_hi[8] == 0x22u,
                       "music pitch retakes shared DSP voice when music track is unmuted");

    if (failures) {
        fprintf(stderr, "SPC pitch-output checks: %u with failures\n", checks);
        return 1;
    }
    printf("SPC pitch-output checks: %u passed (scale, vibrato, DSP registers)\n", checks);
    return 0;
}
