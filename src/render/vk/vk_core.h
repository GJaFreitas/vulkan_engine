#ifndef VK_CORE_H
#define VK_CORE_H

#define VK_USE_PLATFORM_XLIB_KHR
#include <vulkan/vulkan.h>
#include "base_core.h"
#include "base_types.h"
#include "window_manager.h"

// Platform hooks implemented per-OS (vk/linux/linux_vk_layer.c, vk/win/win_vk_layer.c)
const char  **r_vk_os_required_instance_extensions(u32 *count_out);
VkSurfaceKHR  r_vk_os_create_surface(VkInstance instance, WM_Window handle);
#endif // !VK_CORE_H
