#pragma once

#ifdef DXMT_ARCHOLOS_STATS

#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace dxmt::stats {

struct Counters {
  uint64_t draws = 0;
  uint64_t pipeline_builds = 0;
  uint64_t emits = 0;
  uint64_t passes = 0;
  uint64_t maps = 0;
  uint64_t update_subresource = 0;
  uint64_t layout_calls = 0;
  uint64_t layout_skipped = 0;
  uint64_t ib_calls = 0;
  uint64_t ib_skipped = 0;
  uint64_t vb_slots = 0;
  uint64_t vb_skipped = 0;
  uint64_t dss_calls = 0;
  uint64_t dss_skipped = 0;
  uint64_t blend_calls = 0;
  uint64_t blend_skipped = 0;
  uint64_t shader_null_skipped = 0;
};

inline Counters g;
inline uint64_t presents = 0;

inline void
OnPresent() {
  constexpr uint64_t interval = 300;
  if (++presents % interval)
    return;
  const char *path = getenv("DXMT_STATS_PATH");
  FILE *f = fopen(path && *path ? path : "C:\\dxmt-stats.txt", "a");
  if (f) {
    double n = (double)interval;
    fprintf(
        f,
        "presents=%u draws=%.1f pipeline_builds=%.1f emits=%.1f passes=%.1f maps=%.1f update_subresource=%.1f "
        "layout=%.1f skipped=%.1f ib=%.1f skipped=%.1f vb_slots=%.1f skipped=%.1f dss=%.1f skipped=%.1f "
        "blend=%.1f skipped=%.1f shader_null_skipped=%.1f\n",
        (unsigned)presents, g.draws / n, g.pipeline_builds / n, g.emits / n, g.passes / n, g.maps / n,
        g.update_subresource / n, g.layout_calls / n, g.layout_skipped / n, g.ib_calls / n, g.ib_skipped / n,
        g.vb_slots / n, g.vb_skipped / n, g.dss_calls / n, g.dss_skipped / n, g.blend_calls / n, g.blend_skipped / n,
        g.shader_null_skipped / n
    );
    fclose(f);
  }
  g = Counters{};
}

} // namespace dxmt::stats

#define DXMT_STAT(name) (++::dxmt::stats::g.name)
#define DXMT_STAT_PRESENT() ::dxmt::stats::OnPresent()

#else

#define DXMT_STAT(name) ((void)0)
#define DXMT_STAT_PRESENT() ((void)0)

#endif
