
# Kitten Engine
## A High Performance Multithreaded Vulkan Based Rendering Engine

## Tech Stack Used</br>
**c++**</br>
**Vulkan API(1.3)**</br>
**GLfw**  for window and input management</br>
**Cmake** for the build system</br>
**GLSLC**</br>

## Summary</br>
This engine `Kitten Engine` is a 3D renderer and prototype engine focused on explicit GPU memory management,</br> **multi-threaded secondary command buffer recording**, and multi-pipeline glTF 2.0 scene rendering</br>.
Built without third-party Vulkan wrapper libraries (no `vk-bootstrap` or rendering frameworks; memory allocation is handled directly through `vkAllocateMemory` rather than VMA so every resource lifecycle is explicit). All Vulkan handles (`VkInstance`, `VkDevice`, `VkSwapchainKHR`, `VkRenderPass`, `VkCommandPool`, `VkPipeline`, buffers, images, and sync primitives) are encapsulated in lightweight,  RAII classes to prevent copy and  owned by `App` in deterministic reverse-destruction order

# Follow Along
 if you are interested you can follow along the developemnt step by step through my :->
- **youtube channel**:  **https://www.youtube.com/@navonil_802**
- **email**: **nilallwork2026@outlook.com**, **nilsky2002@outlook.com**

## Engine Working Demo 
▶️ **[Full Walkthrough Video (`demo_two.mp4`)](./engine_pictures/demo_two.mp4)**</br>

##
![Version 1 Baseline](./engine_pictures/picture_version_one.png)*Initial single-threaded milestone: 6-face textured cube (`Set 0`) inside a depth-clamped `xyww` skybox (`Set 2`).*

##

![Crytek Sponza Colonnade rendered in Kitten_Engine](./engine_pictures/pic_four.png)</br>*Rendered sponza 3D having 103 meshes, 69 textures rendered via a dedicated secondary command buffer worker thread with  anisotropic texture sampling, per-primitive `Set 3` descriptor binding, and `alpha < 0.5` fragment discard on foliage and banners*

##

![Damaged Helmet in Sponza](./engine_pictures/pic_one.png)</br>*Separate `GraphicsPipeline` and secondary command pool streaming glTF 2.0 mesh & sRGB albedo maps alongside Sponza.*

##

![Sponza Lion Relief](./engine_pictures/pic_three.png)</br>*Close-up showing  anisotropic mip-0 sampling and node-hierarchy transform composition of the sponza model*

##

![Backrooms Environment](./engine_pictures/pic_two.png)</br>*29-mesh architectural glTF Backrooms environment loaded concurrently in world space alongside Sponza*

##

## Features

- **Vulkan  Pipeline & Synchronization:**
  - Automatic discrete GPU selection (`VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU` with integrated fallback), `VK_FORMAT_B8G8R8A8_SRGB` swapchain preferring `VK_PRESENT_MODE_MAILBOX_KHR` triple-buffering (`FIFO` fallback).

- **Multi-Threaded Secondary Command Buffer Recording:**
  - Thread-isolated `VkCommandPool`s per renderable subsystem to satisfy Vulkan's host-synchronization in parallel.
  - Parallel CPU worker threads (`std::async`) record `VK_COMMAND_BUFFER_LEVEL_SECONDARY` buffers simultaneously using `VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT` and `VkCommandBufferInheritanceInfo`, merged onto the primary command buffer via `vkCmdExecuteCommands`.
- **Explicit GPU Memory, Staging & Descriptor Architecture:**.

- **Custom glTF 2.0 Scene & Asset Loader (`GltfModel`):**
  - Parses both ASCII (`.gltf` + `.bin`) and binary (`.glb`) assets via `tinygltf`, recursively accumulating node hierarchy matrices (`4x4` matrix or `T * R * S` quaternion transforms).
  - Unpacks byte-strided `BufferView` and `Accessor` streams (`POSITION`, `NORMAL`, `TEXCOORD_0`, and `8`/`16`/`32`-bit).
- **Skybox, 2D Overlay & Validation Tooling:**
  - Translation-stripped `position.xyww` skybox pass and  depth writes disabled so skybox fragments fill only background pixels.
  - Screen-space NDC 2D quad overlay layer (`App2DLayer` / `RectStructure`) and automatic `VK_LAYER_KHRONOS_validation` + `VK_EXT_debug_utils` debug messenger registration when validation layers are installed during swapchain recration or else.

---

## Prerequisites to build the project
- A **windows 10 or 11** operating system with a C++20 compiler and should must contain the **Visual Studio 2022+** with *Desktop development with C++* or or **Ninja** + MSVC
- **CMake `3.20+`** and **Git** (required so `FetchContent` can pull GLFW, GLM, `tinygltf`, and Bullet3 on first configure)
- **LunarG Vulkan SDK** installed with the **`VULKAN_SDK`** environment variable set (CMake uses `$ENV{VULKAN_SDK}/Bin` to locate `glslc.exe` for automatic shader compilation)
- Rest the cmakelists shall handle.
- A Vulkan 1.3-capable GPU with up-to-date drivers supporting `samplerAnisotropy`.
##

## HOW TO BUILD THE PROJECT
- Make a `build` folder inside the root folder **./Vulkan_First_Person_Shooter/build**
- And Run the commands from inside the ./build folder in the **terminal**

####  Visual Studio Generator (Default on Windows)

```powershell
cmake ..
cmake --build . --config Release
```

> **Note**: The Shader files would be built directlly from the **CmakeLists** POST_BUILD commands. This the puts the </br>
compilled **`.spv`** files to the executable directory.

> **Note**: Similar to the `.spv` files the POST_BUILD command copies the **`./Resources`** and puts them to the </br>executable directory

## If Build is successfull
> from inside the `./build` directory do these
```powershell
cd engine
cd source
cd Release
.\Kitten_Engine.exe

```
---


## Controls

| Input | Action |
| :--- | :--- |
| **Mouse Move** | Look around (Yaw / Pitch) in Free-Fly mode |
| **`W` / `A` / `S` / `D`** | Move forward, left, backward, right |
| **`E` / `Z`** | Fly vertically Up (`+Y`) / Down (`-Y`) |
| **`Left Shift` / `Right Shift`** | Sprint speed multiplier (applies to horizontal and vertical flight) |
| **`Space`** | Jump |
| **`L`** | Toggle between Free-Fly mode (`GLFW_CURSOR_DISABLED`) and Cursor mode (`GLFW_CURSOR_NORMAL`) |
| **`Esc`** | Wait for GPU idle (`vkDeviceWaitIdle`) and exit cleanly |

---


### Current Limitations:

- Currentlly the Engine doesn't uses the normal textures either `fallback` or from the models beacuse no light caculations are currentlly implemented.
-   `ReflectionDescriptor` is not used. it will be when i will implement the reflection objects
-  `Swapchain Recreation` is not implemented.
-  `Bullet physics library` is integrated but not used. It Will be when i will implemnt the collision detection system.
-  `Uniform Buffer Object` currentlly contains a **bones[200]** matrix it will be used when applying the colission detection and gpu skinning ie `gltf node animation actions`. 

## Future Goals:
- Want to Introduce `lightting`.
- `Shadow Mapping`.
- Object to Object and bullet shot to object `collision` detection systeam. In the engine's </br>
  **GltfModel()** class i had the **minimal bounding** box system initiated,but left to be implemented</br>
  later for the **Collision Detection**.
  
- Want to introduce `First person shooter mechanics`.
- `Enemy navigation` and `Attack` AI probablly going to use `Djikstra Algorithmn` as a **Path Finding Algorithmn**.
- `Enemy Detection` system is also in thought to being implemented.
- Want to introduce `Enemy health Damage` and `user Health Damage` systems.
- And Many more.













