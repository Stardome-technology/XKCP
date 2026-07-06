# Tasks: Strip XKCP for XMSS — Task Checklist

> **Status**: Proposed.
> **OpenSpec path**: `openspec/changes/strip-xkcp-for-xmss/`
> **Scope**: XKCP fork only (`https://github.com/Stardome-technology/XKCP.git`, `dev` → MR to `stardome-stripped`)

---

## Phase 1: Strip unwanted directories

*Depends on: nothing*

**Goal**: Remove all XKCP source trees not needed for SHAKE256 on plain-64bit Keccak-p[1600].

- [x] **1.1** Delete `lib/low/KeccakP-1600/ARM/`
- [x] **1.2** Delete `lib/low/KeccakP-1600/ARMv7A-NEON/`
- [x] **1.3** Delete `lib/low/KeccakP-1600/ARMv8A/`
- [x] **1.4** Delete `lib/low/KeccakP-1600/ARMv8A-SHA3/`
- [x] **1.5** Delete `lib/low/KeccakP-1600/AVR8/`
- [x] **1.6** Delete `lib/low/KeccakP-1600/AVX2/`
- [x] **1.7** Delete `lib/low/KeccakP-1600/AVX512/`
- [x] **1.8** Delete `lib/low/KeccakP-1600/XOP/`
- [x] **1.9** Delete `lib/low/KeccakP-1600/compact/`
- [x] **1.10** Delete `lib/low/KeccakP-1600/plain-32bits-inplace/`
- [x] **1.11** Delete `lib/low/KeccakP-1600/ref-32bits/`
- [x] **1.12** Delete `lib/low/KeccakP-1600/ref-64bits/`
- [x] **1.13** Delete `lib/low/KeccakP-1600/aarch64-dispatch/`
- [x] **1.14** Delete `lib/low/KeccakP-1600/x86-64-dispatch/`
- [x] **1.15** Delete `lib/low/KeccakP-1600-times2/`
- [x] **1.16** Delete `lib/low/KeccakP-1600-times4/`
- [x] **1.17** Delete `lib/low/KeccakP-1600-times8/`
- [x] **1.18** Delete `lib/low/Xoodoo/`
- [x] **1.19** Delete `lib/low/Xoodoo-times4/`
- [x] **1.20** Delete `lib/low/Xoodoo-times8/`
- [x] **1.21** Delete `lib/low/Xoodoo-times16/`
- [x] **1.22** Delete `lib/high/KangarooTwelve/`
- [x] **1.23** Delete `lib/high/Kravatte/`
- [x] **1.24** Delete `lib/high/TurboSHAKE/`
- [x] **1.25** Delete `lib/high/ShakingUpAE/`
- [x] **1.26** Delete `lib/high/Xoodyak/`
- [x] **1.27** Delete `lib/high/Xoofff/`
- [x] **1.28** Delete `lib/high/common/`
- [x] **1.29** Delete `Standalone/`
- [x] **1.30** Delete `tests/`
- [x] **1.31** Delete `util/`
- [x] **1.32** Delete `support/`
- [x] **1.33** Delete `CI/`
- [x] **1.34** Delete `doc/`
- [x] **1.35** Delete `.travis.yml`
- [x] **1.36** Delete `.github/`
- [x] **1.37** Delete `usage-example.md`
- [x] **1.38** Delete `Makefile` (root)
- [x] **1.39** Delete `Makefile.build`
- [x] **1.40** Delete `Makefile.ci`

**Phase 1 verification**: Run `git status` to confirm only these files remain in the tree:
```
lib/common/align.h
lib/common/brg_endian.h
lib/common/load-store.h
lib/common/SnP-common.h
lib/low/common/SnP-Relaned.h
lib/low/KeccakP-1600/common/KeccakP-1600-64.macros
lib/low/KeccakP-1600/common/KeccakP-1600-unrolling.macros
lib/low/KeccakP-1600/plain-64bits/KeccakP-1600-opt64.c
lib/low/KeccakP-1600/plain-64bits/KeccakP-1600-plain64.h
lib/low/KeccakP-1600/plain-64bits/SnP/KeccakP-1600-SnP.h
lib/high/Keccak/KeccakSponge.h
lib/high/Keccak/KeccakSponge.inc
lib/high/Keccak/KeccakSponge.c
lib/high/Keccak/FIPS202/SimpleFIPS202.h
lib/high/Keccak/FIPS202/SimpleFIPS202.c
lib/high/Keccak/FIPS202/KeccakHash.h
lib/high/Keccak/FIPS202/KeccakHash.c
LICENSE
README.markdown
openspec/config.yaml
openspec/changes/strip-xkcp-for-xmss/.openspec.yaml
openspec/changes/strip-xkcp-for-xmss/proposal.md
openspec/changes/strip-xkcp-for-xmss/design.md
openspec/changes/strip-xkcp-for-xmss/tasks.md
```

---

## Phase 2: Create XMSS SHAKE256 wrapper

*Depends on: nothing (doesn't need clean tree)*

**Goal**: Create the bridge between XKCP's `SHAKE256()` and the xmss-reference `sha_cb_t` callback signature. Lives inside the XKCP fork so downstream consumers don't need their own wrapper.

- [ ] **2.1** Create `lib/high/Keccak/FIPS202/xmss_shake256_wrapper.h`:
  ```c
  #ifndef XMSS_SHAKE256_WRAPPER_H
  #define XMSS_SHAKE256_WRAPPER_H
  #include <stddef.h>
  #ifdef __cplusplus
  extern "C" {
  #endif
  int xmss_shake256_wrapper(const unsigned char *in,
                            unsigned long long inlen,
                            unsigned char *out);
  #ifdef __cplusplus
  }
  #endif
  #endif
  ```

- [ ] **2.2** Create `lib/high/Keccak/FIPS202/xmss_shake256_wrapper.c`:
  ```c
  #include "SimpleFIPS202.h"
  #include "xmss_shake256_wrapper.h"
  
  int xmss_shake256_wrapper(const unsigned char *in,
                            unsigned long long inlen,
                            unsigned char *out)
  {
      return SHAKE256(out, 32, in, inlen);
  }
  ```

---

## Phase 3: Create build system

*Depends on: Phase 1, Phase 2*

**Goal**: Provide a CMake-based build for the stripped XKCP tree without the XKCBuild XML dependency.

- [ ] **3.1** Create `config.h.in` with content:
  ```c
  #ifndef XKCP_CONFIG_H
  #define XKCP_CONFIG_H
  #define XKCP_has_KeccakP1600
  #endif
  ```
  *Why*: All high-level Keccak headers `#include "config.h"` — XKCBuild generated it, we provide it via CMake `configure_file`.

- [ ] **3.2** Create root `CMakeLists.txt` with 3 library targets:
  - **`keccakp1600`**: builds `lib/low/KeccakP-1600/plain-64bits/KeccakP-1600-opt64.c` with `-DKeccakP1600_fullUnrolling`
  - **`keccaksponge`**: builds `lib/high/Keccak/KeccakSponge.c`, links `keccakp1600`
  - **`xkcp_shake256`**: builds:
    - `lib/high/Keccak/FIPS202/SimpleFIPS202.c`
    - `lib/high/Keccak/FIPS202/KeccakHash.c`
    - `lib/high/Keccak/FIPS202/xmss_shake256_wrapper.c`

  Include dirs per target must cover:
  ```
  lib/low/KeccakP-1600/plain-64bits
  lib/low/KeccakP-1600/common
  lib/low/common
  lib/common
  lib/high/Keccak
  lib/high/Keccak/FIPS202
  ${CMAKE_CURRENT_BINARY_DIR}   # for generated config.h
  ```

- [ ] **3.3** Add `.gitignore` at root:
  ```
  build/
  *.o
  *.a
  ```

---

## Phase 4: Verify XKCP build

*Depends on: Phase 3 (build system)*

**Goal**: Confirm the library compiles and `SHAKE256()` + `xmss_shake256_wrapper()` are callable.

- [ ] **4.1** Create `test_shake256.c` (temporary, deleted after verification):
  ```c
  #include "SimpleFIPS202.h"
  #include <stdio.h>
  #include <string.h>
  
  int main() {
      unsigned char out[32];
      unsigned char input[] = "test";
      int ret = SHAKE256(out, 32, input, 4);
      printf("ret=%d\n", ret);
      for (int i = 0; i < 32; i++) printf("%02x", out[i]);
      printf("\n");
      return ret;
  }
  ```

- [ ] **4.2** Run build:
  ```bash
  cmake -B build && cmake --build build -j
  ```

- [ ] **4.3** Verify SHAKE256 output against known test vector:
  - Empty string SHAKE256(512 bits) = `46b9dd2b0ba88d13233b3feb743eeb243fcd52ea62b81b82b50c27646ed5762fd75dc4ddd8c0f200cb05019d67b592f6fc821c49479ab48640292eacb3b7c4be`
  - First 32 bytes should be: `46b9dd2b0ba88d13233b3feb743eeb24`

- [ ] **4.4** Create `test_wrapper.c` to verify `xmss_shake256_wrapper` produces same output as `SHAKE256` (temporary):
  ```c
  #include "xmss_shake256_wrapper.h"
  #include <stdio.h>
  #include <string.h>
  int main() {
      unsigned char out1[32], out2[32];
      unsigned char input[] = "test";
      SHAKE256(out1, 32, input, 4);
      xmss_shake256_wrapper(input, 4, out2);
      return memcmp(out1, out2, 32) != 0;  // 0 = identical
  }
  ```

- [ ] **4.5** Delete temporary test files (`test_shake256.c`, `test_wrapper.c`)

---

## Phase 5: Update README

*Depends on: Phase 3 (build system)*

- [ ] **5.1** Update `README.markdown` to reflect stripped scope:
  - Title: "XKCP (Stardome stripped) — Minimal Keccak-p[1600] + SHAKE256"
  - Remove references to Xoodoo, KangarooTwelve, ParallelHash, etc.
  - Add build instructions using CMake
  - Add API reference: `SHAKE256()`, `SHA3_256()`, `xmss_shake256_wrapper()`
  - Link to LICENSE (CC0 / public domain)
  - Add "Upstream" section pointing to `https://github.com/XKCP/XKCP`

---

## Phase 6: Commit and push

*Depends on: Phase 1, Phase 2, Phase 3, Phase 4, Phase 5*

- [ ] **6.1** Stage all changes:
  ```bash
  git add -A
  ```

- [ ] **6.2** Commit with message:
  ```
  feat: strip XKCP to minimal SHAKE256 build + XMSS wrapper
  
  Retain only Keccak-p[1600] (plain-64bits) + Sponge + FIPS202/SHAKE256.
  Remove all other permutations (AVX2, AVX512, ARM NEON, ARMv8A-SHA3, AVR8,
  XOP, compact, 32-bit, reference), parallel Keccak implementations,
  Xoodoo family, KangarooTwelve, Kravatte, TurboSHAKE, and all other
  high-level constructs.
  
  Replace XKCBuild XML build system with a CMakeLists.txt producing three
  targets: keccakp1600, keccaksponge, xkcp_shake256.
  
  Add xmss_shake256_wrapper() bridging SHAKE256 to the xmss-reference
  sha_cb_t callback signature for downstream use.
  
  Provides config.h.in for the required XKCP_has_KeccakP1600 define.
  
  Part of the XMSS SHA-256 → SHAKE256 migration.
  ```

- [ ] **6.3** Push `dev` branch:
  ```bash
  git push origin dev
  ```

- [ ] **6.4** Create MR from `dev` to `stardome-stripped` on GitHub

---

## Downstream: sead-service dual-hash integration

This is tracked in a separate openspec change on the sead-service repo at
`openspec/changes/replace-sha256-with-shake256/`. Summary of what it covers:

| Phase | Description | Est. tasks |
|---|---|---|
| sead-1 | Add `third_party/xkcp` submodule (alongside sha256) | ~8 |
| sead-2 | XMSS dual callback dispatcher (SHA-256 ↔ SHAKE256) | ~5 |
| sead-3 | SHAKE256 merkle tree algo (alongside sha256_algo) | ~4 |
| sead-4 | Application hash: add shake256, migrate DAG call sites | ~14 |
| sead-5 | OID migration (SHAKE for DAG, SHA2 for HW) | ~7 |
| sead-6 | Tests + golden vectors | ~5 |
| **Total** | **~43 tasks** | |

---

## Summary

| Phase | Tasks | Dependencies |
|---|---|---|
| 1: Strip unwanted dirs | 40 tasks (1.1–1.40) | nothing |
| 2: Create XMSS wrapper | 2 tasks (2.1–2.2) | nothing |
| 3: Create build system | 3 tasks (3.1–3.3) | Phase 1, Phase 2 |
| 4: Verify build | 5 tasks (4.1–4.5) | Phase 3 |
| 5: Update README | 1 task (5.1) | Phase 3 |
| 6: Commit and push | 4 tasks (6.1–6.4) | Phases 1–5 |
| **Total** | **55 tasks** | |
