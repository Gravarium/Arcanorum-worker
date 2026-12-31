#include "lufia2/spc_driver.h"
#include "spc/spc_ram.h"

#include <stdint.h>
#include <stdio.h>

typedef struct Hardware {
    uint8_t cpu_ports[4];
    uint8_t spc_ports[4];
    uint8_t timer_targets[4];
    uint8_t last_control;
} Hardware;

static uint8_t ReadPort(void *context, unsigned port) {
    return ((Hardware *)context)->cpu_ports[port & 3u];
}
static void WritePort(void *context, unsigned port, uint8_t value) {
    ((Hardware *)context)->spc_ports[port & 3u] = value;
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
    ((Hardware *)context)->last_control = value;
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
    /* Isolate command $02 from boot/reset handshake and start with clean song RAM. */
    driver.step_count = 0u;

    aram[0x4403u] = 0x80u; /* tempo */
    for (unsigned track = 0u; track < SPC_MUSIC_TRACKS; ++track) {
        aram[0x4410u + track] = track == 0u ? SPC_TRACK_PERCUSSION : 0xffu;
        aram[0x4420u + 2u * track] = 0x40u;
        aram[0x4421u + 2u * track] = 0u;
    }
    aram[0x4419u] = 0u; /* no echo buffer */
    aram[0x4440u] = 0x83u; /* order-list transpose +3 */
    aram[0x4441u] = 0x01u; /* pattern page $45 */
    aram[0x4442u] = 0x20u; /* pattern low byte */

    state.cpu_ports[2] = 0x02u;
    state.cpu_ports[3] = 0x02u;
    Lufia2SpcDriverRun(&driver);
    int failures = 0;
    failures |= !Check(state.spc_ports[2] == 0xcdu && state.spc_ports[3] == 0xefu,
                       "play-song command acknowledgement");
    state.cpu_ports[2] = 0u;
    state.cpu_ports[3] = 0u;
    Lufia2SpcDriverRun(&driver);

    SpcRam *ram = (SpcRam *)aram;
    failures |= !Check(driver.wait == LUFIA2_SPC_WAIT_IDLE &&
                       driver.step_count == 0u &&
                       (ram->layout.vars.status & SPC_STATUS_MUSIC_PLAYING) != 0u,
                       "command $02 starts music and returns idle");
    failures |= !Check(ram->layout.vars.track_flags[0] ==
                           (SPC_TRACK_ACTIVE | SPC_TRACK_PERCUSSION) &&
                       (ram->layout.vars.track_flags[1] & SPC_TRACK_ACTIVE) == 0u,
                       "track mode activates only the percussion track");
    failures |= !Check(ram->layout.tracks.transpose[0] == 3u &&
                       ram->layout.tracks.order_lo[0] == 0x41u &&
                       ram->layout.tracks.pattern_hi[0] == 0x45u &&
                       ram->layout.tracks.pattern_lo[0] == 0x20u,
                       "order-list transpose advances into selected pattern");
    failures |= !Check(ram->layout.vars.track_wait[0] == 1u &&
                       ram->layout.vars.patterns_played[0] == 0u,
                       "new track starts at first pattern tick");
    failures |= !Check(state.timer_targets[0] == 0x80u &&
                       state.timer_targets[1] == 0x7du && state.last_control == 0x03u,
                       "song header sets tempo and enables both timers");
    failures |= !Check(state.spc_ports[2] == 0u && state.spc_ports[3] == 0u,
                       "driver clears command acknowledgement after host response");

    if (failures) {
        fprintf(stderr, "SPC song-start checks: %u with failures\n", checks);
        return 1;
    }
    printf("SPC song-start checks: %u passed (command $02, track mode, transpose/order, tempo)\n",
           checks);
    return 0;
}
