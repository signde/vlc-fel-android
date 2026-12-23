# Fire TV Cube 3 and onn 4K Pro (2nd gen) APK provenance

The experimental APK starts from djnice's VLC FEL **v0.2.10-poc** ARM32 APK
(SHA-256 `9bf7578ab9be9a088474be0e030c3a4b42d1ecbc13a81401b5672e08f2224f7a`).
It replaces `libdvfelplay.so` with the shared ARM32 library for both devices and applies:

- Gazelle AudioTrack selection and HDMI-device reapplication, represented in
  `vlc/android-patches/0003-*` and `vlc/jni-patches/0002-*`.
- HTTPS connection-close correction, `vlc/patches/0021-*`.

`tools/prepare-prebuilt.py` reproduces that packaging path using the pinned APK,
a built ARM32 library, and apktool 3.0.3. Its smali patch is the equivalent of
the Java/Kotlin audio patches. The HTTP adapter checks the original ELF hash and
each instruction before patching. This is a patched upstream APK, not a claim
that the full Android app was rebuilt from source for this release.

Build `libdvfelplay/` with Android NDK 28.2.13676358, API 26, `armeabi-v7a`,
`c++_static`, libdovi 3.3.2 for `armv7-linux-androideabi`, and both `DVFEL_KO`
and `DVFEL_KO_SC2` empty. This VLC build includes djnice's v0.2.16 frame-pacing
fix. Strip the resulting shared library with the NDK's `llvm-strip --strip-unneeded`.
The Magisk module supplies the kernel helper; do not embed a Dune helper.

For v0.1.3 experimental, the packaging script sets Android version code
`13070133` and disables the upstream APK’s `android:debuggable` flag. Use
`tools/prepare-prebuilt.py --help` for the required inputs. Run the
[chroma packaging step](#cube-3-chroma-support) on its output, then zipalign
and sign the APK.
The public release certificate is `release/certificate.pem`. Private signing
material is not distributed. Signing changes do not alter DEX/native payloads.

For full source builds, `vlc/build-in-docker.sh` pins VLC Android and libvlcjni
commits and applies the app, JNI and VLC patch series. It retains upstream
non-Gazelle implementation paths for reference. The original VLC, libdovi and
other dependency licenses continue to apply.

## Cube 3 chroma support

After `prepare-prebuilt.py`, run this step before zipalign and signing.

```sh
python3 tools/add-chroma.py --input unsigned.apk --output chroma.apk \
  --cxx "$TOOLCHAIN/bin/armv7a-linux-androideabi26-clang++"
```

Set `TOOLCHAIN` to the NDK LLVM prebuilt directory for your host. This step checks
the HTTP-fixed ARM32 engine hash, then redirects its NDK media lookup to an
app-local adapter. The adapter forwards configure, input, stop and delete to
Android. Other functions resolve through its Media NDK dependency. The adapter
reads the SPS at startup only when the Cube exposes a writable Fire TV AV
chroma device. A missing or busy helper leaves normal decoding in place.
This step covers the pinned APK packaging path only.
