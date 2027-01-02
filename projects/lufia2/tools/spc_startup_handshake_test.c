#include "lufia2/spc_driver.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct Hardware {
    uint8_t cpu_ports[4];
    uint8_t spc_ports[4];
    uint8_t controls[8];
    uint8_t timer_targets[4];
    uint8_t last_control;
    unsigned tempo_reads_remaining;
    unsigned control_writes;
    unsigned target_writes;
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
    (void)context;
    (void)reg; (void)value;
}
static void Delay(void *context, unsigned cycles) {
    (void)context; (void)cycles;
}
static void WriteControl(void *context, uint8_t value) {
    Hardware *hardware = context;
    hardware->last_control = value;
    if (hardware->control_writes < sizeof(hardware->controls))
        hardware->controls[hardware->control_writes] = value;
    ++hardware->control_writes;
}
static void WriteTimerTarget(void *context, unsigned timer, uint8_t value) {
    Hardware *hardware = context;
    if (timer < sizeof(hardware->timer_targets))
        hardware->timer_targets[timer] = value;
    ++hardware->target_writes;
}
static uint8_t ReadTimer(void *context, unsigned timer) {
    Hardware *hardware = context;
    if (timer == 0u && hardware->tempo_reads_remaining != 0u) {
        --hardware->tempo_reads_remaining;
        return 1u;
    }
    return 0u;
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
    /* The reset loop reads this terminator from the uploaded driver image. */
    aram[0x432bu] = 0xffu;
    Hardware hardware_state = {0};
    hardware_state.tempo_reads_remaining = 15u;
    const Lufia2SpcHardware hardware = {
        &hardware_state, ReadPort, WritePort, ReadDsp, WriteDsp, Delay,
        WriteControl, WriteTimerTarget, ReadTimer
    };
    Lufia2SpcDriver driver;
    Lufia2SpcDriverStart(&driver, aram, &hardware);
    Lufia2SpcDriverRun(&driver);

    int failures = 0;
    failures |= !Check(driver.wait == LUFIA2_SPC_WAIT_STARTUP_SIGNAL &&
                       driver.step_count == 2u &&
                       hardware_state.spc_ports[0] == 0xabu &&
                       hardware_state.spc_ports[1] == 0xcdu,
                       "DSP reset completes and startup signature is published");
    failures |= !Check(hardware_state.spc_ports[2] == 0u &&
                       hardware_state.spc_ports[3] == 0u,
                       "startup waits before the host signature reply");

    hardware_state.cpu_ports[2] = 0x67u;
    hardware_state.cpu_ports[3] = 0x89u;
    Lufia2SpcDriverRun(&driver);
    failures |= !Check(hardware_state.last_control == 0x82u &&
                       hardware_state.timer_targets[1] == 0x7du &&
                       driver.wait == LUFIA2_SPC_WAIT_ACKNOWLEDGE &&
                       driver.step_count == 1u,
                       "host signature enables effect timer and queues initial acknowledgement");
    failures |= !Check(hardware_state.spc_ports[2] == 0xcdu &&
                       hardware_state.spc_ports[3] == 0xefu,
                       "startup completion publishes CD/EF acknowledgement");

    hardware_state.cpu_ports[2] = 0u;
    hardware_state.cpu_ports[3] = 0u;
    Lufia2SpcDriverRun(&driver);
    failures |= !Check(driver.wait == LUFIA2_SPC_WAIT_IDLE &&
                       driver.step_count == 0u &&
                       hardware_state.spc_ports[2] == 0u &&
                       hardware_state.spc_ports[3] == 0u,
                       "host clears acknowledgement and driver reaches idle");
    failures |= !Check(hardware_state.target_writes != 0u,
                       "startup configures hardware timer targets");

    driver.counter = 0x5au;
    driver.substep = 0x6bu;
    driver.cursor = 0x7c8du;
    driver.effect_pointer = 0x9eafu;
    driver.effect_id = 0xb0u;
    driver.repeat_command = 0xc1u;
    driver.repeat_arguments = 0xd2e3u;
    memset(hardware_state.cpu_ports, 0, sizeof hardware_state.cpu_ports);
    memset(hardware_state.spc_ports, 0, sizeof hardware_state.spc_ports);
    hardware_state.tempo_reads_remaining = 7u;
    Lufia2SpcDriverStart(&driver, aram, &hardware);
    failures |= !Check(driver.step_count == 3u && driver.counter == 0u &&
                       driver.substep == 0u && driver.cursor == 0u &&
                       driver.effect_pointer == 0u && driver.effect_id == 0u &&
                       driver.repeat_command == 0u && driver.repeat_arguments == 0u,
                       "driver restart clears stale command/transfer state and queues startup");
    Lufia2SpcDriverRun(&driver);
    failures |= !Check(driver.wait == LUFIA2_SPC_WAIT_STARTUP_TIMER &&
                       driver.step_count == 3u && driver.substep == 1u &&
                       driver.counter == 8u && hardware_state.spc_ports[0] == 0u &&
                       hardware_state.spc_ports[1] == 0u,
                       "restart preserves DSP-reset progress when tempo timer stalls");
    hardware_state.tempo_reads_remaining = 8u;
    Lufia2SpcDriverRun(&driver);
    failures |= !Check(driver.wait == LUFIA2_SPC_WAIT_STARTUP_SIGNAL &&
                       driver.step_count == 2u &&
                       hardware_state.spc_ports[0] == 0xabu &&
                       hardware_state.spc_ports[1] == 0xcdu,
                       "reinitialized driver repeats DSP-reset startup handshake");

    if (failures) {
        fprintf(stderr, "SPC startup handshake checks: %u with failures\n", checks);
        return 1;
    }
    printf("SPC startup handshake checks: %u passed (DSP reset, AB/CD signature, 67/89 reply, CD/EF acknowledgement)\n",
           checks);
    return 0;
}
