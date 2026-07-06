cmake_minimum_required(VERSION 3.10)
project(xkcp VERSION 1.0.0 LANGUAGES C)

# ── Keccak-p[1600] permutation (plain 64-bit, full unrolling) ─
add_library(keccakp1600
    lib/low/KeccakP-1600/plain-64bits/KeccakP-1600-opt64.c
)
target_include_directories(keccakp1600 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/low/KeccakP-1600/plain-64bits
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/low/KeccakP-1600/plain-64bits/SnP
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/low/KeccakP-1600/common
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/low/common
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/common
    ${CMAKE_CURRENT_SOURCE_DIR}               # for config.h
)
target_compile_definitions(keccakp1600 PRIVATE
    KeccakP1600_fullUnrolling
)

# ── Sponge wrapper ──────────────────────────────────────────────
add_library(keccaksponge
    lib/high/Keccak/KeccakSponge.c
)
target_include_directories(keccaksponge PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/high/Keccak
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/common
    ${CMAKE_CURRENT_SOURCE_DIR}               # for config.h
)
target_link_libraries(keccaksponge PUBLIC keccakp1600)

# ── FIPS202 (SHAKE128/256, SHA3-*) + XMSS wrapper ───────────────
add_library(xkcp_shake256
    lib/high/Keccak/FIPS202/SimpleFIPS202.c
    lib/high/Keccak/FIPS202/KeccakHash.c
    lib/high/Keccak/FIPS202/xmss_shake256_wrapper.c
)
target_include_directories(xkcp_shake256 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/high/Keccak
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/high/Keccak/FIPS202
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/common
    ${CMAKE_CURRENT_SOURCE_DIR}               # for config.h
)
target_link_libraries(xkcp_shake256 PUBLIC keccaksponge)
