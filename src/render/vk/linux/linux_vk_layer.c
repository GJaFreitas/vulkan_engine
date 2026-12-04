#define VK_USE_PLATFORM_XLIB_KHR
#include "vk_core.h"
#include "window_manager/linux_window_manager.h"

const char ** r_vk_os_required_instance_extensions(u32 *count_out)
{
	Assert(count_out != 0);
	static const char *extensions[] = {
		VK_KHR_SURFACE_EXTENSION_NAME,
		VK_KHR_XLIB_SURFACE_EXTENSION_NAME,
	};
	*count_out = ArrayCount(extensions);
	return extensions;
}

VkSurfaceKHR r_vk_os_create_surface(VkInstance instance, WM_Window handle)
{
	Assert(instance != VK_NULL_HANDLE);
	if(wm_window_match(handle, wm_window_zero())) { return VK_NULL_HANDLE; }

	VkXlibSurfaceCreateInfoKHR create_info = {0};
	create_info.sType  = VK_STRUCTURE_TYPE_XLIB_SURFACE_CREATE_INFO_KHR;
	create_info.dpy    = lnx_wm_display();
	create_info.window = lnx_wm_x11_window(handle);

	VkSurfaceKHR surface = VK_NULL_HANDLE;
	VkResult res = vkCreateXlibSurfaceKHR(instance, &create_info, 0, &surface);
	Assert(res == VK_SUCCESS);

	return surface;
}
