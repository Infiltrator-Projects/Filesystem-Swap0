# Linux swap version 0: technical reference

## 1. Scope and recognition

The historical Linux swap format is a paging area, not an ordinary file namespace. Version 0 marks usable pages in a native bitmap. Version 1 (SWAPSPACE2) belongs to Filesystem-Swap1. This document describes the inherited implementation and does not assert standalone qualification.

The first native page contains the bitmap and the ten-byte ASCII signature SWAP-SPACE at page_bytes−10. The combined source considers 4, 8, 16, 32 and 64 KiB pages. For 4096-byte pages, the signature occupies bytes 4086–4095. Host logical sector size is separate from page size. Suspend/hibernation identities are not ordinary inactive swap media.

## 2. Bitmap decoding

For logical slot n, calculate byte index floor(n/8) and mask 1 << (n mod 8). On little-endian producers, use that byte index directly; for big-endian 32-bit words XOR it with 3, or XOR with 7 for big-endian 64-bit words. The ten signature bytes are excluded; word-swapped bit positions must also stay outside the signature. Slot zero is reserved for the header and must not be usable. A set bit means a usable slot; a clear bit denotes an unavailable slot. Never expose a slot beyond the physical container.

Physical byte zero bit one represents slot 1 in little-endian, slot 25 in big-endian 32-bit and slot 57 in big-endian 64-bit encoding. Some media admit several plausible interpretations. Require explicit known producer geometry for ambiguous inspection and mutation rather than guessing.

The highest usable slot implies the managed end. There is no independent version-0 size, label, UUID or bad-page table. At 4096 bytes per page, 4086 bitmap bytes have 32688 bit positions before excluding reserved slot zero, unavailable pages and out-of-container slots; this is not a guarantee that every producer supports this geometry.

## 3. Offline operations

Map header, unavailable pages and out-of-area space as reserved; usable pages are free only for an exclusive inactive area. Shared readers cannot know live page usage from the bitmap. Resize must preserve interior unavailable slots and reject a final slot that cannot be marked usable. Retirement of the last usable page reduces the inferred managed end. No version-1-only label or UUID mutation may be advertised. Kernel live paging, activation and swapfile extent ownership are not part of this provider.

Native format must initialise the correct page bitmap, optionally screen candidate pages for defects and publish the native signature after writing and verifying the header body. Use exclusive inactive ownership and durable host flush. The predecessor contains a private offline undo protocol; it is implementation provenance, not a native Linux v0 feature, and must be independently reviewed for compatibility before inclusion in the separated provider.

## 4. Common V2 boundary and qualification

Provide hosted recognition, offline format profiles, capacity and allocation mapping and applicable offline integrity and maintenance operations. Do not advertise a file namespace, filesystem defragmentation, or a freestanding BOOT file reader. Keep live usage explicitly unknown without authoritative host information.

Verify the original Debian Etch util-linux v0 interoperability fixture, producer-word layouts, page sizes, ambiguous bitmaps, native bounds, inactive-media protection, I/O failures and interrupted edits. Independent tools are test oracles only. Record exact standalone build and package evidence separately.

## References

- [Pinned combined header engine](https://github.com/Infiltrator-Projects/Filesystem-Swap1/blob/9d3ecd0fc5024c2f8138ae47672797c47f448fe4/module/swap_header.c)
- [Inherited technical reference](https://github.com/Infiltrator-Projects/Filesystem-Swap1/blob/9d3ecd0fc5024c2f8138ae47672797c47f448fe4/docs/Swap-TECHNICAL-REFERENCE.md)
- [Historical fixture provenance](https://github.com/Infiltrator-Projects/Filesystem-Swap1/blob/9d3ecd0fc5024c2f8138ae47672797c47f448fe4/tests/fixtures/README.md)
- [Common V2 ABI](https://github.com/Infiltrator-Projects/Libraries/blob/main/docs/FILESYSTEM_COMMON_ABI_V2.md)
