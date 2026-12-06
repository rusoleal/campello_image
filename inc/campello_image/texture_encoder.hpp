#pragma once

#include <campello_image/constants/texture_format.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace systems::leal::campello_image
{
    class TextureData;

    /**
     * @brief How encodeKtx2() compresses an image.
     */
    struct EncodeOptions
    {
        /// Colour data in sRGB (base colour, emissive): perceptual error
        /// metrics, sRGB mip filtering, an sRGB transfer function in the
        /// file. false: linear data (normal maps, roughness, masks).
        bool srgb = true;
        /// Generate the mip chain (down to 1x1).
        bool mipmaps = true;
        /// Mips filtered with wrapping (textures tiled across a surface);
        /// false: clamped at the edges.
        bool wrap = true;
        /// UASTC effort: 0 (fastest) to 4 (slowest, best quality).
        uint32_t effort = 1;
        /// Use several threads.
        bool threaded = true;
    };

    /**
     * @brief True when this build can encode (the Basis Universal encoder
     * was compiled in: CAMPELLO_IMAGE_ENCODER, on by default).
     */
    bool canEncode();

    /**
     * @brief Encodes RGBA8 pixels (rows top to bottom, 4 bytes per texel)
     * as a KTX2 file: UASTC LDR 4x4, Zstd supercompressed, with its mip
     * chain. A KTX2 transcodes on load to BC7, ASTC 4x4, ETC2 or RGBA8, so
     * one file serves every GPU (TextureData::fromMemory()).
     *
     * @return The file's bytes, or empty on failure (or when canEncode() is
     * false).
     */
    std::vector<uint8_t> encodeKtx2(const uint8_t* rgba, uint32_t width, uint32_t height,
                                    const EncodeOptions& options = {});

    /**
     * @brief Compresses RGBA8 pixels for the GPU in one step: encodeKtx2(),
     * then transcoded to `targetFormat` (BC7, ASTC 4x4, ETC2..., or rgba8),
     * with its mip chain.
     *
     * @return The texture data, or nullptr on failure.
     */
    std::shared_ptr<TextureData> compressRGBA8(const uint8_t* rgba, uint32_t width, uint32_t height,
                                               TextureFormat targetFormat, const EncodeOptions& options = {});

    /**
     * @brief Encodes RGBA8 pixels (rows top to bottom, 4 bytes per texel) as
     * a PNG file (8-bit RGBA, deflate), e.g. a glTF exporter's images.
     * `level` is the deflate effort, 0 (stored) to 10; 6 is the usual one.
     *
     * @return The file's bytes, or empty on failure (or when canEncode() is
     * false: it uses the Basis Universal encoder's deflate).
     */
    std::vector<uint8_t> encodePng(const uint8_t* rgba, uint32_t width, uint32_t height, int level = 6);

    /**
     * @brief Encodes RGBA8 pixels (rows top to bottom, 4 bytes per texel) as
     * a baseline JPEG (alpha dropped), e.g. camera keyframes. `quality` is 1
     * (smallest) to 100 (best); 90 keeps photographic detail at about a tenth
     * of the raw size.
     *
     * Available in every build (stb_image_write; independent of
     * CAMPELLO_IMAGE_ENCODER and canEncode()).
     *
     * @return The file's bytes, or empty on failure.
     */
    std::vector<uint8_t> encodeJpeg(const uint8_t* rgba, uint32_t width, uint32_t height, int quality = 90);

    /// How an OpenEXR file's pixels are compressed. All three are lossless.
    enum class ExrCompression
    {
        none,
        zip,  ///< zlib in blocks of 16 rows: the usual choice for renders.
        piz,  ///< Wavelet: smaller for grainy images (film scans), slower.
    };

    struct ExrOptions
    {
        bool half = true;  ///< 16-bit float channels (VFX's usual); false: 32-bit.
        ExrCompression compression = ExrCompression::zip;
    };

    /**
     * @brief Encodes RGBA float pixels (rows top to bottom, 4 floats per
     * texel) as an OpenEXR file: one part, scanlines, channels R, G, B, A.
     * Values are stored as given, without clamping (above 1.0 stays): give
     * them as EXR expects, linear light with premultiplied alpha.
     *
     * Available in every build (tinyexr, which also reads EXR).
     *
     * @return The file's bytes, or empty on failure.
     */
    std::vector<uint8_t> encodeExr(const float* rgba, uint32_t width, uint32_t height, const ExrOptions& options = {});
}
