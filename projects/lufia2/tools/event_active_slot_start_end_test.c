#include "core/cpu_internal.h"
#include "lufia2/event_script.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE=1<<24, EVENT_BASE=0x7fd194u,
       EVENT_BASE_BANK=0x7fd196u, EVENT_SLOT_TIMERS=0x7fd18cu,
       EVENT_SLOT_POINTERS=0x7fd134u, DP_ACTOR_SLOT=0x00a7u,
       BANK=0x90u, BASE=0x9000u, LIST=0x9100u,
       START_SCRIPT=0x9200u, CURRENT_SCRIPT=0x9300u,
       OPCODE_TABLE_ENTRY=0x80e66au, START_EVENT_AND_END=0xdde3u };
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *ctx,uint32_t address){return ((Bus*)ctx)->bytes[address&0x00ffffffu];}
static void Write(void *ctx,uint32_t address,uint8_t value){((Bus*)ctx)->bytes[address&0x00ffffffu]=value;}
static void Write16(Bus *bus,uint32_t address,uint16_t value){Write(bus,address,(uint8_t)value);Write(bus,address+1u,(uint8_t)(value>>8));}
static uint16_t Read16(Bus *bus,uint32_t address){return (uint16_t)(Read(bus,address)|((uint16_t)Read(bus,address+1u)<<8));}
static int Check(int ok,const char *label){if(ok)return 0;fprintf(stderr,"FAIL %s\n",label);return 1;}
static int Run(Bus *bus,const Lufia2Memory *memory,uint8_t current_slot){
    memset(bus->bytes,0,BUS_SIZE);
    Lufia2CpuState cpu={0};
    cpu.program_bank=0x80u;cpu.data_bank=BANK;cpu.stack=0x1ff0u;
    cpu.accumulator_is_8_bit=1u;cpu.index_is_8_bit=0u;cpu.y=CURRENT_SCRIPT;
    Write16(bus,EVENT_BASE,BASE);Write(bus,EVENT_BASE_BANK,BANK);
    Write16(bus,((uint32_t)BANK<<16)|BASE,0x0100u);
    Write(bus,((uint32_t)BANK<<16)|LIST,0u);
    Write16(bus,((uint32_t)BANK<<16)|(LIST+1u),0x0200u);
    Write(bus,((uint32_t)BANK<<16)|CURRENT_SCRIPT,0x63u);
    Write16(bus,OPCODE_TABLE_ENTRY,START_EVENT_AND_END);
    Write(bus,DP_ACTOR_SLOT,current_slot);
    for(unsigned slot=0;slot<8u;++slot)Write(bus,EVENT_SLOT_TIMERS+slot,0x80u);
    const Lufia2ExecutionResult result=Lufia2FieldRunEventScript(memory,&cpu,NULL,NULL);
    int failures=0;
    failures|=Check(result.flow==LUFIA2_EXECUTION_RETURNED && result.pc==0x80cc49u &&
                    result.dispatches==1u,"opcode 63 ends current script");
    failures|=Check(Read16(bus,EVENT_SLOT_POINTERS)==START_SCRIPT &&
                    Read(bus,EVENT_SLOT_POINTERS+2u)==BANK,
                    "new event staged in wrapped slot zero");
    if(current_slot==0u){
        failures|=Check(Read(bus,EVENT_SLOT_TIMERS)==0u,
                        "slot-zero current event disarms newly staged slot zero");
        failures|=Check(Read(bus,EVENT_SLOT_TIMERS+1u)==0x80u &&
                        Read(bus,EVENT_SLOT_TIMERS+7u)==0x80u,
                        "other armed slots remain armed");
    }else{
        failures|=Check(Read(bus,EVENT_SLOT_TIMERS)==0x81u &&
                        Read(bus,EVENT_SLOT_TIMERS+current_slot)==0u,
                        "wrapped slot zero remains armed and current slot ends");
    }
    failures|=Check(cpu.stack==0x1ff0u && cpu.data_bank==BANK,
                    "current script state restored");
    return failures;
}
int main(void){
    Bus bus={calloc(BUS_SIZE,1u)};if(!bus.bytes)return 2;
    const Lufia2Memory memory={Read,Write,&bus,NULL,NULL};
    int failures=0;
    failures|=Run(&bus,&memory,0u);
    failures|=Run(&bus,&memory,3u);
    if(!failures)puts("event active-slot start/end checks: 10 passed");
    free(bus.bytes);return failures?1:0;
}
