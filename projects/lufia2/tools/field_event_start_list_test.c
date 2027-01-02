#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, EVENT_BASE = 0x7fd194u,
       EVENT_BASE_BANK = 0x7fd196u, EVENT_SLOT_TIMERS = 0x7fd18cu,
       EVENT_SLOT_POINTERS = 0x7fd134u, EVENT_SLOT_VARIABLES = 0x7fd15cu,
       EVENT_SLOT_BITS = 0x7fd14cu, EVENT_CONTEXT_X = 0x7fd17cu,
       EVENT_CONTEXT_Y = 0x7fd184u, EVENT_SEARCH_CURSOR = 0x7fd154u,
       BANK = 0x90u, BASE = 0x9000u, LIST_INDEX = 0x9100u,
       SCRIPT = 0x9200u };
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus,address,(uint8_t)value);
    Write(bus,address+1u,(uint8_t)(value>>8));
}
static uint16_t Read16(Bus *bus, uint32_t address) {
    return (uint16_t)(Read(bus,address) | ((uint16_t)Read(bus,address+1u)<<8));
}
static void Prepare(Bus *bus, Lufia2CpuState *cpu, uint8_t matches) {
    memset(bus->bytes,0,BUS_SIZE);
    memset(cpu,0,sizeof(*cpu));
    cpu->program_bank=0x80u; cpu->stack=0x1ff0u;
    cpu->accumulator_is_8_bit=1u; cpu->index_is_8_bit=0u;
    cpu->x=0u; cpu->y=0x0cu;
    Write16(bus,EVENT_BASE,BASE); Write(bus,EVENT_BASE_BANK,BANK);
    Write16(bus,((uint32_t)BANK<<16)|BASE,0x0100u);
    if (matches) {
        Write(bus,((uint32_t)BANK<<16)|LIST_INDEX,6u);
        Write16(bus,((uint32_t)BANK<<16)|(LIST_INDEX+1u),0x0200u);
    } else {
        Write(bus,((uint32_t)BANK<<16)|LIST_INDEX,4u);
        Write(bus,((uint32_t)BANK<<16)|(LIST_INDEX+3u),0xffu);
    }
    Write(bus,0x008fu,0x12u);
    Write(bus,0x0091u,0x34u);
}
static int Check(int ok, const char *label) {
    if (ok) return 0;
    fprintf(stderr,"FAIL %s\n",label);
    return 1;
}
static int CheckYIndexDomain(Bus *bus, const Lufia2Memory *memory) {
    Lufia2CpuState cpu;
    Prepare(bus,&cpu,1u);
    for (unsigned key=0u;key<128u;++key) {
        const uint32_t record=((uint32_t)BANK<<16)|
            (uint16_t)(LIST_INDEX+3u*key);
        Write(bus,record,(uint8_t)key);
        Write16(bus,record+1u,(uint16_t)(0x0400u+2u*key));
    }
    Write(bus,((uint32_t)BANK<<16)|(uint16_t)(LIST_INDEX+384u),0xffu);
    for (unsigned high_case=0u;high_case<3u;++high_case) {
        const uint8_t high=high_case==0u?0u:high_case==1u?1u:0xffu;
        for (unsigned low=0u;low<256u;++low) {
            memset(&cpu,0,sizeof(cpu));
            cpu.program_bank=0x80u;
            cpu.stack=0x1ff0u;
            cpu.accumulator_is_8_bit=1u;
            cpu.x=0u;
            cpu.y=(uint16_t)(((uint16_t)high<<8)|low);
            for (unsigned slot=0u;slot<8u;++slot)
                Write(bus,EVENT_SLOT_TIMERS+slot,0u);
            Write(bus,EVENT_SLOT_POINTERS,0u);
            Write(bus,EVENT_SLOT_POINTERS+1u,0u);
            Write(bus,EVENT_SLOT_POINTERS+2u,0u);
            Write(bus,0x008fu,0x12u);
            Write(bus,0x0091u,0x34u);
            const Lufia2ExecutionResult result=
                Lufia2FieldStartEvent(memory,&cpu);
            const uint8_t key=(uint8_t)(low>>1);
            const uint16_t target=(uint16_t)(0x9400u+2u*key);
            const int ok=result.flow==LUFIA2_EXECUTION_RETURNED &&
                result.pc==0x80e78cu &&
                Read(bus,EVENT_SLOT_TIMERS)==0x81u &&
                Read16(bus,EVENT_SLOT_POINTERS)==target &&
                Read(bus,EVENT_SLOT_POINTERS+2u)==BANK &&
                Read(bus,EVENT_SLOT_VARIABLES)==key &&
                cpu.stack==0x1ff0u && cpu.program_bank==0x80u;
            if (!ok) {
                fprintf(stderr,"FAIL Y index low=%02x high=%02x key=%02x\n",
                        low,high,key);
                return 1;
            }
        }
    }
    return 0;
}
static int CheckXIndexRoutes(Bus *bus, const Lufia2Memory *memory) {
    static const struct { uint16_t x, pointer_offset, script_offset; uint8_t pointer_bank; }
        cases[] = {
            {0x0000u,0x0100u,0x0200u,BANK},
            {0x000au,0x0200u,0x0300u,BANK},
            {0x8000u,0x0300u,0x0400u,(uint8_t)(BANK+1u)},
        };
    int failures=0;
    for (unsigned i=0u;i<sizeof(cases)/sizeof(cases[0]);++i) {
        Lufia2CpuState cpu;
        Prepare(bus,&cpu,1u);
        const uint16_t pointer_address=(uint16_t)(BASE+cases[i].x);
        const uint16_t pointer_window=pointer_address<0x8000u?
            (uint16_t)(pointer_address|0x8000u):pointer_address;
        Write16(bus,((uint32_t)cases[i].pointer_bank<<16)|pointer_window,
                cases[i].pointer_offset);
        const uint16_t list=(uint16_t)(BASE+cases[i].pointer_offset);
        Write(bus,((uint32_t)BANK<<16)|list,6u);
        Write16(bus,((uint32_t)BANK<<16)|(uint16_t)(list+1u),
                cases[i].script_offset);
        Write(bus,((uint32_t)BANK<<16)|(uint16_t)(list+3u),0xffu);
        cpu.x=cases[i].x;
        const Lufia2ExecutionResult result=Lufia2FieldStartEvent(memory,&cpu);
        const uint16_t script=(uint16_t)(BASE+cases[i].script_offset);
        const int ok=result.flow==LUFIA2_EXECUTION_RETURNED &&
            Read(bus,EVENT_SLOT_TIMERS)==0x81u &&
            Read16(bus,EVENT_SLOT_POINTERS)==script &&
            Read(bus,EVENT_SLOT_POINTERS+2u)==BANK;
        if (!ok) {
            fprintf(stderr,"FAIL X index route %u X=%04x list=%04x script=%04x\n",
                    i,cases[i].x,list,script);
            failures=1;
        }
    }
    return failures;
}
int main(void) {
    Bus bus={calloc(BUS_SIZE,1u)};
    if(!bus.bytes) return 2;
    const Lufia2Memory memory={Read,Write,&bus,NULL,NULL};
    Lufia2CpuState cpu;
    int failures=0;
    Prepare(&bus,&cpu,1u);
    const Lufia2ExecutionResult found=Lufia2FieldStartEvent(&memory,&cpu);
    failures|=Check(found.flow==LUFIA2_EXECUTION_RETURNED && found.pc==0x80e78cu,
                    "matching entry return");
    failures|=Check(Read(&bus,EVENT_SLOT_TIMERS)==0x81u,
                    "event slot armed");
    failures|=Check(Read16(&bus,EVENT_SLOT_POINTERS)==SCRIPT &&
                    Read(&bus,EVENT_SLOT_POINTERS+2u)==BANK,
                    "relative script pointer published");
    failures|=Check(Read(&bus,EVENT_SLOT_VARIABLES)==6u &&
                    Read(&bus,EVENT_SLOT_BITS)==0u,
                    "list key and slot bits copied");
    failures|=Check(Read(&bus,EVENT_CONTEXT_X)==0x12u &&
                    Read(&bus,EVENT_CONTEXT_Y)==0x34u,
                    "probe context copied");
    failures|=Check(cpu.stack==0x1ff0u && cpu.program_bank==0x80u,
                    "caller stack and bank restored");

    Prepare(&bus,&cpu,0u);
    const Lufia2ExecutionResult missing=Lufia2FieldStartEvent(&memory,&cpu);
    failures|=Check(missing.flow==LUFIA2_EXECUTION_RETURNED && missing.pc==0x80e78cu,
                    "missing key returns");
    failures|=Check(Read(&bus,EVENT_SLOT_TIMERS)==0u &&
                    Read(&bus,EVENT_SLOT_POINTERS)==0u,
                    "missing key allocates no slot");

    /* A matching key whose relative target addition wraps 16-bit A crosses
       into the next bank; the finder clears carry after publishing it. */
    Prepare(&bus,&cpu,1u);
    Write16(&bus,EVENT_BASE,0xf000u);
    Write16(&bus,((uint32_t)BANK<<16)|0xf000u,0x0100u);
    Write(&bus,((uint32_t)BANK<<16)|0xf100u,6u);
    Write16(&bus,((uint32_t)BANK<<16)|0xf101u,0x2000u);
    const Lufia2ExecutionResult wrapped=Lufia2FieldStartEvent(&memory,&cpu);
    failures|=Check(wrapped.flow==LUFIA2_EXECUTION_RETURNED &&
                    wrapped.pc==0x80e78cu,
                    "wrapped target returns through event-start boundary");
    failures|=Check(Read(&bus,EVENT_SLOT_TIMERS)==0x81u,
                    "wrapped matching target still allocates a slot");
    failures|=Check(Read16(&bus,EVENT_SLOT_POINTERS)==0x9000u &&
                    Read(&bus,EVENT_SLOT_POINTERS+2u)==(uint8_t)(BANK+1u),
                    "wrapped target slot pointer uses next bank");

    Prepare(&bus,&cpu,1u);
    for (unsigned slot=0;slot<3u;++slot) Write(&bus,EVENT_SLOT_TIMERS+slot,0x81u);
    Write(&bus,EVENT_SLOT_TIMERS+3u,0x7fu);
    const Lufia2ExecutionResult later=Lufia2FieldStartEvent(&memory,&cpu);
    failures|=Check(later.flow==LUFIA2_EXECUTION_RETURNED &&
                    Read(&bus,EVENT_SLOT_TIMERS+3u)==0x81u &&
                    Read16(&bus,EVENT_SLOT_POINTERS+9u)==SCRIPT &&
                    Read(&bus,EVENT_CONTEXT_X+3u)==0x12u,
                    "first non-armed timer slot selected");

    for (unsigned slot=0u;slot<8u;++slot) {
        Prepare(&bus,&cpu,1u);
        for (unsigned prior=0u;prior<slot;++prior)
            Write(&bus,EVENT_SLOT_TIMERS+prior,0x81u);
        Write(&bus,EVENT_SLOT_TIMERS+slot,0x7fu);
        const Lufia2ExecutionResult allocated=Lufia2FieldStartEvent(&memory,&cpu);
        int ok=allocated.flow==LUFIA2_EXECUTION_RETURNED &&
            Read(&bus,EVENT_SLOT_TIMERS+slot)==0x81u &&
            Read16(&bus,EVENT_SLOT_POINTERS+3u*slot)==SCRIPT &&
            Read(&bus,EVENT_SLOT_POINTERS+3u*slot+2u)==BANK &&
            Read(&bus,EVENT_SLOT_VARIABLES+slot)==6u &&
            Read(&bus,EVENT_SLOT_BITS+slot)==0u &&
            Read(&bus,EVENT_CONTEXT_X+slot)==0x12u &&
            Read(&bus,EVENT_CONTEXT_Y+slot)==0x34u;
        for (unsigned prior=0u;prior<slot;++prior)
            ok=ok && Read(&bus,EVENT_SLOT_TIMERS+prior)==0x81u;
        failures|=Check(ok,"each first-free slot receives event state");
    }

    failures|=Check(!CheckYIndexDomain(&bus,&memory),
                    "all low-byte Y/2 selectors and representative high bytes");
    failures|=Check(!CheckXIndexRoutes(&bus,&memory),
                    "three X-selected event lists, including indexed bank rollover");

    Prepare(&bus,&cpu,1u);
    for (unsigned slot=0;slot<8u;++slot) Write(&bus,EVENT_SLOT_TIMERS+slot,0x80u);
    const Lufia2ExecutionResult full=Lufia2FieldStartEvent(&memory,&cpu);
    failures|=Check(full.flow==LUFIA2_EXECUTION_RETURNED &&
                    Read(&bus,EVENT_SLOT_TIMERS)==0x81u &&
                    Read16(&bus,EVENT_SLOT_POINTERS)==SCRIPT &&
                    Read(&bus,EVENT_SLOT_TIMERS+1u)==0x80u &&
                    Read(&bus,EVENT_SLOT_TIMERS+7u)==0x80u,
                    "all-armed scan wraps and writes slot zero");
    if(!failures) puts("field event start list checks: 22 baseline checks, 768 exhaustive Y-index cases, 3 X-index routes passed");
    free(bus.bytes);
    return failures?1:0;
}
