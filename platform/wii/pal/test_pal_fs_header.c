#include "pal_fs.h"

#include <string.h>

int pal_fs_header_selftest(void)
{
    unsigned char tes4[24] = { 'T', 'E', 'S', '4' };
    unsigned char bsa[36] = { 'B', 'S', 'A', 0 };
    PalBethesdaHeaderInfo info;
    int failures = 0;

    tes4[8] = 0x34;
    tes4[9] = 0x12;
    tes4[20] = 15;
    bsa[4] = 0x68;
    bsa[12] = 3;
    bsa[16] = 0x02;
    bsa[17] = 0x01;

    if (pal_fs_probe_bethesda_header(tes4, sizeof(tes4), &info) != 0 ||
        info.type != PAL_HDR_TES4 || info.flags != 0x1234 ||
        info.version != 15 || info.count != 0)
        ++failures;
    if (pal_fs_probe_bethesda_header(bsa, sizeof(bsa), &info) != 0 ||
        info.type != PAL_HDR_BSA || info.version != 0x68 ||
        info.flags != 3 || info.count != 0x102)
        ++failures;
    if (pal_fs_probe_bethesda_header(bsa, 35, &info) == 0 ||
        info.type != PAL_HDR_UNKNOWN)
        ++failures;
    if (pal_fs_probe_bethesda_header(tes4, 23, &info) == 0 ||
        pal_fs_probe_bethesda_header(NULL, 0, &info) == 0 ||
        pal_fs_probe_bethesda_header(tes4, sizeof(tes4), NULL) == 0)
        ++failures;
    return failures;
}
