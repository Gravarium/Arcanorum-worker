#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, SCRIPT_ADDRESS = 0x968000u,
       HANDLER_TABLE = 0x85b483u, ACTION_CODE = 0x7ff454u,
       ACTION_ARGUMENT = 0x7ff456u, ACTION_DISPATCH_TABLE = 0x81a867u,
       ACTION_TARGET_REQUEST = 0x7e0a5du };
typedef struct Bus {
    uint8_t *bytes;
    uint16_t dividend;
    uint8_t divisor;
    uint16_t quotient;
    uint16_t remainder;
    uint8_t multiplicand8;
    uint8_t multiplier8;
    uint16_t product;
    uint8_t multiply_active;
} Bus;
typedef struct Case {
    uint8_t opcode;
    uint8_t operand[5];
    uint8_t operand_bytes;
    uint16_t handler;
    uint16_t expected_code;
    uint16_t expected_argument;
    uint16_t expected_cursor;
    uint16_t initial_f462;
    uint16_t expected_f45a;
    uint16_t expected_f45c;
    uint16_t expected_f462;
    uint16_t expected_f464;
    uint8_t child_carry;
    uint16_t expected_condition;
} Case;
typedef struct ChildState {
    const Lufia2Memory *memory;
    uint8_t unavailable;
    unsigned calls;
    uint8_t dispatch_enabled;
} ChildState;

static uint32_t CanonicalAddress(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if ((bank < 0x40u || (bank >= 0x80u && bank <= 0xbfu)) &&
        offset < 0x2000u)
        return 0x7e0000u | offset;
    return address & 0x00ffffffu;
}
static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    const uint8_t mirrored = bank < 0x40u ||
        (bank >= 0x80u && bank <= 0xbfu);
    switch (mirrored ? offset : 0xffffu) {
    case 0x4214u: return (uint8_t)bus->quotient;
    case 0x4215u: return (uint8_t)(bus->quotient >> 8);
    case 0x4216u: return (uint8_t)(bus->multiply_active ? bus->product : bus->remainder);
    case 0x4217u: return (uint8_t)((bus->multiply_active ? bus->product : bus->remainder) >> 8);
    default: return bus->bytes[CanonicalAddress(address)];
    }
}
static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    const uint8_t mirrored = bank < 0x40u ||
        (bank >= 0x80u && bank <= 0xbfu);
    switch (mirrored ? offset : 0xffffu) {
    case 0x4202u:
        bus->multiplicand8 = value;
        break;
    case 0x4203u:
        bus->multiplier8 = value;
        bus->product = (uint16_t)bus->multiplicand8 * value;
        bus->multiply_active = 1u;
        break;
    case 0x4204u:
        bus->dividend = (uint16_t)((bus->dividend & 0xff00u) | value);
        break;
    case 0x4205u:
        bus->dividend = (uint16_t)((bus->dividend & 0x00ffu) |
                                   ((uint16_t)value << 8));
        break;
    case 0x4206u:
        bus->divisor = value;
        bus->multiply_active = 0u;
        bus->quotient = value == 0u ? 0xffffu :
            (uint16_t)(bus->dividend / value);
        bus->remainder = value == 0u ? bus->dividend :
            (uint16_t)(bus->dividend % value);
        break;
    default:
        bus->bytes[CanonicalAddress(address)] = value;
        break;
    }
}
static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8));
}
static uint16_t Read16(Bus *bus, uint32_t address) {
    return (uint16_t)(Read(bus, address) |
        ((uint16_t)Read(bus, address + 1u) << 8));
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *child = context;
    if (child->dispatch_enabled) {
        Bus *bus = child->memory->context;
        ++child->calls;
        if (target == 0x85cd8cu && site == 0x81a832u && frame_size == 3u) {
            Write(bus, 0x7ff44eu, 0x20u);
            Write16(bus, 0x7ff450u, 0x1234u);
            SimulateRtlFrame(child->memory, cpu);
            return 1u;
        }
        if (target == 0x81b228u && site == 0x81a841u && frame_size == 2u) {
            SimulateRtsFrame(child->memory, cpu);
            return 1u;
        }
        if (target == 0x81b057u && site == 0x81ab07u && frame_size == 3u) {
            SimulateRtlFrame(child->memory, cpu);
            return 1u;
        }
        return 0u;
    }
    (void)site;
    if (frame_size != 3u) return 0u;
    if (target == 0x81895eu) {
        ++child->calls;
        if (child->unavailable == 1u) return 0u; /* child unwind */
        cpu->carry = 0u;
        SimulateRtlFrame(child->memory, cpu);
        if (child->unavailable == 2u)
            cpu->accumulator_is_8_bit = 0u; /* native post-child handoff */
        return 1u;
    }
    if (target == 0x858a2fu || target == 0x85ec81u) {
        ++child->calls;
        cpu->carry = 0u;
        SimulateRtlFrame(child->memory, cpu);
        return 1u;
    }
    if (target != 0x85e0e4u) return 0u;
    ++child->calls;
    cpu->carry = child->unavailable;
    SimulateRtlFrame(child->memory, cpu);
    return 1u;
}

static int RunCase(const Case *test) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    ChildState child = {&memory, test->child_carry, 0u, 0u};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    /* Caller supplies the VM cursor/bank and jump origin in DP/WRAM. */
    Write16(&bus, 0x0000bbu, 0x8000u);
    Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u);
    Write(&bus, 0x7e0a44u, 0x96u);
    Write16(&bus, 0x7e0a45u, 0x8000u);
    Write(&bus, 0x7e0a47u, 0x96u);
    Write16(&bus, 0x7e0a48u, 0x8002u);
    Write(&bus, 0x7e0a4au, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, test->opcode);
    for (uint8_t index = 0u; index < test->operand_bytes; ++index)
        Write(&bus, SCRIPT_ADDRESS + 1u + index, test->operand[index]);
    Write(&bus, SCRIPT_ADDRESS + 1u + test->operand_bytes, 0x00u);
    Write16(&bus, 0x95fa5bu + 2u * 0x2au, 0x0100u);
    Write(&bus, 0x95fb67u, 4u); /* synthetic spell record byte +$0C */
    Write16(&bus, 0x859e47u + 2u * 1u, 0x0108u);
    Write16(&bus, 0x859e47u + 2u * 20u, 0x010au);
    Write16(&bus, 0x7e0108u, test->opcode == 0x2cu && test->initial_f462 != 0u ?
        test->initial_f462 : (test->expected_code == 18u ? 5u : 3u));
    Write16(&bus, 0x7e010au, test->opcode == 0x2cu ?
        test->child_carry : 0u); /* bit 1 is the spell-blocking status */
    Write16(&bus, 0x859e47u + 2u * 4u, 0x0104u);
    Write16(&bus, 0x859e47u + 2u * 8u, 0x0100u);
    Write16(&bus, 0x859e47u + 2u * 13u, 0x0106u);
    Write16(&bus, 0x859e47u + 2u * 17u, 0x0102u);
    Write16(&bus, 0x7e0100u, 7u);
    Write16(&bus, 0x7e0102u, 11u);
    Write16(&bus, 0x7e0104u, 5u);
    Write16(&bus, 0x7e0106u, 9u);
    Write16(&bus, 0x7ff4cau, 2u);
    Write16(&bus, HANDLER_TABLE, 0xb473u); /* opcode $00 */
    Write16(&bus, HANDLER_TABLE + 2u * 0x43u, 0xbdb2u);
    Write16(&bus, HANDLER_TABLE + 2u * test->opcode, test->handler);
    Write16(&bus, 0x7ff462u, test->initial_f462);
    Write16(&bus, 0x7ff45au,
        test->opcode == 0x51u ? test->expected_f45a : 0u);
    Write16(&bus, 0x7ff4d0u,
        test->opcode == 0x51u || test->opcode == 0x52u ? 0x0081u : 0u);
    Write16(&bus, ACTION_CODE, 0xa5a5u);
    Write16(&bus, ACTION_ARGUMENT, 0xbbbbu);
    if (test->opcode == 0x24u || test->opcode == 0x25u)
        Write16(&bus, 0x859f04u, 0x0040u); /* synthetic word-field offset */
    if (test->opcode == 0x26u || test->opcode == 0x27u)
        Write16(&bus, 0x859f0fu, 0x0040u); /* synthetic byte-field offset */
    if (test->opcode == 0x42u) {
        /* $96:FADD + $8623 wraps to the synthetic $96:8100 sub-script. */
        Write16(&bus, 0x96fadfu, 0x8623u); /* table index 1 */
        Write(&bus, 0x968100u, 0x43u);
    }

    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, Child, &child);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read16(&bus, ACTION_CODE) == test->expected_code &&
        Read16(&bus, ACTION_ARGUMENT) == test->expected_argument &&
        Read(&bus, 0x7e0a5bu) == 0u &&
        Read16(&bus, 0x7ff45au) == test->expected_f45a &&
        Read16(&bus, 0x7ff45cu) == test->expected_f45c &&
        Read16(&bus, 0x7ff462u) == test->expected_f462 &&
        Read16(&bus, 0x7ff464u) == test->expected_f464 &&
        Read16(&bus, 0x7e00bbu) == test->expected_cursor &&
        Read(&bus, 0x7e00bdu) == 0x96u &&
        (test->opcode != 0x42u ||
         (Read16(&bus, 0x7e0a45u) == 0x8000u &&
          Read(&bus, 0x7e0a47u) == 0x96u &&
          Read16(&bus, 0x7e0a48u) == 0x8003u &&
          Read(&bus, 0x7e0a4au) == 0x96u)) &&
        child.calls == (test->opcode == 0x2du || test->opcode == 0x3du ? 1u :
            test->opcode == 0x4au ?
                (test->operand[0] == 0u ? 512u : 2u * test->operand[0]) : 0u) &&
        ((test->opcode != 0x4bu && test->opcode != 0x4cu) ||
         Read(&bus, 0x00000011u) ==
            (test->opcode == 0x4bu ? 4u : test->operand[0])) &&
        ((test->opcode != 0x51u && test->opcode != 0x52u) ||
         Read16(&bus, 0x7ff4d0u) == test->expected_condition) &&
        (test->opcode != 0x2cu ||
         Read16(&bus, 0x7e1264u) ==
            (test->expected_code == 18u ? 120u : 0u)) &&
        (test->opcode != 0x24u ||
         (Read16(&bus, 0x7ff48eu) == 0x1234u &&
          Read(&bus, 0x7ff490u) == 0xa5u)) &&
        (test->opcode != 0x25u ||
         (Read16(&bus, 0x7ff48eu) == 0u &&
          Read16(&bus, 0x7ff490u) == 0u &&
          Read16(&bus, 0x7ff492u) == 0x00a5u)) &&
        ((test->opcode != 0x26u && test->opcode != 0x27u) ||
         (Read(&bus, 0x7ff48eu) == (test->opcode == 0x27u ? 0x5au : 0u) &&
          Read(&bus, 0x7ff490u) == (test->opcode == 0x26u ? 0x5au : 0u))) &&
        ((test->opcode != 0x2du && test->opcode != 0x2cu) ||
         Read16(&bus, 0x7ff42eu) == test->expected_condition) &&
        cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    int pipeline_ok = 1;
    if (ok && test->opcode == 0x21u) {
        Write16(&bus, ACTION_DISPATCH_TABLE + 5u * 2u, 0xab07u);
        child.dispatch_enabled = 1u;
        child.calls = 0u;
        cpu.program_bank = 0x81u;
        cpu.data_bank = 0x97u;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        cpu.index_is_8_bit = 0u;
        const Lufia2ExecutionResult dispatched = Lufia2BattleDispatchAction(
            &memory, &cpu, Child, &child);
        pipeline_ok = dispatched.flow == LUFIA2_EXECUTION_RETURNED &&
            dispatched.pc == 0x81ab0bu && child.calls == 3u &&
            Read16(&bus, ACTION_CODE) == 5u &&
            Read16(&bus, ACTION_TARGET_REQUEST) == 0x1234u &&
            cpu.stack == 0x1ff0u && cpu.program_bank == 0x81u &&
            cpu.data_bank == 0x97u && cpu.accumulator_is_8_bit &&
            !cpu.index_is_8_bit && !cpu.decimal && cpu.direct_page == 0u;
        if (!pipeline_ok)
            fprintf(stderr, "battle VM→dispatch type 5 failed: flow=%u pc=$%06X calls=%u action=$%04X request=$%04X\n",
                dispatched.flow, dispatched.pc, child.calls,
                Read16(&bus, ACTION_CODE), Read16(&bus, ACTION_TARGET_REQUEST));
    }
    if (!ok) {
        fprintf(stderr, "battle VM opcode $%02X failed: flow=%u pc=$%06X action=$%04X arg=$%04X cursor=$%04X/$%02X stack=$%04X\n",
                test->opcode, result.flow, result.pc, Read16(&bus, ACTION_CODE),
                Read16(&bus, ACTION_ARGUMENT), Read16(&bus, 0x7e00bbu),
                Read(&bus, 0x7e00bdu), cpu.stack);
        fprintf(stderr, "child-calls=%u condition=$%04X expected=$%04X carry=%u\n",
                child.calls, Read16(&bus, 0x7ff42eu),
                test->expected_condition, cpu.carry);
    }
    free(bus.bytes);
    return ok && pipeline_ok;
}

static int RunPlayEffectBoundary(uint8_t mode) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    ChildState child = {&memory, mode, 0u, 0u};
    cpu.program_bank = 0x85u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u); Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u); Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, 0x3du);
    Write(&bus, SCRIPT_ADDRESS + 1u, 0x2au);
    Write(&bus, SCRIPT_ADDRESS + 2u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u);
    Write16(&bus, HANDLER_TABLE + 2u * 0x3du, 0xbd54u);

    const Lufia2ExecutionResult result = Lufia2BattleScriptWithChildren(
        &memory, &cpu, mode == 0u ? NULL : Child,
        mode == 0u ? NULL : &child);
    uint32_t expected_pc = 0x85b470u;
    uint16_t expected_cursor = 0x8001u;
    uint8_t expected_flow = LUFIA2_EXECUTION_BOUNDARY;
    if (mode == 1u) {
        expected_pc = 0x85bd57u;
        expected_cursor = 0x8002u;
        expected_flow = LUFIA2_EXECUTION_CHILD_UNWOUND;
    } else if (mode == 2u) {
        expected_pc = 0x85bd5bu;
        expected_cursor = 0x8002u;
    }
    const int ok = result.flow == expected_flow && result.pc == expected_pc &&
        (mode != 0u || cpu.resume_pc == expected_pc) &&
        (mode != 2u || (cpu.resume_pc == expected_pc &&
                        !cpu.accumulator_is_8_bit)) &&
        Read16(&bus, 0x7e00bbu) == expected_cursor &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.program_bank == 0x85u;
    if (!ok) fprintf(stderr,
        "battle VM PLAY_EFFECT boundary mode=%u failed: flow=%u pc=$%06X resume=$%06X cursor=$%04X expected=$%04X\n",
        mode, result.flow, result.pc, cpu.resume_pc,
        Read16(&bus, 0x7e00bbu), expected_cursor);
    free(bus.bytes);
    return ok;
}

static int RunWaitCounterHandoff(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u);
    Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u);
    Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, 0x49u);
    Write(&bus, SCRIPT_ADDRESS + 1u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u); /* opcode $00 */
    Write16(&bus, HANDLER_TABLE + 2u * 0x49u, 0xbe1au);
    Write16(&bus, 0x7e1264u, 1u); /* WRAM_BATTLE_WAIT_COUNTER */

    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY &&
        result.pc == 0x85be1au && cpu.resume_pc == 0x85be1au &&
        Read16(&bus, 0x7e00bbu) == 0x8001u &&
        Read(&bus, 0x7e00bdu) == 0x96u && Read16(&bus, 0x7e1264u) == 1u;
    if (!ok) {
        fprintf(stderr,
            "battle VM WAIT_COUNTER handoff failed: flow=%u pc=$%06X resume=$%06X cursor=$%04X/$%02X count=$%04X\n",
            result.flow, result.pc, cpu.resume_pc,
            Read16(&bus, 0x7e00bbu), Read(&bus, 0x7e00bdu),
            Read16(&bus, 0x7e1264u));
    }
    free(bus.bytes);
    return ok;
}

static int RunLivingMaskCase(uint8_t incoming_mask, uint16_t table_base,
                             const uint16_t *record_pointers,
                             const uint8_t *statuses, size_t count,
                             uint8_t expected_mask) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u);
    Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u);
    Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, 0x4du);
    Write(&bus, SCRIPT_ADDRESS + 1u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u); /* opcode $00 */
    Write16(&bus, HANDLER_TABLE + 2u * 0x4du, 0xbe56u);
    Write(&bus, 0x7ff450u, incoming_mask);
    for (size_t index = 0u; index < count; ++index) {
        Write16(&bus, 0x7e0000u + table_base + 2u * (uint32_t)index,
                record_pointers[index]);
        if (record_pointers[index] != 0u)
            Write(&bus, 0x7e0000u + record_pointers[index] + 0x0fu,
                  statuses[index]);
    }

    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read(&bus, 0x7ff450u) == expected_mask &&
        Read16(&bus, 0x7e00bbu) == 0x8002u &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    if (!ok) {
        fprintf(stderr,
            "battle VM LIVING_MASK failed: flow=%u pc=$%06X mask=$%02X expected=$%02X cursor=$%04X\n",
            result.flow, result.pc, Read(&bus, 0x7ff450u), expected_mask,
            Read16(&bus, 0x7e00bbu));
    }
    free(bus.bytes);
    return ok;
}

static int RunF450MaskCase(uint8_t mask, uint8_t initial, uint8_t expected) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u);
    Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u);
    Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, 0x50u);
    Write(&bus, SCRIPT_ADDRESS + 1u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u); /* opcode $00 */
    Write16(&bus, HANDLER_TABLE + 2u * 0x50u, 0xbe68u);
    Write(&bus, 0x7e0a5du, mask);
    Write(&bus, 0x7ff450u, initial);

    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read(&bus, 0x7ff450u) == expected &&
        Read16(&bus, 0x7e00bbu) == 0x8002u &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    if (!ok) {
        fprintf(stderr,
            "battle VM F450_MASK failed: gate=$%02X initial=$%02X final=$%02X expected=$%02X cursor=$%04X\n",
            mask, initial, Read(&bus, 0x7ff450u), expected,
            Read16(&bus, 0x7e00bbu));
    }
    free(bus.bytes);
    return ok;
}

static int RunAverageActorStatCase(uint8_t opcode, uint8_t battler_mask,
                                   uint8_t local_select,
                                   uint8_t destination_selector,
                                   uint16_t first,
                                   uint16_t second, uint16_t expected,
                                   int expect_handoff, int six_member_group) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u);
    Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u);
    Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, opcode);
    Write(&bus, SCRIPT_ADDRESS + 1u, destination_selector);
    Write(&bus, SCRIPT_ADDRESS + 2u, 0x07u); /* stat-offset table index */
    Write(&bus, SCRIPT_ADDRESS + 3u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u); /* opcode $00 */
    Write16(&bus, HANDLER_TABLE + 2u * opcode,
            opcode == 0x13u ? 0xb77bu : opcode == 0x15u ? 0xb7cfu : 0xb81cu);
    Write(&bus, opcode == 0x13u || (opcode == 0x15u && local_select != 0u)
            ? 0x7ff450u : 0x7ff44eu, battler_mask);
    Write(&bus, 0x7e0a52u, local_select);
    Write16(&bus, 0x7e0a13u, 0u); /* zero context selects $0A80 bases */
    Write16(&bus, 0x7e0a80u, 0x1000u);
    Write16(&bus, 0x7e0a82u, 0x1100u);
    Write16(&bus, 0x859e47u + 2u * 7u, 0x0020u);
    Write16(&bus, 0x7ff40eu, 0xa55au); /* destination must survive empty group */
    Write16(&bus, 0x7e1020u, first);
    Write16(&bus, 0x7e1120u, second);
    const uint32_t destination = (destination_selector & 0x80u) == 0u
        ? 0x7ff40eu + 2u * destination_selector
        : 0x7e0015u + (local_select == 0u ? 0x1000u : 0x1100u) +
              2u * (uint16_t)(destination_selector & 0x7fu);
    Write16(&bus, destination, 0xa55au);
    if (six_member_group) {
        static const uint16_t varied_values[6] = {
            0xffffu, 0xfffeu, 0xfffdu, 0xfffcu, 0xfffbu, 0xfffau
        };
        for (unsigned member = 0u; member < 6u; ++member) {
            const uint16_t record = member < 2u
                ? (uint16_t)(0x1000u + member * 0x100u)
                : (uint16_t)(0x1200u + (member - 2u) * 0x100u);
            Write16(&bus, 0x7e0a80u + 2u * member, record);
            const uint16_t value = six_member_group == 2
                ? varied_values[member] : first;
            Write16(&bus, 0x7e0000u + record + 0x20u, value);
        }
    }

    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = expect_handoff
        ? result.flow == LUFIA2_EXECUTION_BOUNDARY &&
          result.pc == 0x85c23eu && cpu.resume_pc == 0x85c23eu &&
          Read16(&bus, destination) == 0xa55au &&
          Read16(&bus, 0x7e00bbu) == 0x8003u &&
          Read(&bus, 0x7e00bdu) == 0x96u
        : result.flow == LUFIA2_EXECUTION_RETURNED &&
          result.pc == 0x85b482u && Read16(&bus, destination) == expected &&
          (destination == 0x7ff40eu ||
           Read16(&bus, 0x7ff40eu) == 0xa55au) &&
          Read16(&bus, 0x7e00bbu) == 0x8004u &&
          Read(&bus, 0x7e00bdu) == 0x96u;
    if (!ok) {
        fprintf(stderr,
            "battle VM average stat $%02X failed: flow=%u pc=$%06X resume=$%06X value=$%04X cursor=$%04X expected=$%04X\n",
            opcode, result.flow, result.pc, cpu.resume_pc, Read16(&bus, destination),
            Read16(&bus, 0x7e00bbu), expected);
    }
    free(bus.bytes);
    return ok;
}

static int RunWriteTargetStatCase(uint8_t target_mask) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u); Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u); Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, 0x14u);
    Write(&bus, SCRIPT_ADDRESS + 1u, 0u); /* source value variable */
    Write(&bus, SCRIPT_ADDRESS + 2u, 7u); /* stat offset table index */
    Write(&bus, SCRIPT_ADDRESS + 3u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u);
    Write16(&bus, HANDLER_TABLE + 2u * 0x14u, 0xb7a8u);
    Write(&bus, 0x7ff450u, target_mask);
    Write16(&bus, 0x7ff40eu, 0x1234u);
    Write16(&bus, 0x859e47u + 2u * 7u, 0x0020u);
    for (unsigned slot = 0u; slot < 6u; ++slot) {
        const uint16_t record = (uint16_t)(0x1000u + slot * 0x0100u);
        Write16(&bus, 0x7e0a80u + 2u * slot, record);
        Write16(&bus, 0x7e0000u + record + 0x20u,
                (uint16_t)(0x0100u + slot));
        Write16(&bus, 0x7e0000u + record + 0x22u,
                (uint16_t)(0xa500u + slot));
    }
    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read16(&bus, 0x7e1020u) == 0x1234u &&
        Read16(&bus, 0x7e00bbu) == 0x8004u &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    for (unsigned slot = 0u; slot < 6u; ++slot) {
        const uint32_t record = 0x7e0000u + 0x1000u + slot * 0x0100u;
        const uint16_t expected = (target_mask & (uint8_t)(1u << slot))
            ? 0x1234u : (uint16_t)(0x0100u + slot);
        ok = ok && Read16(&bus, record + 0x20u) == expected &&
            Read16(&bus, record + 0x22u) == (uint16_t)(0xa500u + slot);
    }
    if (!ok) {
        fprintf(stderr,
            "battle VM WRITE_TARGET_STAT failed: mask=$%02X flow=%u pc=$%06X slot0=$%04X slot5=$%04X cursor=$%04X\n",
            target_mask, result.flow, result.pc, Read16(&bus, 0x7e1020u),
            Read16(&bus, 0x7e1520u), Read16(&bus, 0x7e00bbu));
    }
    free(bus.bytes);
    return ok;
}

static int RunEndFF(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u);
    Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u);
    Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, 0x4fu);
    Write16(&bus, HANDLER_TABLE, 0xb473u); /* opcode $00 */
    Write16(&bus, HANDLER_TABLE + 2u * 0x4fu, 0xb476u);
    Write(&bus, 0x7e0a5bu, 0u);

    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read(&bus, 0x7e0a5bu) == 0xffu &&
        Read16(&bus, 0x7e00bbu) == 0x8001u &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    if (!ok) {
        fprintf(stderr,
            "battle VM END_FF failed: flow=%u pc=$%06X result=$%02X cursor=$%04X\n",
            result.flow, result.pc, Read(&bus, 0x7e0a5bu),
            Read16(&bus, 0x7e00bbu));
    }
    free(bus.bytes);
    return ok;
}

static int RunUnsignedDivideCase(uint16_t initial, uint16_t divisor,
                                 uint16_t expected) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u);
    Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u);
    Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, 0x55u);
    Write(&bus, SCRIPT_ADDRESS + 1u, 0x00u); /* global variable 0 */
    Write16(&bus, SCRIPT_ADDRESS + 2u, divisor);
    Write(&bus, SCRIPT_ADDRESS + 4u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u); /* opcode $00 */
    Write16(&bus, HANDLER_TABLE + 2u * 0x55u, 0xb71du);
    Write16(&bus, 0x7ff40eu, initial);

    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read16(&bus, 0x7ff40eu) == expected &&
        Read16(&bus, 0x7e00bbu) == 0x8005u &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    if (!ok) {
        fprintf(stderr,
            "battle VM UNSIGNED_DIVIDE failed: %u/%u value=$%04X expected=$%04X cursor=$%04X\n",
            initial, divisor, Read16(&bus, 0x7ff40eu), expected,
            Read16(&bus, 0x7e00bbu));
    }
    free(bus.bytes);
    return ok;
}

static int RunSetTimer(uint16_t ticks) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u);
    Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u);
    Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, 0x56u);
    Write16(&bus, SCRIPT_ADDRESS + 1u, ticks);
    Write(&bus, SCRIPT_ADDRESS + 3u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u); /* opcode $00 */
    Write16(&bus, HANDLER_TABLE + 2u * 0x56u, 0xbe22u);

    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read16(&bus, 0x7e1264u) == ticks &&
        Read16(&bus, 0x7e00bbu) == 0x8004u &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    if (!ok) {
        fprintf(stderr,
            "battle VM SET_TIMER failed: flow=%u pc=$%06X ticks=$%04X expected=$%04X cursor=$%04X\n",
            result.flow, result.pc, Read16(&bus, 0x7e1264u), ticks,
            Read16(&bus, 0x7e00bbu));
    }
    free(bus.bytes);
    return ok;
}

static int RunScaleActionSentinel(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u);
    Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u);
    Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, 0x57u);
    Write16(&bus, SCRIPT_ADDRESS + 1u, 0x0123u); /* action bias */
    Write(&bus, SCRIPT_ADDRESS + 3u, 0x77u); /* trailing selector byte */
    Write(&bus, SCRIPT_ADDRESS + 4u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u); /* opcode $00 */
    Write16(&bus, HANDLER_TABLE + 2u * 0x57u, 0xbef5u);
    Write(&bus, 0x7ff44eu, 0x80u); /* negative actor marker skips scaling */

    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read16(&bus, 0x7e09fcu) == 0x0123u &&
        Read16(&bus, 0x7e00bbu) == 0x8005u &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    if (!ok) {
        fprintf(stderr,
            "battle VM SCALE_ACTION sentinel failed: flow=%u pc=$%06X bias=$%04X cursor=$%04X\n",
            result.flow, result.pc, Read16(&bus, 0x7e09fcu),
            Read16(&bus, 0x7e00bbu));
    }
    free(bus.bytes);
    return ok;
}

static int RunScaleAction(uint16_t actor_action, uint16_t signed_value,
                          uint8_t scale, uint16_t expected_signed,
                          int should_match) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u);
    Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u);
    Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, 0x57u);
    Write16(&bus, SCRIPT_ADDRESS + 1u, 0x0123u); /* action bias */
    Write(&bus, SCRIPT_ADDRESS + 3u, scale);
    Write(&bus, SCRIPT_ADDRESS + 4u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u); /* opcode $00 */
    Write16(&bus, HANDLER_TABLE + 2u * 0x57u, 0xbef5u);
    Write(&bus, 0x7ff44eu, 0x01u);
    Write16(&bus, 0x7e0a80u, 0x1700u);
    Write16(&bus, 0x7e176eu, actor_action);
    Write16(&bus, 0x7ff462u, signed_value);
    Write16(&bus, 0x7ff47eu, 400u); /* limited field one */
    Write16(&bus, 0x7ff490u, 300u); /* limited field two */

    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read16(&bus, 0x7e09fcu) == 0x0123u &&
        Read16(&bus, 0x7ff462u) == expected_signed &&
        Read16(&bus, 0x7ff47eu) == (should_match ? 100u : 400u) &&
        Read16(&bus, 0x7ff490u) == (should_match ? 100u : 300u) &&
        Read16(&bus, 0x7e00bbu) == 0x8005u &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    if (!ok) {
        fprintf(stderr,
            "battle VM SCALE_ACTION matched failed: flow=%u pc=$%06X fields=$%04X/$%04X/$%04X cursor=$%04X\n",
            result.flow, result.pc, Read16(&bus, 0x7ff462u),
            Read16(&bus, 0x7ff47eu), Read16(&bus, 0x7ff490u),
            Read16(&bus, 0x7e00bbu));
    }
    free(bus.bytes);
    return ok;
}

static int RunClearModifiers(uint8_t opcode, uint16_t table, uint8_t count,
                             uint16_t handler) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    uint16_t pointers[6] = {0u};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u);
    Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u);
    Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, opcode);
    Write(&bus, SCRIPT_ADDRESS + 1u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u); /* opcode $00 */
    Write16(&bus, HANDLER_TABLE + 2u * opcode, handler);
    for (uint8_t index = 0u; index < count; ++index) {
        pointers[index] = index == 1u ? 0u : (uint16_t)(0x1700u + index * 0x60u);
        Write16(&bus, 0x7e0000u + table + 2u * index, pointers[index]);
        if (pointers[index] == 0u) continue;
        Write16(&bus, 0x7e0000u + pointers[index] + 0x35u, 0x5a5au);
        Write16(&bus, 0x7e0000u + pointers[index] + 0x45u, 0xa5a5u);
        for (uint8_t modifier = 0u; modifier < 7u; ++modifier)
            Write16(&bus, 0x7e0000u + pointers[index] + 0x37u + 2u * modifier,
                    (uint16_t)(0x1100u + index * 0x10u + modifier));
    }

    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read16(&bus, 0x7e00bbu) == 0x8002u &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    for (uint8_t index = 0u; ok && index < count; ++index) {
        if (pointers[index] == 0u) continue;
        ok = Read16(&bus, 0x7e0000u + pointers[index] + 0x35u) == 0x5a5au &&
             Read16(&bus, 0x7e0000u + pointers[index] + 0x45u) == 0xa5a5u;
        for (uint8_t modifier = 0u; ok && modifier < 7u; ++modifier)
            ok = Read16(&bus, 0x7e0000u + pointers[index] + 0x37u + 2u * modifier) == 0u;
    }
    if (!ok) {
        fprintf(stderr,
            "battle VM clear-modifiers $%02X failed: flow=%u pc=$%06X cursor=$%04X\n",
            opcode, result.flow, result.pc, Read16(&bus, 0x7e00bbu));
    }
    free(bus.bytes);
    return ok;
}

static int RunSimpleStateOpcode(uint8_t opcode, uint8_t operand,
                                uint32_t destination, uint8_t expected) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u);
    Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u);
    Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, opcode);
    const uint8_t has_byte_operand = opcode == 0x5au || opcode == 0x35u;
    if (has_byte_operand) {
        Write(&bus, SCRIPT_ADDRESS + 1u, operand);
        Write(&bus, SCRIPT_ADDRESS + 2u, 0x00u);
    } else {
        Write(&bus, SCRIPT_ADDRESS + 1u, 0x00u);
    }
    Write16(&bus, HANDLER_TABLE, 0xb473u); /* opcode $00 */
    Write16(&bus, HANDLER_TABLE + 2u * opcode,
        opcode == 0x5au ? 0xbfa5u : opcode == 0x35u ? 0xbccfu :
        opcode == 0x5bu ? 0xbfaeu : 0xbfb6u);
    Write(&bus, destination, 0x55u);

    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const uint16_t cursor = has_byte_operand ? 0x8003u : 0x8002u;
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read(&bus, destination) == expected &&
        Read16(&bus, 0x7e00bbu) == cursor &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    if (!ok) {
        fprintf(stderr,
            "battle VM state opcode $%02X failed: flow=%u pc=$%06X value=$%02X expected=$%02X cursor=$%04X\n",
            opcode, result.flow, result.pc, Read(&bus, destination), expected,
            Read16(&bus, 0x7e00bbu));
    }
    free(bus.bytes);
    return ok;
}

static int RunSet0A62IfCondition(uint16_t condition, uint8_t operand,
                                 uint8_t scratch_high, uint16_t expected) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u); Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u); Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, 0x36u);
    Write(&bus, SCRIPT_ADDRESS + 1u, operand);
    Write(&bus, SCRIPT_ADDRESS + 2u, 0u);
    Write16(&bus, HANDLER_TABLE, 0xb473u);
    Write16(&bus, HANDLER_TABLE + 2u * 0x36u, 0xbcd8u);
    Write16(&bus, 0x7ff42eu, condition);
    Write(&bus, 0x7e0055u, scratch_high);
    Write16(&bus, 0x7e0a62u, 0x5a5au);
    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read16(&bus, 0x7e0a62u) == expected &&
        Read16(&bus, 0x7e00bbu) == 0x8003u &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu;
    if (!ok) fprintf(stderr, "battle VM SET_0A62_IF_F42E failed\n");
    free(bus.bytes);
    return ok;
}

static int RunLeaderId(uint16_t leader_id) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u); Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u); Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, 0x1cu); Write(&bus, SCRIPT_ADDRESS + 1u, 0u);
    Write(&bus, SCRIPT_ADDRESS + 2u, 0u);
    Write16(&bus, HANDLER_TABLE, 0xb473u);
    Write16(&bus, HANDLER_TABLE + 2u * 0x1cu, 0xb8ebu);
    Write16(&bus, 0x7e11e8u, leader_id);
    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read16(&bus, 0x7ff40eu) == leader_id &&
        Read16(&bus, 0x7e00bbu) == 0x8003u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu;
    if (!ok) fprintf(stderr, "battle VM LEADER_ID failed: input=$%04X output=$%04X\n",
                     leader_id, Read16(&bus, 0x7ff40eu));
    free(bus.bytes);
    return ok;
}

static int RunActionRecordFieldSetup(uint8_t opcode, uint8_t first,
                                     uint8_t second, uint16_t expected_f45c,
                                     uint8_t expected_f45e,
                                     uint8_t expected_f460) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u); Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u); Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, opcode);
    Write(&bus, SCRIPT_ADDRESS + 1u, first);
    Write(&bus, SCRIPT_ADDRESS + 2u, second);
    Write(&bus, SCRIPT_ADDRESS + 3u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u);
    Write16(&bus, HANDLER_TABLE + 2u * opcode,
            opcode == 0x1fu ? 0xb91fu : 0xb92cu);
    Write(&bus, 0x7ff45bu, 0x6du);
    Write16(&bus, 0x7ff45cu, 0xdead); Write(&bus, 0x7ff45eu, 0xa5u);
    Write(&bus, 0x7ff460u, 0x5au); Write(&bus, 0x7ff461u, 0xc3u);
    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read16(&bus, 0x7ff45cu) == expected_f45c &&
        Read(&bus, 0x7ff45eu) == expected_f45e &&
        Read(&bus, 0x7ff460u) == expected_f460 &&
        Read(&bus, 0x7ff45bu) == 0x6du && Read(&bus, 0x7ff461u) == 0xc3u &&
        Read16(&bus, 0x7e00bbu) == 0x8004u &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    if (!ok) {
        fprintf(stderr,
            "battle VM record field setup $%02X failed: F45C=$%04X F45E/F460=$%02X/$%02X cursor=$%04X\n",
            opcode, Read16(&bus, 0x7ff45cu), Read(&bus, 0x7ff45eu),
            Read(&bus, 0x7ff460u), Read16(&bus, 0x7e00bbu));
    }
    free(bus.bytes);
    return ok;
}

static int RunClearActionWorkOpcode(uint16_t fill) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.direct_page = fill;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u); Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u); Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, 0x1du);
    Write(&bus, SCRIPT_ADDRESS + 1u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u);
    Write16(&bus, HANDLER_TABLE + 2u * 0x1du, 0xb904u);
    Write(&bus, 0x7ff451u, 0x5au);
    for (uint16_t offset = 0u; offset < 0x84u; ++offset)
        Write(&bus, 0x7ff452u + offset, 0xa5u);
    Write(&bus, 0x7ff4d6u, 0x5au);
    const Lufia2ExecutionResult result = fill == 0u
        ? Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL)
        : Lufia2BattleClearActionWork(&memory, &cpu);
    int filled = 1;
    for (uint16_t offset = 0u; offset < 0x84u; ++offset) {
        const uint8_t expected = (offset & 1u)
            ? (uint8_t)(fill >> 8u) : (uint8_t)fill;
        if (Read(&bus, 0x7ff452u + offset) != expected) filled = 0;
    }
    const uint32_t expected_pc = fill == 0u ? 0x85b482u : 0x85cce2u;
    const uint16_t expected_cursor = fill == 0u ? 0x8002u : 0x8000u;
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == expected_pc && filled &&
        Read(&bus, 0x7ff451u) == 0x5au && Read(&bus, 0x7ff4d6u) == 0x5au &&
        Read16(&bus, 0x7e00bbu) == expected_cursor &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.direct_page == fill &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    if (!ok)
        fprintf(stderr,
            "battle VM CLEAR_ACTION_WORK failed: fill=$%04X flow=%u pc=$%06X filled=%d cursor=$%04X\n",
            fill, result.flow, result.pc, filled, Read16(&bus, 0x7e00bbu));
    free(bus.bytes);
    return ok;
}

static int RunSideLeader(uint8_t actor_marker, uint8_t context,
                         uint16_t source_address, uint8_t expected) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u); Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u); Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, 0x30u); Write(&bus, SCRIPT_ADDRESS + 1u, 0u);
    Write(&bus, SCRIPT_ADDRESS + 2u, 0u);
    Write16(&bus, HANDLER_TABLE, 0xb473u);
    Write16(&bus, HANDLER_TABLE + 2u * 0x30u, 0xbb7eu);
    Write(&bus, 0x7ff44eu, actor_marker);
    Write(&bus, 0x7e0a13u, context);
    Write(&bus, 0x7e0000u + source_address, expected);
    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read16(&bus, 0x7ff40eu) == expected &&
        Read16(&bus, 0x7e00bbu) == 0x8003u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu;
    if (!ok) fprintf(stderr,
        "battle VM SIDE_LEADER failed: marker=$%02X context=$%02X source=$%04X got=$%04X expected=$%02X cursor=$%04X\n",
        actor_marker, context, source_address, Read16(&bus, 0x7ff40eu),
        expected, Read16(&bus, 0x7e00bbu));
    free(bus.bytes);
    return ok;
}

static int RunPartyByteOpcode(uint8_t opcode, uint8_t operand0,
                              uint8_t operand1, uint8_t operand2,
                              uint8_t record_value, uint16_t expected_cursor) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u); Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u); Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, opcode);
    Write(&bus, SCRIPT_ADDRESS + 1u, operand0);
    Write(&bus, SCRIPT_ADDRESS + 2u, operand1);
    Write(&bus, SCRIPT_ADDRESS + 3u, operand2);
    Write(&bus, SCRIPT_ADDRESS + 4u, 0x00u);
    Write(&bus, SCRIPT_ADDRESS + 0x10u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u);
    Write16(&bus, HANDLER_TABLE + 2u * opcode,
        opcode == 0x44u ? 0xbdcbu : opcode == 0x45u ? 0xbddau : 0xbdf3u);
    Write(&bus, 0x7e0a52u, 0u); /* choose Battler A */
    Write(&bus, 0x7ff44eu, 0u); /* valid, nonnegative actor marker */
    Write(&bus, 0x97fe26u, 1u); /* synthetic byte-record group index */
    Write(&bus, 0x7e14f0u, record_value); /* offset 4 + group stride 6 */

    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u &&
        Read16(&bus, 0x7e00bbu) == expected_cursor &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u &&
        (opcode != 0x44u || Read(&bus, 0x7e14f0u) == operand1) &&
        (opcode != 0x45u || Read16(&bus, 0x7ff40eu) == record_value) &&
        (opcode != 0x46u || expected_cursor == 0x8005u || expected_cursor == 0x8011u);
    if (!ok) fprintf(stderr,
        "battle VM party-byte opcode $%02X failed: flow=%u pc=$%06X cursor=$%04X expected=$%04X bank=$%02X PB/DB=$%02X/$%02X stack=$%04X width=%u/%u result=$%04X\n",
        opcode, result.flow, result.pc, Read16(&bus, 0x7e00bbu), expected_cursor,
        Read(&bus, 0x7e00bdu), cpu.program_bank, cpu.data_bank, cpu.stack, cpu.accumulator_is_8_bit,
        cpu.index_is_8_bit, Read16(&bus, 0x7ff40eu));
    free(bus.bytes);
    return ok;
}

static int RunPartyByteInvalidMarker(uint8_t opcode, uint16_t expected_cursor) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u); Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u); Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, opcode);
    Write(&bus, SCRIPT_ADDRESS + 1u, 0x04u);
    Write(&bus, SCRIPT_ADDRESS + 2u, 0xa5u);
    Write(&bus, SCRIPT_ADDRESS + 3u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u);
    Write16(&bus, HANDLER_TABLE + 2u * opcode,
        opcode == 0x44u ? 0xbdcbu : opcode == 0x45u ? 0xbddau : 0xbdf3u);
    Write(&bus, 0x7e0a52u, 0u); /* choose Battler A */
    Write(&bus, 0x7ff450u, 0x80u); /* selected Battler B invalid-marker bit */

    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY &&
        result.pc == 0x85c0d8u && cpu.resume_pc == 0x85c0d8u &&
        Read16(&bus, 0x7e00bbu) == expected_cursor &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.program_bank == 0x85u &&
        cpu.data_bank == 0x85u;
    if (!ok) fprintf(stderr,
        "battle VM party-byte invalid-marker opcode $%02X failed: flow=%u pc=$%06X resume=$%06X cursor=$%04X expected=$%04X bank=$%02X PB/DB=$%02X/$%02X\n",
        opcode, result.flow, result.pc, cpu.resume_pc,
        Read16(&bus, 0x7e00bbu), expected_cursor, Read(&bus, 0x7e00bdu),
        cpu.program_bank, cpu.data_bank);
    free(bus.bytes);
    return ok;
}

static int RunPartyFlagCount(uint8_t battler_b, uint8_t expected) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    static const uint16_t pointers[5] = {0x1700u, 0x1760u, 0u, 0x1820u, 0x1880u};
    static const uint8_t statuses[5] = {0x04u, 0u, 0u, 0x04u, 0u};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u); Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u); Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, 0x2fu); Write(&bus, SCRIPT_ADDRESS + 1u, 0u);
    Write(&bus, SCRIPT_ADDRESS + 2u, 0u);
    Write16(&bus, HANDLER_TABLE, 0xb473u);
    Write16(&bus, HANDLER_TABLE + 2u * 0x2fu, 0xbb4fu);
    Write(&bus, 0x7ff450u, battler_b);
    for (uint8_t index = 0u; index < 5u; ++index) {
        Write16(&bus, 0x7e0a64u + 2u * index, pointers[index]);
        if (pointers[index] != 0u)
            Write(&bus, 0x7e0000u + pointers[index] + 0x0fu, statuses[index]);
    }
    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read16(&bus, 0x7ff40eu) == expected &&
        Read16(&bus, 0x7e00bbu) == 0x8003u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu;
    if (!ok) fprintf(stderr, "battle VM PARTY_FLAG_COUNT failed\n");
    free(bus.bytes);
    return ok;
}

static int RunSelectBattlers(uint16_t choice, int handoff) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u); Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u); Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, 0x32u);
    Write(&bus, SCRIPT_ADDRESS + 1u, 0u); /* selector index 0 */
    if (!handoff) Write(&bus, SCRIPT_ADDRESS + 2u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u);
    Write16(&bus, HANDLER_TABLE + 2u * 0x32u, 0xbba2u);
    Write16(&bus, 0x85bbb6u, choice);
    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = handoff
        ? result.flow == LUFIA2_EXECUTION_BOUNDARY && result.pc == (0x850000u | choice) &&
          cpu.resume_pc == (0x850000u | choice) && Read16(&bus, 0x7e00bbu) == 0x8002u
        : result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x85b482u &&
          Read16(&bus, 0x7e00bbu) == 0x8003u;
    if (!ok) {
        fprintf(stderr,
            "battle VM SELECT_BATTLERS failed: choice=$%04X handoff=%d flow=%u pc=$%06X cursor=$%04X\n",
            choice, handoff, result.flow, result.pc, Read16(&bus, 0x7e00bbu));
    }
    free(bus.bytes);
    return ok;
}

static int RunSelectBattlersRandomLimit(uint16_t choice,
                                        uint32_t expected_resume) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u); Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u); Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, 0x32u);
    Write(&bus, SCRIPT_ADDRESS + 1u, 0u); /* selector index 0 */
    Write16(&bus, HANDLER_TABLE, 0xb473u);
    Write16(&bus, HANDLER_TABLE + 2u * 0x32u, 0xbba2u);
    Write16(&bus, 0x85bbb6u, choice);
    /* All-zero random bytes and lookup entries cannot satisfy the selected mask. */
    Write(&bus, 0x7e0559u, 0u);

    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY &&
        result.pc == expected_resume && cpu.resume_pc == expected_resume &&
        Read16(&bus, 0x7e00bbu) == 0x8002u &&
        Read(&bus, 0x7e0559u) == (uint8_t)(4096u % 55u) &&
        cpu.stack == 0x1fe8u && cpu.program_bank == 0x85u &&
        cpu.data_bank == 0x85u;
    if (!ok) fprintf(stderr,
        "battle VM selector random cap failed: table=$%04X flow=%u pc=$%06X resume=$%06X index=%u stack=$%04X\n",
        choice, result.flow, result.pc, cpu.resume_pc, Read(&bus, 0x7e0559u),
        cpu.stack);
    free(bus.bytes);
    return ok;
}

static int RunF42EBranch(uint16_t condition, int taken) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u); Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u); Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, 0x04u);
    Write16(&bus, SCRIPT_ADDRESS + 1u, 0x0010u);
    Write(&bus, SCRIPT_ADDRESS + 3u, 0x00u);
    Write(&bus, SCRIPT_ADDRESS + 0x10u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u);
    Write16(&bus, HANDLER_TABLE + 2u * 0x04u, 0xb560u);
    Write16(&bus, 0x7ff42eu, condition);
    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const uint16_t expected_cursor = taken ? 0x8011u : 0x8004u;
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read16(&bus, 0x7e00bbu) == expected_cursor &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    if (!ok) {
        fprintf(stderr,
            "battle VM JUMP_IF_F42E failed: condition=$%04X taken=%d flow=%u pc=$%06X cursor=$%04X expected=$%04X\n",
            condition, taken, result.flow, result.pc,
            Read16(&bus, 0x7e00bbu), expected_cursor);
    }
    free(bus.bytes);
    return ok;
}

static int RunCompareJump(uint8_t opcode, uint16_t left, uint16_t right,
                          int taken, int right_is_variable) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u); Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u); Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, opcode);
    Write(&bus, SCRIPT_ADDRESS + 1u, right_is_variable ? 1u : 0u);
    Write16(&bus, SCRIPT_ADDRESS + 2u, right_is_variable ? 0x8000u : right);
    Write16(&bus, SCRIPT_ADDRESS + 4u, 0x0010u);
    Write(&bus, SCRIPT_ADDRESS + 6u, 0x00u);
    Write(&bus, SCRIPT_ADDRESS + 0x10u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u);
    static const uint16_t handlers[4] = {0xb598u, 0xb5adu, 0xb5c2u, 0xb5e7u};
    static const uint16_t inclusive_handlers[2] = {0xb60au, 0xb62du};
    const uint16_t handler = opcode <= 0x09u
        ? handlers[opcode - 0x06u] : inclusive_handlers[opcode - 0x0au];
    Write16(&bus, HANDLER_TABLE + 2u * opcode, handler);
    Write16(&bus, 0x7ff40eu, right_is_variable ? right : left);
    if (right_is_variable)
        Write16(&bus, 0x7ff410u, left);
    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const uint16_t expected_cursor = taken ? 0x8011u : 0x8007u;
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read16(&bus, 0x7e00bbu) == expected_cursor &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    if (!ok) {
        fprintf(stderr,
            "battle VM compare jump $%02X failed: left=$%04X right=$%04X taken=%d cursor=$%04X expected=$%04X\n",
            opcode, left, right, taken, Read16(&bus, 0x7e00bbu), expected_cursor);
    }
    free(bus.bytes);
    return ok;
}

static int RunRandomJump(uint8_t threshold, uint8_t random_byte, int taken) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u); Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u); Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, 0x05u);
    Write(&bus, SCRIPT_ADDRESS + 1u, threshold);
    Write16(&bus, SCRIPT_ADDRESS + 2u, 0x0010u);
    Write(&bus, SCRIPT_ADDRESS + 4u, 0x00u);
    Write(&bus, SCRIPT_ADDRESS + 0x10u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u);
    Write16(&bus, HANDLER_TABLE + 2u * 0x05u, 0xb582u);
    Write(&bus, 0x7e0559u, 0u); /* next random byte will be index 1 */
    Write(&bus, 0x7e0522u, random_byte);
    const uint8_t scaled = (uint8_t)(((uint16_t)0xffu * random_byte) >> 8);
    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const uint16_t expected_cursor = taken ? 0x8011u : 0x8005u;
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read(&bus, 0x7e0559u) == 1u &&
        Read16(&bus, 0x7e00bbu) == expected_cursor &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u &&
        ((scaled < threshold) == (taken != 0));
    if (!ok) {
        fprintf(stderr,
            "battle VM RANDOM_JUMP failed: threshold=%u random=%u scaled=%u taken=%d cursor=$%04X expected=$%04X\n",
            threshold, random_byte, scaled, taken,
            Read16(&bus, 0x7e00bbu), expected_cursor);
    }
    free(bus.bytes);
    return ok;
}

static int RunVariableMath(uint8_t opcode, uint16_t initial, uint16_t value,
                           int value_is_variable, uint16_t expected) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u); Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u); Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, opcode);
    Write(&bus, SCRIPT_ADDRESS + 1u, 0u); /* destination/in-place variable 0 */
    Write16(&bus, SCRIPT_ADDRESS + 2u, value_is_variable ? 0x8001u : value);
    Write(&bus, SCRIPT_ADDRESS + 4u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u);
    const uint16_t handler = opcode == 0x0cu ? 0xb670u
        : opcode == 0x0du ? 0xb67cu : opcode == 0x0eu ? 0xb698u
        : opcode == 0x16u ? 0xb849u : opcode == 0x17u ? 0xb864u : 0xb87fu;
    Write16(&bus, HANDLER_TABLE + 2u * opcode, handler);
    Write16(&bus, 0x7ff40eu, initial);
    Write16(&bus, 0x7ff410u, value);
    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read16(&bus, 0x7ff40eu) == expected &&
        Read16(&bus, 0x7e00bbu) == 0x8005u &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    if (!ok) {
        fprintf(stderr,
            "battle VM variable math $%02X failed: initial=$%04X value=$%04X var=$%04X expected=$%04X cursor=$%04X\n",
            opcode, initial, value, Read16(&bus, 0x7ff40eu), expected,
            Read16(&bus, 0x7e00bbu));
    }
    free(bus.bytes);
    return ok;
}

static int RunUnaryVariableMath(uint8_t opcode, uint16_t initial,
                                uint16_t expected) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u); Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u); Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, opcode);
    Write(&bus, SCRIPT_ADDRESS + 1u, 0u); /* in-place variable 0 */
    Write(&bus, SCRIPT_ADDRESS + 2u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u);
    const uint16_t handler = opcode == 0x19u ? 0xb89au
        : opcode == 0x1au ? 0xb8b4u : 0xb8ccu;
    Write16(&bus, HANDLER_TABLE + 2u * opcode, handler);
    Write16(&bus, 0x7ff40eu, initial);
    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read16(&bus, 0x7ff40eu) == expected &&
        Read16(&bus, 0x7e00bbu) == 0x8003u &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    if (!ok) {
        fprintf(stderr,
            "battle VM unary $%02X failed: initial=$%04X result=$%04X expected=$%04X cursor=$%04X\n",
            opcode, initial, Read16(&bus, 0x7ff40eu), expected,
            Read16(&bus, 0x7e00bbu));
    }
    free(bus.bytes);
    return ok;
}

static int RunVariableMultiplyDivide(uint8_t opcode, uint16_t initial,
                                     uint16_t value, uint16_t expected) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u); Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u); Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, opcode);
    Write(&bus, SCRIPT_ADDRESS + 1u, 0u); /* in-place variable 0 */
    Write16(&bus, SCRIPT_ADDRESS + 2u, value);
    Write(&bus, SCRIPT_ADDRESS + 4u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u);
    Write16(&bus, HANDLER_TABLE + 2u * opcode,
            opcode == 0x0fu ? 0xb6b7u : 0xb6d2u);
    Write16(&bus, 0x7ff40eu, initial);
    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read16(&bus, 0x7ff40eu) == expected &&
        Read16(&bus, 0x7e00bbu) == 0x8005u &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    if (!ok) {
        fprintf(stderr,
            "battle VM multiply/divide $%02X failed: initial=$%04X value=$%04X result=$%04X expected=$%04X cursor=$%04X\n",
            opcode, initial, value, Read16(&bus, 0x7ff40eu), expected,
            Read16(&bus, 0x7e00bbu));
    }
    free(bus.bytes);
    return ok;
}

static int RunVariableRandomScale(uint16_t initial, uint8_t first,
                                  uint8_t second, uint8_t third,
                                  uint16_t expected) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u); Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u); Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, 0x11u);
    Write(&bus, SCRIPT_ADDRESS + 1u, 0u); /* in-place variable 0 */
    Write(&bus, SCRIPT_ADDRESS + 2u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u);
    Write16(&bus, HANDLER_TABLE + 2u * 0x11u, 0xb73bu);
    Write16(&bus, 0x7ff40eu, initial);
    Write(&bus, 0x7e0559u, 0u);
    Write(&bus, 0x7e0522u, first);
    Write(&bus, 0x7e0523u, second);
    Write(&bus, 0x7e0524u, third);
    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read16(&bus, 0x7ff40eu) == expected &&
        Read16(&bus, 0x7e00bbu) == 0x8003u &&
        Read(&bus, 0x7e00bdu) == 0x96u && Read(&bus, 0x7e0559u) == 3u &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x85u &&
        cpu.data_bank == 0x7eu && cpu.accumulator_is_8_bit == 1u &&
        cpu.index_is_8_bit == 0u;
    if (!ok) {
        fprintf(stderr,
            "battle VM random scale failed: initial=$%04X rolls=%u/%u/%u result=$%04X expected=$%04X cursor=$%04X index=%u\n",
            initial, first, second, third, Read16(&bus, 0x7ff40eu), expected,
            Read16(&bus, 0x7e00bbu), Read(&bus, 0x7e0559u));
    }
    free(bus.bytes);
    return ok;
}

static int RunLongDivide(uint16_t divisor, uint16_t dividend,
                         uint16_t scratch_high, uint16_t expected) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u); Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u); Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, 0x12u);
    Write(&bus, SCRIPT_ADDRESS + 1u, 0u); /* divisor and destination */
    Write(&bus, SCRIPT_ADDRESS + 2u, 1u); /* dividend */
    Write(&bus, SCRIPT_ADDRESS + 3u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u);
    Write16(&bus, HANDLER_TABLE + 2u * 0x12u, 0xb753u);
    Write16(&bus, 0x7ff40eu, divisor);
    Write16(&bus, 0x7ff410u, dividend);
    Write16(&bus, 0x00000064u, scratch_high);
    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read16(&bus, 0x7ff40eu) == expected &&
        Read16(&bus, 0x7e00bbu) == 0x8004u &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    if (!ok) {
        fprintf(stderr,
            "battle VM long divide failed: divisor=%u dividend=%u scratch=$%04X result=$%04X expected=$%04X cursor=$%04X\n",
            divisor, dividend, scratch_high, Read16(&bus, 0x7ff40eu),
            expected, Read16(&bus, 0x7e00bbu));
    }
    free(bus.bytes);
    return ok;
}

static int RunLongDivideLocal(uint8_t local_select, uint16_t divisor,
                              uint16_t dividend, uint16_t expected) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u); Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u); Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, 0x12u);
    Write(&bus, SCRIPT_ADDRESS + 1u, 0x80u); /* local slot 0: divisor/dest */
    Write(&bus, SCRIPT_ADDRESS + 2u, 0x81u); /* local slot 1: dividend */
    Write(&bus, SCRIPT_ADDRESS + 3u, 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u);
    Write16(&bus, HANDLER_TABLE + 2u * 0x12u, 0xb753u);
    /* A zero script context selects $0A80. Battlers 1 and 2 resolve
       distinct local bases at table offsets 0 and 2. */
    Write(&bus, 0x7ff44eu, 1u);
    Write(&bus, 0x7ff450u, 2u);
    Write16(&bus, 0x7e0a80u, 0x0200u);
    Write16(&bus, 0x7e0a82u, 0x0300u);
    Write16(&bus, 0x7e0a52u, local_select);
    const uint32_t selected_base = local_select == 0u ? 0x0200u : 0x0300u;
    const uint32_t other_base = local_select == 0u ? 0x0300u : 0x0200u;
    Write16(&bus, 0x7e0000u + selected_base + 0x15u, divisor);
    Write16(&bus, 0x7e0000u + selected_base + 0x17u, dividend);
    Write16(&bus, 0x7e0000u + other_base + 0x15u, 0xaaaau);
    Write16(&bus, 0x7e0000u + other_base + 0x17u, 0xbbbbu);
    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u &&
        Read16(&bus, 0x7e0000u + selected_base + 0x15u) == expected &&
        Read16(&bus, 0x7e0000u + selected_base + 0x17u) == dividend &&
        Read16(&bus, 0x7e0000u + other_base + 0x15u) == 0xaaaau &&
        Read16(&bus, 0x7e0000u + other_base + 0x17u) == 0xbbbbu &&
        Read16(&bus, 0x7ff40eu) == 0u &&
        Read16(&bus, 0x7e00bbu) == 0x8004u &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    if (!ok) {
        fprintf(stderr,
            "battle VM local long divide failed: select=%u divisor=%u dividend=%u selected0=$%04X selected1=$%04X expected=$%04X cursor=$%04X\n",
            local_select, divisor, dividend,
            Read16(&bus, 0x7e0000u + selected_base + 0x15u),
            Read16(&bus, 0x7e0000u + selected_base + 0x17u), expected,
            Read16(&bus, 0x7e00bbu));
    }
    free(bus.bytes);
    return ok;
}

static void SeedCapsuleAbilityFixture(Bus *bus, uint8_t form, uint16_t packed) {
    Write(bus, 0x7e11a3u, 1u); /* selected capsule ID */
    Write(bus, 0x7e11a4u, form);
    Write16(bus, 0x7e11ccu, packed);
}

static void InitCapsuleVm(Bus *bus, Lufia2CpuState *cpu, uint8_t opcode,
                          uint8_t form, uint16_t packed) {
    cpu->program_bank = 0x85u;
    cpu->data_bank = 0x7eu;
    cpu->stack = 0x1ff0u;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
    Write16(bus, 0x0000bbu, 0x8000u);
    Write(bus, 0x0000bdu, 0x96u);
    Write16(bus, 0x7e0a42u, 0x8000u);
    Write(bus, 0x7e0a44u, 0x96u);
    Write16(bus, HANDLER_TABLE, 0xb473u); /* opcode $00 */
    Write16(bus, HANDLER_TABLE + 2u * opcode,
        opcode == 0x3fu ? 0xb652u : 0xb8f7u);
    SeedCapsuleAbilityFixture(bus, form, packed);
}

static int RunCapsuleAbilities(uint8_t form, uint16_t packed, uint16_t expected) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    InitCapsuleVm(&bus, &cpu, 0x40u, form, packed);
    Write(&bus, SCRIPT_ADDRESS, 0x40u);
    Write(&bus, SCRIPT_ADDRESS + 1u, 0x00u); /* destination selector */
    Write(&bus, SCRIPT_ADDRESS + 2u, 0x00u); /* end */

    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read16(&bus, 0x7ff40eu) == expected &&
        Read16(&bus, 0x7e00bbu) == 0x8003u &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    if (!ok) {
        fprintf(stderr,
            "battle VM CAPSULE_ABILITIES failed: flow=%u pc=$%06X mask=$%04X cursor=$%04X\n",
            result.flow, result.pc, Read16(&bus, 0x7ff40eu),
            Read16(&bus, 0x7e00bbu));
    }
    free(bus.bytes);
    return ok;
}

static int RunCapsuleAbilitySelector(uint8_t selector, uint8_t local_select,
                                     uint16_t local_base) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    InitCapsuleVm(&bus, &cpu, 0x40u, 2u, 0x002du);
    Write(&bus, SCRIPT_ADDRESS, 0x40u);
    Write(&bus, SCRIPT_ADDRESS + 1u, selector);
    Write(&bus, SCRIPT_ADDRESS + 2u, 0x00u);
    uint32_t destination;
    if ((selector & 0x80u) == 0u) {
        destination = 0x7ff40eu + 2u * selector;
    } else {
        Write16(&bus, 0x7e0a52u, local_select);
        Write16(&bus, 0x7e0a13u, local_select);
        Write16(&bus, local_select == 0u ? 0x7e0a80u : 0x7e0a64u,
                local_base);
        destination = 0x7e0015u + local_base +
            2u * (uint16_t)(selector & 0x7fu);
    }
    Write16(&bus, destination, 0xaaaau);
    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read16(&bus, destination) == 0x0005u &&
        Read16(&bus, destination + 2u) == 0u &&
        Read16(&bus, 0x7e00bbu) == 0x8003u &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    if (!ok) fprintf(stderr,
        "battle VM CAPSULE_ABILITIES selector failed: selector=$%02X local=%u base=$%04X value=$%04X db=$%02X dp=$%04X candidates=$%04X/$%04X flow=%u pc=$%06X\n",
        selector, local_select, local_base, Read16(&bus, destination),
        cpu.data_bank, cpu.direct_page,
        Read16(&bus, 0x7e0015u + local_base + 2u * (selector & 0x7fu)),
        Read16(&bus, 0x850015u + local_base + 2u * (selector & 0x7fu)),
        result.flow, result.pc);
    free(bus.bytes);
    return ok;
}

static int RunCapsuleAbilityJump(uint8_t ability_index, int taken) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    InitCapsuleVm(&bus, &cpu, 0x3fu, 2u, 0x002du);
    Write(&bus, SCRIPT_ADDRESS, 0x3fu);
    Write(&bus, SCRIPT_ADDRESS + 1u, ability_index);
    Write16(&bus, SCRIPT_ADDRESS + 2u, 0x0010u);
    Write(&bus, SCRIPT_ADDRESS + 4u, 0x00u); /* fallthrough end */
    Write(&bus, SCRIPT_ADDRESS + 0x10u, 0x00u); /* taken end */

    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const uint16_t expected_cursor = taken ? 0x8011u : 0x8005u;
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u && Read16(&bus, 0x7e00bbu) == expected_cursor &&
        Read(&bus, 0x7e00bdu) == 0x96u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    if (!ok) {
        fprintf(stderr,
            "battle VM JUMP_IF_CAPSULE_ABILITY failed: ability=%u taken=%d flow=%u pc=$%06X cursor=$%04X expected=$%04X\n",
            ability_index, taken, result.flow, result.pc,
            Read16(&bus, 0x7e00bbu), expected_cursor);
    }
    free(bus.bytes);
    return ok;
}

static int RunPopupSlotFilter(uint8_t mode, uint8_t slot_type,
                              uint8_t expected_count) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    const uint8_t opcode = mode == 4u ? 0x4bu : 0x4cu;
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x0000bbu, 0x8000u);
    Write(&bus, 0x0000bdu, 0x96u);
    Write16(&bus, 0x7e0a42u, 0x8000u);
    Write(&bus, 0x7e0a44u, 0x96u);
    Write(&bus, SCRIPT_ADDRESS, opcode);
    if (opcode == 0x4cu) Write(&bus, SCRIPT_ADDRESS + 1u, mode);
    Write(&bus, SCRIPT_ADDRESS + (opcode == 0x4cu ? 2u : 1u), 0x00u);
    Write16(&bus, HANDLER_TABLE, 0xb473u);
    Write16(&bus, HANDLER_TABLE + 2u * opcode,
            opcode == 0x4bu ? 0xbe43u : 0xbe4cu);
    Write(&bus, 0x7ff60cu, slot_type);

    const Lufia2ExecutionResult result =
        Lufia2BattleScriptWithChildren(&memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85b482u &&
        Read(&bus, 0x7e4f0au) == expected_count &&
        Read16(&bus, 0x7e00bbu) == (opcode == 0x4bu ? 0x8002u : 0x8003u) &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x85u &&
        cpu.data_bank == 0x7eu && cpu.accumulator_is_8_bit == 1u &&
        cpu.index_is_8_bit == 0u;
    if (!ok) fprintf(stderr,
        "battle VM popup slot filter failed: mode=%u type=$%02X count=%u expected=%u flow=%u pc=$%06X cursor=$%04X\n",
        mode, slot_type, Read(&bus, 0x7e4f0au), expected_count,
        result.flow, result.pc, Read16(&bus, 0x7e00bbu));
    free(bus.bytes);
    return ok;
}

int main(void) {
    static const Case cases[] = {
        {0x28u, {0u}, 0u, 0xba64u, 0x0001u, 0x0000u, 0x8002u, 0u, 0u, 0u, 0u, 0u, 0u, 0u},
        {0x2bu, {0x34u, 0x12u}, 2u, 0xba93u, 0xa503u, 0x1234u, 0x8004u, 0u, 0u, 0u, 0u, 0u, 0u, 0u},
        {0x3du, {0x2au}, 1u, 0xbd54u, 0xa5a5u, 0xbbbbu, 0x8003u, 0u, 0u, 0u, 0u, 0u, 0u, 0u},
        {0x3eu, {0x7au}, 1u, 0xbd5eu, 0xa50bu, 0xbb7au, 0x8003u, 0u, 0u, 0u, 0u, 0u, 0u, 0u},
        {0x53u, {0x4cu}, 1u, 0xbebfu, 0x0009u, 0x004cu, 0x8003u, 0u, 0u, 0u, 0u, 0u, 0u, 0u},
        {0x54u, {0xa2u}, 1u, 0xbedau, 0x0019u, 0x00a2u, 0x8003u, 0u, 0u, 0u, 0u, 0u, 0u, 0u},
        {0x29u, {0u}, 0u, 0xba81u, 0xa504u, 0xbbbbu, 0x8002u, 0u, 0u, 0u, 0u, 0u, 0u, 0u},
        {0x2au, {0u}, 0u, 0xba8au, 0xa506u, 0xbbbbu, 0x8002u, 0u, 0u, 0u, 0u, 0u, 0u, 0u},
        {0x2eu, {0u}, 0u, 0xbb46u, 0xa50du, 0xbbbbu, 0x8002u, 0u, 0u, 0u, 0u, 0u, 0u, 0u},
        {0x41u, {0u}, 0u, 0xbd6eu, 0xa50cu, 0xbbbbu, 0x8002u, 0u, 0u, 0u, 0u, 0u, 0u, 0u},
        {0x21u, {0x02u, 0x01u, 0x33u, 0x00u, 0x07u}, 5u, 0xb93du,
         0x0005u, 0xbbbbu, 0x8007u, 0u, 0x0020u, 0x0102u, 0xffcdu, 0x0020u, 0u, 0u},
        {0x21u, {0xffu, 0xffu, 0xffu, 0x7fu, 0xffu}, 5u, 0xb93du,
         0x0005u, 0xbbbbu, 0x8007u, 0u, 0x0020u, 0xffffu, 0x8001u, 0x0020u, 0u, 0u},
        {0x23u, {0x34u, 0x12u}, 2u, 0xb9b8u,
         0xa5a5u, 0xbbbbu, 0x8004u, 0u, 0x0020u, 0u, 0xedccu, 0x0020u, 0u, 0u},
        {0x24u, {0x00u, 0x34u, 0x12u, 0xa5u}, 4u, 0xb9dau,
         0xa5a5u, 0xbbbbu, 0x8006u, 0u, 0u, 0u, 0u, 0u, 0u, 0u},
        {0x25u, {0x00u, 0xa5u}, 2u, 0xba02u,
         0xa5a5u, 0xbbbbu, 0x8004u, 0u, 0u, 0u, 0u, 0u, 0u, 0u},
        {0x26u, {0x00u, 0x5au}, 2u, 0xba28u,
         0xa5a5u, 0xbbbbu, 0x8004u, 0u, 0u, 0u, 0u, 0u, 0u, 0u},
        {0x27u, {0x00u, 0x5au}, 2u, 0xba47u,
         0xa5a5u, 0xbbbbu, 0x8004u, 0u, 0u, 0u, 0u, 0u, 0u, 0u},
        {0x37u, {0u}, 0u, 0xbcedu, 0x0001u, 0x0000u, 0x8002u,
         0x3333u, 0u, 0u, 0x3333u, 0x0040u, 0u, 0u},
        {0x37u, {0u}, 0u, 0xbcedu, 0x0001u, 0x0000u, 0x8002u,
         0u, 0u, 0u, 0xfff0u, 0x0040u, 0u, 0u},
        {0x3cu, {0u}, 0u, 0xbd2cu, 0xa5a5u, 0xbbbbu, 0x8002u,
         0u, 0u, 0u, 0u, 0u, 0u, 0u},
        {0x3cu, {0u}, 0u, 0xbd2cu, 0xa5a5u, 0xbbbbu, 0x8002u,
         0x0010u, 0u, 0u, 0x0017u, 0u, 0u, 0u},
        {0x3cu, {0u}, 0u, 0xbd2cu, 0xa5a5u, 0xbbbbu, 0x8002u,
         0xfff0u, 0u, 0u, 0xffe9u, 0u, 0u, 0u},
        {0x3cu, {0u}, 0u, 0xbd2cu, 0xa5a5u, 0xbbbbu, 0x8002u,
         0x8000u, 0u, 0u, 0x7ff9u, 0u, 0u, 0u},
        {0x22u, {0x02u, 0x01u, 0x03u, 0x00u, 0x07u}, 5u, 0xb96eu,
         0x000au, 0xbbbbu, 0x8007u, 0u, 0x01dcu, 0x0102u, 0xffebu, 0x0020u, 0u, 0u},
        {0x2du, {0x2cu}, 1u, 0xbb15u, 0x0007u, 0x002cu, 0x8003u,
         0u, 0u, 0u, 0u, 0u, 0u, 0u},
        {0x2cu, {0x2au}, 1u, 0xbaa6u, 0x0002u, 0x002au, 0x8003u,
         0u, 0u, 0u, 0u, 0u, 0u, 0x0002u},
        {0x2cu, {0x2au}, 1u, 0xbaa6u, 0x0012u, 0x002au, 0x8003u,
         0u, 0u, 0u, 0u, 0u, 0u, 0x0000u},
        {0x2cu, {0x2au}, 1u, 0xbaa6u, 0x0012u, 0x002au, 0x8003u,
         4u, 0u, 0u, 4u, 0u, 0u, 0x0000u},
        {0x2cu, {0x2au}, 1u, 0xbaa6u, 0x0002u, 0x002au, 0x8003u,
         5u, 0u, 0u, 5u, 0u, 2u, 0x0002u},
        {0x43u, {0x00u}, 1u, 0xbdb2u, 0xa5a5u, 0xbbbbu, 0x8003u,
         0u, 0u, 0u, 0u, 0u, 0u, 0u},
        {0x42u, {0x01u, 0x00u}, 2u, 0xbd77u, 0xa5a5u, 0xbbbbu, 0x8004u,
         0u, 0u, 0u, 0u, 0u, 0u, 0u},
        {0x49u, {0u}, 0u, 0xbe1au, 0xa5a5u, 0xbbbbu, 0x8002u,
         0u, 0u, 0u, 0u, 0u, 0u, 0u},
        {0x4au, {1u}, 1u, 0xbe2bu, 0xa5a5u, 0xbbbbu, 0x8003u,
         0u, 0u, 0u, 0u, 0u, 0u, 0u},
        {0x4au, {0u}, 1u, 0xbe2bu, 0xa5a5u, 0xbbbbu, 0x8003u,
         0u, 0u, 0u, 0u, 0u, 0u, 0u},
        {0x4bu, {0u}, 0u, 0xbe43u, 0xa5a5u, 0xbbbbu, 0x8002u,
         0u, 0u, 0u, 0u, 0u, 0u, 0u},
        {0x4cu, {0x02u}, 1u, 0xbe4cu, 0xa5a5u, 0xbbbbu, 0x8003u,
         0u, 0u, 0u, 0u, 0u, 0u, 0u},
        {0x51u, {0u}, 0u, 0xbe7du, 0xa5a5u, 0xbbbbu, 0x8002u,
         0u, 0u, 0u, 0u, 0u, 0u, 0x0083u},
        {0x51u, {0u}, 0u, 0xbe7du, 0xa5a5u, 0xbbbbu, 0x8002u,
         0u, 1u, 0u, 0u, 0u, 0u, 0x0081u},
        {0x52u, {0u}, 0u, 0xbe96u, 0xa5a5u, 0xbbbbu, 0x8002u,
         0u, 0u, 0u, 0u, 0u, 0u, 0x0085u},
        {0x2du, {0x2cu}, 1u, 0xbb15u, 0xa5a5u, 0xbbbbu, 0x8003u,
         0u, 0u, 0u, 0u, 0u, 1u, 0x0002u},
    };
    unsigned passed = 0u;
    for (unsigned index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index)
        passed += (unsigned)RunCase(&cases[index]);
    passed += (unsigned)RunWaitCounterHandoff();
    passed += (unsigned)RunPlayEffectBoundary(0u); /* no child callback */
    passed += (unsigned)RunPlayEffectBoundary(1u); /* child unwinds */
    passed += (unsigned)RunPlayEffectBoundary(2u); /* width handoff */
    {
        static const uint16_t party_pointers[5] = {
            0x1000u, 0x1020u, 0u, 0x1060u, 0x1080u};
        static const uint8_t party_statuses[5] = {0u, 0x04u, 0u, 0u, 0x04u};
        static const uint16_t enemy_pointers[6] = {
            0x1100u, 0x1120u, 0x1140u, 0u, 0x1180u, 0x11a0u};
        static const uint8_t enemy_statuses[6] = {
            0u, 0x04u, 0u, 0u, 0u, 0u};
        passed += (unsigned)RunLivingMaskCase(0x1fu, 0x0a64u,
            party_pointers, party_statuses, 5u, 0x09u);
        passed += (unsigned)RunLivingMaskCase(0xb9u, 0x0a6eu,
            enemy_pointers, enemy_statuses, 6u, 0xb1u);
    }
    passed += (unsigned)RunF450MaskCase(0x5fu, 0xa5u, 0x4fu);
    passed += (unsigned)RunF450MaskCase(0x80u, 0x35u, 0x35u);
    passed += (unsigned)RunAverageActorStatCase(0x4eu, 0x03u, 0u, 0u, 10u, 11u, 10u, 0, 0);
    passed += (unsigned)RunAverageActorStatCase(0x4eu, 0x00u, 0u, 0u, 10u, 11u, 0u, 1, 0);
    passed += (unsigned)RunAverageActorStatCase(0x13u, 0x03u, 0u, 0u, 10u, 11u, 10u, 0, 0);
    passed += (unsigned)RunAverageActorStatCase(0x13u, 0x00u, 0u, 0u, 10u, 11u, 0u, 1, 0);
    passed += (unsigned)RunAverageActorStatCase(0x13u, 0x03u, 0u, 0x82u, 10u, 11u, 10u, 0, 0);
    passed += (unsigned)RunAverageActorStatCase(0x15u, 0x01u, 0u, 0u, 10u, 11u, 10u, 0, 0);
    passed += (unsigned)RunAverageActorStatCase(0x15u, 0x02u, 1u, 0u, 10u, 11u, 11u, 0, 0);
    passed += (unsigned)RunAverageActorStatCase(0x15u, 0x02u, 1u, 0x82u, 10u, 11u, 11u, 0, 0);
    passed += (unsigned)RunAverageActorStatCase(0x4eu, 0x3fu, 0u, 0u,
        0xffffu, 0xffffu, 0xffffu, 0, 1);
    passed += (unsigned)RunAverageActorStatCase(0x4eu, 0x3fu, 0u, 0u,
        0u, 0u, 0xfffcu, 0, 2);
    passed += (unsigned)RunWriteTargetStatCase(0x2du);
    passed += (unsigned)RunEndFF();
    passed += (unsigned)RunUnsignedDivideCase(20u, 3u, 6u);
    passed += (unsigned)RunUnsignedDivideCase(65535u, 1u, 65535u);
    passed += (unsigned)RunUnsignedDivideCase(65535u, 255u, 257u);
    passed += (unsigned)RunUnsignedDivideCase(1u, 0u, 0xfeffu);
    passed += (unsigned)RunSetTimer(0x1234u);
    passed += (unsigned)RunScaleActionSentinel();
    passed += (unsigned)RunScaleAction(0x0123u, 0xe6ffu, 32u, 0xf380u, 1);
    passed += (unsigned)RunScaleAction(0x0123u, 0x8000u, 255u, 0x8001u, 1);
    passed += (unsigned)RunScaleAction(0x0124u, 0xe6ffu, 32u, 0xe6ffu, 0);
    passed += (unsigned)RunClearModifiers(0x58u, 0x0a80u, 5u, 0xbf97u);
    passed += (unsigned)RunClearModifiers(0x59u, 0x0a6eu, 6u, 0xbf9eu);
    passed += (unsigned)RunSimpleStateOpcode(0x5au, 0x7du, 0x7e1262u, 0x7du);
    passed += (unsigned)RunSimpleStateOpcode(0x35u, 0x39u, 0x7e0a62u, 0x39u);
    passed += (unsigned)RunSimpleStateOpcode(0x5bu, 0u, 0x7ff8a5u, 0u);
    passed += (unsigned)RunSimpleStateOpcode(0x5cu, 0u, 0x7ffab6u, 0xffu);
    passed += (unsigned)RunCapsuleAbilities(2u, 0x002du, 0x0005u);
    passed += (unsigned)RunCapsuleAbilities(0u, 0xffffu, 0x0000u);
    for (unsigned selector = 0u; selector <= 255u; ++selector) {
        const uint8_t local_select = (uint8_t)(selector & 1u);
        const uint16_t local_base = local_select ? 0x0200u : 0x0100u;
        passed += (unsigned)RunCapsuleAbilitySelector(
            (uint8_t)selector, local_select,
            selector < 0x80u ? 0u : local_base);
    }
    passed += (unsigned)RunPopupSlotFilter(1u, 0x03u, 1u);
    passed += (unsigned)RunPopupSlotFilter(4u, 0x03u, 0u);
    for (unsigned form = 1u; form <= 6u; ++form) {
        for (unsigned bit = 0u; bit < 16u; ++bit) {
            const uint16_t packed = (uint16_t)(1u << bit);
            const unsigned shift = 3u * (form - 1u);
            const uint16_t expected = shift < 16u
                ? (uint16_t)((packed >> shift) & 7u) : 0u;
            passed += (unsigned)RunCapsuleAbilities(
                (uint8_t)form, packed, expected);
        }
    }
    passed += (unsigned)RunCapsuleAbilities(6u, 0xffffu, 0x0001u);
    passed += (unsigned)RunCapsuleAbilities(7u, 0xffffu, 0x0000u);
    passed += (unsigned)RunCapsuleAbilities(255u, 0xffffu, 0x0000u);
    for (unsigned ability_index = 0u; ability_index <= 255u; ++ability_index) {
        const uint8_t mask = ability_index == 0u ? 0x80u
            : ability_index <= 8u ? (uint8_t)(1u << (ability_index - 1u))
            : 0u;
        passed += (unsigned)RunCapsuleAbilityJump(
            (uint8_t)ability_index, (mask & 0x05u) != 0u);
    }
    passed += (unsigned)RunLeaderId(0x0027u);
    passed += (unsigned)RunLeaderId(0x0000u);
    passed += (unsigned)RunLeaderId(0xffffu);
    passed += (unsigned)RunActionRecordFieldSetup(0x1fu, 0x34u, 0x12u,
        0x1234u, 0xa5u, 0x5au);
    passed += (unsigned)RunActionRecordFieldSetup(0x20u, 0x34u, 0xc5u,
        0xdeadu, 0x34u, 0xc5u);
    passed += (unsigned)RunClearActionWorkOpcode(0u);
    passed += (unsigned)RunClearActionWorkOpcode(0x5aa5u);
    passed += (unsigned)RunSideLeader(0x80u, 0u, 0x15feu, 0x07u);
    passed += (unsigned)RunSideLeader(0x01u, 0u, 0x0a7au, 0x03u);
    passed += (unsigned)RunSideLeader(0x01u, 1u, 0x153cu, 0x09u);
    passed += (unsigned)RunPartyFlagCount(0x80u, 0u);
    passed += (unsigned)RunPartyFlagCount(0x00u, 2u);
    passed += (unsigned)RunPartyByteOpcode(0x44u, 4u, 0xa5u, 0u, 0u, 0x8004u);
    passed += (unsigned)RunPartyByteOpcode(0x45u, 0u, 4u, 0u, 0xa5u, 0x8004u);
    passed += (unsigned)RunPartyByteOpcode(0x46u, 4u, 0x10u, 0u, 0u, 0x8011u);
    passed += (unsigned)RunPartyByteOpcode(0x46u, 4u, 0x10u, 0u, 0xa5u, 0x8005u);
    passed += (unsigned)RunPartyByteInvalidMarker(0x44u, 0x8003u);
    passed += (unsigned)RunPartyByteInvalidMarker(0x45u, 0x8003u);
    passed += (unsigned)RunPartyByteInvalidMarker(0x46u, 0x8002u);
    passed += (unsigned)RunSet0A62IfCondition(0u, 0x34u, 0x12u, 0x5a5au);
    passed += (unsigned)RunSet0A62IfCondition(1u, 0x34u, 0x12u, 0x1234u);
    passed += (unsigned)RunSelectBattlers(0xbbcau, 0);
    passed += (unsigned)RunSelectBattlers(0xbeefu, 1);
    passed += (unsigned)RunSelectBattlersRandomLimit(0xbbcdu, 0x85bbdcu);
    passed += (unsigned)RunSelectBattlersRandomLimit(0xbc73u, 0x85bc80u);
    passed += (unsigned)RunF42EBranch(0u, 0);
    passed += (unsigned)RunF42EBranch(1u, 1);
    passed += (unsigned)RunCompareJump(0x06u, 5u, 5u, 1, 0);
    passed += (unsigned)RunCompareJump(0x06u, 5u, 6u, 0, 0);
    passed += (unsigned)RunCompareJump(0x07u, 5u, 5u, 0, 0);
    passed += (unsigned)RunCompareJump(0x07u, 5u, 6u, 1, 0);
    passed += (unsigned)RunCompareJump(0x08u, 5u, 4u, 1, 0);
    passed += (unsigned)RunCompareJump(0x08u, 5u, 5u, 0, 0);
    passed += (unsigned)RunCompareJump(0x08u, 0x7fffu, 0x8000u, 1, 1);
    passed += (unsigned)RunCompareJump(0x09u, 5u, 6u, 1, 0);
    passed += (unsigned)RunCompareJump(0x09u, 5u, 5u, 0, 0);
    passed += (unsigned)RunCompareJump(0x09u, 0x8000u, 0x7fffu, 1, 0);
    passed += (unsigned)RunCompareJump(0x0au, 0xffffu, 0xfffeu, 1, 1);
    passed += (unsigned)RunCompareJump(0x0au, 0xfffeu, 0xffffu, 0, 1);
    passed += (unsigned)RunCompareJump(0x0bu, 0xffffu, 0xffffu, 1, 1);
    passed += (unsigned)RunCompareJump(0x0bu, 1u, 0xffffu, 0, 1);
    passed += (unsigned)RunRandomJump(0u, 0u, 0);
    passed += (unsigned)RunRandomJump(128u, 0u, 1);
    passed += (unsigned)RunRandomJump(128u, 255u, 0);
    passed += (unsigned)RunRandomJump(255u, 255u, 1);
    passed += (unsigned)RunVariableMath(0x0cu, 0u, 0x1234u, 0, 0x1234u);
    passed += (unsigned)RunVariableMath(0x0cu, 0u, 0x5678u, 1, 0x5678u);
    passed += (unsigned)RunVariableMath(0x0du, 5u, 3u, 0, 8u);
    passed += (unsigned)RunVariableMath(0x0du, 0xffffu, 1u, 0, 0u);
    passed += (unsigned)RunVariableMath(0x0eu, 5u, 3u, 1, 2u);
    passed += (unsigned)RunVariableMath(0x0eu, 0u, 1u, 0, 0xffffu);
    passed += (unsigned)RunVariableMath(0x16u, 0xf0f0u, 0x0ff0u, 0, 0x00f0u);
    passed += (unsigned)RunVariableMath(0x17u, 0xf0f0u, 0x0ff0u, 0, 0xfff0u);
    passed += (unsigned)RunVariableMath(0x18u, 0xaaaau, 0x0f0fu, 1, 0xa5a5u);
    passed += (unsigned)RunUnaryVariableMath(0x19u, 0x1234u, 0x1234u);
    passed += (unsigned)RunUnaryVariableMath(0x19u, 0xfffeu, 2u);
    passed += (unsigned)RunUnaryVariableMath(0x19u, 0x8000u, 0x8000u);
    passed += (unsigned)RunUnaryVariableMath(0x1au, 1u, 0xffffu);
    passed += (unsigned)RunUnaryVariableMath(0x1au, 0xffffu, 1u);
    passed += (unsigned)RunUnaryVariableMath(0x1au, 0x8000u, 0x8000u);
    passed += (unsigned)RunUnaryVariableMath(0x1bu, 0u, 0u);
    passed += (unsigned)RunUnaryVariableMath(0x1bu, 0x8000u, 0xffffu);
    passed += (unsigned)RunUnaryVariableMath(0x1bu, 0x7fffu, 1u);
    passed += (unsigned)RunVariableMultiplyDivide(0x0fu, 5u, 3u, 15u);
    passed += (unsigned)RunVariableMultiplyDivide(0x0fu, 0xffffu, 2u, 0xfffeu);
    passed += (unsigned)RunVariableMultiplyDivide(0x0fu, 0x1234u, 0x10u, 0x2340u);
    passed += (unsigned)RunVariableMultiplyDivide(0x10u, 20u, 3u, 6u);
    passed += (unsigned)RunVariableMultiplyDivide(0x10u, 20u, 0u, 0xfeffu);
    passed += (unsigned)RunVariableMultiplyDivide(0x10u, 0xffecu, 3u, 0xfffau);
    passed += (unsigned)RunVariableMultiplyDivide(0x10u, 0x8000u, 1u, 0x8000u);
    passed += (unsigned)RunVariableRandomScale(1000u, 255u, 201u, 3u, 785u);
    passed += (unsigned)RunVariableRandomScale(0xffffu, 255u, 201u, 3u, 51453u);
    passed += (unsigned)RunVariableRandomScale(1200u, 0u, 0u, 0u, 0u);
    passed += (unsigned)RunLongDivide(3u, 20u, 0u, 6u);
    passed += (unsigned)RunLongDivide(3u, 255u, 0u, 85u);
    passed += (unsigned)RunLongDivide(3u, 0xffffu, 0u, 0xffu);
    passed += (unsigned)RunLongDivide(3u, 762u, 0u, 254u);
    passed += (unsigned)RunLongDivide(3u, 765u, 0u, 255u);
    passed += (unsigned)RunLongDivide(3u, 771u, 0u, 255u);
    passed += (unsigned)RunLongDivide(0u, 10u, 0u, 255u);
    passed += (unsigned)RunLongDivide(3u, 20u, 1u, 6u);
    passed += (unsigned)RunLongDivide(256u, 65535u, 0u, 255u);
    passed += (unsigned)RunLongDivide(1000u, 65535u, 0u, 65u);
    passed += (unsigned)RunLongDivide(65535u, 65535u, 0u, 1u);
    passed += (unsigned)RunLongDivide(1u, 0u, 0u, 0u);
    passed += (unsigned)RunLongDivideLocal(0u, 3u, 20u, 6u);
    passed += (unsigned)RunLongDivideLocal(1u, 3u, 20u, 6u);
    if (passed != sizeof(cases) / sizeof(cases[0]) + 737u) {
        fprintf(stderr, "battle VM synthetic checks: %u/%zu passed\n",
                passed, sizeof(cases) / sizeof(cases[0]) + 737u);
        return 1;
    }
    printf("battle VM synthetic checks: %u passed (action, variables, leader-ID copy, action-work clear, action-record field setup, call/return, wait, repeat, popup, masks, result flags, group-stat average/write, end marker, unsigned/signed/long divide, multiply, random scale, bitwise and unary operations, timer, scale-action, modifier clears, Capsule abilities, selector dispatch, condition/comparison/random jumps, variable set/add/subtract, conditional writes, and state bytes)\n",
           passed);
    return 0;
}
