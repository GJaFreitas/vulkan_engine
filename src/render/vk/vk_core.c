#define VK_USE_PLATFORM_XLIB_KHR
#define VOLK_IMPLEMENTATION
#include "volk.h"
#include "base_arena.h"
#include "base_file.h"
#include "base_math.h"
#include <vulkan/vulkan_core.h>
#include "vma/vma_wrapper.h"
#include "vk_core.h"
#include "gpu_types.h"
#include "render_core.h"

#include <stdio.h>

R_VK_State r_vk_state = {0};

////////////////////////////////
//~ Internal Helpers

#if BUILD_DEBUG
static VKAPI_ATTR VkBool32 VKAPI_CALL
r_vk_debug_callback(
	VkDebugUtilsMessageSeverityFlagBitsEXT      severity,
	VkDebugUtilsMessageTypeFlagsEXT             type,
	const VkDebugUtilsMessengerCallbackDataEXT *data,
	void                                       *user_data)
{
	(void)type;
	(void)user_data;

	if(severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT)
	{
		fprintf(stderr, "[Vulkan] %d - %s: %s\n", data->messageIdNumber, data->pMessageIdName, data->pMessage);
	}
	Assert((severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) == 0);
	return VK_FALSE;
}
#endif

R_Handle r_handle_zero(void)              { R_Handle h = {0}; return h; }
bool     r_handle_match(R_Handle a, R_Handle b) { return a.u64[0] == b.u64[0]; }

internal VkImageAspectFlags
r_vk_aspect_from_format(VkFormat format)
{
	switch(format)
	{
		case VK_FORMAT_D16_UNORM:
		case VK_FORMAT_X8_D24_UNORM_PACK32:
		case VK_FORMAT_D32_SFLOAT:
			return VK_IMAGE_ASPECT_DEPTH_BIT;
		case VK_FORMAT_S8_UINT:
			return VK_IMAGE_ASPECT_STENCIL_BIT;
		case VK_FORMAT_D16_UNORM_S8_UINT:
		case VK_FORMAT_D24_UNORM_S8_UINT:
		case VK_FORMAT_D32_SFLOAT_S8_UINT:
			return VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
		default:
			return VK_IMAGE_ASPECT_COLOR_BIT;
	}
}

internal VkSurfaceFormatKHR
r_vk_choose_surface_format(VkSurfaceFormatKHR *formats, u32 count)
{
	for(u32 i = 0; i < count; i += 1)
	{
		if(formats[i].format == VK_FORMAT_B8G8R8A8_SRGB &&
		   formats[i].colorSpace == VK_COLORSPACE_SRGB_NONLINEAR_KHR)
		{
			return formats[i];
		}
	}
	return formats[0];
}

internal VkPresentModeKHR
r_vk_choose_present_mode(VkPresentModeKHR *modes, u32 count)
{
	for(u32 i = 0; i < count; i += 1)
	{
		if(modes[i] == VK_PRESENT_MODE_MAILBOX_KHR)
		{
			return modes[i];
		}
	}
	return VK_PRESENT_MODE_FIFO_KHR;
}

////////////////////////////////
//~ QOL Buffers, Images, Transitions, Single-Time Commands

void
r_vk_buffer_create(const R_VK_BufferInfo *info, R_VK_Buffer *out_buffer)
{
	Assert(info != 0 && out_buffer != 0 && info->size > 0);
	MemoryZeroStruct(out_buffer);

	VkBufferCreateInfo buf_info = {
		.sType       = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
		.size        = info->size,
		.usage       = info->usage | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
		.sharingMode = VK_SHARING_MODE_EXCLUSIVE,
	};

	VkResult res = vma_create_buffer(
		r_vk_state.vma_allocator,
		&buf_info,
		&out_buffer->handle,
		&out_buffer->allocation,
		info->cpu_accessible,
		&out_buffer->mapped
	);
	Assert(res == VK_SUCCESS);

	out_buffer->capacity = info->size;

	VkBufferDeviceAddressInfo bda_info = {
		.sType  = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
		.buffer = out_buffer->handle,
	};
	out_buffer->device_address = vkGetBufferDeviceAddress(r_vk_state.device, &bda_info);
}

void
r_vk_buffer_destroy(R_VK_Buffer *buffer)
{
	if(buffer != 0 && buffer->handle != VK_NULL_HANDLE)
	{
		vma_destroy_buffer(r_vk_state.vma_allocator, buffer->handle, buffer->allocation);
		MemoryZeroStruct(buffer);
	}
}

void
r_vk_image_create(const R_VK_ImageInfo *info, R_VK_Image *out_image)
{
	Assert(info != 0 && out_image != 0);
	Assert(info->extent.width > 0 && info->extent.height > 0);
	MemoryZeroStruct(out_image);

	u32 mip_levels            = (info->mip_levels > 0)   ? info->mip_levels   : 1;
	u32 array_layers          = (info->array_layers > 0) ? info->array_layers : 1;
	u32 depth                 = (info->extent.depth > 0) ? info->extent.depth : 1;
	VkImageViewType view_type = (info->view_type != 0)   ? info->view_type    : VK_IMAGE_VIEW_TYPE_2D;
	VkImageAspectFlags aspect = (info->aspect != 0)      ? info->aspect       : r_vk_aspect_from_format(info->format);

	VkImageCreateInfo img_info = {
		.sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
		.imageType     = (depth > 1) ? VK_IMAGE_TYPE_3D : VK_IMAGE_TYPE_2D,
		.format        = info->format,
		.extent        = { info->extent.width, info->extent.height, depth },
		.mipLevels     = mip_levels,
		.arrayLayers   = array_layers,
		.samples       = VK_SAMPLE_COUNT_1_BIT,
		.tiling        = VK_IMAGE_TILING_OPTIMAL,
		.usage         = info->usage,
		.sharingMode   = VK_SHARING_MODE_EXCLUSIVE,
		.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
	};

	VkResult res = vma_create_image(r_vk_state.vma_allocator, &img_info, &out_image->handle, &out_image->allocation);
	Assert(res == VK_SUCCESS);

	VkImageViewCreateInfo view_info = {
		.sType    = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
		.image    = out_image->handle,
		.viewType = view_type,
		.format   = info->format,
		.subresourceRange = {
			.aspectMask     = aspect,
			.baseMipLevel   = 0,
			.levelCount     = mip_levels,
			.baseArrayLayer = 0,
			.layerCount     = array_layers,
		},
	};

	res = vkCreateImageView(r_vk_state.device, &view_info, 0, &out_image->view);
	Assert(res == VK_SUCCESS);

	out_image->format       = info->format;
	out_image->extent       = img_info.extent;
	out_image->mip_levels   = mip_levels;
	out_image->array_layers = array_layers;
}

void
r_vk_image_destroy(R_VK_Image *image)
{
	if(image != 0 && image->handle != VK_NULL_HANDLE)
	{
		if(image->view != VK_NULL_HANDLE)
		{
			vkDestroyImageView(r_vk_state.device, image->view, 0);
		}
		vma_destroy_image(r_vk_state.vma_allocator, image->handle, image->allocation);
		MemoryZeroStruct(image);
	}
}

void
r_vk_cmd_transition_image(VkCommandBuffer cmd, const R_VK_ImageTransition *info)
{
	Assert(cmd != VK_NULL_HANDLE && info != 0 && info->image != VK_NULL_HANDLE);

	VkImageSubresourceRange subresource = {
		.aspectMask     = info->aspect,
		.baseMipLevel   = 0,
		.levelCount     = VK_REMAINING_MIP_LEVELS,
		.baseArrayLayer = 0,
		.layerCount     = VK_REMAINING_ARRAY_LAYERS,
	};

	if(info->range != 0)
	{
		subresource.baseMipLevel   = info->range->base_mip_level;
		subresource.levelCount     = info->range->level_count;
		subresource.baseArrayLayer = info->range->base_array_layer;
		subresource.layerCount     = info->range->layer_count;
	}

	VkImageMemoryBarrier2 barrier = {
		.sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
		.srcStageMask        = info->src_stage,
		.srcAccessMask       = info->src_access,
		.dstStageMask        = info->dst_stage,
		.dstAccessMask       = info->dst_access,
		.oldLayout           = info->old_layout,
		.newLayout           = info->new_layout,
		.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.image               = info->image,
		.subresourceRange    = subresource,
	};

	VkDependencyInfo dep_info = {
		.sType                   = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
		.imageMemoryBarrierCount = 1,
		.pImageMemoryBarriers    = &barrier,
	};

	vkCmdPipelineBarrier2(cmd, &dep_info);
}

VkCommandBuffer
r_vk_cmd_begin_single(void)
{
	VkCommandBufferAllocateInfo alloc_info = {
		.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
		.commandPool        = r_vk_state.single_time_pool,
		.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
		.commandBufferCount = 1,
	};

	VkCommandBuffer cmd = VK_NULL_HANDLE;
	VkResult res = vkAllocateCommandBuffers(r_vk_state.device, &alloc_info, &cmd);
	Assert(res == VK_SUCCESS);

	VkCommandBufferBeginInfo begin_info = {
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
		.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
	};
	res = vkBeginCommandBuffer(cmd, &begin_info);
	Assert(res == VK_SUCCESS);

	return cmd;
}

void
r_vk_cmd_end_single(VkCommandBuffer cmd)
{
	Assert(cmd != VK_NULL_HANDLE);

	VkResult res = vkEndCommandBuffer(cmd);
	Assert(res == VK_SUCCESS);

	VkCommandBufferSubmitInfo cmd_info = {
		.sType         = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
		.commandBuffer = cmd,
	};

	VkSubmitInfo2 submit_info = {
		.sType                  = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
		.commandBufferInfoCount = 1,
		.pCommandBufferInfos    = &cmd_info,
	};

	VkFenceCreateInfo fence_info = { .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
	VkFence fence = VK_NULL_HANDLE;
	res = vkCreateFence(r_vk_state.device, &fence_info, 0, &fence);
	Assert(res == VK_SUCCESS);

	res = vkQueueSubmit2(r_vk_state.graphics_queue, 1, &submit_info, fence);
	Assert(res == VK_SUCCESS);

	res = vkWaitForFences(r_vk_state.device, 1, &fence, VK_TRUE, UINT64_MAX);
	Assert(res == VK_SUCCESS);

	vkDestroyFence(r_vk_state.device, fence, 0);
	vkFreeCommandBuffers(r_vk_state.device, r_vk_state.single_time_pool, 1, &cmd);
}

////////////////////////////////
//~ Initialization Chain

internal void
r_vk_create_instance(void)
{
	u32 os_ext_count = 0;
	const char **os_exts = r_vk_os_required_instance_extensions(&os_ext_count);

	const char *extensions[8] = {0};
	u32 extension_count = 0;
	for(u32 i = 0; i < os_ext_count; i += 1)
	{
		extensions[extension_count++] = os_exts[i];
	}

	const char *layers[1] = {0};
	u32 layer_count = 0;

#if BUILD_DEBUG
	extensions[extension_count++] = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
	layers[layer_count++]         = "VK_LAYER_KHRONOS_validation";

	VkDebugUtilsMessengerCreateInfoEXT debug_info = {
		.sType           = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
		.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
		                   VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
		.messageType     = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
		                   VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
		                   VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
		.pfnUserCallback = r_vk_debug_callback,
	};
#endif

	VkApplicationInfo app_info = {
		.sType              = VK_STRUCTURE_TYPE_APPLICATION_INFO,
		.pApplicationName   = "Engine",
		.applicationVersion = VK_MAKE_VERSION(1, 0, 0),
		.pEngineName        = "Engine",
		.engineVersion      = VK_MAKE_VERSION(1, 0, 0),
		.apiVersion         = VK_API_VERSION_1_3,
	};

	VkInstanceCreateInfo inst_info = {
		.sType                   = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
#if BUILD_DEBUG
		.pNext                   = &debug_info,
#endif
		.pApplicationInfo        = &app_info,
		.enabledLayerCount       = layer_count,
		.ppEnabledLayerNames     = layers,
		.enabledExtensionCount   = extension_count,
		.ppEnabledExtensionNames = extensions,
	};

	VkResult res = vkCreateInstance(&inst_info, 0, &r_vk_state.instance);
	Assert(res == VK_SUCCESS);
	volkLoadInstance(r_vk_state.instance);

#if BUILD_DEBUG
	res = vkCreateDebugUtilsMessengerEXT(r_vk_state.instance, &debug_info, 0, &r_vk_state.debug_messenger);
	Assert(res == VK_SUCCESS);
#endif
}

internal void
r_vk_create_device(void)
{
	Temp scratch = scratch_begin(0, 0);

	// 1. Pick physical device (prefer discrete GPU, require Vulkan 1.3 + graphics/compute/transfer queue)
	u32 device_count = 0;
	vkEnumeratePhysicalDevices(r_vk_state.instance, &device_count, 0);
	Assert(device_count > 0);

	VkPhysicalDevice *devices = push_array(scratch.arena, VkPhysicalDevice, device_count);
	vkEnumeratePhysicalDevices(r_vk_state.instance, &device_count, devices);

	VkPhysicalDevice best_device = VK_NULL_HANDLE;
	u32 best_queue_family = UINT32_MAX;
	i32 best_score = -1;

	for(u32 i = 0; i < device_count; i += 1)
	{
		VkPhysicalDevice dev = devices[i];

		VkPhysicalDeviceProperties props = {0};
		vkGetPhysicalDeviceProperties(dev, &props);
		if(props.apiVersion < VK_API_VERSION_1_3)
		{
			continue;
		}

		u32 queue_count = 0;
		vkGetPhysicalDeviceQueueFamilyProperties(dev, &queue_count, 0);
		VkQueueFamilyProperties *queues = push_array(scratch.arena, VkQueueFamilyProperties, queue_count);
		vkGetPhysicalDeviceQueueFamilyProperties(dev, &queue_count, queues);

		u32 chosen_family = UINT32_MAX;
		for(u32 q = 0; q < queue_count; q += 1)
		{
			VkQueueFlags required = VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT;
			if((queues[q].queueFlags & required) == required)
			{
				chosen_family = q;
				break;
			}
		}
		if(chosen_family == UINT32_MAX)
		{
			continue;
		}

		i32 score = (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)   ? 100 :
		            (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU) ? 50  : 1;

		if(score > best_score)
		{
			best_score        = score;
			best_device       = dev;
			best_queue_family = chosen_family;
		}
	}

	Assert(best_device != VK_NULL_HANDLE);
	r_vk_state.physical_device       = best_device;
	r_vk_state.graphics_queue_family = best_queue_family;

	// 2. Verify required Vulkan 1.1 - 1.3 features
	VkPhysicalDeviceVulkan13Features supported_13 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
	VkPhysicalDeviceVulkan12Features supported_12 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, .pNext = &supported_13 };
	VkPhysicalDeviceVulkan11Features supported_11 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES, .pNext = &supported_12 };
	VkPhysicalDeviceFeatures2        supported    = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,        .pNext = &supported_11 };
	vkGetPhysicalDeviceFeatures2(r_vk_state.physical_device, &supported);

	Assert(supported_13.dynamicRendering);
	Assert(supported_13.synchronization2);
	Assert(supported_12.timelineSemaphore);
	Assert(supported_12.bufferDeviceAddress);
	Assert(supported_12.descriptorIndexing);
	Assert(supported_11.shaderDrawParameters);
	Assert(supported.features.depthClamp);

	// 3. Enable features
	VkPhysicalDeviceVulkan13Features features_13 = {
		.sType                         = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
		.synchronization2              = VK_TRUE,
		.dynamicRendering              = VK_TRUE,
		.shaderDemoteToHelperInvocation = supported_13.shaderDemoteToHelperInvocation,
	};
	VkPhysicalDeviceVulkan12Features features_12 = {
		.sType                                        = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
		.pNext                                        = &features_13,
		.drawIndirectCount                            = VK_TRUE,
		.timelineSemaphore                            = VK_TRUE,
		.bufferDeviceAddress                          = VK_TRUE,
		.descriptorIndexing                           = VK_TRUE,
		.descriptorBindingPartiallyBound              = VK_TRUE,
		.descriptorBindingSampledImageUpdateAfterBind = VK_TRUE,
		.shaderSampledImageArrayNonUniformIndexing    = VK_TRUE,
		.runtimeDescriptorArray                       = VK_TRUE,
		.scalarBlockLayout                            = VK_TRUE,
	};
	VkPhysicalDeviceVulkan11Features features_11 = {
		.sType                = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES,
		.pNext                = &features_12,
		.shaderDrawParameters = VK_TRUE,
	};
	VkPhysicalDeviceFeatures2 features = {
		.sType    = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
		.pNext    = &features_11,
		.features = {
			.multiDrawIndirect = VK_TRUE,
			.depthClamp = VK_TRUE,
		},
	};

	f32 queue_priority = 1.0f;
	VkDeviceQueueCreateInfo queue_info = {
		.sType            = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
		.queueFamilyIndex = r_vk_state.graphics_queue_family,
		.queueCount       = 1,
		.pQueuePriorities = &queue_priority,
	};

	const char *device_extensions[] = {
		VK_KHR_SWAPCHAIN_EXTENSION_NAME,
	};

	VkDeviceCreateInfo dev_info = {
		.sType                   = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
		.pNext                   = &features,
		.queueCreateInfoCount    = 1,
		.pQueueCreateInfos       = &queue_info,
		.enabledExtensionCount   = ArrayCount(device_extensions),
		.ppEnabledExtensionNames = device_extensions,
	};

	VkResult res = vkCreateDevice(r_vk_state.physical_device, &dev_info, 0, &r_vk_state.device);
	Assert(res == VK_SUCCESS);
	volkLoadDevice(r_vk_state.device);

	vkGetDeviceQueue(r_vk_state.device, r_vk_state.graphics_queue_family, 0, &r_vk_state.graphics_queue);

	scratch_end(scratch);
}

internal void
r_vk_create_bindless_heap(void)
{
	VkDescriptorSetLayoutBinding bindings[2] = {
		{
			.binding         = 0,
			.descriptorType  = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
			.descriptorCount = R_VK_MAX_BINDLESS_TEXTURES,
			.stageFlags      = VK_SHADER_STAGE_ALL,
		},
		{
			.binding         = 1,
			.descriptorType  = VK_DESCRIPTOR_TYPE_SAMPLER,
			.descriptorCount = R_VK_MAX_BINDLESS_SAMPLERS,
			.stageFlags      = VK_SHADER_STAGE_ALL,
		},
	};

	VkDescriptorBindingFlags bindless_flags =
		VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT |
		VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT;

	VkDescriptorBindingFlags binding_flags[2] = { bindless_flags, bindless_flags };

	VkDescriptorSetLayoutBindingFlagsCreateInfo flags_info = {
		.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO,
		.bindingCount  = ArrayCount(binding_flags),
		.pBindingFlags = binding_flags,
	};

	VkDescriptorSetLayoutCreateInfo layout_info = {
		.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
		.pNext        = &flags_info,
		.flags        = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT,
		.bindingCount = ArrayCount(bindings),
		.pBindings    = bindings,
	};
	VkResult res = vkCreateDescriptorSetLayout(r_vk_state.device, &layout_info, 0, &r_vk_state.bindless_set_layout);
	Assert(res == VK_SUCCESS);

	VkDescriptorPoolSize pool_sizes[2] = {
		{ .type = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, .descriptorCount = R_VK_MAX_BINDLESS_TEXTURES },
		{ .type = VK_DESCRIPTOR_TYPE_SAMPLER,       .descriptorCount = R_VK_MAX_BINDLESS_SAMPLERS },
	};

	VkDescriptorPoolCreateInfo pool_info = {
		.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
		.flags         = VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT,
		.maxSets       = 1,
		.poolSizeCount = ArrayCount(pool_sizes),
		.pPoolSizes    = pool_sizes,
	};
	res = vkCreateDescriptorPool(r_vk_state.device, &pool_info, 0, &r_vk_state.descriptor_pool);
	Assert(res == VK_SUCCESS);

	VkDescriptorSetAllocateInfo alloc_info = {
		.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
		.descriptorPool     = r_vk_state.descriptor_pool,
		.descriptorSetCount = 1,
		.pSetLayouts        = &r_vk_state.bindless_set_layout,
	};
	res = vkAllocateDescriptorSets(r_vk_state.device, &alloc_info, &r_vk_state.bindless_set);
	Assert(res == VK_SUCCESS);

	VkPushConstantRange push_range = {
		.stageFlags = VK_SHADER_STAGE_ALL,
		.offset     = 0,
		.size       = 128,
	};

	VkPipelineLayoutCreateInfo pipe_layout_info = {
		.sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
		.setLayoutCount         = 1,
		.pSetLayouts            = &r_vk_state.bindless_set_layout,
		.pushConstantRangeCount = 1,
		.pPushConstantRanges    = &push_range,
	};
	res = vkCreatePipelineLayout(r_vk_state.device, &pipe_layout_info, 0, &r_vk_state.global_pipeline_layout);
	Assert(res == VK_SUCCESS);

	// Global samplers (LinearRepeat, LinearClamp, NearestClamp)
	VkSamplerCreateInfo sampler_infos[R_VK_GlobalSampler_Count] = {
		[R_VK_GlobalSampler_LinearRepeat] = {
			.sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
			.magFilter    = VK_FILTER_LINEAR,
			.minFilter    = VK_FILTER_LINEAR,
			.mipmapMode   = VK_SAMPLER_MIPMAP_MODE_LINEAR,
			.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT,
			.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT,
			.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT,
			.compareOp    = VK_COMPARE_OP_ALWAYS,
			.maxLod       = VK_LOD_CLAMP_NONE,
		},
		[R_VK_GlobalSampler_LinearClamp] = {
			.sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
			.magFilter    = VK_FILTER_LINEAR,
			.minFilter    = VK_FILTER_LINEAR,
			.mipmapMode   = VK_SAMPLER_MIPMAP_MODE_NEAREST,
			.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
			.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
			.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
			.compareOp    = VK_COMPARE_OP_ALWAYS,
		},
		[R_VK_GlobalSampler_NearestClamp] = {
			.sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
			.magFilter    = VK_FILTER_NEAREST,
			.minFilter    = VK_FILTER_NEAREST,
			.mipmapMode   = VK_SAMPLER_MIPMAP_MODE_NEAREST,
			.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
			.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
			.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
			.compareOp    = VK_COMPARE_OP_ALWAYS,
		},
	};

	VkDescriptorImageInfo img_infos[R_VK_GlobalSampler_Count] = {0};
	VkWriteDescriptorSet  writes[R_VK_GlobalSampler_Count]    = {0};

	for(u32 i = 0; i < R_VK_GlobalSampler_Count; i += 1)
	{
		res = vkCreateSampler(r_vk_state.device, &sampler_infos[i], 0, &r_vk_state.global_samplers[i]);
		Assert(res == VK_SUCCESS);

		img_infos[i].sampler = r_vk_state.global_samplers[i];
		writes[i] = (VkWriteDescriptorSet){
			.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
			.dstSet          = r_vk_state.bindless_set,
			.dstBinding      = 1,
			.dstArrayElement = i,
			.descriptorCount = 1,
			.descriptorType  = VK_DESCRIPTOR_TYPE_SAMPLER,
			.pImageInfo      = &img_infos[i],
		};
	}

	vkUpdateDescriptorSets(r_vk_state.device, R_VK_GlobalSampler_Count, writes, 0, 0);
	r_vk_state.next_free_texture_index = 0;
}

internal void
r_vk_create_frame_resources(void)
{
	VkSemaphoreTypeCreateInfo sem_type_info = {
		.sType         = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO,
		.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE,
		.initialValue  = R_VK_MAX_FRAMES_IN_FLIGHT,
	};

	VkSemaphoreCreateInfo timeline_sem_info = {
		.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
		.pNext = &sem_type_info,
	};

	VkResult res = vkCreateSemaphore(r_vk_state.device, &timeline_sem_info, 0, &r_vk_state.timeline_semaphore);
	Assert(res == VK_SUCCESS);

	VkCommandPoolCreateInfo single_pool_info = {
		.sType            = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
		.flags            = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT,
		.queueFamilyIndex = r_vk_state.graphics_queue_family,
	};
	res = vkCreateCommandPool(r_vk_state.device, &single_pool_info, 0, &r_vk_state.single_time_pool);
	Assert(res == VK_SUCCESS);

	for(u32 i = 0; i < R_VK_MAX_FRAMES_IN_FLIGHT; i += 1)
	{
		R_VK_FrameResources *frame = &r_vk_state.frames[i];

		VkSemaphoreCreateInfo sem_info = { .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
		res = vkCreateSemaphore(r_vk_state.device, &sem_info, 0, &frame->image_acquired_semaphore);
		Assert(res == VK_SUCCESS);

		VkCommandPoolCreateInfo pool_info = {
			.sType            = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
			.queueFamilyIndex = r_vk_state.graphics_queue_family,
		};
		res = vkCreateCommandPool(r_vk_state.device, &pool_info, 0, &frame->cmd_pool);
		Assert(res == VK_SUCCESS);

		VkCommandBufferAllocateInfo cmd_alloc_info = {
			.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
			.commandPool        = frame->cmd_pool,
			.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
			.commandBufferCount = 1,
		};
		res = vkAllocateCommandBuffers(r_vk_state.device, &cmd_alloc_info, &frame->cmd_buf);
		Assert(res == VK_SUCCESS);

		r_vk_buffer_create(&(R_VK_BufferInfo){
			.size           = R_VK_FRAME_UPLOAD_SIZE,
			.usage          = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
			                  VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT |
			                  VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT |
			                  VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
			.cpu_accessible = true,
		}, &frame->upload_buffer);
		Assert(frame->upload_buffer.mapped != 0);
		frame->upload_offset = 0;
	}

	r_vk_state.frame_index       = 0;
	r_vk_state.next_signal_value = R_VK_MAX_FRAMES_IN_FLIGHT + 1;
}

static inline R_VK_FrameResources *
r_vk_current_frame(void)
{
	return &r_vk_state.frames[r_vk_state.frame_index % R_VK_MAX_FRAMES_IN_FLIGHT];
}

R_VK_UploadAlloc
r_vk_frame_upload_alloc(u64 size)
{
	Assert(size > 0);

	R_VK_FrameResources *frame = r_vk_current_frame();
	u64 aligned_offset = AlignPow2(frame->upload_offset, 16);
	Assert(aligned_offset + size <= frame->upload_buffer.capacity);

	frame->upload_offset = aligned_offset + size;

	R_VK_UploadAlloc out = {
		.cpu      = (u8 *)frame->upload_buffer.mapped + aligned_offset,
		.gpu_addr = frame->upload_buffer.device_address + aligned_offset,
		.offset   = aligned_offset,
	};
	return out;
}

void
r_begin_frame(void)
{
	R_VK_FrameResources *frame = r_vk_current_frame();

	u64 wait_value = r_vk_state.next_signal_value - R_VK_MAX_FRAMES_IN_FLIGHT;
	VkSemaphoreWaitInfo wait_info = {
		.sType          = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO,
		.semaphoreCount = 1,
		.pSemaphores    = &r_vk_state.timeline_semaphore,
		.pValues        = &wait_value,
	};
	VkResult res = vkWaitSemaphores(r_vk_state.device, &wait_info, UINT64_MAX);
	Assert(res == VK_SUCCESS);

	res = vkResetCommandPool(r_vk_state.device, frame->cmd_pool, 0);
	Assert(res == VK_SUCCESS);

	frame->upload_offset            = 0;
	r_vk_state.submitted_this_frame = false;
}

void
r_end_frame(void)
{
	if(r_vk_state.submitted_this_frame)
	{
		r_vk_state.frame_index       += 1;
		r_vk_state.next_signal_value += 1;
	}
}

void
r_window_begin_frame(WM_Window window, R_Handle window_equip)
{
	R_VK_Window *win = (R_VK_Window *)window_equip.u64[0];
	Assert(win != 0);
	win->frame_active = false;

	// 1. Check for window resize or dirty swapchain
	Rng2F32 client_rect = wm_client_rect_from_window(window);
	u32 width  = (u32)(client_rect.x1 - client_rect.x0);
	u32 height = (u32)(client_rect.y1 - client_rect.y0);

	if(width == 0 || height == 0)
	{
		return;
	}

	if(win->swapchain_dirty || width != win->extent.width || height != win->extent.height)
	{
		r_vk_window_recreate_swapchain(win, width, height);
	}

	// 2. Acquire next swapchain image
	R_VK_FrameResources *frame = r_vk_current_frame();
	VkResult res = vkAcquireNextImageKHR(
		r_vk_state.device,
		win->swapchain,
		UINT64_MAX,
		frame->image_acquired_semaphore,
		VK_NULL_HANDLE,
		&win->current_image_index
	);

	if(res == VK_ERROR_OUT_OF_DATE_KHR)
	{
		win->swapchain_dirty = true;
		return;
	}
	Assert(res == VK_SUCCESS || res == VK_SUBOPTIMAL_KHR);
	if(res == VK_SUBOPTIMAL_KHR)
	{
		win->swapchain_dirty = true;
	}

	// 3. Begin recording command buffer
	VkCommandBufferBeginInfo begin_info = {
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
		.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
	};
	res = vkBeginCommandBuffer(frame->cmd_buf, &begin_info);
	Assert(res == VK_SUCCESS);

	// 4. Transition swapchain image UNDEFINED -> COLOR_ATTACHMENT_OPTIMAL
	r_vk_cmd_transition_image(frame->cmd_buf, &(R_VK_ImageTransition){
		.image      = win->images[win->current_image_index],
		.old_layout = VK_IMAGE_LAYOUT_UNDEFINED,
		.new_layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		.src_stage  = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		.src_access = 0,
		.dst_stage  = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		.dst_access = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
		.aspect     = VK_IMAGE_ASPECT_COLOR_BIT,
	});

	win->frame_active = true;
}

void
r_window_end_frame(WM_Window window, R_Handle window_equip)
{
	R_VK_Window *win = (R_VK_Window *)window_equip.u64[0];
	if(win == 0 || !win->frame_active)
	{
		return;
	}

	R_VK_FrameResources *frame = r_vk_current_frame();
	u32 img_idx = win->current_image_index;

	// 1. Transition swapchain image COLOR_ATTACHMENT_OPTIMAL -> PRESENT_SRC_KHR
	r_vk_cmd_transition_image(frame->cmd_buf, &(R_VK_ImageTransition){
		.image      = win->images[img_idx],
		.old_layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		.new_layout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
		.src_stage  = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		.src_access = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
		.dst_stage  = VK_PIPELINE_STAGE_2_NONE,
		.dst_access = 0,
		.aspect     = VK_IMAGE_ASPECT_COLOR_BIT,
	});

	VkResult res = vkEndCommandBuffer(frame->cmd_buf);
	Assert(res == VK_SUCCESS);

	// 2. Submit command buffer (waits on image_acquired, signals render_complete + timeline_semaphore)
	VkSemaphoreSubmitInfo wait_sem = {
		.sType     = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
		.semaphore = frame->image_acquired_semaphore,
		.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
	};

	VkSemaphoreSubmitInfo signal_sems[2] = {
		{
			.sType     = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
			.semaphore = win->render_complete_semaphores[img_idx],
			.stageMask = VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT,
		},
		{
			.sType     = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
			.semaphore = r_vk_state.timeline_semaphore,
			.value     = r_vk_state.next_signal_value,
			.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
		},
	};

	VkCommandBufferSubmitInfo cmd_info = {
		.sType         = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
		.commandBuffer = frame->cmd_buf,
	};

	VkSubmitInfo2 submit_info = {
		.sType                    = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
		.waitSemaphoreInfoCount   = 1,
		.pWaitSemaphoreInfos      = &wait_sem,
		.commandBufferInfoCount   = 1,
		.pCommandBufferInfos      = &cmd_info,
		.signalSemaphoreInfoCount = ArrayCount(signal_sems),
		.pSignalSemaphoreInfos    = signal_sems,
	};

	res = vkQueueSubmit2(r_vk_state.graphics_queue, 1, &submit_info, VK_NULL_HANDLE);
	Assert(res == VK_SUCCESS);
	r_vk_state.submitted_this_frame = true;
	if (wm_window_require_first_paint(window)) {
		wm_window_first_paint(window);
	}

	// 3. Present swapchain image
	VkPresentInfoKHR present_info = {
		.sType              = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
		.waitSemaphoreCount = 1,
		.pWaitSemaphores    = &win->render_complete_semaphores[img_idx],
		.swapchainCount     = 1,
		.pSwapchains        = &win->swapchain,
		.pImageIndices      = &img_idx,
	};

	res = vkQueuePresentKHR(r_vk_state.graphics_queue, &present_info);
	if(res == VK_ERROR_OUT_OF_DATE_KHR || res == VK_SUBOPTIMAL_KHR)
	{
		win->swapchain_dirty = true;
	}
	else
	{
		Assert(res == VK_SUCCESS);
	}

	win->frame_active = false;
}

void
r_window_submit(WM_Window window, R_Handle window_equip, R_PassList *passes)
{
	R_VK_Window *win = (R_VK_Window *)window_equip.u64[0];
	if(win == 0 || !win->frame_active) {
		return;
	}

	R_VK_FrameResources *frame = r_vk_current_frame();
	VkCommandBuffer cmd = frame->cmd_buf;
	u32 img_idx = win->current_image_index;

	// 1. Begin Dynamic Rendering (Swapchain Clear + Color Output)
	// TODO: Attach win->depth_image.view when 3D passes are added
	VkRenderingAttachmentInfo color_attachment = {
		.sType       = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
		.imageView   = win->image_views[img_idx],
		.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR,
		.storeOp     = VK_ATTACHMENT_STORE_OP_STORE,
		.clearValue  = { .color = {{ 0.0f, 0.0f, 0.0f, 1.0f }} },
	};

	VkRenderingInfo rendering_info = {
		.sType                = VK_STRUCTURE_TYPE_RENDERING_INFO,
		.renderArea           = { .offset = { 0, 0 }, .extent = win->extent },
		.layerCount           = 1,
		.colorAttachmentCount = 1,
		.pColorAttachments    = &color_attachment,
	};

	vkCmdBeginRendering(cmd, &rendering_info);

	// 2. Bind Global Bindless Descriptor Set
	vkCmdBindDescriptorSets(
		cmd,
		VK_PIPELINE_BIND_POINT_GRAPHICS,
		r_vk_state.global_pipeline_layout,
		0,
		1,
		&r_vk_state.bindless_set,
		0,
		0
	);

	// 3. Iterate Render Passes
	if(passes != 0)
	{
		for(R_PassNode *pass_node = passes->first; pass_node != 0; pass_node = pass_node->next)
		{
			R_Pass *pass = &pass_node->v;
			switch(pass->kind)
			{
				default: break;

				case R_PassKind_UI:
				{
					R_PassParams_UI *ui = pass->params_ui;
					if(ui == 0 || ui->rects.count == 0)
					{
						break;
					}

					// Full-window viewport for 2D UI pixel coordinates
					VkViewport viewport = {
						.x        = 0.0f,
						.y        = 0.0f,
						.width    = (f32)win->extent.width,
						.height   = (f32)win->extent.height,
						.minDepth = 0.0f,
						.maxDepth = 1.0f,
					};
					vkCmdSetViewport(cmd, 0, 1, &viewport);

					VkPipeline ui_pipeline = r_vk_pipeline_get_or_create(
						r_vk_pipeline_key_ui(r_vk_state.ui_shader_id, win->surface_format.format)
					);
					vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, ui_pipeline);
					r_vk_cmd_set_default_dynamic_state(cmd, VK_CULL_MODE_NONE, VK_COMPARE_OP_ALWAYS, false, false);
					vkCmdSetPrimitiveTopology(cmd, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP);

					// Each BatchGroup2DNode shares a clip_rect -> 1 scissor + 1 indirect draw
					for(R_BatchGroup2DNode *group = ui->rects.first; group != 0; group = group->next)
					{
						u64 total_bytes = group->batches.byte_count;
						if(total_bytes == 0)
						{
							continue;
						}

						Assert(group->batches.bytes_per_inst == sizeof(R_Rect2DInst));
						u32 instance_count = (u32)(total_bytes / sizeof(R_Rect2DInst));

						// Compute clamped scissor from group clip_rect (empty clip -> full window)
						Rng2F32 clip = group->params.clip;
						bool has_clip = (clip.x1 > clip.x0) && (clip.y1 > clip.y0);
						VkRect2D scissor = {
							.offset = { 0, 0 },
							.extent = win->extent,
						};
						if(has_clip)
						{
							i32 x0 = (i32)Clamp(0.0f, clip.x0, (f32)win->extent.width);
							i32 y0 = (i32)Clamp(0.0f, clip.y0, (f32)win->extent.height);
							i32 x1 = (i32)Clamp(0.0f, clip.x1, (f32)win->extent.width);
							i32 y1 = (i32)Clamp(0.0f, clip.y1, (f32)win->extent.height);
							if(x1 <= x0 || y1 <= y0)
							{
								continue;
							}
							scissor.offset.x      = x0;
							scissor.offset.y      = y0;
							scissor.extent.width  = (u32)(x1 - x0);
							scissor.extent.height = (u32)(y1 - y0);
						}
						vkCmdSetScissor(cmd, 0, 1, &scissor);

						// Stream all chunked R_Batch2DNodes into one contiguous GPU allocation
						R_VK_UploadAlloc inst_alloc = r_vk_frame_upload_alloc(total_bytes);
						u8 *dst = (u8 *)inst_alloc.cpu;
						for(R_Batch2DNode *batch = group->batches.first; batch != 0; batch = batch->next)
						{
							if(batch->byte_count > 0)
							{
								MemoryCopy(dst, batch->v, batch->byte_count);
								dst += batch->byte_count;
							}
						}

						// Push BDA pointer for this group's instance slice
						UIRootConstants push = {
							.instance_addr = inst_alloc.gpu_addr,
							.viewport_size = v2f32((f32)win->extent.width, (f32)win->extent.height),
						};
						vkCmdPushConstants(
							cmd,
							r_vk_state.global_pipeline_layout,
							VK_SHADER_STAGE_ALL,
							0,
							sizeof(push),
							&push
						);

						// Write indirect command & draw
						R_VK_UploadAlloc indirect_alloc = r_vk_frame_upload_alloc(sizeof(VkDrawIndirectCommand));
						VkDrawIndirectCommand *indirect_cmd = (VkDrawIndirectCommand *)indirect_alloc.cpu;
						*indirect_cmd = (VkDrawIndirectCommand){
							.vertexCount   = 4,
							.instanceCount = instance_count,
							.firstVertex   = 0,
							.firstInstance = 0,
						};

						vkCmdDrawIndirect(
							cmd,
							frame->upload_buffer.handle,
							indirect_alloc.offset,
							1,
							sizeof(VkDrawIndirectCommand)
						);
					}
				} break;
			}
		}
	}

	// 4. End Dynamic Rendering
	vkCmdEndRendering(cmd);
}

void
r_init()
{
	r_vk_state.arena = arena_alloc();
	VkResult res = volkInitialize();
	Assert(res == VK_SUCCESS);
	r_vk_create_instance();
	r_vk_create_device();
	r_vk_state.vma_allocator = vma_init(
		r_vk_state.physical_device,
		r_vk_state.device,
		r_vk_state.instance,
		VK_API_VERSION_1_3
	);
	Assert(r_vk_state.vma_allocator != 0);
	r_vk_create_bindless_heap();
	r_vk_create_frame_resources();

	r_vk_state.ui_shader_id = r_vk_shader_register(str8_lit_const("ui_uber"), R_VK_ShaderStageMask_VertexFragment);
	VkPipeline pipeline = r_vk_pipeline_get_or_create(r_vk_pipeline_key_ui(r_vk_state.ui_shader_id, VK_FORMAT_B8G8R8A8_SRGB));
	Assert(pipeline != VK_NULL_HANDLE);
}

////////////////////////////////
//~ Window Equip / Unequip

internal void
r_vk_window_create_swapchain(R_VK_Window *win, u32 width, u32 height, VkSwapchainKHR old_swapchain)
{
	VkSurfaceCapabilitiesKHR caps = {0};
	VkResult res = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(r_vk_state.physical_device, win->surface, &caps);
	Assert(res == VK_SUCCESS);

	VkExtent2D extent = { width, height };
	if(caps.currentExtent.width != UINT32_MAX)
	{
		extent = caps.currentExtent;
	}
	win->extent = extent;

	u32 requested_images = 3;
	if(requested_images < caps.minImageCount)
	{
		requested_images = caps.minImageCount;
	}
	if(caps.maxImageCount > 0 && requested_images > caps.maxImageCount)
	{
		requested_images = caps.maxImageCount;
	}

	VkSwapchainCreateInfoKHR swap_info = {
		.sType            = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
		.surface          = win->surface,
		.minImageCount    = requested_images,
		.imageFormat      = win->surface_format.format,
		.imageColorSpace  = win->surface_format.colorSpace,
		.imageExtent      = extent,
		.imageArrayLayers = 1,
		.imageUsage       = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
		.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
		.preTransform     = caps.currentTransform,
		.compositeAlpha   = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
		.presentMode      = win->present_mode,
		.clipped          = VK_TRUE,
		.oldSwapchain     = old_swapchain,
	};

	res = vkCreateSwapchainKHR(r_vk_state.device, &swap_info, 0, &win->swapchain);
	Assert(res == VK_SUCCESS);

	if(old_swapchain != VK_NULL_HANDLE)
	{
		vkDestroySwapchainKHR(r_vk_state.device, old_swapchain, 0);
	}

	u32 image_count = 0;
	vkGetSwapchainImagesKHR(r_vk_state.device, win->swapchain, &image_count, 0);
	Assert(image_count > 0);

	if(win->images == 0 || image_count > win->image_count)
	{
		win->images                     = push_array(r_vk_state.arena, VkImage,     image_count);
		win->image_views                = push_array(r_vk_state.arena, VkImageView, image_count);
		win->render_complete_semaphores = push_array(r_vk_state.arena, VkSemaphore, image_count);
	}
	win->image_count = image_count;

	vkGetSwapchainImagesKHR(r_vk_state.device, win->swapchain, &image_count, win->images);

	for(u32 i = 0; i < image_count; i += 1)
	{
		VkImageViewCreateInfo view_info = {
			.sType    = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
			.image    = win->images[i],
			.viewType = VK_IMAGE_VIEW_TYPE_2D,
			.format   = win->surface_format.format,
			.subresourceRange = {
				.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
				.baseMipLevel   = 0,
				.levelCount     = 1,
				.baseArrayLayer = 0,
				.layerCount     = 1,
			},
		};
		res = vkCreateImageView(r_vk_state.device, &view_info, 0, &win->image_views[i]);
		Assert(res == VK_SUCCESS);

		VkSemaphoreCreateInfo sem_info = { .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
		res = vkCreateSemaphore(r_vk_state.device, &sem_info, 0, &win->render_complete_semaphores[i]);
		Assert(res == VK_SUCCESS);
	}

	r_vk_image_create(&(R_VK_ImageInfo){
		.extent = { extent.width, extent.height, 1 },
		.format = VK_FORMAT_D32_SFLOAT,
		.usage  = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
	}, &win->depth_image);

	win->swapchain_dirty = false;
}

internal void
r_vk_window_destroy_swapchain_resources(R_VK_Window *win)
{
	r_vk_image_destroy(&win->depth_image);

	for(u32 i = 0; i < win->image_count; i += 1)
	{
		if(win->image_views[i] != VK_NULL_HANDLE)
		{
			vkDestroyImageView(r_vk_state.device, win->image_views[i], 0);
			win->image_views[i] = VK_NULL_HANDLE;
		}
		if(win->render_complete_semaphores[i] != VK_NULL_HANDLE)
		{
			vkDestroySemaphore(r_vk_state.device, win->render_complete_semaphores[i], 0);
			win->render_complete_semaphores[i] = VK_NULL_HANDLE;
		}
	}
}

void
r_vk_window_recreate_swapchain(R_VK_Window *win, u32 width, u32 height)
{
	Assert(win != 0);

	// Avoid creating a 0x0 swapchain if the window is minimized
	if(width == 0 || height == 0)
	{
		win->swapchain_dirty = true;
		return;
	}

	vkDeviceWaitIdle(r_vk_state.device);

	VkSwapchainKHR old_swapchain = win->swapchain;
	r_vk_window_destroy_swapchain_resources(win);
	r_vk_window_create_swapchain(win, width, height, old_swapchain);
}

R_Handle
r_window_equip(WM_Window window)
{
	Temp scratch = scratch_begin(0, 0);

	R_VK_Window *win = push_array(r_vk_state.arena, R_VK_Window, 1);
	win->surface = r_vk_os_create_surface(r_vk_state.instance, window);
	Assert(win->surface != VK_NULL_HANDLE);

	VkBool32 present_supported = VK_FALSE;
	vkGetPhysicalDeviceSurfaceSupportKHR(
		r_vk_state.physical_device,
		r_vk_state.graphics_queue_family,
		win->surface,
		&present_supported
	);
	Assert(present_supported == VK_TRUE);

	u32 format_count = 0;
	vkGetPhysicalDeviceSurfaceFormatsKHR(r_vk_state.physical_device, win->surface, &format_count, 0);
	Assert(format_count > 0);
	VkSurfaceFormatKHR *formats = push_array(scratch.arena, VkSurfaceFormatKHR, format_count);
	vkGetPhysicalDeviceSurfaceFormatsKHR(r_vk_state.physical_device, win->surface, &format_count, formats);
	win->surface_format = r_vk_choose_surface_format(formats, format_count);

	u32 mode_count = 0;
	vkGetPhysicalDeviceSurfacePresentModesKHR(r_vk_state.physical_device, win->surface, &mode_count, 0);
	Assert(mode_count > 0);
	VkPresentModeKHR *modes = push_array(scratch.arena, VkPresentModeKHR, mode_count);
	vkGetPhysicalDeviceSurfacePresentModesKHR(r_vk_state.physical_device, win->surface, &mode_count, modes);
	win->present_mode = r_vk_choose_present_mode(modes, mode_count);

	Rng2F32 client_rect = wm_client_rect_from_window(window);
	u32 width  = (u32)(client_rect.x1 - client_rect.x0);
	u32 height = (u32)(client_rect.y1 - client_rect.y0);
	if(width == 0)  { width = 1; }
	if(height == 0) { height = 1; }

	r_vk_window_create_swapchain(win, width, height, VK_NULL_HANDLE);

	scratch_end(scratch);

	R_Handle out = {0};
	out.u64[0] = (u64)win;
	return out;
}

void
r_window_unequip(WM_Window window, R_Handle window_equip)
{
	R_VK_Window *win = (R_VK_Window *)window_equip.u64[0];
	if(win == 0) { return; }

	vkDeviceWaitIdle(r_vk_state.device);

	r_vk_window_destroy_swapchain_resources(win);

	if(win->swapchain != VK_NULL_HANDLE)
	{
		vkDestroySwapchainKHR(r_vk_state.device, win->swapchain, 0);
	}
	if(win->surface != VK_NULL_HANDLE)
	{
		vkDestroySurfaceKHR(r_vk_state.instance, win->surface, 0);
	}
}

////////////
// Pipelines

internal VkShaderModule
r_vk_load_shader_module(String8 name)
{
	Temp scratch = scratch_begin(0, 0);

	// Build null-terminated path: "shaders/compiled/<name>.spv"
	String8 path = str8f(scratch.arena, "shaders/compiled/%.*s.spv", (int)name.size, name.str);

	// Replace with your file-reading helper from base layer
	File file = file_open(AccessFlags_Read, path);
	FileProperties props = file_properties_from_file(file);
	Assert(props.size > 0 && (props.size % 4) == 0);

	u8 *code = push_array(scratch.arena, u8, props.size);
	file_read(file, rng_1u64(0, props.size), code);
	file_close(file);

	VkShaderModuleCreateInfo info = {
		.sType    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
		.codeSize = props.size,
		.pCode    = (const u32 *)code,
	};

	VkShaderModule module = VK_NULL_HANDLE;
	VkResult res = vkCreateShaderModule(r_vk_state.device, &info, 0, &module);
	Assert(res == VK_SUCCESS);

	scratch_end(scratch);
	return module;
}

u8
r_vk_shader_register(String8 name, R_VK_ShaderStageMask stages)
{
	R_VK_PipelineRegistry *reg = &r_vk_state.pipeline_registry;

	for(u8 i = 0; i < reg->shader_count; i += 1)
	{
		if(str8_match(reg->shaders[i].name, name, 0))
		{
			return i;
		}
	}

	Assert(reg->shader_count < R_VK_MAX_SHADERS);
	u8 id = reg->shader_count++;
	R_VK_Shader *shader = &reg->shaders[id];
	MemoryZeroStruct(shader);

	shader->name   = push_str8_copy(r_vk_state.arena, name);
	shader->module = r_vk_load_shader_module(name);

	switch(stages)
	{
		case R_VK_ShaderStageMask_VertexOnly:
		{
			shader->stages[shader->stage_count++] = (VkPipelineShaderStageCreateInfo){
				.sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
				.stage  = VK_SHADER_STAGE_VERTEX_BIT,
				.module = shader->module,
				.pName  = "vertMain",
			};
		} break;

		case R_VK_ShaderStageMask_VertexFragment:
		{
			shader->stages[shader->stage_count++] = (VkPipelineShaderStageCreateInfo){
				.sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
				.stage  = VK_SHADER_STAGE_VERTEX_BIT,
				.module = shader->module,
				.pName  = "vertMain",
			};
			shader->stages[shader->stage_count++] = (VkPipelineShaderStageCreateInfo){
				.sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
				.stage  = VK_SHADER_STAGE_FRAGMENT_BIT,
				.module = shader->module,
				.pName  = "fragMain",
			};
		} break;

		case R_VK_ShaderStageMask_Compute:
		{
			shader->stages[shader->stage_count++] = (VkPipelineShaderStageCreateInfo){
				.sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
				.stage  = VK_SHADER_STAGE_COMPUTE_BIT,
				.module = shader->module,
				.pName  = "computeMain",
			};
		} break;

		default:
		{
			Assert(0 && "Invalid R_VK_ShaderStageMask");
		} break;
	}

	Assert(shader->stage_count > 0);
	return id;
}

VkPipeline
r_vk_pipeline_get_or_create(R_VK_PipelineKey key)
{
	R_VK_PipelineRegistry *reg = &r_vk_state.pipeline_registry;

	for(u32 i = 0; i < reg->pipeline_count; i += 1)
	{
		if(reg->keys[i].raw == key.raw)
		{
			return reg->pipelines[i];
		}
	}

	Assert(key.shader_id < reg->shader_count);
	Assert(reg->pipeline_count < R_VK_MAX_PIPELINES);

	R_VK_Shader *shader = &reg->shaders[key.shader_id];
	VkPipeline new_pipeline = VK_NULL_HANDLE;

	if(key.type == R_VK_PipelineType_Compute)
	{
		VkComputePipelineCreateInfo compute_info = {
			.sType  = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
			.stage  = shader->stages[0],
			.layout = r_vk_state.global_pipeline_layout,
		};
		VkResult res = vkCreateComputePipelines(r_vk_state.device, VK_NULL_HANDLE, 1, &compute_info, 0, &new_pipeline);
		Assert(res == VK_SUCCESS);
	}
	else
	{
		// Empty vertex input: all geometry pulled via BDA + gl_VertexIndex / gl_InstanceIndex / gl_DrawID
		VkPipelineVertexInputStateCreateInfo vertex_input = {
			.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
		};

		VkPipelineInputAssemblyStateCreateInfo input_assembly = {
			.sType    = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
			.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
		};

		VkPipelineViewportStateCreateInfo viewport_state = {
			.sType         = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
			.viewportCount = 1,
			.scissorCount  = 1,
		};

		VkPipelineRasterizationStateCreateInfo rasterizer = {
			.sType           = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
			.polygonMode     = VK_POLYGON_MODE_FILL,
			.frontFace       = VK_FRONT_FACE_COUNTER_CLOCKWISE,
			.depthBiasEnable = (key.pass == R_VK_PassType_Shadow) ? VK_TRUE : VK_FALSE,
			.depthClampEnable = (key.pass == R_VK_PassType_Shadow) ? VK_TRUE : VK_FALSE,
			.lineWidth       = 1.0f,
		};

		VkPipelineMultisampleStateCreateInfo multisampling = {
			.sType                = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
			.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
		};

		VkPipelineDepthStencilStateCreateInfo depth_stencil = {
			.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
		};

		VkPipelineColorBlendAttachmentState blend_attachment = {
			.colorWriteMask = VK_COLOR_COMPONENT_R_BIT |
			                  VK_COLOR_COMPONENT_G_BIT |
			                  VK_COLOR_COMPONENT_B_BIT |
			                  VK_COLOR_COMPONENT_A_BIT,
		};

		switch((R_VK_BlendMode)key.blend)
		{
			case R_VK_BlendMode_Premultiplied:
			{
				blend_attachment.blendEnable         = VK_TRUE;
				blend_attachment.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
				blend_attachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
				blend_attachment.colorBlendOp        = VK_BLEND_OP_ADD;
				blend_attachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
				blend_attachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
				blend_attachment.alphaBlendOp        = VK_BLEND_OP_ADD;
			} break;

			case R_VK_BlendMode_Alpha:
			{
				blend_attachment.blendEnable         = VK_TRUE;
				blend_attachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
				blend_attachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
				blend_attachment.colorBlendOp        = VK_BLEND_OP_ADD;
				blend_attachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
				blend_attachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
				blend_attachment.alphaBlendOp        = VK_BLEND_OP_ADD;
			} break;

			case R_VK_BlendMode_Additive:
			{
				blend_attachment.blendEnable         = VK_TRUE;
				blend_attachment.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
				blend_attachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE;
				blend_attachment.colorBlendOp        = VK_BLEND_OP_ADD;
				blend_attachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
				blend_attachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
				blend_attachment.alphaBlendOp        = VK_BLEND_OP_ADD;
			} break;

			default:
			{
				blend_attachment.blendEnable = VK_FALSE;
			} break;
		}

		VkPipelineColorBlendStateCreateInfo color_blending = {
			.sType           = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
			.attachmentCount = (key.pass == R_VK_PassType_Shadow) ? 0 : 1,
			.pAttachments    = (key.pass == R_VK_PassType_Shadow) ? 0 : &blend_attachment,
		};

		// Vulkan 1.3 core dynamic states: eliminates cull, depth, and topology permutations
		VkDynamicState dynamic_states[] = {
			VK_DYNAMIC_STATE_VIEWPORT,
			VK_DYNAMIC_STATE_SCISSOR,
			VK_DYNAMIC_STATE_DEPTH_BIAS,
			VK_DYNAMIC_STATE_CULL_MODE,
			VK_DYNAMIC_STATE_FRONT_FACE,
			VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE,
			VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE,
			VK_DYNAMIC_STATE_DEPTH_COMPARE_OP,
			VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY,
		};

		VkPipelineDynamicStateCreateInfo dynamic_state = {
			.sType             = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
			.dynamicStateCount = ArrayCount(dynamic_states),
			.pDynamicStates    = dynamic_states,
		};

		VkFormat color_format = (VkFormat)key.color_format;
		VkPipelineRenderingCreateInfo rendering_info = {
			.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
		};

		switch((R_VK_PassType)key.pass)
		{
			case R_VK_PassType_Main:
			{
				rendering_info.colorAttachmentCount    = 1;
				rendering_info.pColorAttachmentFormats = &color_format;
				rendering_info.depthAttachmentFormat   = VK_FORMAT_D32_SFLOAT;
			} break;

			case R_VK_PassType_Shadow:
			{
				rendering_info.colorAttachmentCount  = 0;
				rendering_info.depthAttachmentFormat = VK_FORMAT_D32_SFLOAT;
			} break;

			case R_VK_PassType_UI:
			{
				rendering_info.colorAttachmentCount    = 1;
				rendering_info.pColorAttachmentFormats = &color_format;
				rendering_info.depthAttachmentFormat   = VK_FORMAT_UNDEFINED;
			} break;
		}

		VkGraphicsPipelineCreateInfo pipeline_info = {
			.sType               = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
			.pNext               = &rendering_info,
			.stageCount          = shader->stage_count,
			.pStages             = shader->stages,
			.pVertexInputState   = &vertex_input,
			.pInputAssemblyState = &input_assembly,
			.pViewportState      = &viewport_state,
			.pRasterizationState = &rasterizer,
			.pMultisampleState   = &multisampling,
			.pDepthStencilState  = &depth_stencil,
			.pColorBlendState    = &color_blending,
			.pDynamicState       = &dynamic_state,
			.layout              = r_vk_state.global_pipeline_layout,
		};

		VkResult res = vkCreateGraphicsPipelines(r_vk_state.device, VK_NULL_HANDLE, 1, &pipeline_info, 0, &new_pipeline);
		Assert(res == VK_SUCCESS);
	}

	u32 idx = reg->pipeline_count++;
	reg->keys[idx]      = key;
	reg->pipelines[idx] = new_pipeline;
	return new_pipeline;
}

void
r_vk_cmd_set_default_dynamic_state(VkCommandBuffer cmd, VkCullModeFlags cull, VkCompareOp depth_op, bool depth_test, bool depth_write)
{
	vkCmdSetCullMode(cmd, cull);
	vkCmdSetFrontFace(cmd, VK_FRONT_FACE_COUNTER_CLOCKWISE);
	vkCmdSetDepthTestEnable(cmd, depth_test ? VK_TRUE : VK_FALSE);
	vkCmdSetDepthWriteEnable(cmd, depth_write ? VK_TRUE : VK_FALSE);
	vkCmdSetDepthCompareOp(cmd, depth_op);
	vkCmdSetPrimitiveTopology(cmd, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
	vkCmdSetDepthBias(cmd, 0.0f, 0.0f, 0.0f);
}
