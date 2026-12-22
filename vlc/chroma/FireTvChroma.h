// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

// Optional Fire TV AV v1 interface. No dependency on the FEL device or library.
namespace ftav
{
class Sps
{
public:
  // Annex B. Reject malformed or conflicting SPSs. Ignore enhancement layer NALs.
  static int Location(const uint8_t* data, size_t size, bool hevc)
  {
    if (!data || size > 1024 * 1024)
      return -1;
    int found = -1;
    size_t start = size;
    for (size_t i = 2; i <= size; ++i)
    {
      if (i < size && (data[i] != 1 || data[i-1] || data[i-2]))
        continue;
      const size_t end = i == size ? size : i - 2;
      if (start < end && (hevc ? data[start] == 66 : (data[start] & 159) == 7))
      {
        if (hevc && start + 1 >= end)
          return -1;
        if (!hevc || (data[start+1] >= 1 && data[start+1] <= 7))
        {
          Sps bits(data + start + (hevc ? 2 : 1), data + end);
          if (!(hevc ? bits.Hevc() : bits.Avc()))
            return -1;
          const int loc = bits.Vui(hevc);
          if (!bits.valid || loc < 0 || (found >= 0 && found != loc))
            return -1;
          found = loc;
        }
      }
      start = i + 1;
    }
    return found;
  }

private:
  Sps(const uint8_t* begin, const uint8_t* limit) : p(begin), end(limit) {}
  const uint8_t* p;
  const uint8_t* end;
  unsigned left = 0, zeros = 0, byte = 0;
  bool valid = true;

  unsigned Read(unsigned n = 1)
  {
    unsigned value = 0;
    while (n--)
    {
      if (!left)
      {
        if (zeros >= 2 && p < end && *p == 3)
        {
          ++p;
          zeros = 0;
        }
        if (p == end)
        {
          valid = false;
          return 0;
        }
        byte = *p++;
        zeros = byte ? 0 : zeros + 1;
        left = 8;
      }
      value = (value << 1) | ((byte >> --left) & 1);
    }
    return value;
  }

  unsigned Ue(unsigned max = 65535)
  {
    unsigned n = 0;
    while (valid && !Read())
      if (++n > 16)
      {
        valid = false;
        return 0;
      }
    const unsigned value = (1u << n) - 1 + Read(n);
    if (value > max)
      valid = false;
    return valid ? value : 0;
  }

  void SkipCodes(unsigned n)
  {
    while (valid && n--)
      Ue();
  }

  bool Hevc()
  {
    Read(4);
    const unsigned sub = Read(3);
    Read(42); // nesting, profile, compatibility and progressive source flag
    if (sub > 6 || Read()) // interlaced source
      return false;
    Read(54);
    unsigned flags[6]{};
    for (unsigned i = 0; i < sub; ++i)
      flags[i] = Read(2);
    if (sub)
      Read(2 * (8 - sub));
    for (unsigned flag : flags)
    {
      if (flag & 2)
        Read(88);
      if (flag & 1)
        Read(8);
    }
    Ue(15);
    if (Ue() != 1) // 4:2:0
      return false;
    SkipCodes(2);
    if (Read())
      SkipCodes(4);
    Ue(8);
    Ue(8);
    const unsigned poc = Ue(12) + 4;
    SkipCodes(3 * (Read() ? sub + 1 : 1) + 6);
    if (Read() && Read()) // scaling lists
    {
      for (int s = 0; s < 4; ++s)
        for (int m = 0; m < (s == 3 ? 2 : 6); ++m)
          SkipCodes(Read() ? (s == 0 ? 16 : 64) + (s > 1) : 1);
    }
    Read(2);
    if (Read())
    {
      Read(8);
      SkipCodes(2);
      Read();
    }
    unsigned deltas = 0;
    const unsigned sets = Ue(64);
    for (unsigned i = 0; i < sets; ++i)
    {
      if (i && Read()) // predicted short-term reference picture set
      {
        Read();
        Ue();
        unsigned count = 0;
        for (unsigned j = 0; j <= deltas; ++j)
          if (Read() || Read())
            ++count;
        deltas = count;
      }
      else
      {
        deltas = Ue(16);
        deltas += Ue(16);
        for (unsigned j = 0; j < deltas; ++j)
        {
          Ue();
          Read();
        }
      }
    }
    if (Read())
      for (unsigned n = Ue(32); n; --n)
        Read(poc + 1);
    Read(2);
    return valid;
  }

  bool Avc()
  {
    const unsigned profile = Read(8);
    Read(16);
    Ue(31);
    if (profile == 100 || profile == 110 || profile == 122 || profile == 244)
    {
      if (Ue() != 1)
        return false;
      SkipCodes(2);
      Read();
      if (Read())
        for (int i = 0; i < 8; ++i)
          if (Read())
          {
            unsigned next = 8;
            for (int j = 0; next && j < (i < 6 ? 16 : 64); ++j)
            {
              const unsigned code = Ue();
              next = (next + ((code & 1) ? (code + 1) / 2 : -(code / 2))) & 255;
            }
          }
    }
    else if (profile != 66 && profile != 77 && profile != 88)
      return false;
    Ue();
    const unsigned order = Ue(2);
    if (!order)
      Ue();
    else if (order == 1)
    {
      Read();
      SkipCodes(2);
      SkipCodes(Ue(255));
    }
    Ue();
    Read();
    SkipCodes(2);
    if (!Read()) // frame_mbs_only_flag
      return false;
    Read();
    if (Read())
      SkipCodes(4);
    return valid;
  }

  int Vui(bool hevc)
  {
    if (!Read())
      return 255;
    if (Read() && Read(8) == 255)
      Read(32);
    if (Read())
      Read();
    if (Read())
    {
      Read(4);
      if (Read())
        Read(24);
    }
    unsigned loc = 255;
    if (Read())
    {
      loc = Ue(5);
      if (Ue(5) != loc)
        return -1;
    }
    if (hevc)
    {
      Read();
      if (Read()) // field_seq_flag
        return -1;
    }
    return static_cast<int>(loc);
  }
};

class Session
{
public:
  Session() = default;
  Session(const Session&) = delete;
  Session& operator=(const Session&) = delete;
  ~Session() { Reset(); }

  void Reset()
  {
    if (fd >= 0)
      close(fd);
    fd = -1;
    node = nullptr;
  }

  bool Available(const char* alias, int w, int h)
  {
    if (w < 3200 || w > 4096 || h < 240 || h > 2160 || ((w | h) & 1))
      return false;
    node = Writable(alias) ? alias : "/dev/ftav_chroma";
    return node == alias || Writable(node);
  }

  void Start(int loc, int w, int h, bool dv, bool dual)
  {
    if (!node || fd >= 0 || loc < 0 || (dv && (loc < 2 || loc > 5)))
      return;
    const uint8_t request[] = {1, uint8_t(loc), uint8_t(!dv ? 2 : dual ? 4 : 0), 0,
                               uint8_t(w), uint8_t(w >> 8), uint8_t(h), uint8_t(h >> 8)};
    fd = open(node, O_WRONLY | O_CLOEXEC | O_NOFOLLOW);
    if (fd >= 0 && write(fd, request, sizeof(request)) != sizeof(request))
      Reset();
  }

private:
  static bool Writable(const char* path)
  {
    struct stat st{};
    return lstat(path, &st) == 0 && S_ISCHR(st.st_mode) && access(path, W_OK) == 0;
  }
  int fd = -1;
  const char* node = nullptr;
};
} // namespace ftav
