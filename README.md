# Filesystem-Swap0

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

**Status: repository established; independent implementation pending.** The project has been separated architecturally from the [existing combined source repository](https://github.com/Infiltrator-Projects/Filesystem-Swap1). Its functionality and historical qualification are not automatically inherited by this repository. No local runtime, formatter, installable package or verified release is claimed.

## 2. Implementation and integration contract

The target is a native shared object exporting the canonical `infiltrator_filesystem_api_v2` through [Common V2](https://github.com/Infiltrator-Projects/Libraries). The proposed provider identity is `swap0`; the compiled descriptor, package and consumer integration must agree before publication. This is a paging-area provider, not a hierarchical filesystem. Expose native paging-area recognition, formatting, geometry, allocation and applicable integrity operations; do not invent a file namespace or firmware file reader. Format recognition must not claim another provider's independently assigned format. Use bounded partition-relative host I/O; no Common V1, kernel VFS/FUSE, external formatter, worker protocol, fabricated allocation or success fallback.

## 3. Source provenance and completion

The extraction starting point is [Swap1: module/swap_header.c](https://github.com/Infiltrator-Projects/Filesystem-Swap1/blob/9d3ecd0fc5024c2f8138ae47672797c47f448fe4/module/swap_header.c). Preserve applicable inherited licences and notices; new project-authored code is GPL-3.0-or-later. Extract only the assigned format and retain its native variants. Validate against original-format references and independent media; record implementation completion separately from qualification. A historical combined-provider release is not a release of this provider.

## 4. Build and release policy

The intended release is a portable amd64 DEB and CPU-native source-first RUN; GitHub supplies the automatic source archive. Installation paths, technical documentation and build commands must be documented from the actual implementation once present. No package or BOOT support is currently asserted.

## Technical reference

[Native format layout and extraction reference](docs/Swap0-TECHNICAL-REFERENCE.md) — field offsets, allocation and mapping semantics, identification requirements and explicit qualification boundaries.
