# VLC FEL v0.1.3 experimental

The same APK supports the rooted Fire TV Cube 3 and onn 4K Pro (2nd gen).
Install the [module for your device](../README.md#installation) and reboot.
The APK alone does not enable FEL.

On the Cube, enable digital audio passthrough in VLC and use Fire OS **Best Available** audio.
The package is `org.videolan.vlc.fel`, separate from regular VLC. If an older
VLC FEL build has a different signature, uninstall it before installing this one.
The release key is retained privately for future updates.

On the Cube, 24/25 fps FEL, audio and seeking have been tested. 4K60 FEL pacing remains
experimental. External-player launches have been tested from Emby, Jellyfin
and Plezy; the server must supply the original Dolby Vision stream.
This is experimental software. Use at your own risk.

See [the main README](../README.md) and [APK provenance](../docs/BUILD.Gazelle.md).
