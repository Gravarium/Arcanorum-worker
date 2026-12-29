/*
 * Small synthetic smoke check for the checked-in Lufia II resource decoder.
 *
 * Build from the project checkout after building lufia2_resource_format:
 *   cc -std=c11 -Wall -Wextra -Werror -Ilib/lufia2-decomp/include \
 *     projects/lufia2/tools/resource_codec_smoke.c \
 *     build/decomp-tests/liblufia2_resource_format.a -o /tmp/resource-codec-smoke
 *   /tmp/resource-codec-smoke
 *
 * These synthetic streams validate decoder mechanics only; they are not ROM
 * fixtures and do not establish original-ROM compatibility.
 */
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "lufia2/resource_format.h"

int main(void) {
    size_t consumed = 0;
    uint8_t output[16] = {0};

    const uint8_t literal[] = {3, 0, 0, 'A', 'B', 'C'};
    assert(Lufia2ResourceDecode(literal, sizeof literal, output,
                                sizeof output, &consumed) == LUFIA2_RESOURCE_OK);
    assert(consumed == sizeof literal);
    assert(memcmp(output, "ABC", 3) == 0);

    const uint8_t overlapping_reference[] = {4, 0, 0x80, 'A', 0xFF, 0xF1};
    memset(output, 0, sizeof output);
    consumed = 0;
    assert(Lufia2ResourceDecode(overlapping_reference,
                                sizeof overlapping_reference, output,
                                sizeof output, &consumed) == LUFIA2_RESOURCE_OK);
    assert(consumed == sizeof overlapping_reference);
    assert(memcmp(output, "AAAA", 4) == 0);

    const uint8_t reference_before_output[] = {3, 0, 0x80, 0xFF, 0xF1};
    assert(Lufia2ResourceDecode(reference_before_output,
                                sizeof reference_before_output, output,
                                sizeof output, NULL) ==
           LUFIA2_RESOURCE_BAD_REFERENCE);

    const uint8_t empty_stream[] = {0, 0};
    assert(Lufia2ResourceDecode(empty_stream, sizeof empty_stream, output,
                                sizeof output, NULL) == LUFIA2_RESOURCE_OVERRUN);

    return 0;
}
