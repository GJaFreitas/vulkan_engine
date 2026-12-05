### Critical Rules for Pipeline Registry & Dynamic State
1. **Always zero-initialize `R_VK_PipelineKey`:** Use `R_VK_PipelineKey key = { .shader_id = ..., ... };` so `_pad` bits are guaranteed `0` for `key.raw == cached.raw`.
2. **Always set dynamic state after binding a graphics pipeline:** Because `CULL_MODE`, `FRONT_FACE`, `DEPTH_TEST_ENABLE`, `DEPTH_WRITE_ENABLE`, `DEPTH_COMPARE_OP`, `PRIMITIVE_TOPOLOGY`, and `DEPTH_BIAS` are declared dynamic on the pipeline, call `r_vk_cmd_set_default_dynamic_state(cmd, ...)` once after `vkCmdBindPipeline` before issuing `vkCmdDraw*`.
3. **Pass attachment rules:**
   - `R_VK_PassType_Main`: `colorAttachmentCount = 1`, `depthAttachmentFormat = VK_FORMAT_D32_SFLOAT`
   - `R_VK_PassType_Shadow`: `colorAttachmentCount = 0`, `depthAttachmentFormat = VK_FORMAT_D32_SFLOAT`
   - `R_VK_PassType_UI`: `colorAttachmentCount = 1`, `depthAttachmentFormat = VK_FORMAT_UNDEFINED`

---

## 5. Ryan Fleury Frontend/Backend Data Flow

```text
┌─────────────────────────────────────────────────────────────────────────┐
│ FRONTEND (render_core.h / render_core.c) — Zero Vulkan/OS headers       │
│  • Owns per-frame Arena (`r_begin_frame` resets it)                     │
│  • Builds `R_PassList` -> `R_Pass` (UI, Geo3D, Blur...)                 │
│  • Inside `R_PassKind_UI`: `R_BatchGroup2DList` -> `R_BatchGroup2D`     │
│  • Inside each batch: chunked arrays of `R_Rect2DInst`                  │
└───────────────────────────────────┬─────────────────────────────────────┘
                                    │ r_window_submit(win, equip, &passes)
                                    ▼
┌─────────────────────────────────────────────────────────────────────────┐
│ BACKEND (vk_core.c)                                                     │
│  • Streams `R_Rect2DInst` batches into `frame->upload_buffer` (BDA)     │
│  • Writes `VkDrawIndirectCommand` (`vertexCount = 4`, `instanceCount`)  │
│  • Binds `bindless_set` + UI Uber-Pipeline (`Premultiplied`, `Pass_UI`) │
│  • Pushes `{ viewport_size, instance_buffer_addr }` (128B Push Const)   │
│  • Fires `vkCmdDrawIndirect`                                            │
└─────────────────────────────────────────────────────────────────────────┘
```

### Unified 2D UI Instance (`R_Rect2DInst`)
Handles boxes, gradients, rounded corners, hollow borders, drop shadows, textured icons, and later Slug text in one shader via `gl_VertexIndex` (`0..3` `TRIANGLE_STRIP`) + `gl_InstanceIndex`:
```c
typedef struct R_Rect2DInst
{
	Vec2F32 dst_p0, dst_p1;   // Screen-space min/max
	Vec2F32 src_p0, src_p1;   // UV min/max
	Vec4F32 colors[4];        // Corner colors (TL, BL, TR, BR)
	f32     corner_radii[4];  // Per-corner radius in px
	f32     border_thickness; // 0 = filled, >0 = border ring
	f32     edge_softness;    // Anti-aliasing / shadow blur in px
	u32     tex_id;           // Bindless texture index (0 = 1x1 white)
	u32     sampler_id;       // Bindless sampler index
	u32     flags;            // OmitTexture, Shadow, SlugText, etc.
	u32     _pad;
} R_Rect2DInst;
```

### Bindless Texture Arena Model
- Vulkan descriptor array capacity is fixed at descriptor-set creation (`R_VK_MAX_BINDLESS_TEXTURES = 4096` or `16384`), using `VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT`.
- Unpopulated slots cost zero `VkImage` memory.
- Manage indices on the CPU with a **bump cursor + free-list** (`free_indices[]`), returning released indices to the free-list 2 frames later via the per-frame graveyard.

---

## 6. Single-Frame Vulkan Execution Timeline

1. **`r_begin_frame()` (Global Start)**
   - Select `frame_idx = frame_index % R_VK_MAX_FRAMES_IN_FLIGHT`.
   - Wait on `timeline_semaphore` for `wait_value = signal_value - R_VK_MAX_FRAMES_IN_FLIGHT`.
   - `vkResetCommandPool`, reset `frame->upload_offset = 0`, flush deferred-deletion graveyard for this frame slot.

2. **`r_window_begin_frame(window, window_equip)` (Per Window)**
   - Check window size / `win->swapchain_dirty` -> call `r_vk_window_recreate_swapchain(win, width, height)` (skips if `0x0` minimized).
   - `vkAcquireNextImageKHR` (signaling `frame->image_acquired_semaphore`).
   - `vkBeginCommandBuffer`.
   - **Barrier 1:** Transition `win->images[img_idx]` from `UNDEFINED` -> `COLOR_ATTACHMENT_OPTIMAL`.

3. **Frontend UI / World Build (CPU)**
   - Push `R_Rect2DInst` / draw items into `R_PassList` on the frontend frame arena.

4. **`r_window_submit(window, window_equip, &passes)` (Per Window)**
   - `vkCmdBeginRendering` targeting `win->image_views[img_idx]`.
   - `vkCmdBindDescriptorSets` (`r_vk_state.bindless_set`).
   - Walk passes: copy instances & indirect commands into `frame->upload_buffer`, bind pipeline + set dynamic state, push BDA addresses, call `vkCmdDrawIndirect` / `vkCmdDrawIndexedIndirectCount`.
   - `vkCmdEndRendering`.

5. **`r_window_end_frame(window, window_equip)` (Per Window)**
   - **Barrier 2:** Transition `win->images[img_idx]` from `COLOR_ATTACHMENT_OPTIMAL` -> `PRESENT_SRC_KHR`.
   - `vkEndCommandBuffer`.
   - `vkQueueSubmit2`: waits on `image_acquired_semaphore`, signals `win->render_complete_semaphores[img_idx]` + `timeline_semaphore` (`signal_value`).
   - `vkQueuePresentKHR` waiting on `win->render_complete_semaphores[img_idx]`.

6. **`r_end_frame()` (Global End)**
   - Increment `frame_index += 1` and `next_signal_value += 1`.


## 7. Multi-Threaded & GPU Compute Architecture

### Ownership Matrix
| Thread / Queue | Owns | Sync Rule |
| :--- | :--- | :--- |
| **Sim / Worker Threads** | Game state, AI, CPU broadphase, Frontend `Arena` (`R_PassList`) | Workers write to disjoint slices; join before handing immutable `R_RenderFramePacket` to Render Thread. |
| **1 Render Thread** | `VkDevice`, `VkCommandPool`s, `VkQueue`s, `VmaAllocator`, Swapchains, Upload Ring | Sole thread calling `vkQueueSubmit2` / `vkQueuePresentKHR` / `vkUpdateDescriptorSets`. |
| **GPU Compute + Graphics** | Device-local physics/culling buffers, indirect command buffers, textures | Synchronized via `VkBufferMemoryBarrier2` (same queue) or Timeline Semaphores (async compute). |

### The Only 3 Sync Points
- **Sync A (CPU Sim -> Render):** Double-buffered `R_RenderFramePacket` ring; Sim never touches Frame `N`'s arena after handoff until 2 frames later. Background asset loaders push decoded textures/meshes onto an MPSC queue drained by the Render Thread at `r_begin_frame`.
- **Sync B (GPU Compute -> Graphics):** Single `VkBufferMemoryBarrier2` (`COMPUTE_SHADER_BIT | SHADER_WRITE_BIT` -> `DRAW_INDIRECT_BIT | INDIRECT_COMMAND_READ_BIT` + `VERTEX_SHADER_BIT | SHADER_READ_BIT`) on the unified graphics/compute queue (or a `compute_timeline` semaphore if split onto an async compute queue later).
- **Sync C (GPU -> CPU Ring Reuse):** `vkWaitSemaphores` on `timeline_semaphore` at the top of `r_begin_frame`.

---
