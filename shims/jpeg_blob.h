// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>

namespace xiaomi::camera {

constexpr size_t kJpegFooterSize = 8;
constexpr size_t kExtraFooterSize = 8;
constexpr uint16_t kJpegBlobId = 0x00ff;

inline size_t jpegCapacity(uint32_t width, uint32_t height, uint32_t stride, bool rgba) {
    constexpr uint32_t kMaxByteBufferSize = std::numeric_limits<int32_t>::max();
    if (!rgba) return height == 1 && width <= kMaxByteBufferSize ? width : 0;
    if (height == 0 || stride < width) return 0;

    // Android's RGBA-backed JPEG footer follows the last active pixel, not stride padding.
    const uint64_t pixels = uint64_t{stride} * (height - 1) + width;
    return pixels <= kMaxByteBufferSize / 4 ? pixels * 4 : 0;
}

struct JpegPlanes {
    size_t jpegSize;
    size_t extraSize;
};

inline JpegPlanes readJpegPlanes(const uint8_t* data, size_t capacity, size_t planeSize) {
    const size_t fallback = std::min(capacity, planeSize);
    if (capacity < kJpegFooterSize) return {fallback, 0};

    const uint8_t* footer = data + capacity - kJpegFooterSize;
    uint16_t id;
    uint32_t jpegSize;
    std::memcpy(&id, footer, sizeof(id));
    std::memcpy(&jpegSize, footer + 4, sizeof(jpegSize));
    if (id != kJpegBlobId || jpegSize == 0) return {fallback, 0};

    const size_t payloadCapacity = capacity - kJpegFooterSize;
    if (jpegSize > payloadCapacity || jpegSize > planeSize) {
        return {std::min(payloadCapacity, planeSize), 0};
    }

    uint32_t extraSize = 0;
    if (payloadCapacity - jpegSize >= kExtraFooterSize) {
        // Xiaomi stores the optional de-watermark image length before the JPEG footer.
        std::memcpy(&extraSize, footer - kExtraFooterSize, sizeof(extraSize));
        if (extraSize > payloadCapacity - jpegSize - kExtraFooterSize) extraSize = 0;
    }
    return {jpegSize, extraSize};
}

}  // namespace xiaomi::camera
