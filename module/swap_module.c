/* SPDX-License-Identifier: GPL-3.0-or-later
 * A hosted paging area exposes offline storage operations through Common V2.
 * Its descriptor lets both legacy-length and media-aware V2 clients negotiate
 * the same VOLUME group without manufacturing a mounted directory namespace.
 */
#include "filesystem_partition_provider_v2.h"
#include "swap_internal.h"
#include <infiltratr/filesystem_format_choices_v2.h>
#include <string.h>

#include "filesystem_identity_v2.h"

static int identify_format_v2(const IfsFsHostRuntimeV2 *h)
{
    static const uint64_t offsets[] = { 4086u, 8182u, 16374u, 32758u, 65526u };
    uint8_t b[10];
    for (unsigned i = 0; i < sizeof offsets / sizeof offsets[0]; ++i) {
        int rc = ifs_id_read(h, offsets[i], b, sizeof b);
        if (rc == IFS_FS_NOT_FOUND) continue;
        if (rc) return rc;
        if (ifs_id_bytes(b, "SWAP-SPACE", 10)) return IFS_FS_OK;
    }
    return IFS_FS_NOT_FOUND;
}

static const IfsFsIdentityCoreV2 core = {
    {
        .header = {IFS_FS_GROUP_ABI_V2, sizeof(IfsFsIdentityCoreV2),
                   IFS_FS_GROUP_CORE, 0u, IFS_FS_CORE_PROBE},
        .probe = swap_probe
    },
    IFS_FS_IDENTITY_TAG_V2, identify_format_v2
};
static const IfsFsVolumeIdentityOpsV2 volume = {
    .media = {
        .volume = {
            .header = {IFS_FS_GROUP_ABI_V2, sizeof(IfsFsVolumeIdentityOpsV2),
                       IFS_FS_GROUP_VOLUME, 0u, IFS_FS_VOLUME_FORMAT},
            .format = swap_format
        },
        .media_abi = IFS_FS_GROUP_ABI_V2,
        .media_capabilities = IFS_FS_MEDIA_ALL & ~IFS_FS_MEDIA_SET_LABEL,
        .inspect = swap_inspect, .map = swap_map,
        .resize = swap_resize, .check = swap_check, .repair = swap_repair,
        .retire = swap_retire, .trim = swap_trim
    },
    .set_uuid = NULL
};
/* The format does not encode the producer's word order in a v0 bitmap.
 * That ambiguity is an expected probe result even after a known formatter
 * created it. Preserve the input variant for an explicit subsequent inspect. */
static int format_choice(uint32_t index, IfsFsFormatChoiceV2 *choice)
{
    static const struct { uint32_t bits; const char *name; } layouts[] = {
        {SWAP_V0, "v0 little-endian"}, {SWAP_V0 | SWAP_BE32, "v0 big-endian 32-bit"},
        {SWAP_V0 | SWAP_BE64, "v0 big-endian 64-bit"}
    };
    if (!choice || choice->structure_bytes < sizeof(*choice)) return IFS_FS_INVALID;
    if (index >= 5 * (sizeof(layouts) / sizeof(layouts[0]))) return IFS_FS_END;
    uint32_t layout = index / 5;
    uint32_t page = SWAP_MIN_PAGE << (index % 5);
    uint32_t variant = layouts[layout].bits | page;
    uint64_t units = (uint64_t)(page - SWAP_MAGIC) * 8;
    /* A host partition may include a final incomplete page. The bitmap's
     * highest bit is not addressable at every intermediate BE geometry. The
     * formatter rejects these geometries before writing. */
    {
        uint32_t byte_xor = variant & SWAP_BE64 ? 7u : variant & SWAP_BE32 ? 3u : 0u;
        while (swap_bitmap_byte((uint32_t)(units - 1), byte_xor) >= page - SWAP_MAGIC)
            units -= 8;
    }
    uint64_t capacity = units * page;
    uint64_t recommended = UINT64_C(2) * 1024 * 1024 * 1024;
    if (capacity < recommended) recommended = capacity;
    *choice = (IfsFsFormatChoiceV2){
        .structure_bytes = sizeof(*choice), .supported_format_flags = IFS_FS_FORMAT_SCAN_BAD_UNITS,
        .alternate_probe_variant = SWAP_V0 | SWAP_AMBIGUOUS | page,
        .profile = {
            .structure_bytes = sizeof(IfsFsFormatProfileV2),
            .flags = 0,
            .format_variant = variant, .probe_variant = variant,
            .exact_block_bytes = page, .layout = IFS_FS_LAYOUT_NO_NAMESPACE,
            .minimum_bytes = (uint64_t)page * 2, .recommended_bytes = recommended,
            .maximum_bytes = capacity + page - 512
        }
    };
    static const char *const sizes[] = {", 4 KiB pages", ", 8 KiB pages",
        ", 16 KiB pages", ", 32 KiB pages", ", 64 KiB pages"};
    const char *suffix = sizes[index % 5];
    size_t prefix_bytes = strlen(layouts[layout].name);
    size_t suffix_bytes = strlen(suffix) + 1;
    if (prefix_bytes + suffix_bytes > sizeof(choice->name)) return IFS_FS_INVALID;
    memcpy(choice->name, layouts[layout].name, prefix_bytes);
    memcpy(choice->name + prefix_bytes, suffix, suffix_bytes);
    return IFS_FS_OK;
}

static int default_format_profile(IfsFsFormatProfileV2 *profile)
{
    if (!profile || profile->structure_bytes < sizeof(*profile)) return IFS_FS_INVALID;
    IfsFsFormatChoiceV2 choice = {.structure_bytes = sizeof(choice)};
    int rc = format_choice(0, &choice);
    if (rc == IFS_FS_OK) *profile = choice.profile;
    return rc;
}
static const IfsFsFormatChoicesOpsV2 format_profile_ops = {
    .base = {
        .header = {IFS_FS_GROUP_ABI_V2, sizeof(IfsFsFormatChoicesOpsV2),
                   IFS_FS_GROUP_FORMAT_PROFILE, 0u, IFS_FS_FORMAT_PROFILE_DEFAULT},
        .get_default = default_format_profile
    },
    .get_choice = format_choice
};
static const IfsFsGroupHeaderV2 *group(uint32_t id,
                                       uint32_t minimum, uint32_t maximum)
{
    if (minimum > IFS_FS_GROUP_ABI_V2 ||
        maximum < IFS_FS_GROUP_ABI_V2)
        return NULL;
    if (id == IFS_FS_GROUP_CORE) return &core.base.header;
    if (id == IFS_FS_GROUP_VOLUME) return &volume.media.volume.header;
    if (id == IFS_FS_GROUP_FORMAT_PROFILE) return &format_profile_ops.base.header;
    return NULL;
}
static const IfsPartitionModuleV2 api = {
    {
    IFS_FS_COMMON_ABI_V2, sizeof(IfsPartitionModuleV2), "swap0",
    (IFS_FS_PROFILE_HOSTED | IFS_FS_PROFILE_FREESTANDING | IFS_FS_PROFILE_FIRMWARE),
    IFS_FS_GROUP_BIT(IFS_FS_GROUP_CORE) |
        IFS_FS_GROUP_BIT(IFS_FS_GROUP_VOLUME) |
        IFS_FS_GROUP_BIT(IFS_FS_GROUP_FORMAT_PROFILE),
    group
},
    IFS_PARTITION_PROVIDER_V2
};
__attribute__((visibility("default")))
const IfsFsModuleApiV2 *infiltrator_filesystem_api_v2(void) { return &api.base; }
