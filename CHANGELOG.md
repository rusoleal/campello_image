# Changelog

All notable changes to campello_image are documented here.

## [Unreleased]

## [0.14.0] - 2026-12-23

Raw DEFLATE, for reading zip files.

### Added
- **`deflateDecompress()`** (`compression.hpp`): raw DEFLATE (RFC 1951, no zlib or gzip header) of a known size, as in zip entries. It uses the decoder stb_image already has for PNG: no new dependency. The size must come out exactly as given, or it returns `std::nullopt`. For Pure Draw's brush import (Procreate brushes are zip files). Not named `inflate`: tinyexr and Basis Universal's miniz `#define inflate`. Tests `DeflateDecompress.*`: fixed and dynamic Huffman blocks made with Python's zlib, stored blocks over 65535 bytes, a wrong size, bad and cut-short input, and every byte of a stream flipped (run under the address and undefined-behaviour sanitizers too).

## [0.13.0] - 2026-12-20

An app can link campello_image statically, into its own binary.

### Added
- **`CAMPELLO_IMAGE_SHARED`** (default `ON`, as before): `OFF` builds a static library instead of a shared one on Android, macOS, iOS, Windows and Linux (the web build stays static). For an app that links every campello library into its one binary: set it `OFF` together with the others' (`CAMPELLO_WIDGETS_SHARED`, ...), or each would carry its own copy. In Pure Draw on Android, campello_widgets, campello_gpu and campello_image linked statically, with only the app's entry point exported, made the APK 7.4 MB instead of 15.1 MB.

## [0.12.1] - 2026-12-13

### Added
- **Installable package.** `cmake --install` writes the shared library, the headers and `lib/cmake/campello_image`, so `find_package(campello_image CONFIG)` gives `campello_image::campello_image` (also an alias in source builds). The version file matches the same minor only (0.x). Shared builds only: web builds are static and install nothing.

### Changed
- **libwebp and Basis Universal are linked privately** (their headers were never public), and libwebp is kept out of `all` and of the install (CMake 3.28+), so installing campello_image no longer installs a static libwebp next to it.

## [0.12.0] - 2026-12-06

### Added
- **`encodeExr()`** (`texture_encoder.hpp`): RGBA float pixels to an OpenEXR file (one part, scanlines, channels R, G, B, A), for renders that VFX and compositing take. `ExrOptions` picks 16-bit (half, the default) or 32-bit float channels and lossless compression: ZIP (default), PIZ or none. Values are stored as given, unclamped: linear light with premultiplied alpha, as EXR expects. It uses the vendored tinyexr that already reads EXR, so it is in every build with no new dependency. Tests `EncodeExr.*`: every compression and depth decodes back with `Image::fromMemory` (exact for 32-bit, within half precision for 16-bit, values up to 1000 and alpha kept); macOS ImageIO opens the files too.

### Fixed
- **THIRD_PARTY_LICENSES lists tinyexr**, with the OpenEXR (Industrial Light & Magic) notice it carries and its embedded miniz. It has been vendored for reading EXR but was missing from the list.

## [0.11.1] - 2026-11-25

### Fixed
- **Web builds are static again.** Under Emscripten the library was declared `SHARED`; emsdk 7 builds that as a side module (`libcampello_image.so`) the page has to fetch and load at runtime, where older releases quietly built a static library. It is now `STATIC` on the web, so it links into the app's own `.wasm`. Native platforms still build a shared library.

## [0.11.0] - 2026-11-25

### Added
- **`encodeJpeg()`** (`texture_encoder.hpp`): RGBA8 to baseline JPEG (alpha dropped), quality 1-100, e.g. camera keyframes. It is available in every build: it uses stb_image_write (vendored, v1.16, public domain), independent of `CAMPELLO_IMAGE_ENCODER`, with its symbols private to the library. Test `EncodeJpeg.RoundTripsAPhotoLikeImage`: quality 90 decodes back within 4 RMSE on a gradient-plus-checker image.

## [0.10.1] - 2026-11-23

### Fixed
- **Tests in builds without the encoder** (`CAMPELLO_IMAGE_ENCODER=OFF`): `TextureEncoder.EncodesKtx2WithMips`, `CompressesForEachGpuFamily` and `LinearDataAndOptions` asserted `canEncode()` and failed; they now skip, as `EncodesPng` already did. New `TextureEncoder.WithoutEncoderReturnsNothing` checks that such builds report failure from every encoder entry point, as documented. Tests only: the library is unchanged.

## [0.10.0] - 2026-11-23

### Added
- **Zstd compression** (`compression.hpp`): `zstdCompress()` / `zstdDecompress()`, lossless, for raw data that isn't an image file (depth and confidence maps, recordings, caches). It uses the Zstd 1.5.7 that Basis Universal already bundles, so there is no new dependency, and it is available in every build, with or without `CAMPELLO_IMAGE_ENCODER`. Each call writes or reads one standard Zstd frame that records its decompressed size and a checksum; decompression rejects invalid, truncated, corrupted or trailing data and frames larger than `maxSize`. Tests `Zstd.*`.

## [0.9.0] - 2026-11-23

### Added
- **16-bit decoding** (`DecodeOptions::keep16Bit`, new `fromFile()`/`fromMemory()` overloads): a 16-bit PNG decodes to the new `ImageFormat::rgba16` (16-bit unsigned per channel; grayscale fills R, G and B, A is 65535) instead of being reduced to RGBA8. For data images such as depth maps (campello_scanner reads TUM RGB-D depth, millimetres x 5 in 16-bit PNG). Opt-in: the default decode is unchanged, and `rgba16` is never returned without the option. Tests `ImageDecode16Bit.*`.

### Notes
- `ImageFormat` has a new enumerator (`rgba16`). Code that switches over `ImageFormat` without a `default` (e.g. campello_renderer) may get a `-Wswitch` warning; it never receives `rgba16` unless it passes `keep16Bit`.

## [0.8.0] - 2026-11-22

### Added
- **`encodePng()`**: RGBA8 pixels as a PNG file (8-bit RGBA, deflate level 0–10), with the Basis Universal encoder's deflate (so only where `canEncode()`). For exporters, e.g. campello_bim's glTF export. Test `TextureEncoder.EncodesPng` decodes it back to the same pixels.

## [0.7.0] - 2026-11-20

### Changed
- **WebAssembly builds use SIMD** (`-msimd128`), on by default: every browser with WebGPU supports it. The option `CAMPELLO_IMAGE_WASM_SIMD` turns it off. It applies to the library and the codecs it builds (Basis Universal, libwebp and the others) and is passed on to consumers (compile and link, so wasm-opt accepts the SIMD instructions).

## [0.6.0] - 2026-11-19

### Added

- **KTX2 encoding** (`texture_encoder.hpp`), for compressing generated textures (baked procedural materials) for the GPU:
  - `encodeKtx2()` encodes RGBA8 pixels as a KTX2 file (UASTC LDR 4x4, Zstd supercompressed) with its mip chain. One file transcodes on load to BC7, ASTC 4x4, ETC2 or RGBA8.
  - `compressRGBA8()` does it in one step: encode, then transcode to the format asked for.
  - **Options** (`EncodeOptions`): sRGB or linear data (normal maps), mips wrapped (tiled textures) or clamped, effort 0..4, threads.
  - Built from basis_universal's encoder (`CAMPELLO_IMAGE_ENCODER`, on by default). It brings its own transcoder and zstd, so campello_image no longer compiles its own copies; it builds outside the unity build. `canEncode()` says whether a build can encode.
  - **Encode time**, 512x512 with mips, worst-case noise, on a 6-core Intel Mac: 86 ms at effort 0 on all threads (310 ms on one), 196 ms at effort 1. Transcoding to BC7 takes about 6 ms.
  - basis_universal's SSE is turned off on ARM (its CMake enables it for every MSVC build, which broke Windows on ARM64).
  - 4 new tests: KTX2 with mips and a faithful round trip (PSNR above 35 dB); BC7, ASTC 4x4 and ETC block sizes; linear data without mips; empty input.

## [0.5.2] - 2026-11-05

### Fixed

- **UWP builds (`CMAKE_SYSTEM_NAME=WindowsStore`) used the Linux build settings**, so MSVC produced no
  import library and consumers failed to link. They now use `windows.cmake`.

## [0.5.1] - 2026-08-31

### Changed

- **basis_universal upgraded from `1.16.4` to `v2_50`** — the 1.x line has no HDR transcode
  targets at all (no BC6H, no ASTC HDR); real HDR support (UASTC HDR → BC6H/ASTC HDR/RGB9E5) was
  added starting `v2_0` and refined through `v2_50`. `v1.6`'s own release notes also describe a
  transcoder-initialization bug specific to "apps that only used the transcoder module" — exactly
  this library's usage pattern — fixed in `v2_0`, a real correctness fix independent of HDR.
  Compiled source paths (`transcoder/basisu_transcoder.cpp`, `zstd/zstd.c`) are unchanged; full
  test suite passes clean against the new version with no code changes required for the upgrade
  itself.

### Fixed

- **Build**: `basisu_encoder` and the `example`/`example_capi`/`example_transcoding` targets from
  basis_universal's own `CMakeLists.txt` are now excluded from `ALL` (`CMakeLists.txt`). Under
  `v2_50`, `basisu_encoder` doesn't compile cleanly with this project's `CMAKE_UNITY_BUILD ON` once
  it propagates into the fetched subdirectory — namespace ambiguities between `basist::color_rgba`
  and `basisu::color_rgba` across unity translation units. None of these targets were ever linked
  into campello_image (transcoder-only by design), so excluding them is free.

### Documented (no behavior change)

- **`TextureFormat::etc2_rgb8a1unorm` has no valid Basis transcode target and never will with this
  library.** Investigated adding a mapping to `basist::cTFETC2_RGBA` — that format is a different,
  16-byte-per-block full-8-bit-alpha layout, not the 8-byte punch-through-alpha layout
  `etc2_rgb8a1unorm` actually is (per its own block-size table in `constants/texture_format.cpp`).
  No punch-through-alpha transcode target exists anywhere in basis_universal's transcoder. Stays
  unsupported; `src/texture_data.cpp` now documents why in place, so this isn't re-attempted
  without re-discovering the same block-size mismatch.
- **`TextureFormat::bc6h_rgb_ufloat` is not safely mappable to `basist::cTFBC6H` without
  source-format detection this library doesn't have.** `cTFBC6H` exists in `v2_50` and its numeric
  value does align with `campello_gpu::PixelFormat::bc6h_rgb_ufloat` (151), but it's only handled by
  the UASTC-HDR low-level transcoder — the ETC1S (SDR/`.basis`) transcoder's `transcode_image()` has
  no case for it and hits `assert(0)`, a hard crash rather than a graceful failure. Confirmed
  directly: mapping it turned the existing `TextureDataBasis.UnsupportedFormatReturnsNullptr` test
  (which uses `bc6h_rgb_ufloat` against an SDR asset as its known-safe-to-fail case) into a crash.
  `fromFile()`/`fromMemory()` have no HDR-vs-LDR source detection to gate on before dispatching to
  this target, and there's no local UASTC-HDR test asset to validate the intended happy path
  either — real follow-up work, not a one-line mapping. Stays unsupported, documented in place.

### Tests

- No new tests added this release — existing 33-test universal suite re-validated clean against
  `v2_50` (all three investigations above were caught/confirmed by tests already in the suite).

## [0.5.0] - 2026-04-27

### Added

- **Basis Universal + KTX2 transcoding** — `TextureData` class for GPU-ready block-compressed texture data
  - `TextureData::fromFile(path, targetFormat)` and `TextureData::fromMemory(data, size, targetFormat)` — auto-detect Basis (.basis), KTX2 (.ktx2), and uncompressed image formats
  - **Supported transcoding targets**: RGBA8, BC1, BC3, BC4, BC5, BC7, ETC2_RGB8, EAC_R11, EAC_RG11, ASTC_4x4
  - **Basis Universal transcoder** — fetched via CMake `FetchContent` (BinomialLLC/basis_universal @ 1.16.4)
  - **KTX2 parser** — built on basis_universal's `ktx2_transcoder`; supports ETC1S and UASTC payloads with Zstd supercompression
  - **Mip level support** — all mip levels from the source file are transcoded and accessible via `getData(mipLevel)` / `getDataSize(mipLevel)`
  - **Block info helpers** — `getBlockWidth()`, `getBlockHeight()`, `getBlockBytes()`, `isCompressed()` for computing GPU upload parameters
- **`TextureFormat` enum** — campello_image's own format enum (no dependency on campello_gpu); values map 1:1 to campello_gpu's `PixelFormat` for zero-cost casting when both libraries are used together
  - Block helpers: `getTextureFormatBlockBytes()`, `getTextureFormatBlockWidth()`, `getTextureFormatBlockHeight()`, `isTextureFormatCompressed()`
- **Uncompressed image fallback** — PNG, JPEG, WebP, HDR, EXR files loaded through `TextureData` decode to RGBA8 via the existing `Image` pipeline
- **GPU format bridge** — `inc/campello_image/gpu_format_bridge.hpp` provides `textureFormatToPixelFormat()` and `pixelFormatToTextureFormat()` conversions
  - Guarded by `__has_include(<campello_gpu/constants/pixel_format.hpp>)` so campello_image stays standalone when campello_gpu is absent
  - `TextureFormat` uses explicit underlying values that match `campello_gpu::PixelFormat` for zero-cost casting: `static_cast<PixelFormat>(static_cast<uint32_t>(TextureFormat::bc7_rgba_unorm))`

### Tests

- 17 new `TextureData` universal tests:
  - Basis → RGBA8, BC1, BC7, ETC2, ASTC_4x4 transcoding
  - KTX2 → RGBA8, BC7, ASTC_4x4 transcoding
  - Uncompressed PNG → RGBA8 fallback
  - Null/invalid input rejection
  - Unsupported format rejection (e.g., BC6H from Basis)
  - Out-of-range mip level safety
- Vendored test assets: `tests/images/test.basis` and `tests/images/test.ktx2` (8×8 RGBA with 4 mip levels, encoded with basisu)

### Build
- **CMake 4.0 compatibility** — set `CMAKE_POLICY_VERSION_MINIMUM=3.5` before `FetchContent_MakeAvailable(basis_universal)` to work around `basis_universal` 1.16.4's `cmake_minimum_required(VERSION 2.8)`

## [0.4.0] - 2026-04-23

### Added
- **HDR (Radiance `.hdr`) support** — decoded via stb_image to RGBA32F; detected by `#?RADIANCE` / `#?RGBE` magic bytes
- **OpenEXR (`.exr`) support** — decoded via tinyexr v1.0.0 (vendored single-header) to RGBA32F
- **`ImageFormat::rgba16f`** and **`ImageFormat::rgba32f`** — pixel format enum variants for floating-point output
- **`PixelSource::tinyexr`** — internal allocator tracking for EXR pixel buffers

### Changed
- **`Image::getData()`** return type changed from `const uint8_t*` to `const void*`. Callers must cast based on `getFormat()`:
  - `ImageFormat::rgba8`   → `static_cast<const uint8_t*>(img->getData())`
  - `ImageFormat::rgba32f` → `static_cast<const float*>(img->getData())`
- **`Image::getDataSize()`** now accounts for the actual pixel format (4, 8, or 16 bytes per pixel)
- **`Image::getFormat()`** is no longer hard-coded to `rgba8`; it returns the format determined by the decoder

## [0.3.1] - 2026-04-06

### Changed
- **googletest** — upgraded from v1.14.0 to v1.17.0

### Build
- **Unity build** — enabled to reduce compilation time; selectively disabled for libwebp targets with internal naming conflicts

## [0.3.0] - 2026-04-06

### Changed
- **libwebp** — upgraded from v1.5.0 to v1.6.0 (fetched from GitHub mirror for better reliability)

## [0.2.0] - 2026-04-06

### Added
- **`THIRD_PARTY_LICENSES`** — attribution file for vendored and fetched dependencies (stb_image MIT, libwebp BSD 3-Clause)

## [0.1.0] - 2026-04-06

### Added
- **`Image` class** — CPU-side decoded image with handle-based abstraction pattern
- **`Image::fromFile(path)`** — decodes an image file to RGBA8; returns `nullptr` on failure
- **`Image::fromMemory(data, size)`** — decodes from an in-memory byte buffer; returns `nullptr` on failure
- **Supported formats** — JPEG, PNG, BMP, TGA, GIF via stb_image; WebP via libwebp
- **Always-RGBA8 output** — pixel data is always 4 channels, 8 bits per channel regardless of source format; safe for direct GPU texture upload
- **`ImageFormat` enum** — `rgba8` constant in `campello_image/constants/image_format.hpp`
- **Getters** — `getWidth()`, `getHeight()`, `getFormat()`, `getData()`, `getDataSize()`
- **CMake build** — platform-dispatched (`android.cmake`, `macos.cmake`, `ios.cmake`, `windows.cmake`, `linux.cmake`); dependencies fetched via `FetchContent` (stb @ master, libwebp @ v1.5.0)
- **Universal tests** — 12 GoogleTest cases covering null inputs, invalid data, PNG decoding, and WebP decoding; no GPU required
- **CI** — GitHub Actions pipeline: universal tests on macOS/Linux/Windows, build check for iOS simulator, build check for Android (arm64-v8a, API 28)
