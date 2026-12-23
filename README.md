# VLC FEL for Fire TV Cube 3 and onn 4K Pro (2nd gen)

**Experimental software. Use at your own risk.**

**VLC FEL v0.1.3 experimental** adds Dolby Vision Profile 7 **Full Enhancement Layer (FEL)** playback on the **onn 4K Pro (2nd gen, jarvis2)**. Thanks to [kushmint](https://github.com/kushmint) for the [player changes](https://github.com/signde/vlc-fel-android/pull/1) and the onn module.

The same [APK](https://github.com/signde/vlc-fel-android/releases) works on the **Fire TV Cube 3 (Gazelle)**. Each device needs its own [Magisk module](#installation).

This is a fork of [djnice's VLC FEL for Android](https://github.com/djnice/vlc-fel-android), adapted from his Dune HD S905X4 work. His player modifications and hardware-composer integration made this port possible. Thank you to **djnice**, the upstream contributors, and **VideoLAN**.

## 4K chroma settings

On a Cube 3 with [Fire TV AV v0.2.11 or later](https://github.com/signde/firetv-passthrough#4k-chroma-settings), open **Picture filters**, enable the options you want and reboot the Cube. Both are off by default.

- **Vertical chroma position** follows the placement specified in the video, including the enhancement layer during Dolby Vision FEL playback.
- **Bypass deinterlacing for 4K** preserves fine color detail in progressive SDR and HDR10. It also skips the deinterlacer’s noise reduction and deblocking. Dolby Vision already bypasses this stage.

These options require hardware decoding of compatible, unencrypted 4K AVC or HEVC video on the Cube. Playback continues normally if the module doesn’t provide the chroma helper.

## How it works

The player separates the base and enhancement layers and decodes both in hardware. The device’s kernel helper pairs the decoded frames and sends them to the Dolby Vision hardware composer. The RPU remains Profile 7.

Fire OS also needs reversible in-memory corrections to its video driver and one guarded check in the stock Dolby module. The `dovi_vs12.ko` file and firmware partitions remain unchanged.

## Compatibility

### onn 4K Pro (2nd gen)

We tested 23.976 and 24 fps FEL playback and seeking on a rooted **jarvis2** with module v2026.12.23.1. When the module reports **Off**, VLC skips FEL composition. Only the second-generation model is supported.

### Fire TV Cube 3

| Device | Fire OS | Build | Kernel | Status |
|---|---|---|---|---|
| Fire TV Cube 3 / Gazelle | 7.7.0.2 | PS7702/4965 | 5.4.125-ab27 | Playback tested |
| Fire TV Cube 3 / Gazelle | 7.7.1.7 | PS7717/5741 | 5.4.125-ab25 | Playback tested |

The table lists the original playback tests. For the full list of supported Cube 3 builds, check the [FEL column in Fire TV AV](https://github.com/signde/firetv-passthrough#supported-firmware). Root and the Fire TV AV Magisk module are required.

## Fire TV Cube 3 playback tests

| Test | Result |
|---|---|
| 24 fps Profile 7 FEL diagnostic | FEL image verified visually |
| 4K60 Profile 7 FEL | Experimental; frame pacing still needs work |
| Pause/resume and forward/backward seeks | Playback recovers; diagnostic FEL text remains visible during seeks |
| Stop and restart | Display buffers released and playback restarts |

A brief audio break remains during seeking. Some seek traces still contain short base-layer fallbacks, so this is not a claim of seamless playback for every file. Broader playback coverage still needs testing.

The upstream GPU demo and 3D MVC features are not supported by this Cube port. TrueHD/Atmos passthrough was checked on Fire OS. Enable digital audio passthrough in VLC; app/server transcoding can still change the supplied format.

## Known limitations

- **Unsupported test clip:** `DV FEL All Layers Test (Woman at 80s).mkv`
  (the rainbow pinwheel) has mismatched base/enhancement-layer GOPs and picture
  ordering, contrary to [Profile 7's layer-alignment requirement](https://ott.dolby.com/OnDelKits/Dolby_Vision_Online_Delivery_Kit/v1/Documentation/Specs/Visio_Profiles/help_files/topics/c_notes_profile_public.html).
  It is not supported and should not be used to judge FEL playback of normal movies.

## Installation

**The APK alone does not enable FEL.** Install the module for your device in Magisk and reboot.

- **Fire TV Cube 3** requires [Fire TV AV](https://github.com/signde/firetv-passthrough/releases) on a supported rooted Cube. Existing users can update the player without changing module settings.
- **onn 4K Pro (2nd gen)** requires [ONN 4K Dolby Vision FEL](https://github.com/kushmint/ONN4k-Dolby-Vision-FEL/releases). We recommend [v2026.12.23.1](https://github.com/kushmint/ONN4k-Dolby-Vision-FEL/releases/tag/v2026.12.23.1) or newer for the 60 Hz and output switching fixes.

You can install VLC FEL before or after the module. Player updates don’t require a reboot.

The app uses `org.videolan.vlc.fel` and can coexist with regular VLC. It shares the package name with upstream VLC FEL, so switching between differently signed builds may require uninstalling the other build first.

## Source

| Path | Purpose |
|---|---|
| [kernel/gazelle](kernel/gazelle/) | Gazelle helper, guarded driver corrections and frame ownership |
| [libdvfelplay](libdvfelplay/) | Enhancement-layer decoding, pairing and seek handling |
| [vlc](vlc/) | Upstream VLC, libVLC JNI and Android app patches |
| [Port notes](docs/gazelle-port.md) | Current checkpoint and firmware-specific implementation |

The APK uses upstream VLC FEL v0.2.10-poc with this fork's rebuilt `libdvfelplay.so`, Gazelle AudioTrack fixes, the HTTPS close correction and the [chroma adapter](vlc/chroma/). See [build/provenance notes](docs/BUILD.Gazelle.md). Other platform implementations remain in the source for upstream comparison; their firmware instructions and release notes are available in the [original repository](https://github.com/djnice/vlc-fel-android).

## License and credits

GPL-2.0-or-later for this project's player library and kernel code; see [LICENSE](LICENSE) and the notices in individual files. The retained edge264-mvc code is BSD-2-Clause. Upstream authorship and license notices are preserved.

Original FEL implementation: [djnice](https://github.com/djnice) and contributors. Fire TV Cube 3 adaptation: [signde](https://github.com/signde). Built on VideoLAN's VLC and the upstream project's dependencies.

Dolby Vision is a trademark of Dolby Laboratories. This project is not affiliated with Amazon, Dolby Laboratories, Dune HD or VideoLAN.
