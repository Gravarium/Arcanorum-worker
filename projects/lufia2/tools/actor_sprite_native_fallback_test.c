#include <stdio.h>
#include <stdlib.h>

#include "common_cpu_infra.h"
#include "common_rtl.h"
#include "cpu_state.h"
#include "snes/cpu.h"

RecompReturn Lufia2DecompBridge_83ABE9(CpuState *cpu);

/* The app launcher references this ROM preparation helper from the removed
 * main.c object. It is unrelated to SnesInit's synthetic listing image. */
bool Lufia2FruePrepareFromFile(const char *path) {
    (void)path;
    return false;
}

static int fail(const char *message) {
    fprintf(stderr, "FAIL native sprite fallback: %s\n", message);
    return 1;
}

int main(int argc, char **argv) {
    if (argc != 2) return fail("expected generated program image path");
    FILE *file = fopen(argv[1], "rb");
    if (!file) return fail("cannot open generated program image");
    if (fseek(file, 0, SEEK_END) != 0) return fail("cannot seek image");
    const long end = ftell(file);
    if (end <= 0 || fseek(file, 0, SEEK_SET) != 0)
        return fail("invalid generated program image size");
    uint8_t *image = malloc((size_t)end);
    if (!image) return fail("cannot allocate image buffer");
    const size_t length = fread(image, 1u, (size_t)end, file);
    fclose(file);
    if (length != (size_t)end) {
        free(image);
        return fail("short read of generated program image");
    }

    const RtlGameInfo info = {.title = "Lufia2 synthetic native fallback"};
    RtlRegisterGame(&info);
    if (!SnesInit(image, (int)length)) {
        free(image);
        return fail("runner rejected generated program image");
    }
    free(image);

    g_cpu.PB = 0x83u;
    g_cpu.DB = 0x7eu;
    g_cpu.S = 0x1ff0u;
    g_cpu.host_return_valid = 3u;
    g_cpu.A = 0x1200u;
    g_cpu.X = 0x0100u;
    g_cpu.Y = 0u;
    g_cpu.D = 0u;
    g_cpu.m_flag = 1u;
    g_cpu.x_flag = 0u;
    g_cpu.emulation = 0u;
    g_cpu._flag_C = 0u;
    g_cpu._flag_D = 0u;
    cpu_mirrors_to_p(&g_cpu);
    g_cpu.ram[0x1ff1u] = 0xe5u;
    g_cpu.ram[0x1ff2u] = 0xf0u;
    g_cpu.ram[0x1ff3u] = 0x80u;

    const RecompReturn result = Lufia2DecompBridge_83ABE9(&g_cpu);
    if (result != RECOMP_RETURN_NORMAL || g_cpu.A != 0x2120u ||
        g_cpu.PB != 0x80u || g_cpu.S != 0x1ff3u ||
        g_cpu.m_flag != 0u || g_cpu.x_flag != 0u || g_cpu._flag_C != 0u) {
        fprintf(stderr, "FAIL native sprite fallback: result=%u A=%04x PB=%02x "
                "S=%04x M=%u X=%u C=%u\n", (unsigned)result, g_cpu.A,
                g_cpu.PB, g_cpu.S, g_cpu.m_flag, g_cpu.x_flag,
                g_cpu._flag_C);
        return 1;
    }

    puts("native sprite fallback checks: 1 passed (real X16 interpreter tail, A=$2120, RTL frame restored)");
    return 0;
}
