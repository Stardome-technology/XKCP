# Design: Strip XKCP for XMSS — SHAKE256 as Sole Hash Primitive

## Overview

```
XKCP fork (GitHub: Stardome-technology/XKCP.git, branch: stardome-stripped)
  └─ Minimal Keccak-p[1600] + Sponge + FIPS202/SHAKE256
  └─ XMSS wrapper: xmss_shake256_wrapper()  (matches sha_cb_t)
  └─ CMake build: keccakp1600 + keccaksponge + xkcp_shake256 targets

sead-service (downstream, separate openspec change)
  └─ third_party/xkcp/  (git submodule → stardome-stripped)
  └─ Replace all SHA-256 → SHAKE256:
       ├── XMSS callback (core_hash path)
       ├── application hash (hash.hpp → sead::hash::shake256)
       └── merkle tree algo (new xmss_shake256 algo definition)
  └─ Delete third_party/sha256/
  └─ Strip XMSS SHA2 support from xmss-reference
```

---

## Part A: XKCP fork — `stardome-stripped` branch

### A.1 Tree to keep

```
XKCP/
├── config.h.in                   # NEW — CMake generates config.h
├── CMakeLists.txt                 # NEW — 3 library targets
├── .gitignore                     # NEW — build/, *.o, *.a
├── lib/
│   ├── common/
│   │   ├── align.h
│   │   ├── brg_endian.h
│   │   ├── load-store.h
│   │   └── SnP-common.h
│   ├── low/
│   │   ├── common/
│   │   │   └── SnP-Relaned.h
│   │   └── KeccakP-1600/
│   │       ├── common/
│   │       │   ├── KeccakP-1600-64.macros
│   │       │   └── KeccakP-1600-unrolling.macros
│   │       └── plain-64bits/
│   │           ├── KeccakP-1600-opt64.c
│   │           ├── KeccakP-1600-plain64.h
│   │           └── SnP/
│   │               └── KeccakP-1600-SnP.h
│   └── high/
│       └── Keccak/
│           ├── KeccakSponge.h
│           ├── KeccakSponge.inc
│           ├── KeccakSponge.c
│           └── FIPS202/
│               ├── SimpleFIPS202.h
│               ├── SimpleFIPS202.c
│               ├── KeccakHash.h
│               ├── KeccakHash.c
│               └── xmss_shake256_wrapper.h   # NEW
│               └── xmss_shake256_wrapper.c   # NEW
├── LICENSE
├── README.markdown
└── openspec/
    ├── config.yaml
    └── changes/
        └── strip-xkcp-for-xmss/
```

### A.2 XMSS SHAKE256 wrapper (lives inside XKCP fork)

**`lib/high/Keccak/FIPS202/xmss_shake256_wrapper.h`**:
```c
#ifndef XMSS_SHAKE256_WRAPPER_H
#define XMSS_SHAKE256_WRAPPER_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/// SHAKE256 wrapper matching xmss-reference sha_cb_t signature.
/// Absorbs all input, squeezes exactly outlen bytes.
/// Returns 0 on success.
int xmss_shake256_wrapper(const unsigned char *in,
                          unsigned long long inlen,
                          unsigned char *out);
#ifdef __cplusplus
}
#endif

#endif
```

**`lib/high/Keccak/FIPS202/xmss_shake256_wrapper.c`**:
```c
#include "SimpleFIPS202.h"
#include "xmss_shake256_wrapper.h"

int xmss_shake256_wrapper(const unsigned char *in,
                          unsigned long long inlen,
                          unsigned char *out)
{
    // SHAKE256 absorb all input, squeeze 32 bytes
    return SHAKE256(out, 32, in, inlen);
}
```

This is added as a 4th source file in the `xkcp_shake256` CMake target.

### A.3 CMakeLists.txt for XKCP

```cmake
cmake_minimum_required(VERSION 3.10)
project(xkcp VERSION 1.0.0 LANGUAGES C)

# ── config.h generation ──────────────────────────────────────
configure_file(config.h.in "${CMAKE_CURRENT_BINARY_DIR}/config.h")

# ── Keccak-p[1600] permutation (plain 64-bit) ───────────────
add_library(keccakp1600
    lib/low/KeccakP-1600/plain-64bits/KeccakP-1600-opt64.c
)
target_include_directories(keccakp1600 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/low/KeccakP-1600/plain-64bits
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/low/KeccakP-1600/common
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/low/common
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/common
)
target_compile_definitions(keccakp1600 PRIVATE
    KeccakP1600_fullUnrolling
)

# ── Sponge wrapper ───────────────────────────────────────────
add_library(keccaksponge
    lib/high/Keccak/KeccakSponge.c
)
target_include_directories(keccaksponge PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/high/Keccak
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/common
    ${CMAKE_CURRENT_BINARY_DIR}
)
target_link_libraries(keccaksponge PUBLIC keccakp1600)

# ── FIPS202 (SHAKE128/256, SHA3-*) + XMSS wrapper ───────────
add_library(xkcp_shake256
    lib/high/Keccak/FIPS202/SimpleFIPS202.c
    lib/high/Keccak/FIPS202/KeccakHash.c
    lib/high/Keccak/FIPS202/xmss_shake256_wrapper.c
)
target_include_directories(xkcp_shake256 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/high/Keccak
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/high/Keccak/FIPS202
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/common
    ${CMAKE_CURRENT_BINARY_DIR}
)
target_link_libraries(xkcp_shake256 PUBLIC keccaksponge)
```

### A.4 config.h.in

```c
#ifndef XKCP_CONFIG_H
#define XKCP_CONFIG_H

#define XKCP_has_KeccakP1600

#endif
```

### A.5 Preserved files

- `LICENSE` — Keccak code is public domain / CC0
- `README.markdown` — will be updated to reflect stripped scope

---

## Part B: sead-service — scope (separate openspec change)

### B.1 Submodule addition

```ini
[submodule "third_party/xkcp"]
    path = third_party/xkcp
    url = https://github.com/Stardome-technology/XKCP.git
    branch = stardome-stripped
```

### B.2 Replace XMSS hash callback

In `lib/protocol/signers/xmss_signer.hpp` and `verifiers/xmss_verifier.hpp`:
```cpp
// Before:
#include "sha256.h"
xmss_set_sha_cb(xmss_sha256_wrapper);

// After:
#include "xmss_shake256_wrapper.h"
xmss_set_sha_cb(xmss_shake256_wrapper);
```

In `third_party/xmss-reference/core/hash.c`, strip `XMSS_SHA2` path from
`core_hash()` — keep only SHAKE:

```c
static int core_hash(const xmss_params *params,
                     unsigned char *out,
                     const unsigned char *in, unsigned long long inlen)
{
    if (sha_cb == NULL) return -1;

    // SHAKE256 for SHAKE-based OIDs (n=32 for 256-bit, n=24 for 192-bit, n=64 for 512-bit)
    if (params->func == XMSS_SHAKE128 || params->func == XMSS_SHAKE256) {
        return sha_cb(in, inlen, out);
    }

    return -1;
}
```

### B.3 Replace application hash

In `lib/protocol/hash.hpp`:
```cpp
// Before:
#include "sha256.h"
inline hash32_t sha256(const uint8_t* data, size_t len) { ... }

// After:
#include "SimpleFIPS202.h"
inline hash32_t shake256(const uint8_t* data, size_t len) {
    hash32_t result{};
    SHAKE256(result.data(), result.size(), data, len);
    return result;
}
```

Then rename all 15 call sites (`sead::hash::sha256` → `sead::hash::shake256`).

The type `hash32_t` stays — it's always 32 bytes regardless of hash function.

### B.4 Replace merkle tree hash algo

Create a new SHAKE256 backend analogous to `merkle_tree_sha256.c`:

```
third_party/merkle-tree/merkle_tree_shake256.c         (new)
third_party/merkle-tree/merkle_tree_shake256_backend.h (new)
third_party/merkle-tree/merkle_tree_shake256_xmss.c    (new)
```

The pattern mirrors SHA-256 exactly:

**`merkle_tree_shake256_backend.h`**:
```c
void merkle_tree_shake256_digest(const uint8_t* data, size_t len, uint8_t* result);
```

**`merkle_tree_shake256_xmss.c`**:
```c
#include "merkle_tree_shake256_backend.h"
#include "xmss_shake256_wrapper.h"

void merkle_tree_shake256_digest(const uint8_t* data, size_t len, uint8_t* result) {
    xmss_shake256_wrapper(data, (unsigned long long)len, result);
}
```

**`merkle_tree_shake256.c`**:
```c
#include "merkle_tree.h"
#include "merkle_tree_shake256_backend.h"

static void shake256_hash(const uint8_t* left, const uint8_t* right, uint8_t* result) {
    size_t len = (size_t)(right - left);
    merkle_tree_shake256_digest(left, len, result);
}

const hash_algo_t shake256_algo = {
    .hash_func = shake256_hash,
    .algo_name = "shake256",
    .hash_size = HASH_SIZE
};
```

Update `lib/protocol/merkle/tree.hpp` to reference `shake256_algo` instead
of `sha256_algo`.

### B.5 Delete `third_party/sha256/`

Remove:
- `third_party/sha256/sha256.c`
- `third_party/sha256/sha256.h`

Remove `sha256` library target from `lib/protocol/CMakeLists.txt`.

### B.6 Update CMakeLists.txt for xkcp

Add to `lib/protocol/CMakeLists.txt`:

```cmake
# ── XKCP SHAKE256 (git submodule: third_party/xkcp) ──────────
if(NOT TARGET xkcp_shake256)
    add_subdirectory(${CMAKE_SOURCE_DIR}/third_party/xkcp
                     ${CMAKE_BINARY_DIR}/xkcp)
endif()
```

Replace `sha256` references with `xkcp_shake256` in:
- `xmss_reference` target (include dirs + link)
- `merkle_tree` target (source files + include dirs + link)
- `protocol` target (link)
- `test/CMakeLists.txt` (link)
- `tools/CMakeLists.txt` (link)

### B.7 OID migration

Switch all consumers from SHA2 OIDs to SHAKE OIDs:

| Role | Old OID | New OID |
|---|---|---|
| SEAD signing | `0x03` (XMSS-SHA2_20_256) | `0x09` (XMSS-SHAKE_20_256) |
| Keygen tool default | `0x03` | `0x09` |
| Test vectors | `0x01` (SHA2_10_256) | `0x07` (SHAKE_10_256) |

### B.8 Test updates

- `test/xmss_test.cpp` — switch OIDs from 0x01 to 0x07
- `test/commit_test.cpp` — same OID migration
- `test/receipt_test.cpp` — same
- `test/storage_test.cpp` — same
- New golden vectors for SHAKE-based keypairs (captured during implementation)

---

## Golden vector verification

For canonical seeds, verify bit-for-bit identical output between:
1. Reference XMSS `fips202.c` SHAKE256 (upstream) → generates expected pk/sk/sig
2. XKCP-backed SHAKE256 → actual pk/sk/sig

Procedure:
1. Temporarily build upstream `xmss-reference` (with `fips202.c`) as a standalone
2. Generate keypair + signature with known seed
3. Build with XKCP backend and same seed
4. Assert: `pk_expected == pk_actual && sig_expected == sig_actual`

This confirms the XKCP SHAKE256 is a drop-in replacement at the XMSS level.
```

### B.3 core_hash() extension

In `third_party/xmss-reference/core/hash.c`, extend `core_hash()`:

```c
static int core_hash(const xmss_params *params,
                     unsigned char *out,
                     const unsigned char *in, unsigned long long inlen)
{
    if (sha_cb == NULL) {
        return -1;
    }

    if (params->n == 32 && params->func == XMSS_SHA2) {
        return sha_cb(in, inlen, out);
    }

    // SHAKE256-based: n=32 for SHAKE128-256, n=24 for SHAKE256-192, n=64 for SHAKE256-512
    if (params->func == XMSS_SHAKE128 || params->func == XMSS_SHAKE256) {
        return sha_cb(in, inlen, out);
    }

    return -1;
}
```

The callback abstraction already handles it — the same `sha_cb_t` pointer works
for both SHA-256 and SHAKE256 since both produce fixed `[n]`-byte output. The
caller chooses which callback to register at startup.

### B.4 Registration in sead-service consumers

Current pattern in `ensure_xmss_callbacks()`:
```c
xmss_set_sha_cb(xmss_sha256_wrapper);
```

For SHAKE-based operation, services register `shake256_xmss_wrapper` instead.
The sead-core and edge-service can determine which callback to use based on
the configured OID.

We add a helper:
```cpp
// lib/protocol/hash.hpp
void ensure_xmss_sha_cb(uint32_t oid);  // inspects OID, registers SHA-256 or SHAKE256
```

Or simpler: register **both** callbacks and let `core_hash()` dispatch based
on `params->func`. But the `sha_cb_t` is a single function pointer, so we'd
need a dispatcher.

**Design decision**: Create a single dispatcher callback that inspects the
input length and selects the right hash. Actually, the simpler approach:

**Separate OID-based dispatch in `ensure_xmss_callbacks()`**:

```c
void ensure_xmss_callbacks(uint32_t oid) {
    xmss_params params;
    xmss_parse_oid(&params, oid);

    if (params.func == XMSS_SHA2) {
        xmss_set_sha_cb(xmss_sha256_wrapper);
    } else if (params.func == XMSS_SHAKE128 || params.func == XMSS_SHAKE256) {
        xmss_set_sha_cb(shake256_xmss_wrapper);
    }
    xmss_set_rng_cb(xmss_rng_wrapper);
}
```

### B.5 keygen tool updates

The existing `keygen --oid 0x09` (XMSS-SHAKE_20_256) would automatically use
the SHAKE256 path after the integration.

### B.6 Test coverage

New tests:
- `test/shake256_test.cpp` — verify SHAKE256 produces correct digest vs known vectors
- `test/xmss_shake_test.cpp` — generate keypair + sign + verify with SHAKE-based OIDs
- Existing `xmss_test.cpp` — verify no regression on SHA2 OIDs

---

## Part C: Verification

### C.1 Golden vectors

For fixed seed, verify:

```
OID 0x07 (XMSS-SHAKE_10_256):
  public_key == expected_pk (from upstream xmss-reference reference fips202.c)
  signature == expected_sig

OID 0x09 (XMSS-SHAKE_20_256):
  same check
```

Since the upstream xmss-reference has `fips202.c` (which is the reference
Keccak/SHAKE), we can cross-validate by temporarily building the upstream
reference to capture golden vectors, then compare with XKCP-backed output.

### C.2 Backward compatibility

All existing SHA2-based tests must still pass.

---

## File changes summary

### XKCP fork (`dev` → MR to `stardome-stripped`)

| Action | File |
|---|---|
| **DELETE** | All files/dirs not in keep-list (A.1) |
| **CREATE** | `config.h.in` |
| **CREATE** | `CMakeLists.txt` |

### sead-service

| Action | File |
|---|---|
| **CREATE** | `lib/protocol/shake256_xmss_wrapper.c` |
| **CREATE** | `lib/protocol/shake256_wrapper.hpp` (C++ header exposing the callback) |
| **EDIT** | `.gitmodules` — add XKCP submodule |
| **EDIT** | `lib/protocol/CMakeLists.txt` — add `xkcp` target |
| **EDIT** | `third_party/xmss-reference/core/hash.c` — extend `core_hash()` |
| **EDIT** | `lib/protocol/hash.hpp` — add `ensure_xmss_sha_cb()` overload taking OID |
| **EDIT** | `src/*/main.cpp` — update `ensure_xmss_callbacks()` calls |
| **CREATE** | `test/shake256_test.cpp` |
| **CREATE** | `test/xmss_shake_test.cpp` |
| **EDIT** | `test/CMakeLists.txt` — link XKCP for new tests |
