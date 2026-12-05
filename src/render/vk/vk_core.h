#pragma once

#include "base_core.h"
#include "base_str.h"
#include "base_thread_ctx.h"

#include <stdbool.h>
#include <stdint.h>

#define VK_NO_PROTOTYPES
#include <vulkan/vulkan_core.h>
#include "volk.h"
#include "base_core.h"
#include "window_manager.h"

typedef union R_Handle R_Handle;
union R_Handle
{
  u64 u64[1];
  u32 u32[2];
  u16 u16[4];
};

R_Handle r_handle_zero(void);
bool     r_handle_match(R_Handle a, R_Handle b);

#define R_VK_MAX_FRAMES_IN_FLIGHT   2
#define R_VK_MAX_BINDLESS_TEXTURES  4096
#define R_VK_MAX_BINDLESS_SAMPLERS  16

typedef enum R_VK_GlobalSampler
{
	R_VK_GlobalSampler_LinearRepeat = 0,
	R_VK_GlobalSampler_LinearClamp  = 1,
	R_VK_GlobalSampler_NearestClamp = 2,
	R_VK_GlobalSampler_Count,
} R_VK_GlobalSampler;

////////////////////////////////
//~ Platform Hooks (implemented in vk/linux/linux_vk_layer.c, etc.)

const char  **r_vk_os_required_instance_extensions(u32 *count_out);
VkSurfaceKHR  r_vk_os_create_surface(VkInstance instance, WM_Window handle);

////////////////////////////////
//~ Buffers & Images

typedef struct R_VK_Buffer
{
	VkBuffer     handle;
	VkDeviceSize capacity;
	void        *allocation;
	u64          device_address;
	void        *mapped;
} R_VK_Buffer;

typedef struct R_VK_BufferInfo
{
	VkDeviceSize       size;
	VkBufferUsageFlags usage;
	bool               cpu_accessible;
} R_VK_BufferInfo;

typedef struct R_VK_Image
{
	VkImage       handle;
	VkImageView   view;
	void         *allocation;
	VkFormat      format;
	VkExtent3D    extent;
	u32           mip_levels;
	u32           array_layers;
} R_VK_Image;

typedef struct R_VK_ImageInfo
{
	VkExtent3D         extent;
	VkFormat           format;
	VkImageUsageFlags  usage;
	VkImageAspectFlags aspect;       // 0 -> inferred from format
	u32                mip_levels;   // 0 -> defaults to 1
	u32                array_layers; // 0 -> defaults to 1
	VkImageViewType    view_type;    // 0 -> defaults to VK_IMAGE_VIEW_TYPE_2D
} R_VK_ImageInfo;

////////////////////////////////
//~ Synchronization2 Barriers

typedef struct R_VK_TransitionRange
{
	u32 base_mip_level;
	u32 level_count;
	u32 base_array_layer;
	u32 layer_count;
} R_VK_TransitionRange;

typedef struct R_VK_ImageTransition
{
	VkImage                     image;
	VkImageLayout               old_layout;
	VkImageLayout               new_layout;
	VkPipelineStageFlags2       src_stage;
	VkAccessFlags2              src_access;
	VkPipelineStageFlags2       dst_stage;
	VkAccessFlags2              dst_access;
	VkImageAspectFlags          aspect;
	const R_VK_TransitionRange *range; // NULL -> entire image
} R_VK_ImageTransition;

////////////
// Pipelines

#define R_VK_MAX_SHADERS   64
#define R_VK_MAX_PIPELINES 64

typedef enum R_VK_PipelineType
{
	R_VK_PipelineType_Graphics = 0,
	R_VK_PipelineType_Compute  = 1,
} R_VK_PipelineType;

typedef enum R_VK_PassType
{
	R_VK_PassType_Main   = 0, // Color + Depth
	R_VK_PassType_Shadow = 1, // Depth Only
	R_VK_PassType_UI     = 2, // Color Only (No Depth)
} R_VK_PassType;

typedef enum R_VK_BlendMode
{
	R_VK_BlendMode_None          = 0,
	R_VK_BlendMode_Premultiplied = 1, // Default for 2D UI
	R_VK_BlendMode_Alpha         = 2, // Straight alpha for 3D translucency
	R_VK_BlendMode_Additive      = 3,
} R_VK_BlendMode;

typedef union R_VK_PipelineKey
{
	u64 raw;
	struct
	{
		u64 shader_id    : 8;
		u64 type         : 1;  // R_VK_PipelineType
		u64 pass         : 3;  // R_VK_PassType
		u64 blend        : 3;  // R_VK_BlendMode
		u64 color_format : 32; // VkFormat (matches target attachment)
	};
} R_VK_PipelineKey;
StaticAssert(sizeof(R_VK_PipelineKey) == sizeof(u64));

static inline R_VK_PipelineKey
r_vk_pipeline_key_graphics(u8 shader_id, R_VK_PassType pass, R_VK_BlendMode blend, VkFormat color_format)
{
	R_VK_PipelineKey key = {0};
	key.shader_id    = shader_id;
	key.type         = R_VK_PipelineType_Graphics;
	key.pass         = pass;
	key.blend        = blend;
	key.color_format = (u32)color_format;
	return key;
}

static inline R_VK_PipelineKey
r_vk_pipeline_key_ui(u8 shader_id, VkFormat color_format)
{
	return r_vk_pipeline_key_graphics(
		shader_id,
		R_VK_PassType_UI,
		R_VK_BlendMode_Premultiplied,
		color_format
	);
}

static inline R_VK_PipelineKey
r_vk_pipeline_key_compute(u8 shader_id)
{
	R_VK_PipelineKey key = {0};
	key.shader_id = shader_id;
	key.type      = R_VK_PipelineType_Compute;
	return key;
}

typedef enum R_VK_ShaderStageMask
{
	R_VK_ShaderStageMask_VertexOnly     = VK_SHADER_STAGE_VERTEX_BIT, // Shadow / Depth-only passes
	R_VK_ShaderStageMask_VertexFragment = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, // Standard 2D UI & 3D PBR passes
	R_VK_ShaderStageMask_Compute        = VK_SHADER_STAGE_COMPUTE_BIT, // Compute culling, physics, post-process
} R_VK_ShaderStageMask;

typedef struct R_VK_Shader
{
	String8                         name;
	VkShaderModule                  module;
	u32                             stage_count;
	VkPipelineShaderStageCreateInfo stages[2];
} R_VK_Shader;

typedef struct R_VK_PipelineRegistry
{
	u8              pipeline_count;
	u8              shader_count;
	R_VK_Shader      shaders[R_VK_MAX_SHADERS];
	R_VK_PipelineKey keys[R_VK_MAX_PIPELINES];
	VkPipeline       pipelines[R_VK_MAX_PIPELINES];
} R_VK_PipelineRegistry;

u8 r_vk_shader_register(String8 name, R_VK_ShaderStageMask stages);
VkPipeline r_vk_pipeline_get_or_create(R_VK_PipelineKey key);
void       r_vk_cmd_set_default_dynamic_state(VkCommandBuffer cmd, VkCullModeFlags cull, VkCompareOp depth_op, bool depth_test, bool depth_write);

////////////////////////////////
//~ Per-Frame & Per-Window State

#define R_VK_FRAME_UPLOAD_SIZE MB(32)

typedef struct R_VK_UploadAlloc
{
	void *cpu;
	u64   gpu_addr;
	u64   offset;
} R_VK_UploadAlloc;

typedef struct R_VK_FrameResources
{
	VkCommandPool   cmd_pool;
	VkCommandBuffer cmd_buf;
	VkSemaphore     image_acquired_semaphore;

	R_VK_Buffer     upload_buffer;
	u64             upload_offset;
} R_VK_FrameResources;

R_VK_UploadAlloc r_vk_frame_upload_alloc(u64 size, u64 alignment);

void      r_begin_frame(void);
void      r_end_frame(void);
void      r_window_begin_frame(WM_Window window, R_Handle window_equip);
void      r_window_end_frame(WM_Window window, R_Handle window_equip);
// Forward-declare or include your frontend pass list header
typedef struct R_PassList R_PassList;

void r_window_submit(WM_Window window, R_Handle window_equip, R_PassList *passes);

typedef struct R_VK_Window
{
	VkSurfaceKHR       surface;
	VkSwapchainKHR     swapchain;
	VkSurfaceFormatKHR surface_format;
	VkPresentModeKHR   present_mode;
	VkExtent2D         extent;
	bool               swapchain_dirty;
	bool               frame_active;

	u32                image_count;
	VkImage           *images;
	VkImageView       *image_views;
	VkSemaphore       *render_complete_semaphores; // Indexed by acquired swapchain image_index

	R_VK_Image         depth_image;
	u32                current_image_index;
} R_VK_Window;

typedef struct R_VK_State
{
	Arena                   *arena;

	// Core handles
	VkInstance               instance;
	VkDebugUtilsMessengerEXT debug_messenger;
	VkPhysicalDevice         physical_device;
	VkDevice                 device;
	VkQueue                  graphics_queue;
	u32                      graphics_queue_family;
	void                    *vma_allocator;

	// Timeline synchronization & frame ring
	VkSemaphore              timeline_semaphore;
	u64                      next_signal_value;
	u64                      frame_index;
	u64                      submitted_this_frame;
	R_VK_FrameResources      frames[R_VK_MAX_FRAMES_IN_FLIGHT];
	VkCommandPool            single_time_pool;

	// Global bindless descriptor heap
	VkDescriptorPool         descriptor_pool;
	VkDescriptorSetLayout    bindless_set_layout;
	VkDescriptorSet          bindless_set;
	VkPipelineLayout         global_pipeline_layout;
	VkSampler                global_samplers[R_VK_GlobalSampler_Count];
	u32                      next_free_texture_index;

	// Pipeline registry
	R_VK_PipelineRegistry    pipeline_registry;

	// TODO: Remove this
	u8	ui_shader_id;
} R_VK_State;


extern R_VK_State r_vk_state;

////////////////////////////////
//~ QOL Helpers

void            r_vk_buffer_create(const R_VK_BufferInfo *info, R_VK_Buffer *out_buffer);
void            r_vk_buffer_destroy(R_VK_Buffer *buffer);

void            r_vk_image_create(const R_VK_ImageInfo *info, R_VK_Image *out_image);
void            r_vk_image_destroy(R_VK_Image *image);

void            r_vk_cmd_transition_image(VkCommandBuffer cmd, const R_VK_ImageTransition *info);

VkCommandBuffer r_vk_cmd_begin_single(void);
void            r_vk_cmd_end_single(VkCommandBuffer cmd);

////////////////////////////////
//~ Backend Hooks

void     r_init();
R_Handle r_window_equip(WM_Window window);
void     r_window_unequip(WM_Window window, R_Handle window_equip);

void     r_vk_window_recreate_swapchain(R_VK_Window *win, u32 width, u32 height);
