// SPDX-License-Identifier: Apache-2.0

#include "jpeg_blob.h"

#include <android/hardware_buffer.h>
#include <android/hardware_buffer_jni.h>
#include <jni.h>

namespace {

struct {
    jclass planeClass;
    jfieldID closeLock;
    jmethodID getHardwareBuffer;
    jmethodID closeHardwareBuffer;
    jmethodID getPlanes;
    jmethodID getBuffer;
    jmethodID planeConstructor;
} ids;

class ImageLock {
  public:
    ImageLock(JNIEnv* env, jobject lock) : env_(env), lock_(lock) {
        held_ = lock && env->MonitorEnter(lock) == JNI_OK;
    }

    ImageLock(const ImageLock&) = delete;
    ImageLock& operator=(const ImageLock&) = delete;

    ~ImageLock() {
        if (held_) env_->MonitorExit(lock_);
    }

    explicit operator bool() const { return held_; }

  private:
    JNIEnv* const env_;
    const jobject lock_;
    bool held_;
};

jobject makePlane(JNIEnv* env, jobject image, uint8_t* data, size_t length) {
    jobject buffer = env->NewDirectByteBuffer(data, length);
    if (!buffer) return nullptr;

    jobject plane = env->NewObject(ids.planeClass, ids.planeConstructor, image, 0, 0, buffer);
    env->DeleteLocalRef(buffer);
    return plane;
}

}  // namespace

extern "C" JNIEXPORT void JNICALL Java_com_android_camera_JpegUtil_nativeClassInit(JNIEnv* env,
                                                                                  jclass) {
    const jclass image = env->FindClass("android/media/ImageReader$SurfaceImage");
    if (!image) return;
    ids.closeLock = env->GetFieldID(image, "mCloseLock", "Ljava/lang/Object;");
    if (!ids.closeLock) return;
    ids.getHardwareBuffer =
            env->GetMethodID(image, "getHardwareBuffer", "()Landroid/hardware/HardwareBuffer;");
    if (!ids.getHardwareBuffer) return;
    ids.getPlanes = env->GetMethodID(image, "getPlanes", "()[Landroid/media/Image$Plane;");
    if (!ids.getPlanes) return;

    const jclass hardwareBuffer = env->FindClass("android/hardware/HardwareBuffer");
    if (!hardwareBuffer) return;
    ids.closeHardwareBuffer = env->GetMethodID(hardwareBuffer, "close", "()V");
    if (!ids.closeHardwareBuffer) return;

    const jclass plane = env->FindClass("android/media/ImageReader$SurfaceImage$SurfacePlane");
    if (!plane) return;
    ids.getBuffer = env->GetMethodID(plane, "getBuffer", "()Ljava/nio/ByteBuffer;");
    if (!ids.getBuffer) return;
    ids.planeConstructor = env->GetMethodID(
            plane, "<init>", "(Landroid/media/ImageReader$SurfaceImage;IILjava/nio/ByteBuffer;)V");
    if (!ids.planeConstructor) return;
    ids.planeClass = static_cast<jclass>(env->NewGlobalRef(plane));
}

extern "C" JNIEXPORT jobjectArray JNICALL Java_com_android_camera_JpegUtil_nativeGetPlanesExtra(
        JNIEnv* env, jclass, jobject image) {
    if (!image || !ids.planeClass) return nullptr;

    // Use SurfaceImage's close lock while borrowing the framework plane and its allocation.
    const ImageLock imageLock(env, env->GetObjectField(image, ids.closeLock));
    if (!imageLock) return nullptr;

    AHardwareBuffer_Desc desc{};
    jobject hardwareBuffer = env->CallObjectMethod(image, ids.getHardwareBuffer);
    if (env->ExceptionCheck() || !hardwareBuffer) return nullptr;
    AHardwareBuffer* nativeBuffer = AHardwareBuffer_fromHardwareBuffer(env, hardwareBuffer);
    if (nativeBuffer) AHardwareBuffer_describe(nativeBuffer, &desc);
    env->CallVoidMethod(hardwareBuffer, ids.closeHardwareBuffer);
    if (env->ExceptionCheck()) return nullptr;

    const bool rgba = desc.format == AHARDWAREBUFFER_FORMAT_R8G8B8A8_UNORM;
    if (!rgba && desc.format != AHARDWAREBUFFER_FORMAT_BLOB) return nullptr;
    const size_t capacity = xiaomi::camera::jpegCapacity(desc.width, desc.height, desc.stride, rgba);
    if (capacity < xiaomi::camera::kJpegFooterSize) return nullptr;

    // getPlanes records the CPU mapping on SurfaceImage. ImageReader releases it on close.
    const auto planes = static_cast<jobjectArray>(env->CallObjectMethod(image, ids.getPlanes));
    if (env->ExceptionCheck() || !planes || env->GetArrayLength(planes) != 1) return nullptr;
    jobject firstPlane = env->GetObjectArrayElement(planes, 0);
    if (!firstPlane) return nullptr;
    jobject buffer = env->CallObjectMethod(firstPlane, ids.getBuffer);
    if (env->ExceptionCheck() || !buffer) return nullptr;

    auto* data = static_cast<uint8_t*>(env->GetDirectBufferAddress(buffer));
    const jlong planeSize = env->GetDirectBufferCapacity(buffer);
    if (!data || planeSize <= 0) return nullptr;

    const auto sizes = xiaomi::camera::readJpegPlanes(data, capacity, static_cast<size_t>(planeSize));
    jobjectArray result = env->NewObjectArray(2, ids.planeClass, nullptr);
    if (!result) return nullptr;
    jobject jpeg = makePlane(env, image, data, sizes.jpegSize);
    if (!jpeg) return nullptr;
    env->SetObjectArrayElement(result, 0, jpeg);

    if (sizes.extraSize && !env->ExceptionCheck()) {
        jobject extra = makePlane(env, image, data + sizes.jpegSize, sizes.extraSize);
        if (!extra) return nullptr;
        env->SetObjectArrayElement(result, 1, extra);
    }
    return result;
}
