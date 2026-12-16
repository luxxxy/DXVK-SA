#include "d3d9/d3d9_sa_hud.h"

#include <cassert>
#include <chrono>
#include <iostream>
#include <thread>

using namespace dxvk;

static void checkScopes() {
  SaProbe p;
  uint32_t checks = 0;
  assert(!p.enter(SaPhase::Draw, [&] { return ++checks; }) && !checks);
  p.watch(SaScope::currentId());
  p.tick();
  {
    SaScope parent(p, SaPhase::Draw);
    p.tick();
    SaScope nested(p, SaPhase::Data);
    p.tick();
    SaScope moved(std::move(parent));
    p.tick();
    std::thread other([&] {
      SaScope otherCall(p, SaPhase::Present);
      p.tick();
    });
    other.join();
    p.tick();
  }
  std::thread other([&] {
    SaScope wrongOwner(p, SaPhase::State);
    p.tick();
  });
  other.join();
  {
    SaScope state(p, SaPhase::State);
    p.tick();
  }
  auto r = p.snapshot();
  assert(r.total() == 8 && r.get(SaPhase::Out) == 2);
  assert(r.get(SaPhase::Draw) == 5 && r.get(SaPhase::State) == 1);
  assert(r.get(SaPhase::Present) == 0 && r.get(SaPhase::Data) == 0);
  SaSamples old;
  old.n[0] = UINT32_MAX;
  assert(r.delta(old).n[0] == 3);
}

static void checkReport() {
  D3D9SaHistory h;
  D3D9SaCounters c = {};
  c.cpu = {10, 100};
  SaSamples samples;
  auto read = [&] { return c; };
  uint64_t now = 1;
  assert(h.record(now, 0, read, samples));
  assert(saFormatReport(h.report())[0].empty());
  for (int i = 0; i < 120; ++i) {
    // Five 50 ms frames and two 125 ms frames per 500 ms period.
    bool slow = i % 7 >= 5;
    now += slow ? 125000 : 50000;
    c.cpu.main += 40000;
    c.cpu.worker += 10000;
    c.draws += 700;
    c.idle += 6000;
    samples.add(slow ? SaSamples{{15, 5, 3, 1, 1}} : SaSamples{{4, 3, 1, 2, 0}});
    if (!h.record(now, 1000, read, samples)) continue;
    const auto& r = h.report();
    const auto periods = std::min(10, (i + 1) / 7);
    assert(r.frames == 7u * periods && r.slow == 2u * periods);
    assert(r.cpu.main == r.frames * 40000 && r.cpu.worker == r.frames * 10000);
    assert(r.slowSamples.total() == 50u * periods);
    assert(r.slowSamples.get(SaPhase::Out) == 30u * periods);
    assert(r.samples.total() == 100u * periods && r.samples.api() == 48u * periods);
  }
  auto display = saFormatReport(h.report());
  assert(display[1] == "CPU/frame  Main 40ms  Worker 10ms");
  assert(display[3] == "All       50    25    11    12     2");
  assert(display[4] == "Slow      60    20    12     4     4");
  for (const auto& line : display) std::cout << line << "\n";
  auto small = h.report();
  small.slowSamples = {{3, 2, 0, 0, 0}};
  small.cpu = {};
  assert(saFormatReport(small)[4].find('-') != std::string::npos);
  assert(saFormatReport(small)[1].find("n/a") != std::string::npos);
  assert(h.record(now + 2100000, 0, read, samples));
  assert(!h.report().frames && !h.report().slowSamples.total());
  assert(SaCpuTimes::diff(40, 50, 80) == SaCpuTimes::Missing);
  assert(SaCpuTimes::diff(40, 40, 80) == SaCpuTimes::Missing);
  assert(SaCpuTimes::diff(400000, 30, 80000) == SaCpuTimes::Missing);
  assert(SaCpuTimes::diff(100, SaCpuTimes::Missing, 80) == SaCpuTimes::Missing);
}

static void checkLive() {
  using namespace std::chrono;
  SaSampler sampler;
  assert(sampler.bindCaller());
  assert(!sampler.bindCaller());
  for (SaPhase phase : {SaPhase::Draw, SaPhase::State, SaPhase::Data, SaPhase::Present}) {
    SaScope scope(sampler.probe, phase);
    auto before = sampler.probe.snapshot().get(phase);
    for (unsigned retry = 0; retry < 100 && sampler.probe.snapshot().get(phase) - before < 3; ++retry)
      std::this_thread::sleep_for(milliseconds(10));
    assert(sampler.probe.snapshot().get(phase) > before);
  }
  std::thread other([&] { assert(sampler.bindCaller()); });
  other.join();
  assert(sampler.bindCaller());
#ifdef _WIN32
  const auto mainBefore = ThreadFn::cpuTimeUs(::GetCurrentThread());
  std::atomic<bool> stop {false};
  dxvk::thread worker([&] {
    volatile uint32_t k = 1;
    while (!stop.load()) k = k * 31 + 1;
  });
  const auto workerBefore = worker.cpuTimeUs();
  volatile uint32_t k = 1;
  auto end = steady_clock::now() + milliseconds(350);
  while (steady_clock::now() < end) k = k * 53 + 1;
  const auto mainAfter = ThreadFn::cpuTimeUs(::GetCurrentThread());
  const auto workerAfter = worker.cpuTimeUs();
  stop.store(true);
  worker.join();
  std::cout << "Thread clock readings in us, caller " << mainBefore << " -> " << mainAfter
            << " worker " << workerBefore << " -> " << workerAfter << "\n";
#endif
}

int main() {
  checkScopes();
  checkReport();
  checkLive();
  std::cout << "Phase attribution, CPU clock checks, rolling windows and live sampling passed.\n";
}
