#include "core/cpu_internal.h"
#include "battle/battle_lifecycle_internal.h"
#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, SOURCE = 0x7ff8a3u, RESOURCE = 0x7ff8a4u,
       STYLE = 0x7ff8a0u, TABLE = 0x97c53du, ROW_OFFSET = 0xd000u,
       CHARACTER_SPRITES = 0x9685c0u, CHARACTER_WORDS = 0x9685cfu,
       SPRITE_COORDINATES = 0x97ca64u };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState { const Lufia2Memory *memory; unsigned clear_calls, sprite_calls, size_calls; } ChildState;
static uint8_t Read(void *ctx, uint32_t address) { return ((Bus *)ctx)->bytes[address & 0x00ffffffu]; }
static void Write(void *ctx, uint32_t address, uint8_t value) { ((Bus *)ctx)->bytes[address & 0x00ffffffu] = value; }
static void Write16(Bus *bus, uint32_t address, uint16_t value) { Write(bus,address,(uint8_t)value); Write(bus,address+1u,(uint8_t)(value>>8)); }
static uint16_t Read16(Bus *bus, uint32_t address) { return (uint16_t)(Read(bus,address) | ((uint16_t)Read(bus,address+1u)<<8)); }
static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target, uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    if (target == 0x85de8eu && site == 0x8181e6u && frame_size == 3u) {
        ++state->clear_calls;
    } else if (target == 0x81fbc6u && frame_size == 3u) {
        ++state->sprite_calls;
        const Lufia2ExecutionResult result = Lufia2CharacterSpriteWord(state->memory, cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x81fbdau) return 0u;
    } else if (target == 0x81fb8eu && frame_size == 3u) {
        ++state->size_calls;
        const Lufia2ExecutionResult result = Lufia2SpriteCoordinatesPacked(state->memory, cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x81fba1u) return 0u;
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
    for (unsigned key = 0; key < 16u; ++key) {
        const uint16_t intermediate = (uint16_t)(0x20u + key * 2u);
        const uint16_t sprite_word = (uint16_t)(0x40u + key);
        Write16(&bus, CHARACTER_SPRITES + 2u * key, intermediate);
        Write16(&bus, CHARACTER_WORDS + intermediate, sprite_word);
        const uint16_t packed_dimensions = (uint16_t)((((0x10u + key) & 0x1fu) << 8u) |
                                                       ((0x08u + key) & 0x1fu));
        Write16(&bus, SPRITE_COORDINATES + 2u * (sprite_word - 1u), packed_dimensions);
    }
    Write16(&bus, TABLE + 6u, ROW_OFFSET);
    const uint32_t row = TABLE + ROW_OFFSET;
    const uint8_t keys[6] = {4u, 0xffu, 7u, 2u, 0xffu, 9u};
    const uint8_t positions[12] = {0x10u,0x11u,0x20u,0x21u,0x30u,0x31u,0x40u,0x41u,0x50u,0x51u,0x60u,0x61u};
    for (unsigned i=0;i<6u;i++) Write(&bus,row+i,keys[i]);
    for (unsigned i=0;i<12u;i++) Write(&bus,row+6u+i,positions[i]);
    Write(&bus,row+18u,0xeeu); Write16(&bus,row+19u,0x1234u); Write16(&bus,row+21u,0xabcdu);
    Write(&bus,row+23u,0xa1u); Write(&bus,row+24u,0x02u); Write(&bus,row+25u,0xc3u);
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
    CHECK("group dimensions", Read(&bus,0x1339u)==0x0cu && Read(&bus,0x133au)==0u &&
          Read(&bus,0x133bu)==0x0fu && Read(&bus,0x133cu)==0x0au &&
          Read(&bus,0x133du)==0u && Read(&bus,0x133eu)==0x11u &&
          Read(&bus,0x133fu)==0x14u && Read(&bus,0x1340u)==0u &&
          Read(&bus,0x1341u)==0x17u && Read(&bus,0x1342u)==0x12u &&
          Read(&bus,0x1343u)==0u && Read(&bus,0x1344u)==0x19u);
    CHECK("experience and gold", Read16(&bus,0x1605u)==0x1234u && Read16(&bus,0x1608u)==0xabcdu);
    CHECK("special fields", Read(&bus,0x11deu)==0xa1u && Read(&bus,0x11e0u)==0x02u && Read(&bus,0x11e7u)==0xc3u && Read(&bus,0x11ddu)==0xffu);
    CHECK("background", Read(&bus,0x11e1u)==0x27u);
    BattleContext battle = BattleContextCreate(&memory, &cpu, Child, &child, 0x81u);
    BattleApplyScenario(&battle);
    CHECK("scenario 2 layout", Read(&bus,0x153cu)==2u && Read(&bus,0x153du)==2u &&
          Read(&bus,0x153eu)==1u && Read(&bus,0x153fu)==0xffu && Read(&bus,0x1540u)==0xffu &&
          Read16(&bus,0x0a64u)==0x0d29u && Read16(&bus,0x0a66u)==0x0c6bu &&
          Read16(&bus,0x0a68u)==0u && Read16(&bus,0x0a6au)==0u &&
          Read(&bus,0x1542u)==Read(&bus,0x0d38u) && Read(&bus,0x1543u)==Read(&bus,0x0c7au));
    Write(&bus,0x11e0u,1u);
    BattleApplyScenario(&battle);
    CHECK("scenario 1 layout", Read(&bus,0x153cu)==2u && Read(&bus,0x153du)==0u &&
          Read(&bus,0x153eu)==4u && Read(&bus,0x153fu)==0xffu && Read(&bus,0x1540u)==0xffu &&
          Read16(&bus,0x0a64u)==0x0badu && Read16(&bus,0x0a66u)==0x0ea5u &&
          Read16(&bus,0x0a68u)==0u && Read16(&bus,0x0a6au)==0u &&
          Read(&bus,0x1542u)==Read(&bus,0x0bbcu) && Read(&bus,0x1543u)==Read(&bus,0x0eb4u));
    Write(&bus,0x11e0u,3u);
    BattleApplyScenario(&battle);
    CHECK("scenario 3 encounter flag", Read(&bus,0x7ff8a5u)==1u);
    CHECK("return state", cpu.stack==0x1ff0u && cpu.data_bank==0u);
#undef CHECK
    if (!failures) puts("battle special encounter checks: 20 passed");
    free(bus.bytes);
    return failures ? 1 : 0;
}
