#include "core/cpu_internal.h"
#include "lufia2/ancient_cave.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1u << 24, HEADER_BANK = 0x7eu,
       ENTRANCE = 0x7ef200u, ROOM_AREAS = 0x7ef400u,
       ROOM_POINTS = 0x7ef600u, OBJECTS = 0x7ef800u,
       START_COLUMN = 0x7fe6a9u, START_ROW = 0x7fe6aau,
       STAIR_COLUMN = 0x7fe6abu, STAIR_ROW = 0x7fe6acu,
       ROOM_LINKS = 0x7fe6f1u, ROOM_POINT_COUNT = 0x7fe731u,
       OBJECT_COUNT = 0x7fe734u, OBJECT_COLUMNS = 0x7fe736u,
       OBJECT_ROWS = 0x7fe73eu, OBJECT_FLAGS = 0x7fe747u };

typedef struct Bus { uint8_t *bytes; } Bus;

static uint32_t Canonical(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16u);
    const uint16_t offset = (uint16_t)address;
    if ((bank < 0x40u || (bank >= 0x80u && bank <= 0xbfu)) && offset < 0x2000u)
        return 0x7e0000u | offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[Canonical(address)] = value;
}

static void Put8(Bus *bus, uint32_t address, uint8_t value) {
    bus->bytes[Canonical(address)] = value;
}

static uint8_t Get8(Bus *bus, uint32_t address) {
    return bus->bytes[Canonical(address)];
}

static void Prepare(Bus *bus, Lufia2CpuState *cpu, Lufia2Memory *memory) {
    bus->bytes = calloc(BUS_SIZE, 1u);
    memset(cpu, 0, sizeof(*cpu));
    memory->read_byte = Read;
    memory->write_byte = Write;
    memory->context = bus;
    memory->checkpoint = NULL;
    memory->checkpoint_context = NULL;
    cpu->stack = 0x1ff0u;
    cpu->program_bank = 0x8eu;
    cpu->data_bank = 0x00u;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
}

int main(void) {
    Bus bus = {0};
    Lufia2CpuState cpu;
    Lufia2Memory memory;
    Prepare(&bus, &cpu, &memory);
    if (!bus.bytes) return 1;

    Put8(&bus, START_COLUMN, 0x22u);
    Put8(&bus, START_ROW, 0x31u);
    Put8(&bus, STAIR_COLUMN, 0x44u);
    Put8(&bus, STAIR_ROW, 0x55u);
    Put8(&bus, ROOM_LINKS, 0x10u);
    Put8(&bus, ROOM_LINKS + 1u, 0x21u);
    Put8(&bus, ROOM_LINKS + 2u, 0xffu);
    Put8(&bus, ROOM_POINT_COUNT, 2u);
    Put8(&bus, 0x7fe6b1u, 0x03u);
    Put8(&bus, 0x7fe6b2u, 0x00u);
    Put8(&bus, 0x7fe6d1u, 0x04u);
    Put8(&bus, 0x7fe6d2u, 0x00u);
    Put8(&bus, OBJECT_COUNT, 2u);
    Put8(&bus, OBJECT_COLUMNS, 0x06u);
    Put8(&bus, OBJECT_COLUMNS + 1u, 0x09u);
    Put8(&bus, OBJECT_ROWS, 0x07u);
    Put8(&bus, OBJECT_ROWS + 1u, 0x0au);
    Put8(&bus, OBJECT_FLAGS, 0x00u);
    Put8(&bus, OBJECT_FLAGS + 1u, 0x00u);
    Put8(&bus, OBJECT_FLAGS + 2u, 0x40u);
    Put8(&bus, OBJECT_FLAGS + 3u, 0x00u);
    cpu.x = 0u;
    cpu.y = 0u;

    const Lufia2ExecutionResult result = Lufia2CaveBuildMapHeader(&memory, &cpu);
    int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x8eb992u &&
             cpu.stack == 0x1ff0u && cpu.data_bank == 0x00u && cpu.program_bank == 0x8eu &&
             Get8(&bus, ENTRANCE) == 0u && Get8(&bus, ENTRANCE + 1u) == 0x44u &&
             Get8(&bus, ENTRANCE + 2u) == 0x55u && Get8(&bus, ENTRANCE + 3u) == 0x45u &&
             Get8(&bus, ENTRANCE + 4u) == 0x56u && Get8(&bus, ENTRANCE + 5u) == 0xf0u &&
             Get8(&bus, ENTRANCE + 8u) == 0xf0u && Get8(&bus, ENTRANCE + 9u) == 0xffu &&
             Get8(&bus, ROOM_AREAS) == 0u && Get8(&bus, ROOM_AREAS + 15u) == 1u &&
             Get8(&bus, ROOM_AREAS + 30u) == 0xffu &&
             Get8(&bus, ROOM_POINTS) == 1u && Get8(&bus, ROOM_POINTS + 1u) == 0x03u &&
             Get8(&bus, ROOM_POINTS + 2u) == 0x04u && Get8(&bus, ROOM_POINTS + 8u) == 0xffu &&
             Get8(&bus, OBJECTS) == 0u && Get8(&bus, OBJECTS + 1u) == 0x06u &&
             Get8(&bus, OBJECTS + 2u) == 0x07u && Get8(&bus, OBJECTS + 3u) == 1u &&
             Get8(&bus, OBJECTS + 4u) == 1u && Get8(&bus, OBJECTS + 5u) == 0x09u &&
             Get8(&bus, OBJECTS + 6u) == 0x0au && Get8(&bus, OBJECTS + 7u) == 2u &&
             Get8(&bus, OBJECTS + 8u) == 0xffu &&
             Get8(&bus, 0x7ef006u) == 0x00u && Get8(&bus, 0x7ef007u) == 0x02u &&
             Get8(&bus, 0x7ef002u) == 0x00u && Get8(&bus, 0x7ef003u) == 0x04u &&
             Get8(&bus, 0x7ef010u) == 0x00u && Get8(&bus, 0x7ef011u) == 0x06u &&
             Get8(&bus, 0x7ef026u) == 0x00u && Get8(&bus, 0x7ef027u) == 0x08u;
    if (!ok) {
        fprintf(stderr, "Cave header result=%d pc=%06x DB=%02x stack=%04x entrance=%02x/%02x/%02x rooms=%02x/%02x/%02x points=%02x/%02x/%02x objects=%02x/%02x/%02x\n",
                (int)result.flow, (unsigned)result.pc, cpu.data_bank, cpu.stack,
                Get8(&bus, ENTRANCE), Get8(&bus, ENTRANCE + 1u), Get8(&bus, ENTRANCE + 2u),
                Get8(&bus, ROOM_AREAS), Get8(&bus, ROOM_AREAS + 15u),
                Get8(&bus, ROOM_AREAS + 30u), Get8(&bus, ROOM_POINTS),
                Get8(&bus, ROOM_POINTS + 1u), Get8(&bus, ROOM_POINTS + 8u),
                Get8(&bus, OBJECTS), Get8(&bus, OBJECTS + 1u), Get8(&bus, OBJECTS + 8u));
    }
    free(bus.bytes);
    if (!ok) return 1;
    puts("Ancient Cave map-header checks: passed (entrance, linked-room stride/sentinel, room-point filtering, chest kind/stride/sentinel, section offsets)");
    return 0;
}
