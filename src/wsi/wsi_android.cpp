#if defined(DXVK_WSI_ANDROID)

#include "wsi_platform.h"
#include "wsi_android.h"

#include "../util/util_error.h"

#include <android/native_window.h>
#include <vulkan/vulkan_android.h>

#include <mutex>

namespace dxvk::wsi {

  namespace {
    std::mutex s_windowMutex;
    ANativeWindow* s_encoderWindow = nullptr;

    ANativeWindow* acquireEncoderWindow() {
      std::lock_guard<std::mutex> lock(s_windowMutex);

      if (s_encoderWindow)
        ANativeWindow_acquire(s_encoderWindow);

      return s_encoderWindow;
    }
  }

  void setAndroidNativeWindow(ANativeWindow* window) {
    if (window)
      ANativeWindow_acquire(window);

    ANativeWindow* previous = nullptr;

    {
      std::lock_guard<std::mutex> lock(s_windowMutex);
      previous = s_encoderWindow;
      s_encoderWindow = window;
    }

    if (previous)
      ANativeWindow_release(previous);
  }

  class AndroidWsiDriver final : public WsiDriver {
  public:
    std::vector<const char*> getInstanceExtensions() override {
      return {
        VK_KHR_SURFACE_EXTENSION_NAME,
        VK_KHR_ANDROID_SURFACE_EXTENSION_NAME,
      };
    }

    HMONITOR getDefaultMonitor() override {
      return nullptr;
    }

    HMONITOR enumMonitors(uint32_t) override {
      return nullptr;
    }

    HMONITOR enumMonitors(const LUID*[], uint32_t, uint32_t) override {
      return nullptr;
    }

    bool getDisplayName(HMONITOR, WCHAR (&)[32]) override {
      return false;
    }

    bool getDesktopCoordinates(HMONITOR, RECT*) override {
      return false;
    }

    bool getDisplayMode(HMONITOR, uint32_t, WsiMode*) override {
      return false;
    }

    bool getCurrentDisplayMode(HMONITOR, WsiMode*) override {
      return false;
    }

    bool getDesktopDisplayMode(HMONITOR, WsiMode*) override {
      return false;
    }

    WsiEdidData getMonitorEdid(HMONITOR) override {
      return {};
    }

    void getWindowSize(HWND, uint32_t* width, uint32_t* height) override {
      ANativeWindow* window = acquireEncoderWindow();

      if (!window) {
        if (width) *width = 0;
        if (height) *height = 0;
        return;
      }

      if (width)
        *width = uint32_t(ANativeWindow_getWidth(window));

      if (height)
        *height = uint32_t(ANativeWindow_getHeight(window));

      ANativeWindow_release(window);
    }

    void resizeWindow(HWND, DxvkWindowState*, uint32_t, uint32_t) override {
      // The encoder controls the dimensions of its input surface.
    }

    void saveWindowState(HWND, DxvkWindowState*, bool) override {
    }

    void restoreWindowState(HWND, DxvkWindowState*, bool) override {
    }

    bool setWindowMode(HMONITOR, HWND, DxvkWindowState*, const WsiMode&) override {
      return false;
    }

    bool enterFullscreenMode(HMONITOR, HWND, DxvkWindowState*, bool) override {
      return true;
    }

    bool leaveFullscreenMode(HWND, DxvkWindowState*) override {
      return true;
    }

    bool restoreDisplayMode() override {
      return true;
    }

    HMONITOR getWindowMonitor(HWND) override {
      return nullptr;
    }

    bool isWindow(HWND) override {
      ANativeWindow* window = acquireEncoderWindow();
      if (!window)
        return false;

      ANativeWindow_release(window);
      return true;
    }

    bool isMinimized(HWND) override {
      return false;
    }

    bool isOccluded(HWND) override {
      return false;
    }

    void updateFullscreenWindow(HMONITOR, HWND, bool) override {
    }

    VkResult createSurface(
            HWND,
            PFN_vkGetInstanceProcAddr getInstanceProcAddr,
            VkInstance instance,
            VkSurfaceKHR* surface) override {
      if (!surface || !getInstanceProcAddr)
        return VK_ERROR_INITIALIZATION_FAILED;

      ANativeWindow* window = acquireEncoderWindow();
      if (!window)
        return VK_ERROR_SURFACE_LOST_KHR;

      auto createAndroidSurface =
        reinterpret_cast<PFN_vkCreateAndroidSurfaceKHR>(
          getInstanceProcAddr(instance, "vkCreateAndroidSurfaceKHR"));

      if (!createAndroidSurface) {
        ANativeWindow_release(window);
        return VK_ERROR_EXTENSION_NOT_PRESENT;
      }

      VkAndroidSurfaceCreateInfoKHR info = {
        VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR
      };
      info.window = window;

      VkResult result = createAndroidSurface(instance, &info, nullptr, surface);
      ANativeWindow_release(window);
      return result;
    }
  };

  static bool createAndroidWsiDriver(WsiDriver** driver) {
    try {
      *driver = new AndroidWsiDriver();
    } catch (...) {
      return false;
    }

    return true;
  }

  WsiBootstrap AndroidWSI = {
    "Android",
    createAndroidWsiDriver
  };

}

#endif
