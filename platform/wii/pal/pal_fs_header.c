#include "pal_fs.h"
#include "../compat/endian_wii.h"

#include <string.h>

int pal_fs_probe_bethesda_header(const void* buf, size_t len,
                                 PalBethesdaHeaderInfo* out_info)
{
    const unsigned char* bytes = (const unsigned char*)buf;
    PalBethesdaHeaderInfo info = { PAL_HDR_UNKNOWN, 0, 0, 0 };

    if (!out_info)
        return -1;
    *out_info = info;
    if (!bytes || len < 4)
        return -1;

    /* TES4 record header is 24 bytes in the PC game. */
    if (memcmp(bytes, "TES4", 4) == 0) {
        if (len < 24)
            return -1;
        info.type = PAL_HDR_TES4;
        info.flags = fnv_read_le32(bytes + 8);
        info.version = fnv_read_le16(bytes + 20);
    } else if (memcmp(bytes, "BSA\0", 4) == 0) {
        if (len < 36)
            return -1;
        info.type = PAL_HDR_BSA;
        info.version = fnv_read_le32(bytes + 4);
        info.flags = fnv_read_le32(bytes + 12);
        info.count = fnv_read_le32(bytes + 16);
    } else {
        return -1;
    }

    *out_info = info;
    return 0;
}
