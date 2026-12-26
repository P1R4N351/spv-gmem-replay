# spv-gmem-replay

Zero-dependency C11 SPIR-V binary rewriter for straight-line vertex shaders that emulate raw 64-bit GPU pointers (buffer device address / guest virtual addresses) through a runtime descriptor pool table.

## Problem

Translated console vertex shaders that perform dozens of unaligned or pointer-chasing global memory loads (`GMEM_MAP` helpers) normally inline a 13-step binary search (`log2(8192)`) over an 8192-entry pool table at every load site. On mobile TBDR shader compilers such as Mesa Turnip (`ir3` on Adreno 7xx/8xx), dozens of inlined binary-search loops in a single vertex shader explode live SSA ranges, trigger `PrivateMemory` fiber spilling, and inflate pipeline compile times and kernel `GL mtrack` footprint.

## Approach

`spv_gmem_replay_vs` inspects an input SPIR-V (`< 1.4`) module and rewrites straight-line `OpEntryPoint Vertex` `main` functions whose helper calls only target recognized pool-table helpers (`RK_RUN`, `RK_WIDE`, `RK_WORD`):

1. **Private-memory LRU cache (`SPV_GMEM_REPLAY_SLOTS = 4`, `SPV_GMEM_REPLAY_GAPS = 2`):** Each vertex invocation caches recently resolved `(lo, hi, delta)` pool entries and known unmapped gaps in `Private` variables.
2. **Inlined fast path per call site:** Each rewritten call site performs straight-line 64-bit interval checks against the 4 cached pool slots and executes `OpLoad PhysicalStorageBuffer` directly without any binary search loop inside the hot path.
3. **Bounded replay wrapper (`SPV_GMEM_REPLAY_RUNS = 7`):** On the first cold load or any cache miss into uncached regions, the cloned body records `missed = 1` and the first missing address; `main` runs the binary search once outside the body, updates the next slot/gap ring entry, and replays the body up to `7` iterations (`1 + 4 + 2`).
4. **Strict conservative opt-out:** Non-vertex stages, SPIR-V `>= 1.4` modules, multi-block `main`, `Private` reads before writes, surviving helper-to-helper calls, and already-rewritten modules return `NULL` with empty `err` so callers keep the original module untouched.

## Engineering Guarantees

- Pure **C11** with libc headers only (`<assert.h>`, `<stddef.h>`, `<stdint.h>`, `<stdio.h>`, `<stdlib.h>`, `<string.h>`).
- Zero Vulkan, Android NDK, or emulator host dependencies.
- **NASA Power-of-Ten compliant:** bounded loops, zero recursion, zero dynamic allocation after initial buffer setup, `-std=c11 -Wall -Wextra -Werror` clean.

## C11 API

```c
#include "spv_gmem_replay.h"

size_t out_nw = 0;
spv_gmem_replay_stats stats = {0};
char err[160] = "";

uint32_t *rewritten = spv_gmem_replay_vs(
    words, word_count,
    /*table_set=*/0, /*table_binding=*/0,
    &out_nw, &stats, err, sizeof err
);
```

A drop-in `vka_spv_gmem_replay(...)` compatibility inline wrapper is also exposed in `include/spv_gmem_replay.h`.

## Build & Verify

```sh
make test
make asan
```

Optional SPIR-V validation runs automatically if `spirv-val` is on `PATH` or pointed to by `SPIRV_VAL=/path/to/spirv-val`.

## Observed Benchmarks

- **Offline Validation (Linux NDK r28 spirv-val) (`OoT Switch 2 v131072` library, `282` vertex shaders):** `281/282` parity via SPIR-V interpreter check (`1` module un-rewritten conservatively) and `0` `spirv-val --target-env vulkan1.3` validation errors.
- **AYN Thor (`Adreno 740`, Turnip `27.0.0-devel`):** Rewrote heavy OoT vertex shaders live (`70–71` call sites per module across `7` vertex shaders observed in Kokiri Forest) and prewarmed `324/324` device-local pipeline keys cleanly.

## Licence

Code: [PolyForm Noncommercial 1.0.0](LICENSE). Documentation: [CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/).
You may use, change and share this for any noncommercial purpose. You may not sell it or use it commercially.

Versions published before 2026-12-26 (up to 0.1.0) were released under the MIT License, and copies of them keep that licence.

## Support

If this project is useful to you, tips are appreciated:

- **Bitcoin (BTC, Native SegWit):** `bc1q4a3lqcg87rvw7vxulausdqhhuwkwwa6w6v4mxx`
- **Ethereum & EVM (ETH / USDC / USDT):** `0x9148A3340B89ACB3EB3d17CCCDf2758A746E0991`
- **Solana (SOL / USDC-SOL):** `EcfjgTCw24U3YLVdt631bZy2E9KjxzZzEE5ua3HiYajA`
- **Litecoin (LTC, Native SegWit):** `ltc1q4h33r6favcstm4y3ckz6us066qk5vvuc0vd36z`
