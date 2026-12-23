// Lookup of frames by presentation time. Kept apart from dvfelplay.cpp so that
// test/pts_lookup_test.cpp can run on the build host.
#pragma once

#include <cstdint>
#include <cstdlib>
#include <map>

constexpr int64_t PTS_TOLERANCE_US = 1000;

// std::map lookup of the first entry within the tolerance around pts
template<typename T>
typename std::map<int64_t, T>::iterator FindPts(std::map<int64_t, T>& m, int64_t pts)
{
  auto it = m.lower_bound(pts - PTS_TOLERANCE_US);
  if (it != m.end() && std::llabs(it->first - pts) <= PTS_TOLERANCE_US)
    return it;
  return m.end();
}

// The entry at exactly pts; only without one, an entry within the tolerance
template<typename T>
typename std::map<int64_t, T>::iterator FindPtsExactFirst(std::map<int64_t, T>& m, int64_t pts)
{
  auto it = m.find(pts);
  return it != m.end() ? it : FindPts(m, pts);
}
