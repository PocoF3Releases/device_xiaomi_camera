# Xiaomi Camera for the POCO F3

Everything around Xiaomi's camera app that lets it run on Android 17 on the POCO F3, Redmi K40 and Mi 11X (alioth, aliothin): settings, permissions, compatibility code and the patches for the app. The app itself is in a second repository, [vendor_xiaomi_camera](https://gitlab.com/johnmart19/vendor_xiaomi_camera). You need both.

[Build guide](https://github.com/PocoF3Releases) · [Telegram](https://t.me/PocoF3_Updates) · [Camera notes](https://github.com/PocoF3Releases/Agents.md/blob/main/memory/miuicamera.md) · [Security policy](SECURITY.md)

## What is different here

The app is a modified version of Xiaomi's camera, newer than the one this phone shipped with. Our patches fit it to the cameras of this phone.

| What you notice | Patch in `patches/` |
| --- | --- |
| Portrait mode and studio lights take photos instead of filling the memory until the phone stalls | `alioth-portrait-session` |
| 960 fps slow motion ends by itself and saves the clip | `alioth-slow-motion-960` |
| The macro lens (M) can be chosen in Professional photo mode | `alioth-pro-macro` |
| 1080p at 60 fps on the front camera | `alioth-front-1080p60` |
| 4K at 60 fps on the main camera without a corrupted picture | `alioth-videosat60-session-mode` |
| HEIF photos are saved with correct colors and thumbnails | `alioth-heif-*`, `alioth-direct-heif-encoder` |
| The app also works without Xiaomi's Gallery | `gallery-optional-*` |

Some options are hidden or limited on purpose, because the camera hardware or driver cannot do them:

- **HLG and Dolby Vision video:** the driver records normal 8-bit video with either one selected.
- **4K on the ultrawide camera:** in 4K, zoom starts at 1x.
- **Stabilization in 4K on the rear camera, and in front video:** switched off.

## Use it

Clone both repositories. The app is stored with [Git LFS](https://git-lfs.com), so install that first.

```sh
git lfs install
git clone -b aosp-17 https://github.com/PocoF3Releases/device_xiaomi_camera device/xiaomi/camera
git clone -b aosp-17 https://gitlab.com/johnmart19/vendor_xiaomi_camera vendor/xiaomi/camera
```

Our [POCO F3 device tree](https://github.com/Synkaeon-Devices/device_xiaomi_alioth) already includes the camera. In another tree, add this to `device.mk`:

```makefile
include device/xiaomi/camera/miuicamera.mk
```

The build signs the app with the platform key of the ROM, and the app replaces the ROM's own camera app. Full steps: [organization page](https://github.com/PocoF3Releases).

## Layout

| Folder or file | What it holds |
| --- | --- |
| `patches/` | Changes to the app, applied when it is extracted |
| `configs/` | Camera driver settings, permissions and phone features |
| `shims/` | Small libraries that connect Xiaomi's code to current Android |
| `sepolicy/` | SELinux rules |
| `rro_overlays/` | Settings for the app that do not need a patch |
| `miuicamera.mk` | Adds all of this to a build |
| `extract-files.py` | Extracts the files again and applies the patches |

You do not need to extract anything for a normal build: the vendor repository holds the patched app.

## Notes for porting

- Other phones are not tested. Many patches check for `alioth` or use its camera numbers.
- Xiaomi's camera driver asks for the old display service `vendor.display.config@1.9`. Our [display HAL](https://github.com/PocoF3Releases/hardware_qcom-caf_sm8250_display) provides it.
- Watermarks are kept in the app's own storage. Xiaomi's MiSys service is not needed.

## Credits

- Extraction tools and parts of the build setup: [LineageOS](https://github.com/LineageOS) and the VoidUI Project.
- Compatibility library for the camera's graphics calls: with Arian and Alexander Winkowski.
- The source files here state the Apache License 2.0. The camera app and its libraries belong to Xiaomi and its suppliers and are only for these phones.
