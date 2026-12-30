#define VK_NO_PROTOTYPES
#define VMA_IMPLEMENTATION
#define VMA_STATIC_VULKAN_FUNCTIONS 0
#define VMA_DYNAMIC_VULKAN_FUNCTIONS 1
#define VMA_USE_VULKAN_H_FROM_VOLK

// Replace std::mutex / std::shared_mutex with raw pthread primitives
#include <pthread.h>
#include <stdlib.h>

struct VmaPthreadMutex {
	pthread_mutex_t m;
	VmaPthreadMutex()  { pthread_mutex_init(&m, nullptr); }
	~VmaPthreadMutex() { pthread_mutex_destroy(&m); }
	void Lock()        { pthread_mutex_lock(&m); }
	void Unlock()      { pthread_mutex_unlock(&m); }
	bool TryLock()     { return pthread_mutex_trylock(&m) == 0; }
};

struct VmaPthreadRWMutex {
	pthread_rwlock_t m;
	VmaPthreadRWMutex()  { pthread_rwlock_init(&m, nullptr); }
	~VmaPthreadRWMutex() { pthread_rwlock_destroy(&m); }
	void LockRead()      { pthread_rwlock_rdlock(&m); }
	void UnlockRead()    { pthread_rwlock_unlock(&m); }
	bool TryLockRead()   { return pthread_rwlock_tryrdlock(&m) == 0; }
	void LockWrite()     { pthread_rwlock_wrlock(&m); }
	void UnlockWrite()   { pthread_rwlock_unlock(&m); }
	bool TryLockWrite()  { return pthread_rwlock_trywrlock(&m) == 0; }
};

#define VMA_MUTEX    VmaPthreadMutex
#define VMA_RW_MUTEX VmaPthreadRWMutex

// Stubs so zero libstdc++ symbols are ever needed
void operator delete(void *p) noexcept                { free(p); }
void operator delete(void *p, size_t) noexcept        { free(p); }
void operator delete[](void *p) noexcept              { free(p); }
void operator delete[](void *p, size_t) noexcept      { free(p); }
extern "C" void __cxa_pure_virtual()                  { abort(); }

#include "volk.h"
#include "vma.h"
#include "vma_wrapper.h"

extern "C" void *
vma_init(VkPhysicalDevice physical_device, VkDevice device, VkInstance instance, uint32_t vulkan_api_version)
{
	VmaVulkanFunctions vma_func_info = {};
	vma_func_info.vkGetInstanceProcAddr = vkGetInstanceProcAddr;
	vma_func_info.vkGetDeviceProcAddr   = vkGetDeviceProcAddr;

	VmaAllocatorCreateInfo vma_alloc_info = {
		.flags            = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT,
		.physicalDevice   = physical_device,
		.device           = device,
		.pVulkanFunctions = &vma_func_info,
		.instance         = instance,
		.vulkanApiVersion = vulkan_api_version,
	};

	vmaImportVulkanFunctionsFromVolk(&vma_alloc_info, &vma_func_info);

	VmaAllocator vma_allocator = VK_NULL_HANDLE;
	if(vmaCreateAllocator(&vma_alloc_info, &vma_allocator) != VK_SUCCESS)
	{
		return nullptr;
	}
	return vma_allocator;
}

extern "C" void
vma_destroy(void *vma_allocator)
{
	if(vma_allocator != nullptr)
	{
		vmaDestroyAllocator((VmaAllocator)vma_allocator);
	}
}

extern "C" VkResult
vma_create_image(void *allocator, const VkImageCreateInfo *img_info, VkImage *img, void **img_allocation)
{
	VmaAllocationCreateInfo alloc_info = {
		.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
	};
	return vmaCreateImage((VmaAllocator)allocator, img_info, &alloc_info, img, (VmaAllocation *)img_allocation, nullptr);
}

extern "C" void
vma_destroy_image(void *allocator, VkImage img, void *allocation)
{
	vmaDestroyImage((VmaAllocator)allocator, img, (VmaAllocation)allocation);
}

extern "C" VkResult
vma_create_buffer(void *allocator, const VkBufferCreateInfo *buf_info, VkBuffer *buffer, void **allocation, bool cpu_accessible, void **mapped_data)
{
	VmaAllocationCreateInfo alloc_info = {
		.flags = cpu_accessible ? (VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT) : 0,
		.usage = VMA_MEMORY_USAGE_AUTO,
	};
	VmaAllocationInfo info = {};
	VkResult res = vmaCreateBuffer((VmaAllocator)allocator, buf_info, &alloc_info, buffer, (VmaAllocation *)allocation, &info);
	if(mapped_data != nullptr)
	{
		*mapped_data = (res == VK_SUCCESS) ? info.pMappedData : nullptr;
	}
	return res;
}

extern "C" VkResult
vma_map_memory(void *allocator, void *allocation, void **data)
{
	return vmaMapMemory((VmaAllocator)allocator, (VmaAllocation)allocation, data);
}

extern "C" void
vma_unmap_memory(void *allocator, void *allocation)
{
	vmaUnmapMemory((VmaAllocator)allocator, (VmaAllocation)allocation);
}

extern "C" void
vma_destroy_buffer(void *allocator, VkBuffer buffer, void *allocation)
{
	vmaDestroyBuffer((VmaAllocator)allocator, buffer, (VmaAllocation)allocation);
}
