#include "field/event_script_internal.h"
#include "lufia2/field.h"
#include "lufia2/system.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    OBJECT_BITS = 0x7fd095u,
    SLOT_X = 0x7fd17cu,
    SCENE_BYTES = 0x7e09dfu,
    SAVE_BUFFER = 0x7e3800u,
    SAVED_OVERLAP = SAVE_BUFFER + 0x3aau
};

typedef struct Bus {
    uint8_t *bytes;
    uint8_t multiply_a;
    uint16_t multiply_result;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    if ((address & 0xffffu) == 0x4216u)
        return (uint8_t)bus->multiply_result;
    if ((address & 0xffffu) == 0x4217u)
        return (uint8_t)(bus->multiply_result >> 8u);
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    bus->bytes[address] = value;
    if ((address & 0xffffu) == 0x4202u)
        bus->multiply_a = value;
    else if ((address & 0xffffu) == 0x4203u)
        bus->multiply_result = (uint16_t)bus->multiply_a * value;
}

static int Run(Bus *bus, const Lufia2Memory *memory,
               uint8_t operand, uint8_t selector, uint8_t mask,
               uint8_t scene_first) {
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.y = 0x8000u;
    cpu.stack = 0x1ff0u;
    cpu.data_bank = 0x80u;
    cpu.program_bank = 0x80u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    bus->bytes[0x808000u] = operand;
    bus->bytes[0x7fd197u] = 0x80u;
    bus->bytes[0x80be45u + (selector & 7u)] = mask;
    bus->bytes[SLOT_X] = selector;
    bus->bytes[OBJECT_BITS + 8u] = 0u;
    bus->bytes[SCENE_BYTES] = scene_first;
    bus->bytes[0x00a7u] = 0u;
    bus->bytes[0x00a8u] = 0u;

    uint32_t handoff = 0u;
    const unsigned flow = Lufia2EventOpObjectBit(
        memory, &cpu, EVENT_OP_OBJECT_BIT_ON, &handoff);
    const uint8_t actual = bus->bytes[OBJECT_BITS + 8u];
    if (flow != EVENT_OPCODE_NEXT || actual != mask) {
        fprintf(stderr,
                "FAIL operand=$%02X selector=$%02X flow=%u handoff=$%06X byte8=$%02X expected=$%02X\n",
                operand, selector, flow, handoff,
                actual, mask);
        return 0;
    }

    cpu.program_bank = 0x8eu;
    cpu.data_bank = 0x7eu;
    const Lufia2ExecutionResult captured =
        Lufia2CaptureFieldSaveState(memory, &cpu);
    if (captured.flow != LUFIA2_EXECUTION_RETURNED ||
        captured.pc != 0x8eba80u ||
        bus->bytes[SAVED_OVERLAP] != scene_first) {
        fprintf(stderr,
                "FAIL capture flow=%u pc=$%06X saved-overlap=$%02X scene=$%02X object=$%02X\n",
                (unsigned)captured.flow, captured.pc,
                bus->bytes[SAVED_OVERLAP], scene_first, mask);
        return 0;
    }
    bus->bytes[OBJECT_BITS + 8u] = 0x99u;
    bus->bytes[SCENE_BYTES] = 0x00u;
    const Lufia2ExecutionResult restored =
        Lufia2RestoreSavedFieldState(memory, &cpu);
    if (restored.flow != LUFIA2_EXECUTION_RETURNED ||
        restored.pc != 0x8eba0cu ||
        bus->bytes[OBJECT_BITS + 8u] != scene_first) {
        fprintf(stderr,
                "FAIL restore flow=%u pc=$%06X object-byte-8=$%02X expected-scene=$%02X\n",
                (unsigned)restored.flow, restored.pc,
                bus->bytes[OBJECT_BITS + 8u], scene_first);
        return 0;
    }
    return 1;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u), 0u, 0u};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    if (!Run(&bus, &memory, 0xffu, 0x40u, 0x01u, 0x5au)) {
        free(bus.bytes);
        return 1;
    }
    ++checks;
    if (!Run(&bus, &memory, 0xffu, 0x47u, 0x80u, 0xc3u)) {
        free(bus.bytes);
        return 1;
    }
    ++checks;
    printf("event object-bit slot-X/save-overlap checks: %u passed (opcode, variable resolver, capture, restore)\n",
           checks);
    free(bus.bytes);
    return 0;
}
