#pragma once

#include <stdbool.h>
#include <stdint.h>

#define VK_NO_PROTOTYPES
#include "volk.h"

#ifdef __cplusplus
# define EXTERNC extern "C"
#else
# define EXTERNC
#endif

EXTERNC void    *vma_init(VkPhysicalDevice physical_device, VkDevice device, VkInstance instance, uint32_t vulkan_api_version);
EXTERNC void     vma_destroy(void *vma_allocator);

EXTERNC VkResult vma_create_image(void *allocator, const VkImageCreateInfo *img_info, VkImage *img, void **img_allocation);
EXTERNC void     vma_destroy_image(void *allocator, VkImage img, void *allocation);

EXTERNC VkResult vma_create_buffer(void *allocator, const VkBufferCreateInfo *buf_info, VkBuffer *buffer, void **allocation, bool cpu_accessible, void **mapped_data);
EXTERNC VkResult vma_map_memory(void *allocator, void *allocation, void **data);
EXTERNC void     vma_unmap_memory(void *allocator, void *allocation);
EXTERNC void     vma_destroy_buffer(void *allocator, VkBuffer buffer, void *allocation);
