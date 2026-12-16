# MineCraftPlusPlus

A Minecraft Clone in C++. This is a production-grade, high-performance C++ voxel engine built from first principles with modern systems engineering patterns. Designed to achieve a seamless, stutter-free streaming experience through multi-threaded asynchronous pipelining, time-budgeted scheduling, and advanced graphics memory management.

# Setup Command

mkdir -p src/graphics src/world src/physics src/entity src/inventory src/gui assets/shaders assets/textures

## Vendored Libraries

GLFW: Creates the OS application window, manages the OpenGL context, captures raw hardware input (WASD, mouse offsets), and handles frame swapping.

GLAD: Loads physical OpenGL function pointers at runtime. Because GPU drivers vary by vendor (NVIDIA, AMD, Intel), GLAD maps function calls (like glGenBuffers) to driver memory addresses.

GLM: Provides 3D vector and matrix math math utilities (glm::mat4, glm::vec3, glm::perspective, glm::lookAt) matching GLSL shader syntax.

stb_image: Decodes image byte streams (.png, .jpg) into raw RGBA pixel arrays in memory so OpenGL can upload them to VRAM.

FastNoiseLite (FNL): Provides noise functions for terrain and cave generation.

---

## Architecture & Core Systems

### 1. Multi-Threaded Asynchronous Producer-Consumer Pipeline
To completely eliminate frame drops caused by heavy mathematical workloads (multi-octave Perlin noise sampling, cave carving, and ore distribution), procedural chunk generation is decoupled from the main render loop. This allows us to use multiple CPU cores.

* **Background Worker Pool:** Spawns a dedicated pool of background threads matching hardware concurrency upon initialization, allowing CPU-bound tasks to execute concurrently across physical and logical cores.

* **Task Queues & Synchronization:**
  * **`m_genQueue` (Generation Task Queue):** Stores missing chunk coordinates requested by player movement, sorted by radial distance.
  * **`m_completedQueue` (Completion Queue):** Holds fully generated `Chunk` instances produced by background workers, safely passing memory across thread boundaries.
  * **`m_meshQueue` (GPU Upload Queue):** Holds coordinates of chunks whose voxel data is ready in RAM, waiting for the main thread to build their VBO meshes.

* **Mutual Exclusion (`std::mutex`):** A **Mutex** (Mutual Exclusion lock) is a synchronization primitive that grants only one thread access to shared data at a time, preventing data races and memory corruption. The engine utilizes three specialized mutexes:
  * `m_genMutex`: Protects `m_genQueue` when background workers pop tasks and the main thread pushes new generation requests.
  * `m_completedMutex`: Protects `m_completedQueue` during the cross-thread hand-off of generated `Chunk` unique pointers.
  * `m_generatingMutex`: Protects the `m_generating` tracking set to prevent duplicate task scheduling for chunks already in-flight.

* **Condition Variables (`std::condition_variable`):** Worker threads sleep efficiently when idle (`m_cv.wait`), eliminating wasteful CPU polling, and are instantly awakened (`m_cv.notify_all()`) the moment new generation tasks are enqueued.

### 2. Time-Budgeted Task Scheduling (`std::chrono`)

Even with multithreading, GPU mesh uploads (`BuildMesh`) occur on the main OpenGL context thread. To prevent upload spikes:

* The engine uses `<chrono>` (`std::chrono::high_resolution_clock`) to enforce strict per-frame time budgets (e.g., a 1.5ms cap).

* If the time budget is exhausted during mesh processing, the loop breaks gracefully, deferring remaining work to subsequent frames to lock frame rates at maximum refresh capacity.

### 3. Spatial Partitioning & Face-Culling

* **Chunk Grid:** The world is partitioned into 16x128x16 chunks stored in a sparse, hashed hash-map (`std::unordered_map` with a custom coordinate hash).

* **Optimized Face-Culling:** During mesh generation, each block inspects its 6 orthogonal neighbors (+X, -X, +Y, -Y, +Z, -Z). Geometry is generated *only* for faces exposed to air or transparent blocks, slashing vertex counts and GPU memory overhead.

* **Pre-Allocated Vectors:** Vertex buffers (`std::vector<float>`) pre-reserve memory to eliminate dynamic heap reallocations during geometry building.

### 4. Graphical Memory Management & Buffer Orphaning

* **RAII Resource Lifecycle:** Vertex Array Objects (VAO) and Vertex Buffer Objects (VBO) are managed safely via custom `Mesh` destructors, guaranteeing zero GPU memory leaks.

* **Buffer Orphaning (`GL_DYNAMIC_DRAW`):** To eliminate CPU-GPU pipeline stalls during dynamic updates, `glBufferData` is called with `nullptr` prior to `glBufferSubData`. This instructs the OpenGL driver to orphan the old memory buffer asynchronously while the GPU finishes reading it, avoiding CPU synchronization bubbles.

* `vertex.vs`: 3D world vertex shader; transforms chunk vertices by `model`, `view`, and `projection` matrices and passes shading, UV, and grass/leaf tint flags.

* `fragment.fs`: 3D world fragment shader; samples the terrain atlas, applies biome green tinting to grass tops and leaves, and handles leaf/cutout shading.


### 5. Procedural World Generation

* **Multi-Octave Perlin Noise:** Powered by *FastNoiseLite* to generate smooth surface topography and rolling hills.

* **Winding Cave Networks:** Dual 3D Perlin noise samplers (`CAVE_FREQ_XZ`, `CAVE_FREQ_Y`) evaluated against density thresholds carve organic, tubular cave systems.

* **Deterministic Ore Vein Placement:** Custom pseudorandom number generators (`ChunkRNG`) with chunk-specific seeds ensure reproducible, organically embedded ore veins (Coal, Iron, Gold, Lapis, Redstone, Diamond) strictly within solid stone strata.

### 6. GUI

* `UIRenderer.h` / `UIRenderer.cpp`: Low-level 2D renderer; loads GUI PNGs from `assets/gui/` (menu background, buttons, hotbar, selection frame, inventory panel, logo, and 6 heart sprites), draws rects/textures/3-slice buttons/isometric block icons, and provides the built-in 5×7 bitmap font.

* `UIManager.h` / `UIManager.cpp`: High-level UI controller; computes resolution-independent UI scaling, handles click hit-testing and inventory/hotbar item swapping, and draws the Start Menu, Playing HUD, Survival Health Bar, Hotbar, and Inventory Screen.

* `ui.vs`: 2D UI vertex shader; transforms screen-space quads using an orthographic projection matrix.

* `ui.fs`: 2D UI fragment shader; renders either solid-colored quads or textured GUI sprites with alpha discard.
