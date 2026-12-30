#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, SOURCE = 0x7ff8a3u, RESOURCE = 0x7ff8a4u,
       STYLE = 0x7ff8a0u, TABLE = 0x97c53du, ROW_OFFSET = 0xd000u };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState { const Lufia2Memory *memory; unsigned clear_calls, sprite_calls, size_calls; } ChildState;
static uint8_t Read(void *ctx, uint32_t address) { return ((Bus *)ctx)->bytes[address & 0x00ffffffu]; }
static void Write(void *ctx, uint32_t address, uint8_t value) { ((Bus *)ctx)->bytes[address & 0x00ffffffu] = value; }
static void Write16(Bus *bus, uint32_t address, uint16_t value) { Write(bus,address,(uint8_t)value); Write(bus,address+1u,(uint8_t)(value>>8)); }
static uint16_t Read16(Bus *bus, uint32_t address) { return (uint16_t)(Read(bus,address) | ((uint16_t)Read(bus,address+1u)<<8)); }
static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target, uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    if (target == 0x85de8eu && site == 0x8181e6u && frame_size == 3u) ++state->clear_calls;
    else if (target == 0x81fbc6u && frame_size == 3u) ++state->sprite_calls;
    else if (target == 0x81fb8eu && frame_size == 3u) {
        ++state->size_calls;
        cpu->accumulator = 0x0503u;
        cpu->accumulator_is_8_bit = 1u;
    } else return 0u;
    SimulateRtlFrame(state->memory, cpu);
    return 1u;
}
int main(void) {
    Bus bus = { calloc(BUS_SIZE, 1u) };
    if (!bus.bytes) return 2;
    Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    Lufia2CpuState cpu = { 0 };
    ChildState child = { &memory, 0u, 0u, 0u };
    cpu.program_bank = 0x81u; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write(&bus, SOURCE, 0xffu); Write(&bus, RESOURCE, 3u); Write(&bus, STYLE, 0x27u);
    Write16(&bus, TABLE + 6u, ROW_OFFSET);
    const uint32_t row = TABLE + ROW_OFFSET;
    const uint8_t keys[6] = {4u, 0xffu, 7u, 2u, 0xffu, 9u};
    const uint8_t positions[12] = {0x10u,0x11u,0x20u,0x21u,0x30u,0x31u,0x40u,0x41u,0x50u,0x51u,0x60u,0x61u};
    for (unsigned i=0;i<6u;i++) Write(&bus,row+i,keys[i]);
    for (unsigned i=0;i<12u;i++) Write(&bus,row+6u+i,positions[i]);
    Write(&bus,row+18u,0xeeu); Write16(&bus,row+19u,0x1234u); Write16(&bus,row+21u,0xabcdu);
    Write(&bus,row+23u,0xa1u); Write(&bus,row+24u,0xb2u); Write(&bus,row+25u,0xc3u);
    const Lufia2ExecutionResult result = Lufia2BattleLoadEncounter(&memory,&cpu,Child,&child);
    int failures = 0;
#define CHECK(label, condition) do { if (!(condition)) { fprintf(stderr,"FAIL %s\n",label); ++failures; } } while (0)
    CHECK("special path returned", result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x818350u);
    CHECK("child calls", child.clear_calls == 1u && child.sprite_calls == 4u && child.size_calls == 4u);
    CHECK("group keys", memcmp(&bus.bytes[0x1345u],keys,6u)==0);
    CHECK("x positions", Read(&bus,0x132du)==0x10u && Read(&bus,0x132eu)==0x20u && Read(&bus,0x132fu)==0x30u && Read(&bus,0x1330u)==0x40u && Read(&bus,0x1331u)==0x50u && Read(&bus,0x1332u)==0x60u);
    CHECK("y positions", Read(&bus,0x1333u)==0x11u && Read(&bus,0x1334u)==0x21u && Read(&bus,0x1335u)==0x31u && Read(&bus,0x1336u)==0x41u && Read(&bus,0x1337u)==0x51u && Read(&bus,0x1338u)==0x61u);
    for(unsigned i=0;i<6u;i++) CHECK("group flags zero", Read(&bus,0x134bu+i)==0u);
    CHECK("enemy counts", Read(&bus,0x15feu)==4u && Read(&bus,0x154eu)==4u);
    CHECK("experience and gold", Read16(&bus,0x1605u)==0x1234u && Read16(&bus,0x1608u)==0xabcdu);
    CHECK("special fields", Read(&bus,0x11deu)==0xa1u && Read(&bus,0x11e0u)==0xb2u && Read(&bus,0x11e7u)==0xc3u && Read(&bus,0x11ddu)==0xffu);
    CHECK("background", Read(&bus,0x11e1u)==0x27u);
    CHECK("return state", cpu.stack==0x1ff0u && cpu.data_bank==0u);
#undef CHECK
    if (!failures) puts("battle special encounter checks: 16 passed");
    free(bus.bytes);
    return failures ? 1 : 0;
}
