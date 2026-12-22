# VLC FEL for Fire TV Cube 3

**Experimental software. Use at your own risk.**

Experimental Dolby Vision Profile 7 **Full Enhancement Layer (FEL)** playback in Fire OS on the **Fire TV Cube 3 (Gazelle)**.

This is a fork of [djnice's VLC FEL for Android](https://github.com/djnice/vlc-fel-android), adapted from his Dune HD S905X4 work. His player modifications and hardware-composer integration made this port possible. Thank you to **djnice**, the upstream contributors, and **VideoLAN**.

## 4K chroma settings

VLC FEL **v0.1.2 experimental** adds support for these options during hardware decoding.

On a Cube 3 with [Fire TV AV v0.2.11 or later](https://github.com/signde/firetv-passthrough#4k-chroma-settings), open **Picture filters**, enable the options you want and reboot the Cube. Both are off by default.

- **Vertical chroma position** follows the placement specified in the video, including the enhancement layer during Dolby Vision FEL playback.
- **Bypass deinterlacing for 4K** preserves fine color detail in progressive SDR and HDR10. It also skips the deinterlacer’s noise reduction and deblocking. Dolby Vision already bypasses this stage.

These options apply to compatible, unencrypted 4K AVC and HEVC video. Playback continues normally if the module doesn’t provide the chroma helper.

## How it works

The player separates the base and enhancement layers and decodes both in hardware. A Gazelle-specific kernel helper pairs the decoded frames and feeds them to the Cube's Dolby Vision hardware composer. The RPU remains Profile 7; this path does not use GPU composition.

Fire OS also needs reversible in-memory corrections to its video driver and one guarded check in the stock Dolby module. The `dovi_vs12.ko` file and firmware partitions remain unchanged.

## Compatibility

| Device | Fire OS | Build | Kernel | Status |
|---|---|---|---|---|
| Fire TV Cube 3 / Gazelle | 7.7.0.2 | PS7702/4965 | 5.4.125-ab27 | Playback tested |
| Fire TV Cube 3 / Gazelle | 7.7.1.7 | PS7717/5741 | 5.4.125-ab25 | Playback tested |

The table lists the original playback tests. For the full list of supported Cube 3 builds, check the [FEL column in Fire TV AV](https://github.com/signde/firetv-passthrough#supported-firmware). Root and the Fire TV AV Magisk module are required.

## Tested playback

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

Install [Fire TV AV](https://github.com/signde/firetv-passthrough/releases) on a supported rooted Cube and reboot. Install VLC FEL before or after the module; no player whitelist or additional reboot is needed. **The APK alone does not enable FEL.** Disable/remove the module and reboot to clear its in-memory corrections.

The app uses `org.videolan.vlc.fel` and can coexist with regular VLC. It shares the package name with upstream VLC FEL, so switching between differently signed builds may require uninstalling the other build first.

Cube-specific packages and instructions are in [this fork's releases](https://github.com/signde/vlc-fel-android/releases). Use the matching player and Gazelle helper, not the upstream Dune installer.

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
