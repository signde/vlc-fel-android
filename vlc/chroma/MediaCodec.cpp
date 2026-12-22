// SPDX-License-Identifier: GPL-2.0-or-later
// The pinned libVLC loads the NDK media API by name. Forward four decoder
// operations locally. All other exports resolve in our libmediandk dependency.
#include "FireTvChroma.h"
#include <atomic>
#include <cstring>
#include <dirent.h>
#include <media/NdkMediaCodec.h>
#include <mutex>
#include <sys/system_properties.h>

namespace
{
std::mutex lock;
ftav::Session session;
AMediaCodec* owner = nullptr;
std::atomic<AMediaCodec*> pending{nullptr};
int32_t width, height;
bool hevc, dv;
int location;

// The FEL library opens its own descriptor before the first base-layer frame.
// Check only this process, once. Profile 5/8 must not request the second layer.
bool HasEnhancementDecoder()
{
  DIR* dir = opendir("/proc/self/fd");
  if (!dir)
    return false;
  bool active = false;
  while (const auto* entry = readdir(dir))
  {
    char path[32];
    const ssize_t len = readlinkat(dirfd(dir), entry->d_name, path, sizeof(path));
    if (len == 10 && !memcmp(path, "/dev/dvfel", 10))
    {
      active = true;
      break;
    }
  }
  closedir(dir);
  return active;
}

void Release(AMediaCodec* codec)
{
  std::lock_guard<std::mutex> guard(lock);
  if (owner == codec)
  {
    pending = nullptr;
    owner = nullptr;
    session.Reset();
  }
}
} // namespace

extern "C" media_status_t FMediaCodec_configure(AMediaCodec* codec, const AMediaFormat* format,
    ANativeWindow* surface, AMediaCrypto* crypto, uint32_t flags)
{
  Release(codec);
  auto result = AMediaCodec_configure(codec, format, surface, crypto, flags);
  if (result != AMEDIA_OK || !surface || crypto || flags)
    return result;
  char device[PROP_VALUE_MAX]{};
  __system_property_get("ro.product.device", device);
  if (strcmp(device, "gazelle"))
    return result;

  std::lock_guard<std::mutex> guard(lock);
  auto* config = const_cast<AMediaFormat*>(format);
  const char* mime = nullptr;
  if (owner || !AMediaFormat_getString(config, "mime", &mime) ||
      !AMediaFormat_getInt32(config, "width", &width) ||
      !AMediaFormat_getInt32(config, "height", &height) ||
      !session.Available("/dev/ftav_chroma.vlc", width, height))
    return result;
  dv = !strcmp(mime, "video/dolby-vision");
  hevc = dv || !strcmp(mime, "video/hevc");
  if (!hevc && strcmp(mime, "video/avc"))
    return result;
  void* csd = nullptr;
  size_t size = 0;
  location = AMediaFormat_getBuffer(config, "csd-0", &csd, &size)
      ? ftav::Sps::Location(static_cast<const uint8_t*>(csd), size, hevc) : -1;
  owner = codec;
  pending = codec;
  return result;
}

extern "C" media_status_t FMediaCodec_queueInputBuffer(AMediaCodec* codec, size_t idx,
    off_t offset, size_t size, uint64_t time, uint32_t flags)
{
  if (size && pending.load() == codec)
  {
    std::lock_guard<std::mutex> guard(lock);
    if (pending.load() == codec)
    {
      if (location < 0)
      {
        size_t capacity = 0;
        const auto* data = AMediaCodec_getInputBuffer(codec, idx, &capacity);
        if (data && offset >= 0 && size <= capacity && size_t(offset) <= capacity - size)
          location = ftav::Sps::Location(data + offset, size > 65536 ? 65536 : size, hevc);
      }
      if (!(flags & AMEDIACODEC_BUFFER_FLAG_CODEC_CONFIG))
      {
        pending = nullptr;
        session.Start(location, width, height, dv, dv && HasEnhancementDecoder());
      }
    }
  }
  return AMediaCodec_queueInputBuffer(codec, idx, offset, size, time, flags);
}

extern "C" media_status_t FMediaCodec_stop(AMediaCodec* codec)
{
  auto result = AMediaCodec_stop(codec);
  Release(codec);
  return result;
}

extern "C" media_status_t FMediaCodec_delete(AMediaCodec* codec)
{
  Release(codec);
  return AMediaCodec_delete(codec);
}
