#include "spc/spc_driver_internal.h"
#include "spc/spc_ram.h"

#include <stdint.h>
#include <stdio.h>

typedef struct Hardware {
    uint8_t ports[4];
    uint8_t timer_targets[4];
    uint8_t controls[4];
    uint8_t dsp[256];
    unsigned control_count;
} Hardware;
static uint8_t ReadPort(void *context, unsigned port) {
    return ((Hardware *)context)->ports[port & 3u];
}
static void WritePort(void *context, unsigned port, uint8_t value) {
    ((Hardware *)context)->ports[port & 3u] = value;
}
static uint8_t ReadDsp(void *context, uint8_t reg) {
    return ((Hardware *)context)->dsp[reg];
}
static void WriteDsp(void *context, uint8_t reg, uint8_t value) {
    ((Hardware *)context)->dsp[reg] = value;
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

static void WriteExtendedWait(uint8_t *aram, uint16_t pattern, unsigned offset,
                              uint8_t command, uint8_t value) {
    aram[pattern + offset] = 0xffu;
    aram[pattern + offset + 1u] = command;
    aram[pattern + offset + 2u] = value;
    aram[pattern + offset + 3u] = 0xf3u;
    aram[pattern + offset + 4u] = 1u;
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
    SpcSettings *settings = &ram->layout.settings;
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

    tracks->pattern_lo[0] = 0x35u;
    vars->track_wait[0] = 0u;
    vars->track_flags[0] = 0u;
    ram->layout.instruments[0x12u] = (SpcInstrument){0x91u, 0x72u, 0x34u, 0x56u};
    aram[pattern + 21u] = 0xf7u; /* instrument: wait 2, ID $12 */
    aram[pattern + 22u] = 2u;
    aram[pattern + 23u] = 0x12u;
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(tracks->instrument[0] == 0x12u &&
                       tracks->tune_lo[0] == 0x34u && tracks->tune_hi[0] == 0x56u,
                       "instrument command installs the selected ARAM record");
    failures |= !Check(state.dsp[0x04u] == 0x12u &&
                       state.dsp[0x05u] == 0x91u && state.dsp[0x06u] == 0x72u,
                       "instrument command writes source and ADSR DSP registers");
    failures |= !Check(tracks->pattern_lo[0] == 0x38u && vars->track_wait[0] == 2u,
                       "instrument command advances three bytes and stores wait");

    tracks->pattern_lo[0] = 0x38u;
    vars->track_wait[0] = 0u;
    vars->track_flags[0] = SPC_TRACK_MUTED_BY_EFFECT;
    tracks->tune_lo[0] = 0xaau;
    tracks->tune_hi[0] = 0xbbu;
    state.dsp[0x04u] = 0xc1u;
    state.dsp[0x05u] = 0xc2u;
    state.dsp[0x06u] = 0xc3u;
    ram->layout.instruments[0x13u] = (SpcInstrument){0x81u, 0x62u, 0x43u, 0x24u};
    aram[pattern + 24u] = 0xf7u; /* muted instrument: wait 1, ID $13 */
    aram[pattern + 25u] = 1u;
    aram[pattern + 26u] = 0x13u;
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(tracks->instrument[0] == 0x13u &&
                       tracks->tune_lo[0] == 0xaau && tracks->tune_hi[0] == 0xbbu,
                       "muted instrument command stores ID without loading instrument tuning");
    failures |= !Check(state.dsp[0x04u] == 0xc1u &&
                       state.dsp[0x05u] == 0xc2u && state.dsp[0x06u] == 0xc3u &&
                       tracks->pattern_lo[0] == 0x3bu && vars->track_wait[0] == 1u,
                       "muted instrument command preserves DSP registers and advances");

    tracks->pattern_lo[0] = 0x3bu;
    vars->track_wait[0] = 0u;
    vars->track_flags[0] = 0u;
    vars->music_owned_voices = 0x0fu;
    vars->music_echo_voices = 0x80u;
    vars->effect_echo_voices = 0x02u;
    aram[pattern + 27u] = 0xffu; /* extended echo on */
    aram[pattern + 28u] = 3u;
    aram[pattern + 29u] = 0u;
    aram[pattern + 30u] = 0xf3u; /* stop at following one-tick wait */
    aram[pattern + 31u] = 1u;
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(vars->music_echo_voices == 0x81u &&
                       vars->effect_echo_voices == 0x02u && state.dsp[0x4du] == 0x03u,
                       "extended echo-on adds the music voice and writes owned combined mask");
    failures |= !Check(tracks->pattern_lo[0] == 0x40u && vars->track_wait[0] == 1u,
                       "extended echo-on consumes its two parameters and following wait");

    tracks->pattern_lo[0] = 0x40u;
    vars->track_wait[0] = 0u;
    aram[pattern + 32u] = 0xffu; /* extended echo off */
    aram[pattern + 33u] = 4u;
    aram[pattern + 34u] = 0u;
    aram[pattern + 35u] = 0xf3u;
    aram[pattern + 36u] = 1u;
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(vars->music_echo_voices == 0x80u &&
                       vars->effect_echo_voices == 0x02u && state.dsp[0x4du] == 0x02u,
                       "extended echo-off removes the music voice and preserves other masks");
    failures |= !Check(tracks->pattern_lo[0] == 0x45u && vars->track_wait[0] == 1u,
                       "extended echo-off consumes its parameters and following wait");

    tracks->pattern_lo[0] = 0x45u;
    vars->track_wait[0] = 0u;
    state.dsp[0x7du] = 0xa5u;
    aram[pattern + 37u] = 0xffu; /* extended echo delay */
    aram[pattern + 38u] = 0u;
    aram[pattern + 39u] = 6u;
    aram[pattern + 40u] = 0xf3u;
    aram[pattern + 41u] = 1u;
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(settings->echo_delay == 6u && state.dsp[0x7du] == 0xa5u,
                       "extended echo-delay updates setup state without immediate DSP write");
    failures |= !Check(tracks->pattern_lo[0] == 0x4au && vars->track_wait[0] == 1u,
                       "extended echo-delay consumes its parameters and following wait");

    tracks->pattern_lo[0] = 0x4au;
    vars->track_wait[0] = 0u;
    aram[pattern + 42u] = 0xffu; /* extended echo feedback */
    aram[pattern + 43u] = 1u;
    aram[pattern + 44u] = 0xc7u;
    aram[pattern + 45u] = 0xf3u;
    aram[pattern + 46u] = 1u;
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(settings->echo_feedback == 0xc7u && state.dsp[0x0du] == 0xc7u,
                       "extended echo-feedback updates setup state and DSP register");
    failures |= !Check(tracks->pattern_lo[0] == 0x4fu && vars->track_wait[0] == 1u,
                       "extended echo-feedback consumes its parameters and following wait");

    tracks->pattern_lo[0] = 0x4fu;
    vars->track_wait[0] = 0u;
    settings->echo_filter = 1u;
    for (unsigned i = 0; i < 8u; ++i)
        aram[0x3fe5u + i] = (uint8_t)(0x80u + i);
    aram[pattern + 47u] = 0xffu; /* extended echo filter */
    aram[pattern + 48u] = 2u;
    aram[pattern + 49u] = 1u;
    aram[pattern + 50u] = 0xf3u;
    aram[pattern + 51u] = 1u;
    SpcProcessTrackEvents(&driver, 0);
    int filter_matches = 1;
    for (unsigned i = 0; i < 8u; ++i)
        filter_matches &= state.dsp[0x0fu + i * 0x10u] == (uint8_t)(0x80u + i);
    failures |= !Check(settings->echo_filter == 1u && filter_matches,
                       "extended echo-filter writes eight coefficients from selected ARAM preset");
    failures |= !Check(tracks->pattern_lo[0] == 0x54u && vars->track_wait[0] == 1u,
                       "extended echo-filter consumes its parameters and following wait");

    tracks->pattern_lo[0] = 0x54u;
    vars->track_wait[0] = 0u;
    state.dsp[0x05u] = 0xa0u;
    aram[pattern + 52u] = 0xffu; /* extended attack */
    aram[pattern + 53u] = 8u;
    aram[pattern + 54u] = 0xffu;
    aram[pattern + 55u] = 0xf3u;
    aram[pattern + 56u] = 1u;
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(state.dsp[0x05u] == 0xafu,
                       "extended attack replaces ADSR1 low nibble and preserves high nibble");
    failures |= !Check(tracks->pattern_lo[0] == 0x59u && vars->track_wait[0] == 1u,
                       "extended attack consumes parameters and following wait");

    tracks->pattern_lo[0] = 0x59u;
    vars->track_wait[0] = 0u;
    aram[pattern + 57u] = 0xffu; /* extended decay */
    aram[pattern + 58u] = 9u;
    aram[pattern + 59u] = 0xa3u;
    aram[pattern + 60u] = 0xf3u;
    aram[pattern + 61u] = 1u;
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(state.dsp[0x05u] == 0xbfu,
                       "extended decay swaps nibbles, sets ADSR mode, and preserves attack nibble");
    failures |= !Check(tracks->pattern_lo[0] == 0x5eu && vars->track_wait[0] == 1u,
                       "extended decay consumes parameters and following wait");

    tracks->pattern_lo[0] = 0x5eu;
    vars->track_wait[0] = 0u;
    state.dsp[0x06u] = 0x15u;
    aram[pattern + 62u] = 0xffu; /* extended sustain level */
    aram[pattern + 63u] = 10u;
    aram[pattern + 64u] = 0xa5u;
    aram[pattern + 65u] = 0xf3u;
    aram[pattern + 66u] = 1u;
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(state.dsp[0x06u] == 0xb5u,
                       "extended sustain-level maps high bits and preserves low ADSR2 bits");
    failures |= !Check(tracks->pattern_lo[0] == 0x63u && vars->track_wait[0] == 1u,
                       "extended sustain-level consumes parameters and following wait");

    tracks->pattern_lo[0] = 0x63u;
    vars->track_wait[0] = 0u;
    aram[pattern + 67u] = 0xffu; /* extended sustain rate */
    aram[pattern + 68u] = 11u;
    aram[pattern + 69u] = 0xffu;
    aram[pattern + 70u] = 0xf3u;
    aram[pattern + 71u] = 1u;
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(state.dsp[0x06u] == 0xbfu,
                       "extended sustain-rate replaces low five ADSR2 bits");
    failures |= !Check(tracks->pattern_lo[0] == 0x68u && vars->track_wait[0] == 1u,
                       "extended sustain-rate consumes parameters and following wait");

    tracks->pattern_lo[0] = 0x68u;
    vars->track_wait[0] = 0u;
    aram[pattern + 72u] = 0xffu; /* extended envelope setting */
    aram[pattern + 73u] = 12u;
    aram[pattern + 74u] = 0xd6u;
    aram[pattern + 75u] = 0xf3u;
    aram[pattern + 76u] = 1u;
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(tracks->envelope_setting[0] == 0x96u,
                       "extended envelope stores marker plus masked five-bit setting");
    failures |= !Check(tracks->pattern_lo[0] == 0x6du && vars->track_wait[0] == 1u,
                       "extended envelope consumes parameters and following wait");

    settings->master_volume = 0x80u;
    tracks->pattern_lo[0] = 0x6du;
    vars->track_wait[0] = 0u;
    WriteExtendedWait(aram, pattern, 77u, 13u, 0xa5u);
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(settings->echo_volume_right == 0xa5u &&
                       settings->echo_volume_left == 0xa5u,
                       "extended echo-volume scales and assigns both channels");
    failures |= !Check(tracks->pattern_lo[0] == 0x72u && vars->track_wait[0] == 1u,
                       "extended echo-volume consumes parameters and following wait");

    tracks->pattern_lo[0] = 0x72u;
    vars->track_wait[0] = 0u;
    settings->echo_volume_right = 0x11u;
    settings->echo_volume_left = 0x22u;
    WriteExtendedWait(aram, pattern, 82u, 14u, 0x37u);
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(settings->echo_volume_right == 0x37u &&
                       settings->echo_volume_left == 0x22u,
                       "extended right echo-volume changes only the right channel");

    tracks->pattern_lo[0] = 0x77u;
    vars->track_wait[0] = 0u;
    WriteExtendedWait(aram, pattern, 87u, 15u, 0x49u);
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(settings->echo_volume_right == 0x37u &&
                       settings->echo_volume_left == 0x49u,
                       "extended left echo-volume changes only the left channel");

    tracks->pattern_lo[0] = 0x7cu;
    vars->track_wait[0] = 0u;
    settings->dsp_flags = 0xa0u;
    WriteExtendedWait(aram, pattern, 92u, 16u, 0xffu);
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(settings->dsp_flags == 0xbfu && state.dsp[0x6cu] == 0xbfu,
                       "extended noise-clock updates only the low five DSP flag bits");

    tracks->pattern_lo[0] = 0x81u;
    vars->track_wait[0] = 0u;
    vars->music_owned_voices = 0x0fu;
    vars->music_noise_voices = 0x80u;
    vars->effect_noise_voices = 0x02u;
    WriteExtendedWait(aram, pattern, 97u, 17u, 0u);
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(vars->music_noise_voices == 0x81u &&
                       vars->effect_noise_voices == 0x02u && state.dsp[0x3du] == 0x03u,
                       "extended noise-on sets owned music voice and preserves effect mask");

    tracks->pattern_lo[0] = 0x86u;
    vars->track_wait[0] = 0u;
    WriteExtendedWait(aram, pattern, 102u, 18u, 0u);
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(vars->music_noise_voices == 0x80u &&
                       vars->effect_noise_voices == 0x02u && state.dsp[0x3du] == 0x02u,
                       "extended noise-off clears music voice and retains effect mask");

    tracks->pattern_lo[0] = 0x8bu;
    vars->track_wait[0] = 0u;
    vars->music_pitch_mod_voices = 0x80u;
    vars->effect_pitch_mod_voices = 0x01u;
    WriteExtendedWait(aram, pattern, 107u, 19u, 0u);
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(vars->music_pitch_mod_voices == 0x81u &&
                       vars->effect_pitch_mod_voices == 0x01u && state.dsp[0x2du] == 0x01u,
                       "extended pitch-modulation-on applies owned voice mask");

    tracks->pattern_lo[0] = 0x90u;
    vars->track_wait[0] = 0u;
    WriteExtendedWait(aram, pattern, 112u, 20u, 0u);
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(vars->music_pitch_mod_voices == 0x80u &&
                       vars->effect_pitch_mod_voices == 0x01u && state.dsp[0x2du] == 0x01u,
                       "extended pitch-modulation-off clears music voice and keeps effect mask");

    tracks->pattern_lo[0] = 0x95u;
    vars->track_wait[0] = 0u;
    WriteExtendedWait(aram, pattern, 117u, 21u, 0x31u);
    SpcProcessTrackEvents(&driver, 0);
    tracks->pattern_lo[0] = 0x9au;
    vars->track_wait[0] = 0u;
    WriteExtendedWait(aram, pattern, 122u, 22u, 0x42u);
    SpcProcessTrackEvents(&driver, 0);
    tracks->pattern_lo[0] = 0x9fu;
    vars->track_wait[0] = 0u;
    WriteExtendedWait(aram, pattern, 127u, 23u, 0x53u);
    SpcProcessTrackEvents(&driver, 0);
    tracks->pattern_lo[0] = 0xa4u;
    vars->track_wait[0] = 0u;
    WriteExtendedWait(aram, pattern, 132u, 24u, 0x64u);
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(tracks->tremolo_depth[0] == 0x31u &&
                       tracks->vibrato_depth[0] == 0x42u &&
                       tracks->tremolo_speed[0] == 0x53u &&
                       tracks->vibrato_speed[0] == 0x64u,
                       "extended modulation depth/speed commands store raw bytes");
    failures |= !Check(tracks->pattern_lo[0] == 0xa9u && vars->track_wait[0] == 1u,
                       "extended modulation commands advance through waits");

    vars->track_flags[0] = 0x83u;
    tracks->pattern_lo[0] = 0xa9u;
    vars->track_wait[0] = 0u;
    WriteExtendedWait(aram, pattern, 137u, 25u, 0u);
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(vars->track_flags[0] == 0xa3u,
                       "extended left inversion sets its bit and preserves other track flags");
    tracks->pattern_lo[0] = 0xaeu;
    vars->track_wait[0] = 0u;
    WriteExtendedWait(aram, pattern, 142u, 26u, 0u);
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(vars->track_flags[0] == 0xe3u,
                       "extended right inversion sets its bit independently");
    tracks->pattern_lo[0] = 0xb3u;
    vars->track_wait[0] = 0u;
    WriteExtendedWait(aram, pattern, 147u, 27u, 0u);
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(vars->track_flags[0] == 0x83u,
                       "extended no-inversion clears only the two inversion bits");

    vars->echo_phase_flags = 0x84u;
    tracks->pattern_lo[0] = 0xb8u;
    vars->track_wait[0] = 0u;
    WriteExtendedWait(aram, pattern, 152u, 28u, 0u);
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(vars->echo_phase_flags == 0x94u,
                       "extended left echo inversion preserves unrelated phase flags");
    tracks->pattern_lo[0] = 0xbdu;
    vars->track_wait[0] = 0u;
    WriteExtendedWait(aram, pattern, 157u, 29u, 0u);
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(vars->echo_phase_flags == 0x9cu,
                       "extended right echo inversion sets its bit independently");
    tracks->pattern_lo[0] = 0xc2u;
    vars->track_wait[0] = 0u;
    WriteExtendedWait(aram, pattern, 162u, 30u, 0u);
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(vars->echo_phase_flags == 0x84u,
                       "extended no-echo-inversion clears only left/right phase bits");

    tracks->pattern_lo[0] = 0xc7u;
    vars->track_wait[0] = 0u;
    WriteExtendedWait(aram, pattern, 167u, 5u, 0x12u);
    SpcProcessTrackEvents(&driver, 0);
    tracks->pattern_lo[0] = 0xccu;
    vars->track_wait[0] = 0u;
    WriteExtendedWait(aram, pattern, 172u, 6u, 0x34u);
    SpcProcessTrackEvents(&driver, 0);
    tracks->pattern_lo[0] = 0xd1u;
    vars->track_wait[0] = 0u;
    WriteExtendedWait(aram, pattern, 177u, 7u, 0x56u);
    SpcProcessTrackEvents(&driver, 0);
    failures |= !Check(tracks->pattern_lo[0] == 0xd6u && vars->track_wait[0] == 1u &&
                       vars->echo_phase_flags == 0x84u && vars->track_flags[0] == 0x83u,
                       "extended no-op commands consume operands without state changes");

    settings->echo_delay = 0x44u;
    settings->echo_feedback = 0x55u;
    vars->echo_phase_flags = 0x84u;
    vars->track_flags[0] = 0x83u;
    state.dsp[0x0du] = 0x66u;
    const uint8_t invalid_extended[] = {31u, 32u, 0xffu};
    for (unsigned i = 0; i < sizeof(invalid_extended); ++i) {
        const uint8_t cursor = (uint8_t)(0xd6u + i * 5u);
        tracks->pattern_lo[0] = cursor;
        vars->track_wait[0] = 0u;
        WriteExtendedWait(aram, pattern, 182u + i * 5u,
                          invalid_extended[i], (uint8_t)(0xa0u + i));
        SpcProcessTrackEvents(&driver, 0);
        failures |= !Check(tracks->pattern_lo[0] == (uint8_t)(cursor + 5u) &&
                           vars->track_wait[0] == 1u,
                           "out-of-range extended command consumes its operand and next wait");
        failures |= !Check(settings->echo_delay == 0x44u &&
                           settings->echo_feedback == 0x55u &&
                           vars->echo_phase_flags == 0x84u &&
                           vars->track_flags[0] == 0x83u && state.dsp[0x0du] == 0x66u,
                           "out-of-range extended command leaves checked state unchanged");
    }

    const uint8_t disabled_commands[] = {0xf5u, 0xf8u, 0xf9u, 0xfau};
    for (unsigned i = 0; i < sizeof(disabled_commands); ++i) {
        const uint8_t cursor = (uint8_t)(0xe5u + i * 3u);
        const unsigned offset = 197u + i * 3u;
        tracks->pattern_lo[0] = cursor;
        vars->track_wait[0] = 0u;
        aram[pattern + offset] = disabled_commands[i];
        aram[pattern + offset + 1u] = 0xf3u;
        aram[pattern + offset + 2u] = 1u;
        SpcProcessTrackEvents(&driver, 0);
        failures |= !Check(tracks->pattern_lo[0] == (uint8_t)(cursor + 3u) &&
                           vars->track_wait[0] == 1u,
                           "disabled command advances one byte before the next wait");
        failures |= !Check(settings->echo_delay == 0x44u &&
                           settings->echo_feedback == 0x55u &&
                           vars->echo_phase_flags == 0x84u &&
                           vars->track_flags[0] == 0x83u,
                           "disabled command does not alter checked extended-command state");
    }

    /* Compose every native pan operand through the parser and DSP volume writer. */
    const uint16_t pan_pattern = 0x4600u;
    for (unsigned track = 0; track < SPC_TRACK_COUNT; ++track)
        vars->track_flags[track] = 0u;
    vars->track_flags[0] = SPC_TRACK_ACTIVE;
    vars->output_options = 0u;
    tracks->mixed_volume[0] = 128u;
    tracks->vibrato_amount[0] = 0u;
    tracks->tremolo_value[0] = 0u;
    settings->music_fade = 0xffu;
    for (unsigned raw_pan = 0; raw_pan < 256u; ++raw_pan) {
        tracks->pattern_hi[0] = (uint8_t)(pan_pattern >> 8);
        tracks->pattern_lo[0] = (uint8_t)pan_pattern;
        vars->track_wait[0] = 0u;
        aram[pan_pattern] = 0xf2u;
        aram[pan_pattern + 1u] = 0u;
        aram[pan_pattern + 2u] = (uint8_t)raw_pan;
        aram[pan_pattern + 3u] = 0xf3u;
        aram[pan_pattern + 4u] = 1u;

        SpcProcessTrackEvents(&driver, 0);
        SpcWriteVolumes(&driver);

        const uint8_t pan = (uint8_t)raw_pan;
        uint8_t expected_left;
        uint8_t expected_right;
        if (pan == 0x40u) {
            expected_left = 63u;
            expected_right = 63u;
        } else {
            const uint8_t doubled_pan = (uint8_t)(pan << 1);
            expected_right = (uint8_t)(((uint16_t)doubled_pan * 127u) >> 8);
            const uint8_t borrow = (pan & 0x80u) ? 0u : 1u;
            expected_left = (uint8_t)(127u - expected_right - (1u - borrow));
        }
        failures |= !Check(tracks->pan[0] == pan && tracks->pattern_lo[0] == 5u &&
                           vars->track_wait[0] == 1u,
                           "all pan operands parse and advance through following wait");
        failures |= !Check(state.dsp[0] == expected_left && state.dsp[1] == expected_right,
                           "parsed pan operand reaches expected stereo DSP channel levels");
    }

    /* Compose every native volume operand through mixing, fade, and DSP output. */
    tracks->velocity[0] = 0xffu;
    tracks->pan[0] = 0x40u;
    settings->music_volume = 0xffu;
    settings->music_fade = 0xffu;
    for (unsigned raw_volume = 0; raw_volume < 256u; ++raw_volume) {
        tracks->pattern_hi[0] = (uint8_t)(pan_pattern >> 8);
        tracks->pattern_lo[0] = (uint8_t)pan_pattern;
        vars->track_wait[0] = 0u;
        aram[pan_pattern] = 0xf1u;
        aram[pan_pattern + 1u] = 0u;
        aram[pan_pattern + 2u] = (uint8_t)raw_volume;
        aram[pan_pattern + 3u] = 0xf3u;
        aram[pan_pattern + 4u] = 1u;

        SpcProcessTrackEvents(&driver, 0);
        SpcWriteVolumes(&driver);

        const uint8_t odd_volume = (uint8_t)((raw_volume << 1) | 1u);
        const uint8_t scaled_velocity = (uint8_t)((0xffu * 0xffu) >> 8);
        const uint8_t mixed_volume =
            (uint8_t)(((uint16_t)odd_volume * scaled_velocity) >> 8);
        const uint8_t faded_volume = (uint8_t)(((uint16_t)mixed_volume * 0xffu) >> 8);
        const uint8_t expected_channel = (uint8_t)(faded_volume >> 1);
        failures |= !Check(tracks->volume[0] == (uint8_t)raw_volume &&
                           tracks->mixed_volume[0] == mixed_volume &&
                           tracks->pattern_lo[0] == 5u && vars->track_wait[0] == 1u,
                           "all volume operands update track, mix, and following wait cursor");
        failures |= !Check(state.dsp[0] == expected_channel &&
                           state.dsp[1] == expected_channel,
                           "parsed volume reaches centered faded DSP channel levels");
    }

    if (failures) {
        fprintf(stderr, "SPC pattern-command checks: %u with failures\n", checks);
        return 1;
    }
    printf("SPC pattern-command checks: %u passed (volume, pan, wait, vibrato, tempo, scale, instrument, mute, and echo setup/mask commands)\n",
           checks);
    return 0;
}
