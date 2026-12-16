#include "d3d9/d3d9_sa_cache.h"
#include "d3d9/d3d9_sa_timing.h"

#include <cassert>
#include <iostream>
#include <random>

using namespace dxvk;

namespace {
  // Verify light reuse and invalidation without a Windows SDK or a GPU.
  struct Light {
    uint32_t id;
    Vector4 position;
  };
  struct Packed {
    static inline unsigned builds = 0;
    uint32_t id;
    Vector4 position;
    Packed(const Light& input, const Matrix4& view)
    : id(input.id), position(view * input.position) { ++builds; }
  };

  void verifyCache() {
    D3D9SaCache<Light, Packed, 8> c;
    Matrix4 view, world;
    Light light = { 1, {1, 2, 3, 1} };
    c.update(view, world);
    assert(c.saved() == 0 && c.total() == 2);
    assert(c.light(0, light).id == 1);
    c.update(view, world);
    c.light(0, light);
    assert(c.saved() == 2 && Packed::builds == 1);
    c.light(7, light);
    world[3][0] = 15;
    c.update(view, world);
    c.light(0, light);
    assert(c.saved() == 3 && Packed::builds == 2);
    ++light.id;
    assert(c.light(0, light).id == 2 && Packed::builds == 3);
    view[3][0] = 2;
    c.update(view, world);
    assert(c.saved() == 3 && c.total() == 8);
    assert(c.light(0, light).position.x == 3 && Packed::builds == 4);
    assert(c.light(7, light).position.x == 3 && Packed::builds == 5);
    world[0][1] = -0.0f;
    c.update(view, world);
    assert(c.saved() == 4);

    std::mt19937 rnd(97);
    auto value = [&]() { return (int(rnd() % 129) - 64) / 32.0f; };
    for (unsigned i = 0; i < 20000; ++i) {
      if (!(i % 37)) view[3][i % 3] = value();
      if (!(i % 3)) world[3][i % 2] = value();
      if (!(i % 7)) world[0][1] = value();
      if (!(i % 11)) world[1][2] = value();
      if (!(i % 23)) light.position.y = value();
      c.update(view, world);
      const auto wv = view * world;
      const auto normal = inverse(wv);
      const auto inv = transpose(inverse(view));
      assert(!std::memcmp(&c.worldView(), &wv, sizeof(wv)));
      assert(!std::memcmp(&c.normal(), &normal, sizeof(normal)));
      assert(!std::memcmp(&c.inverseView(), &inv, sizeof(inv)));
      assert(c.light(rnd() % 8, light).position == view * light.position);
    }
    std::cout << "20,000 transform and light comparisons passed\n";
  }

  void verifyHistory() {
    D3D9SaHistory h;
    uint64_t now = 1;
    D3D9SaCounters counters = {};
    counters.saved = UINT32_MAX - 10;
    counters.total = UINT32_MAX - 20;
    unsigned reads = 0;
    auto read = [&]() { ++reads; return counters; };
    assert(h.record(now, 0, read) && !h.report().frames);
    for (unsigned i = 1; i <= 105; ++i) {
      now += 50000;
      counters.idle += 12500;
      counters.draws += 250;
      counters.saved += 21;
      counters.total += 42;
      const bool changed = h.record(now, 4000, read);
      assert(changed == (i % 10 == 0));
    }
    assert(reads == 11);
    auto r = h.report();
    assert(r.frames == 100 && r.elapsed == 5000000);
    assert(r.present == 400000 && r.worst == 50000 && !r.slow);
    assert(r.busy == 3750000 && r.draws == 25000);
    assert(r.saved == 2100 && r.total == 4200);
    assert(h.record(now += 300000, 250000, read));
    r = h.report();
    assert(r.frames == 96 && r.elapsed == 5050000 && r.worst == 300000 && r.slow == 1);
    assert(h.record(now += 3000000, 0, read) && !h.report().frames);
    counters.idle += 700000;
    for (unsigned i = 0; i < 5; ++i) h.record(now += 100000, 0, read);
    assert(!h.report().busy && !h.report().slow && h.report().frames == 5);
    assert(h.record(now - 1, 0, read) && !h.report().frames);
    std::cout << "Timing windows, counter wrap, long gaps and idle clamping passed\n";
  }
}

int main() {
  verifyCache();
  verifyHistory();
}
