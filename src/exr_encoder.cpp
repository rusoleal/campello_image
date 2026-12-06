// encodeExr() (texture_encoder.hpp): tinyexr's writer, in every build. The
// implementation is compiled once, in image.cpp (which reads EXR).

#include <campello_image/texture_encoder.hpp>

#include "tinyexr.h"

#include <cstdlib>
#include <cstring>
#include <vector>

namespace systems::leal::campello_image
{

std::vector<uint8_t> encodeExr(const float* rgba, uint32_t width, uint32_t height, const ExrOptions& options)
{
    std::vector<uint8_t> out;
    if (!rgba || width == 0 || height == 0 || width > 0x7fffffffu / 4u || height > 0x7fffffffu / width) return out;

    // EXR stores channels by name, in alphabetical order: A, B, G, R.
    const size_t count = size_t(width) * height;
    std::vector<float> planes[4];
    for (auto& plane : planes) plane.resize(count);
    for (size_t i = 0; i < count; ++i) {
        planes[0][i] = rgba[i * 4 + 3];
        planes[1][i] = rgba[i * 4 + 2];
        planes[2][i] = rgba[i * 4 + 1];
        planes[3][i] = rgba[i * 4 + 0];
    }
    float* pointers[4] = {planes[0].data(), planes[1].data(), planes[2].data(), planes[3].data()};

    EXRImage image;
    InitEXRImage(&image);
    image.num_channels = 4;
    image.images = reinterpret_cast<unsigned char**>(pointers);
    image.width = int(width);
    image.height = int(height);

    EXRHeader header;
    InitEXRHeader(&header);
    header.num_channels = 4;
    EXRChannelInfo channels[4];
    const char* names[4] = {"A", "B", "G", "R"};
    int pixelTypes[4];
    int requested[4];
    for (int c = 0; c < 4; ++c) {
        std::memset(&channels[c], 0, sizeof channels[c]);
        std::strncpy(channels[c].name, names[c], sizeof channels[c].name - 1);
        pixelTypes[c] = TINYEXR_PIXELTYPE_FLOAT;  // what's given
        requested[c] = options.half ? TINYEXR_PIXELTYPE_HALF : TINYEXR_PIXELTYPE_FLOAT;  // what's stored
    }
    header.channels = channels;
    header.pixel_types = pixelTypes;
    header.requested_pixel_types = requested;
    header.line_order = 0;  // increasing y: rows top to bottom
    switch (options.compression) {
    case ExrCompression::none: header.compression_type = TINYEXR_COMPRESSIONTYPE_NONE; break;
    case ExrCompression::zip: header.compression_type = TINYEXR_COMPRESSIONTYPE_ZIP; break;
    case ExrCompression::piz: header.compression_type = TINYEXR_COMPRESSIONTYPE_PIZ; break;
    }

    unsigned char* memory = nullptr;
    const char* error = nullptr;
    const size_t size = SaveEXRImageToMemory(&image, &header, &memory, &error);
    if (size > 0 && memory) out.assign(memory, memory + size);
    std::free(memory);
    if (error) FreeEXRErrorMessage(error);
    return out;
}

}
