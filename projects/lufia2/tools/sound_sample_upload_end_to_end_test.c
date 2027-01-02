#include "core/cpu_internal.h"
#include "lufia2/spc_driver.h"
#include "lufia2/system.h"
#include "spc/spc_ram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, SAMPLE_START = 0x3000u };
typedef struct Bus {
    uint8_t *bytes;
    uint8_t cpu_ports[4];
    uint8_t spc_ports[4];
    Lufia2SpcDriver driver;
    const Lufia2Memory *memory;
    unsigned driver_runs;
    unsigned host_waits;
    unsigned header_sends;
    unsigned payload_sends;
    int failed;
} Bus;

static int PortIndex(uint32_t address, unsigned *port) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    const int mirrored_bank = bank < 0x40u || (bank >= 0x80u && bank <= 0xbfu);
    if (mirrored_bank && offset >= 0x2140u && offset <= 0x2143u) {
        *port = (unsigned)(offset - 0x2140u);
        return 1;
    }
    return 0;
}

static uint8_t ReadMemory(void *context, uint32_t address) {
    Bus *bus = context;
    unsigned port;
    if (PortIndex(address, &port)) return bus->spc_ports[port];
    return bus->bytes[address & 0x00ffffffu];
}
static void RunDriver(Bus *bus) {
    ++bus->driver_runs;
    Lufia2SpcDriverRun(&bus->driver);
}
static void WriteMemory(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    unsigned port;
    if (PortIndex(address, &port)) {
        bus->cpu_ports[port] = value;
        RunDriver(bus);
        return;
    }
    bus->bytes[address & 0x00ffffffu] = value;
}
static uint8_t ReadPort(void *context, unsigned port) {
    return ((Bus *)context)->cpu_ports[port & 3u];
}
static void WritePort(void *context, unsigned port, uint8_t value) {
    ((Bus *)context)->spc_ports[port & 3u] = value;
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

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame) {
    Bus *bus = context;
    (void)site;
    Lufia2ExecutionResult result;
    if (frame != 2u) return 0u;
    if (target == 0x809a0au) {
        ++bus->host_waits;
        result = Lufia2WaitSoundDriverReply(bus->memory, cpu);
    } else if (target == 0x8098a5u) {
        ++bus->header_sends;
        result = Lufia2SendSoundResourceHeader(bus->memory, cpu, Child, bus);
    } else if (target == 0x809945u) {
        ++bus->payload_sends;
        result = Lufia2SendSoundPayload(bus->memory, cpu, Child, bus);
    } else {
        return 0u;
    }
    if (result.flow != LUFIA2_EXECUTION_RETURNED) {
        bus->failed = 1;
        return 0u;
    }
    SimulateRtsFrame(bus->memory, cpu);
    return 1u;
}

int main(void) {
    static uint8_t aram_bytes[0x10000];
    Bus bus = {0};
    bus.bytes = calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {ReadMemory, WriteMemory, &bus, NULL, NULL};
    bus.memory = &memory;
    const Lufia2SpcHardware hardware = {
        &bus, ReadPort, WritePort, ReadDsp, WriteDsp, Delay,
        WriteControl, WriteTimerTarget, ReadTimer
    };
    Lufia2SpcDriverStart(&bus.driver, aram_bytes, &hardware);
    /* Ignore the unrelated SPC boot handshake; test the normal resource path. */
    bus.driver.step_count = 0u;
    SpcRam *aram = (SpcRam *)bus.driver.aram;
    SpcWordSet(&aram->layout.vars.sample_alloc, SAMPLE_START);
    aram->layout.vars.instrument_offset = 8u;

    /* Resource-table slot 1 resolves to bank $98, address $8010. */
    bus.bytes[0x988003u] = 0x10u;
    bus.bytes[0x988004u] = 0u;
    bus.bytes[0x988005u] = 0u;
    static const uint8_t resource[] = {
        4u, 0u, 1u, 0u, 0x8fu, 0xadu, 0x34u, 0x12u,
        0x10u, 0x20u, 0x30u, 0x40u
    };
    memcpy(bus.bytes + 0x988010u, resource, sizeof(resource));

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x00u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = 0x0001u; /* bank-$98 resource-table slot 1 */
    cpu.accumulator_is_8_bit = 0u;
    cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult result = Lufia2UploadSoundResourceSlot(
        &memory, &cpu, Child, &bus);

    const uint8_t expected_payload[4] = {0x10u, 0x20u, 0x30u, 0x40u};
    const int ok = !bus.failed && result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x8098a4u && bus.host_waits == 3u &&
        bus.header_sends == 1u && bus.payload_sends == 1u &&
        bus.driver.wait == LUFIA2_SPC_WAIT_IDLE && bus.driver.step_count == 0u &&
        SpcWordValue(aram->layout.directory[2].start) == SAMPLE_START &&
        SpcWordValue(aram->layout.directory[2].loop) == SAMPLE_START + 1u &&
        SpcWordValue(aram->layout.vars.sample_alloc) == SAMPLE_START + 4u &&
        aram->layout.vars.instrument_offset == 12u &&
        aram->layout.instruments[2].adsr1 == 0x8fu &&
        aram->layout.instruments[2].adsr2 == 0xadu &&
        aram->layout.instruments[2].tune_lo == 0x34u &&
        aram->layout.instruments[2].tune_hi == 0x12u &&
        memcmp(bus.driver.aram + SAMPLE_START, expected_payload,
               sizeof(expected_payload)) == 0 && cpu.stack == 0x1ff0u;
    if (!ok) fprintf(stderr,
        "sound upload integration failed: flow=%u pc=$%06X waits=%u headers=%u payloads=%u driver-wait=%u steps=%u stack=$%04X failed=%d dir=%04X/%04X alloc=%04X instrument=%02X/%02X/%02X/%02X payload=%02X%02X%02X%02X\n",
        result.flow, result.pc, bus.host_waits, bus.header_sends,
        bus.payload_sends, bus.driver.wait, bus.driver.step_count, cpu.stack,
        bus.failed, SpcWordValue(aram->layout.directory[2].start),
        SpcWordValue(aram->layout.directory[2].loop),
        SpcWordValue(aram->layout.vars.sample_alloc),
        aram->layout.instruments[2].adsr1, aram->layout.instruments[2].adsr2,
        aram->layout.instruments[2].tune_lo, aram->layout.instruments[2].tune_hi,
        bus.driver.aram[SAMPLE_START], bus.driver.aram[SAMPLE_START + 1u],
        bus.driver.aram[SAMPLE_START + 2u], bus.driver.aram[SAMPLE_START + 3u]);
    free(bus.bytes);
    if (!ok) return 1;
    printf("host/SPC sample upload integration: passed (command $14, 8-byte header, 4-byte sample, 3 acknowledgements)\n");
    return 0;
}
