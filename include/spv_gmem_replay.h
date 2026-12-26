// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Runtime C11 SPIR-V rewrite for straight-line vertex shaders with global-memory
// pool-table lookups (raw global memory loads via BDA pool tables).
// Pure C11 with zero Vulkan, Android NDK, or host dependencies so it can be
// reused across GPU translators and mobile TBDR drivers (e.g., Turnip ir3).
#pragma once

#include <stddef.h>
#include <stdint.h>

enum {
    SPV_GMEM_REPLAY_SLOTS = 4,   // pool entries cached in Private variables per invocation
    SPV_GMEM_REPLAY_GAPS = 2,    // unmapped gap stretches cached in Private variables
    SPV_GMEM_REPLAY_RUNS = 1 + SPV_GMEM_REPLAY_SLOTS + SPV_GMEM_REPLAY_GAPS,
    SPV_GMEM_TABLE_LAST = 8191,  // last entry index in the 8192-entry pool table
};

typedef struct {
    int sites;         // rewritten helper call sites in OpEntryPoint Vertex main
    int run_helpers;   // sites matching RK_RUN (multi-word vector loader)
    int wide_helpers;  // sites matching RK_WIDE (vec4 load with Private lane spill)
    int word_helpers;  // sites matching RK_WORD (scalar u32 physical load)
    size_t in_words;   // input module word count
    size_t out_words;  // rewritten module word count
} spv_gmem_replay_stats;

// Rewrites SPIR-V (< 1.4) vertex module `w` (`nw` words) so raw global memory helper
// calls read directly through cached Private pool/gap bounds and re-run `main` on a
// miss instead of inlining binary searches at every call site.
//
// Returns a malloc'd word buffer (`*out_nw` words, `out_stats->sites > 0`) on
// rewrite. Returns NULL with `err[0] == '\0'` and `*out_nw = 0` when the module
// should stay unchanged (non-vertex stage, SPIR-V >= 1.4, unsupported body/callee,
// or already rewritten). Returns NULL with `err` populated on malformed SPIR-V or OOM.
uint32_t *spv_gmem_replay_vs(const uint32_t *w, size_t nw,
                             uint32_t table_set, uint32_t table_binding,
                             size_t *out_nw,
                             spv_gmem_replay_stats *out_stats,
                             char *err, size_t errn);

// Drop-in compatibility aliases matching BananaNative's vk_android naming.
enum {
    VKA_GMEM_REPLAY_SLOTS = SPV_GMEM_REPLAY_SLOTS,
    VKA_GMEM_REPLAY_GAPS = SPV_GMEM_REPLAY_GAPS,
    VKA_GMEM_REPLAY_RUNS = SPV_GMEM_REPLAY_RUNS,
    VKA_GMEM_TABLE_LAST = SPV_GMEM_TABLE_LAST,
};

typedef spv_gmem_replay_stats vka_spv_gmem_stats;
#define vka_spv_gmem_replay_vs spv_gmem_replay_vs

static inline uint32_t *vka_spv_gmem_replay(const uint32_t *w, size_t nw,
                                            uint32_t table_set, uint32_t table_binding,
                                            size_t *out_nw, int *out_sites,
                                            char *err, size_t errn) {
    spv_gmem_replay_stats st = {0};
    uint32_t *res = spv_gmem_replay_vs(w, nw, table_set, table_binding, out_nw, &st, err, errn);
    if (out_sites) *out_sites = res ? st.sites : 0;
    return res;
}
