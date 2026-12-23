// Host test: c++ -std=c++17 -Isrc test/pts_lookup_test.cpp -o /tmp/pts_lookup_test && /tmp/pts_lookup_test
#include "pts_lookup.h"

#include <cstdio>

static int failures = 0;

static void Check(const char* name, bool ok)
{
  std::printf("%s: %s\n", ok ? "ok" : "FAILED", name);
  failures += !ok;
}

int main()
{
  // Two entries inside one tolerance window: the exact one wins.
  std::map<int64_t, uint32_t> close{{8257499, 1}, {8257999, 2}};
  auto it = FindPtsExactFirst(close, 8257999);
  Check("exact match before an earlier entry in the window",
        it != close.end() && it->first == 8257999 && it->second == 2);

  // The S7D decoder returns 8257999 for a frame committed at 8258000.
  std::map<int64_t, uint32_t> film{{8216291, 1}, {8258000, 2}, {8299708, 3}};
  it = FindPtsExactFirst(film, 8257999);
  Check("1 us rounding finds the committed time",
        it != film.end() && it->first == 8258000 && it->second == 2);
  Check("an exact-only lookup does not", film.find(8257999) == film.end());

  Check("nothing within the tolerance", FindPtsExactFirst(film, 8280000) == film.end());
  std::map<int64_t, uint32_t> empty;
  Check("empty map", FindPtsExactFirst(empty, 0) == empty.end());
  return failures != 0;
}
