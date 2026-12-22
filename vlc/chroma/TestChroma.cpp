// SPDX-License-Identifier: GPL-2.0-or-later
// Host test. Compile with -std=c++17 and the directory containing FireTvChroma.h on the include path.
#include "FireTvChroma.h"
#include <cassert>
#include <string>
#include <vector>

using Bytes = std::vector<uint8_t>;

static Bytes AnnexB(const std::string& hex)
{
  Bytes bytes{0, 0, 0, 1};
  for (size_t i = 0; i < hex.size(); i += 2)
    bytes.push_back(static_cast<uint8_t>(std::stoul(hex.substr(i, 2), nullptr, 16)));
  return bytes;
}

int main()
{
  const auto top = AnnexB("420101022000000300900000030000030096a001e020021c4d96566924c2e6a1220136c2000007d20000bb8010");
  const auto centre = AnnexB("420101022000000300900000030000030096a001e020021c4d96566924c2e6a122013c2000007d20000bb801");
  const auto avc = AnnexB("6742c028da01e0089f962dc0000003004000000c03c60ca8");
  using ftav::Sps;
  assert(Sps::Location(top.data(), top.size(), true) == 2);
  assert(Sps::Location(centre.data(), centre.size(), true) == 0);
  assert(Sps::Location(avc.data(), avc.size(), false) == 2);
  for (size_t n = 0; n < 20; ++n)
    assert(Sps::Location(top.data(), n, true) == -1);
  auto both = top;
  both.insert(both.end(), centre.begin(), centre.end());
  assert(Sps::Location(both.data(), both.size(), true) == -1);
  assert(Sps::Location(nullptr, 0, true) == -1);
  assert(Sps::Location(top.data(), 1024 * 1024 + 1, true) == -1);
  ftav::Session session;
  assert(!session.Available("/dev/null", 1920, 1080));
  assert(!session.Available("/dev/null", 3840, 2159));
  assert(!session.Available(__FILE__, 3840, 2160));
}
