Persistent Mapped Staging Ring Buffer: Keep a host-visible, persistently mapped ring buffer for per-frame dynamic uniforms and CPU-to-GPU uploads—no vkMapMemory/vkUnmapMemory churn every frame.

Deferred Deletion Queue (Per-Frame Graveyard): Push destroyed buffers, images, views, and pipelines into a ring queue keyed by frame-in-flight index, freeing them safely once that frame's fence completes.
