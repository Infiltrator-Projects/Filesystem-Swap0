# Filesystem-Swap0

## Offline engineering handbook

The [Linux swap version 0 handbook](docs/Swap0.pdf) explores **The original availability bitmap**. Its 32 pages include a worked image, annotated source, field tables, I/O traces, recovery exercises and a linked index.

The lab pins the provider source at [887c95ccd3cf](https://github.com/Infiltrator-Projects/Filesystem-Swap0/tree/887c95ccd3cf4a662b795163d64af709709a54a8). It exercises the stated geometry. The project’s qualification limits still apply.

Save the original PDF and extract the attached `workshop.zip`. With the Linux development tools listed in the lab, run these commands from the checkout root using a fresh study directory.

```sh
mkdir study
pdfdetach -save 1 -o study/workshop.zip docs/Swap0.pdf
cd study
unzip -q workshop.zip
sh run.sh
python3 construct.py empty
python3 construct.py example
cmp example.img specimen.img
```

The Python constructors use the recorded sector placements for this example. The separate compiled exercise calculates the layout through the formatter. Both work on new regular files without network access. See `START.txt` and `ORIGIN` in the attachment for prerequisites and source revisions.

## Mandatory original operating-system compatibility

**Modern implementation; original filesystem behaviour; complete native compatibility.** This is a binding engineering requirement for this provider, not a claim that qualification is already complete.

- The authoritative target is the original on-disk format and the original operating system(s) for each supported historical version and variant. Use original specifications, manuals, reference implementations and observed original-system behaviour; a modern driver or utility is an independent oracle, not a substitute for the original system.
- Media created or modified by the Common V2 provider must be recognised and usable by the original system, and original-system media must be usable by the provider. Verify bidirectional creation, reading, writing, modification, remounting and native checking/repair wherever applicable. For non-file formats, apply the equivalent native lifecycle and semantics.
- Preserve native signatures, structures, allocation rules, metadata, names, limits, feature flags, ordering, recovery semantics and variant boundaries. Implement every applicable original feature; do not invent unsupported features or silently substitute another format. Default to the original-compatible profile; later legitimate native variants must be explicitly selected where necessary.
- Better algorithms, caching, memory management, indexing, allocation and defragmentation are encouraged only when their externally observable behaviour and resulting media remain fully compatible. No private on-disk journals, reserved-field markers, proprietary extensions or modernised format semantics. Do not consume reserved space contrary to original rules.
- The production implementation remains the canonical Common V2 shared object; no kernel VFS/FUSE, external formatter or alternate production engine may substitute for it. External implementations may be used as independent test oracles only.
- Qualification must include original-system interoperability on genuine hardware or an authentic original OS running in emulation/virtualisation, including both media origins, native limits and variants, and applicable native recovery/maintenance. Record OS/version, geometry, exact source revision, operations, evidence and limitations. Modern-tool exchange, internal tests, packaging, and publication are separate evidence; none alone establishes original-system parity. Never weaken tests or report unsupported operations as successful.
- Treat any discovered incompatibility as a defect, even after a stable release. Keep implementation completion, original-system interoperability and release status distinct; explicitly record unverified scope and do not claim full compatibility before it is demonstrated.


Linux swap version 0 — independent native InfiltratorOS Common V2 provider.

## 1. Purpose and format scope

The historical SWAP-SPACE paging-area header uses a bitmap to describe usable pages. The inherited implementation covers little-endian and big-endian 32-/64-bit bitmap profiles and 4–64 KiB page sizes. These are geometry/encoding modes, not additional providers.

`SWAP0.so` exports a Common V2 paging provider with the ID `swap0`. It owns the historic SWAP-SPACE bitmap, with 15 combinations of native page size and bitmap order. The API requires an explicit order for ambiguous images. It omits labels, UUIDs and file operations.

## 2. Media operations

The module provides probe, format, inspection, allocation mapping, verification, offline resize, retirement, discard and interrupted-update recovery. Tests cover the historical util-linux header, read-only refusal, concurrent independent media and injected failures. The tests use disposable storage. Original kernel interoperability requires separate evidence.

## 3. Source provenance and completion

The module and tests were extracted from [Swap1 at 24e929b](https://github.com/Infiltrator-Projects/Filesystem-Swap1/tree/24e929b247a8b89cf65662b3f0de7efa4e05c909). Earlier provenance is recorded in [Swap1: module/swap_header.c](https://github.com/Infiltrator-Projects/Filesystem-Swap1/blob/9d3ecd0fc5024c2f8138ae47672797c47f448fe4/module/swap_header.c). Preserve applicable inherited licences and notices; new project-authored code is GPL-3.0-or-later. Extract only the assigned format and retain its native variants. Validate against original-format references and independent media; record implementation completion separately from qualification. A historical combined-provider release is not a release of this provider.

## 4. Build and release policy

The portable DEB and CPU-native RUN install `/System/Libraries/Filesystems/Swap 0.so` and `/System/Resources/Manuals/Filesystems/Swap 0.pdf`. Build with CMake and run CTest in GitHub Actions. BOOT and file relocation do not apply to paging areas.

## Technical reference

[Native format layout and extraction reference](docs/Swap0-TECHNICAL-REFERENCE.md) — field offsets, allocation and mapping semantics, identification requirements and explicit qualification boundaries.
