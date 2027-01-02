/* Exercise actual pinned RtlWriteSram with a failed backup rotation. */
#include "common_rtl.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

enum { SRAM_SIZE = 8 };

static uint8_t sram[SRAM_SIZE];

static int WriteBytes(const char *path, const uint8_t *bytes, size_t count) {
    FILE *file = fopen(path, "wb");
    if (!file) return 0;
    const int ok = fwrite(bytes, 1u, count, file) == count;
    return fclose(file) == 0 && ok;
}

static int CheckBytes(const char *path, const uint8_t *bytes, size_t count) {
    uint8_t actual[SRAM_SIZE + 1u];
    FILE *file = fopen(path, "rb");
    if (!file) return 0;
    const size_t read = fread(actual, 1u, sizeof(actual), file);
    const int ok = fclose(file) == 0 && read == count &&
        memcmp(actual, bytes, count) == 0;
    return ok;
}

int main(void) {
    static const uint8_t old_sram[SRAM_SIZE] = {
        0x11u, 0x12u, 0x13u, 0x14u, 0x15u, 0x16u, 0x17u, 0x18u
    };
    static const uint8_t new_sram[SRAM_SIZE] = {
        0x81u, 0x82u, 0x83u, 0x84u, 0x85u, 0x86u, 0x87u, 0x88u
    };
    static const uint8_t sentinel[] = {0xA5u};
    (void)mkdir("sram-write-test", 0755);
    (void)mkdir("sram-write-test/save.srm.bak", 0755);
    if (!WriteBytes("sram-write-test/save.srm", old_sram, sizeof(old_sram)) ||
        !WriteBytes("sram-write-test/save.srm.bak/sentinel", sentinel,
                    sizeof(sentinel))) {
        fputs("could not seed SRAM test files\n", stderr);
        return 2;
    }

    memcpy(sram, new_sram, sizeof(sram));
    g_sram = sram;
    g_sram_size = (int)sizeof(sram);
    RtlSetSaveRoot("sram-write-test");
    RtlWriteSram();

    const int current_replaced = CheckBytes("sram-write-test/save.srm",
                                             new_sram, sizeof(new_sram));
    const int backup_obstruction_preserved = CheckBytes(
        "sram-write-test/save.srm.bak/sentinel", sentinel, sizeof(sentinel));
    if (!current_replaced || !backup_obstruction_preserved) {
        fprintf(stderr,
            "direct SRAM write after backup-rename failure: current=%d backup=%d\n",
            current_replaced, backup_obstruction_preserved);
        return 1;
    }

    if (access("/dev/full", W_OK) == 0) {
        FILE *probe = fopen("/dev/full", "wb");
        if (!probe) return 2;
        const size_t probe_written = fwrite(new_sram, 1u, sizeof(new_sram), probe);
        const int probe_closed = fclose(probe);
        if (probe_written == sizeof(new_sram) && probe_closed == 0) {
            fputs("/dev/full did not produce the expected write/close error\n", stderr);
            return 2;
        }
        if (unlink("sram-write-test/save.srm") != 0 ||
            symlink("/dev/full", "sram-write-test/save.srm") != 0) {
            fputs("could not install full-device save target\n", stderr);
            return 2;
        }
        RtlWriteSram();
        struct stat status;
        char target[32];
        const ssize_t target_size = readlink("sram-write-test/save.srm",
                                             target, sizeof(target));
        const int failed_write_ignored = lstat("sram-write-test/save.srm", &status) == 0 &&
            S_ISLNK(status.st_mode) && target_size == 9 &&
            memcmp(target, "/dev/full", 9u) == 0;
        if (!failed_write_ignored) {
            fputs("RtlWriteSram changed the /dev/full test target\n", stderr);
            return 1;
        }
        puts("RtlWriteSram ignored backup-rename and /dev/full write/close failures");
    } else {
        puts("RtlWriteSram ignored failed backup rotation and overwrote current SRAM; /dev/full unavailable");
    }
    return 0;
}
