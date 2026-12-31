#include "lufia2/spc_driver.h"
#include "spc/spc_ram.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct Ports {
    uint8_t cpu[4];
    uint8_t spc[4];
} Ports;

static uint8_t ReadPort(void *context, unsigned port) {
    return ((Ports *)context)->cpu[port & 3u];
}
static void WritePort(void *context, unsigned port, uint8_t value) {
    ((Ports *)context)->spc[port & 3u] = value;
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

static void RunAcked(Lufia2SpcDriver *driver, Ports *ports) {
    ports->cpu[2] = 0u;
    ports->cpu[3] = 0u;
    Lufia2SpcDriverRun(driver);
}

int main(void) {
    static uint8_t aram[0x10000];
    Ports ports = {{0u}, {0u}};
    const Lufia2SpcHardware hardware = {
        &ports, ReadPort, WritePort, ReadDsp, WriteDsp, Delay,
        WriteControl, WriteTimerTarget, ReadTimer
    };
    Lufia2SpcDriver driver;
    Lufia2SpcDriverStart(&driver, aram, &hardware);
    /* Isolate command $14 from the separate driver-startup handshake. */
    driver.step_count = 0u;
    SpcRam *ram = (SpcRam *)aram;
    SpcWordSet(&ram->layout.vars.sample_alloc, 0x3000u);
    ram->layout.vars.instrument_offset = 8u;

    int failures = 0;
    ports.cpu[2] = 0x14u; ports.cpu[3] = 0x14u;
    Lufia2SpcDriverRun(&driver);
    failures |= !Check(ports.spc[2] == 0xcdu && ports.spc[3] == 0xefu,
                       "command $14 initial acknowledgement");
    RunAcked(&driver, &ports);
    failures |= !Check(driver.wait == LUFIA2_SPC_WAIT_HEADER_BYTE,
                       "waits for first sample-header byte");

    static const uint8_t header[8] = {
        4u, 0u, 1u, 0u, 0x8fu, 0xadu, 0x34u, 0x12u
    };
    for (unsigned i = 0u; i < 8u; ++i) {
        ports.cpu[0] = header[i];
        ports.cpu[2] = (uint8_t)(8u - i);
        Lufia2SpcDriverRun(&driver);
    }
    failures |= !Check(driver.wait == LUFIA2_SPC_WAIT_HEADER_END &&
                       ram->layout.instruments[2].adsr1 == 0x8fu &&
                       ram->layout.instruments[2].adsr2 == 0xadu &&
                       ram->layout.instruments[2].tune_lo == 0x34u &&
                       ram->layout.instruments[2].tune_hi == 0x12u,
                       "header decodes length/loop and writes selected instrument");

    ports.cpu[2] = 0xffu;
    Lufia2SpcDriverRun(&driver);
    failures |= !Check(ports.spc[2] == 0xcdu && ports.spc[3] == 0xefu,
                       "header end is acknowledged before data block");
    RunAcked(&driver, &ports);
    failures |= !Check(driver.wait == LUFIA2_SPC_WAIT_BLOCK_START,
                       "waits for payload block start");

    ports.cpu[2] = 0xffu;
    Lufia2SpcDriverRun(&driver);
    static const uint8_t payload[4] = {0x10u, 0x20u, 0x30u, 0x40u};
    for (unsigned pair = 0u; pair < 2u; ++pair) {
        ports.cpu[0] = payload[pair * 2u];
        ports.cpu[1] = payload[pair * 2u + 1u];
        ports.cpu[2] = (uint8_t)(pair * 2u);
        Lufia2SpcDriverRun(&driver);
        failures |= !Check(ports.spc[2] == (uint8_t)(0x80u | pair * 2u),
                           "payload pair sequence acknowledgement");
    }
    ports.cpu[3] = 0xffu;
    Lufia2SpcDriverRun(&driver);
    failures |= !Check(ports.spc[2] == 0xcdu && ports.spc[3] == 0xefu,
                       "payload end acknowledgement");
    RunAcked(&driver, &ports);

    const SpcDirectoryEntry entry = ram->layout.directory[2];
    failures |= !Check(SpcWordValue(entry.start) == 0x3000u &&
                       SpcWordValue(entry.loop) == 0x3001u &&
                       SpcWordValue(ram->layout.vars.sample_alloc) == 0x3004u &&
                       ram->layout.vars.instrument_offset == 12u,
                       "directory, allocation cursor, and instrument slot advance");
    failures |= !Check(memcmp(aram + 0x3000u, payload, sizeof(payload)) == 0,
                       "payload pair bytes land at sample start");
    failures |= !Check(driver.wait == LUFIA2_SPC_WAIT_IDLE && driver.step_count == 0u,
                       "command completes and driver returns idle");
    if (failures) {
        fprintf(stderr, "SPC sample upload receiver checks: %u with failures\n", checks);
        return 1;
    }
    printf("SPC sample upload receiver checks: %u passed (command $14 header, instrument/directory, paired payload, completion)\n",
           checks);
    return 0;
}
