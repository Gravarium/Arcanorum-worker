#include "core/cpu_internal.h"
#include "lufia2/party.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24, RECORD = 0x7e0034u };
typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static void Put16(Bus *bus, uint16_t offset, uint16_t value) {
    bus->bytes[RECORD + offset] = (uint8_t)value;
    bus->bytes[RECORD + offset + 1u] = (uint8_t)(value >> 8u);
}

static uint16_t Get16(Bus *bus, uint16_t offset) {
    return (uint16_t)(bus->bytes[RECORD + offset] |
        ((uint16_t)bus->bytes[RECORD + offset + 1u] << 8u));
}

static void InitCpu(Lufia2CpuState *cpu) {
    *cpu = (Lufia2CpuState){0};
    cpu->program_bank = 0x81u;
    cpu->data_bank = 0x7eu;
    cpu->stack = 0x1ff0u;
    cpu->accumulator = 0xa55au;
    cpu->x = (uint16_t)RECORD;
    cpu->y = 0x7cu;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 1u;
    cpu->negative = 1u;
    cpu->overflow = 1u;
    cpu->zero = 0u;
    cpu->carry = 1u;
    cpu->irq_disable = 1u;
    cpu->decimal = 0u;
}

static int CheckState(const Lufia2CpuState *cpu, const char *pass, uint8_t decimal) {
    const int okay = cpu->x == (uint16_t)RECORD && cpu->y == 0x7cu &&
        cpu->accumulator == 0xa55au && cpu->accumulator_is_8_bit &&
        cpu->index_is_8_bit && cpu->negative && cpu->overflow && !cpu->zero &&
        cpu->carry && cpu->irq_disable && cpu->decimal == decimal && cpu->data_bank == 0x7eu &&
        cpu->stack == 0x1ff0u;
    if (!okay) fprintf(stderr, "%s state A=%04x X=%04x Y=%04x S=%04x DB=%02x widths=%u/%u flags=%u%u%u%u\n",
        pass, cpu->accumulator, cpu->x, cpu->y, cpu->stack, cpu->data_bank,
        cpu->accumulator_is_8_bit, cpu->index_is_8_bit, cpu->negative,
        cpu->overflow, cpu->zero, cpu->carry);
    return okay;
}

static int Run(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Put16(&bus, 0x51u, 0xfff0u); Put16(&bus, 0x74u, 0x0020u); /* wraps to $0010 */
    Put16(&bus, 0x53u, 0x3456u); Put16(&bus, 0x76u, 0x0102u);
    Put16(&bus, 0x5du, 0xffffu); Put16(&bus, 0x84u, 1u); Put16(&bus, 0x92u, 0u);
    Put16(&bus, 0x5bu, 190u); Put16(&bus, 0x82u, 5u); Put16(&bus, 0x90u, 5u);
    Put16(&bus, 0x59u, 100u); Put16(&bus, 0x80u, 200u); Put16(&bus, 0x8eu, 2u);
    Put16(&bus, 0x57u, 0xfffeu); Put16(&bus, 0x7eu, 1u); Put16(&bus, 0x8cu, 1u);
    Put16(&bus, 0x55u, 20u); Put16(&bus, 0x7cu, 30u); Put16(&bus, 0x8au, 40u);
    Put16(&bus, 0x86u, 7u); Put16(&bus, 0x88u, 6u);

    Lufia2CpuState cpu;
    InitCpu(&cpu);
    const Lufia2ExecutionResult normal = Lufia2PartyDerivedStats(&memory, &cpu);
    int okay = normal.flow == LUFIA2_EXECUTION_RETURNED && normal.pc == 0x81f4e8u &&
        CheckState(&cpu, "normal", 0u);
    const uint16_t expected_offsets[] = {0x25u, 0x27u, 0x35u, 0x33u, 0x31u, 0x2fu,
                                         0x2du, 0x29u, 0x2bu};
    const uint16_t expected_values[] = {0x0010u, 0x3558u, 1u, 199u, 302u, 0u, 90u, 97u, 51u};
    unsigned checks = 2u;
    for (unsigned i = 0u; okay && i < sizeof(expected_offsets) / sizeof(expected_offsets[0]); ++i) {
        const uint16_t got = Get16(&bus, expected_offsets[i]);
        okay &= got == expected_values[i];
        if (got != expected_values[i])
            fprintf(stderr, "derived offset $%02x got=$%04x expected=$%04x\n",
                    expected_offsets[i], got, expected_values[i]);
        ++checks;
    }

    Put16(&bus, 0x78u, 0xbeefu);
    Put16(&bus, 0x7au, 0xcafeu);
    InitCpu(&cpu);
    const Lufia2ExecutionResult overrides = Lufia2PartyDerivedStats(&memory, &cpu);
    okay &= overrides.flow == LUFIA2_EXECUTION_RETURNED && overrides.pc == 0x81f4e8u &&
        Get16(&bus, 0x29u) == 0xbeefu && Get16(&bus, 0x2bu) == 0xcafeu &&
        CheckState(&cpu, "override", 0u);
    checks += 4u;

    for (unsigned offset = 0u; offset <= 0x94u; ++offset)
        bus.bytes[RECORD + offset] = 0u;
    Put16(&bus, 0x51u, 0x0099u);
    Put16(&bus, 0x74u, 0x0001u);
    InitCpu(&cpu);
    cpu.decimal = 1u;
    const Lufia2ExecutionResult bcd = Lufia2PartyDerivedStats(&memory, &cpu);
    okay &= bcd.flow == LUFIA2_EXECUTION_RETURNED && bcd.pc == 0x81f4e8u &&
        Get16(&bus, 0x25u) == 0x0100u && CheckState(&cpu, "BCD", 1u);
    checks += 3u;
    free(bus.bytes);
    if (!okay) return 1;
    printf("party derived stats: %u passed (16-bit carry/wrap, two-modifier carry feed, >=200 agility cap, dependent totals, overrides, BCD add, CPU/P restoration)\n",
           checks);
    return 0;
}

int main(void) { return Run(); }
