// SPDX-License-Identifier: Apache-2.0

#define LOG_TAG "MiuiCameraSurface"

#include <android_runtime/android_view_Surface.h>
#include <gui/Surface.h>
#include <log/log.h>

namespace {

class CameraSurfaceListener final : public android::StubSurfaceListener {
  public:
    // The Alioth stock listener requests release notifications and handles
    // release, discard, and detach without maintaining buffer state.
    bool needsReleaseNotify() override { return true; }
};

}  // namespace

extern "C" __attribute__((visibility("default"))) ANativeWindow* miui_camera_connect_output_surface(
        JNIEnv* env, jobject surfaceObject) {
    if (!surfaceObject || !android::android_view_Surface_isInstanceOf(env, surfaceObject)) {
        return nullptr;
    }

    const auto surface = android::android_view_Surface_getSurface(env, surfaceObject);
    if (!surface) {
        return nullptr;
    }

    const auto listener = android::sp<CameraSurfaceListener>::make();
    const int status = surface->connect(NATIVE_WINDOW_API_CPU, listener,
                                        /*reportBufferRemoval=*/false,
                                        /*needsAcquiredNotify=*/false,
                                        /*needsDroppedNotify=*/false);
    // Stock callers can request the same window again. connect() can reject a
    // repeated producer connection while the borrowed window stays usable.
    ALOGW_IF(status != android::OK, "Camera output Surface connect returned %d", status);
    return surface.get();
}
