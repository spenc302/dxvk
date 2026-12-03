#pragma once

#if defined(DXVK_WSI_ANDROID)

#include <android/native_window.h>

namespace dxvk::wsi {

  // Installs the current MediaCodec input window. The WSI layer takes its
  // own reference, so the caller may release the reference returned by
  // ANativeWindow_fromSurface after this call.
  void setAndroidNativeWindow(ANativeWindow* window);

  // Stable C ABI exported by DXGI for the Android JNI bridge.
  extern "C" void dxvkSetAndroidNativeWindow(ANativeWindow* window);

}

#endif
