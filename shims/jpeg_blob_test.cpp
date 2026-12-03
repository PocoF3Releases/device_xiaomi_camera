// SPDX-License-Identifier: Apache-2.0

#include "jpeg_blob.h"

#include <array>

#include <gtest/gtest.h>

namespace xiaomi::camera {
namespace {

using Blob = std::array<uint8_t, 128>;

Blob jpegBlob(uint32_t jpegSize, uint32_t extraSize) {
    Blob data{};
    uint8_t* footer = data.data() + data.size() - kJpegFooterSize;
    std::memcpy(footer, &kJpegBlobId, sizeof(kJpegBlobId));
    std::memcpy(footer + 4, &jpegSize, sizeof(jpegSize));
    std::memcpy(footer - kExtraFooterSize, &extraSize, sizeof(extraSize));
    return data;
}

TEST(JpegBlob, UsesLastActivePixelForRgba) {
    EXPECT_EQ(jpegCapacity(16, 16, 20, true), 1264u);
    EXPECT_EQ(jpegCapacity(128, 1, 128, false), 128u);
    EXPECT_EQ(jpegCapacity(16, 16, 15, true), 0u);
    EXPECT_EQ(jpegCapacity(UINT32_MAX, UINT32_MAX, UINT32_MAX, true), 0u);
    EXPECT_EQ(jpegCapacity(UINT32_MAX, 1, UINT32_MAX, false), 0u);
}

TEST(JpegBlob, RetainsExtraDataBeyondFrameworkJpegView) {
    const Blob data = jpegBlob(80, 32);
    const JpegPlanes planes = readJpegPlanes(data.data(), data.size(), 80);
    EXPECT_EQ(planes.jpegSize, 80u);
    EXPECT_EQ(planes.extraSize, 32u);
}

TEST(JpegBlob, AcceptsStandardJpegAtPayloadBoundary) {
    const Blob data = jpegBlob(120, 0);
    const JpegPlanes planes = readJpegPlanes(data.data(), data.size(), 120);
    EXPECT_EQ(planes.jpegSize, 120u);
    EXPECT_EQ(planes.extraSize, 0u);
}

TEST(JpegBlob, IgnoresExtraDataOutsidePayload) {
    const Blob data = jpegBlob(80, 33);
    const JpegPlanes planes = readJpegPlanes(data.data(), data.size(), 80);
    EXPECT_EQ(planes.jpegSize, 80u);
    EXPECT_EQ(planes.extraSize, 0u);
}

TEST(JpegBlob, BoundsInconsistentJpegLength) {
    const Blob data = jpegBlob(121, 0);
    const JpegPlanes planes = readJpegPlanes(data.data(), data.size(), 128);
    EXPECT_EQ(planes.jpegSize, 120u);
    EXPECT_EQ(planes.extraSize, 0u);
}

TEST(JpegBlob, KeepsFrameworkLengthWhenFooterIsAbsent) {
    const Blob data{};
    const JpegPlanes planes = readJpegPlanes(data.data(), data.size(), 90);
    EXPECT_EQ(planes.jpegSize, 90u);
    EXPECT_EQ(planes.extraSize, 0u);
}

}  // namespace
}  // namespace xiaomi::camera
