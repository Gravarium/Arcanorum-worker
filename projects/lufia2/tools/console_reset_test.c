#include <stddef.h>
#include <stdbool.h>
#include <stdlib.h>

static int g_fail_next_alloc;
static unsigned g_overlay_calls;
static unsigned g_snapshot_calls;
static bool g_snapshot_result;
static const void *g_snapshot_data;
static size_t g_snapshot_size;

static void *HarnessMalloc(size_t size) {
    if (g_fail_next_alloc) {
        g_fail_next_alloc = 0;
        return NULL;
    }
    return malloc(size);
}

static void HarnessFree(void *pointer) { free(pointer); }

#define malloc HarnessMalloc
#define free HarnessFree
#define main Lufia2EmbeddedProgramMain
#include "../upstream/Lufia2SNESRecomp/src/main.c"
#undef main
#undef free
#undef malloc

uint8 *g_sram;
int g_sram_size;

bool RtlLoadSnapshotFromMemory(const void *data, size_t size) {
    ++g_snapshot_calls;
    g_snapshot_data = data;
    g_snapshot_size = size;
    return g_snapshot_result;
}

void Lufia2OverlayUiPush(const char *message, int duration_ms) {
    (void)duration_ms;
    if (message && strcmp(message, "Reset unavailable") == 0)
        ++g_overlay_calls;
}

static unsigned g_checks;

static int Check(int condition, const char *label) {
    ++g_checks;
    if (condition) return 1;
    fprintf(stderr, "FAIL %s\n", label);
    return 0;
}

static void ResetHarness(void) {
    g_overlay_calls = 0;
    g_snapshot_calls = 0;
    g_snapshot_result = true;
    g_snapshot_data = NULL;
    g_snapshot_size = 0;
    g_fail_next_alloc = 0;
    s_power_on_state = NULL;
    s_power_on_size = 0;
    g_sram = NULL;
    g_sram_size = 0;
}

int main(void) {
    static uint8_t sram[8];
    static uint8_t baseline[4] = {1, 2, 3, 4};
    unsigned failures = 0;

    ResetHarness();
    for (unsigned i = 0; i < sizeof(sram); ++i) sram[i] = (uint8_t)(0xA0u + i);
    g_sram = sram;
    g_sram_size = (int)sizeof(sram);
    s_power_on_state = baseline;
    s_power_on_size = sizeof(baseline);
    ResetConsole();
    failures += !Check(g_snapshot_calls == 1, "successful reset calls snapshot once");
    failures += !Check(g_snapshot_data == baseline && g_snapshot_size == sizeof(baseline),
                       "saved baseline pointer and size forwarded");
    failures += !Check(sram[0] == 0xA0 && sram[7] == 0xA7,
                       "successful reset restores SRAM bytes");
    failures += !Check(g_overlay_calls == 0, "successful reset has no unavailable overlay");

    ResetHarness();
    for (unsigned i = 0; i < sizeof(sram); ++i) sram[i] = (uint8_t)(0x50u + i);
    g_sram = sram;
    g_sram_size = (int)sizeof(sram);
    s_power_on_state = baseline;
    s_power_on_size = sizeof(baseline);
    g_snapshot_result = false;
    ResetConsole();
    failures += !Check(g_snapshot_calls == 1, "failed snapshot load is called once");
    failures += !Check(sram[0] == 0x50 && sram[7] == 0x57,
                       "failed snapshot load still restores SRAM bytes");

    ResetHarness();
    g_sram = sram;
    g_sram_size = (int)sizeof(sram);
    ResetConsole();
    failures += !Check(g_snapshot_calls == 0 && g_overlay_calls == 1,
                       "missing baseline reports reset unavailable without loading");

    ResetHarness();
    g_sram = sram;
    g_sram_size = (int)sizeof(sram);
    s_power_on_state = baseline;
    s_power_on_size = sizeof(baseline);
    g_fail_next_alloc = 1;
    ResetConsole();
    failures += !Check(g_snapshot_calls == 0 && g_overlay_calls == 1,
                       "SRAM-copy allocation failure reports unavailable without loading");

    if (failures) return 1;
    printf("console reset checks: %u passed (snapshot success/failure, SRAM preservation, missing baseline, allocation failure)\n",
           g_checks);
    return 0;
}
