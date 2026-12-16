#include "d3d9/d3d9_sa_draw.h"
#include "util/util_bit.h"
#include <array>
#include <cassert>
#include <iostream>
#include <random>
using namespace dxvk;
int main() {
  SaBoundStreams active;
  unsigned long long probes = 0;
  for (uint32_t mask = 0; mask < 65536; ++mask) {
    for (unsigned i = 0; i < 16; ++i)
      active.set(i, mask & (1u << i));
    unsigned seen = 0;
    for (auto i : bit::BitMask(active.mask())) {
      assert(i < 16 && !(seen & (1u << i)));
      seen |= 1u << i;
      ++probes;
    }
    assert(seen == mask);
    active.set(0, false);
    assert(active.mask() == (mask & ~1u));
  }
  assert(probes == 524288);
  using Key = std::array<unsigned,16>;
  SaShaderBinding<Key> keys[2];
  std::mt19937 gen(100);
  Key wanted[2] = {}, bound[2] = {};
  bool valid[2] = {};
  unsigned skipped = 0;
  for (unsigned n = 0; n < 100000; ++n) {
    auto i = gen()%2;
    if (gen()%5 == 0) { keys[i].invalidate(); valid[i] = false; }
    if (gen()%13 == 0) {
      for (auto& k : keys) k.invalidate();
      valid[0] = valid[1] = false;
    }
    if (gen()%3 == 0) wanted[i][gen()%16] ^= 1u << (gen()%32);
    bool send = keys[i].change(wanted[i]);
    assert(send == (!valid[i] || bound[i] != wanted[i]));
    if (send) { valid[i] = true; bound[i] = wanted[i]; }
    else ++skipped;
  }
  assert(skipped > 0);
  std::cout << "All 65536 stream masks and 100000 synthetic binding transitions passed\n";
}
