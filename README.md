# Vulkan Engine

A lightweight rendering engine written in C++ using Vulkan 1.3. This project is built from scratch to explore low-level graphics programming and modern rendering techniques.

## Features

- Vulkan 1.3
- Dynamic Rendering
- Swapchain and Image View management
- Graphics Pipeline creation
- Command Buffers
- GPU synchronization
- GLFW window management
- CMake build system
- Basic triangle rendering

## Requirements

- C++20
- Vulkan SDK
- GLFW
- CMake
- Vulkan 1.3 compatible GPU

## Build

```bash
cmake -S . -B out
cmake --build out
```

## Roadmap

- [x] Vulkan initialization
- [x] Graphics Pipeline
- [x] Triangle rendering
- [ ] Swapchain recreation
- [ ] Vertex and Index Buffers
- [ ] Uniform Buffers
- [ ] Depth Testing
- [ ] Texture loading
- [ ] 3D model rendering
- [ ] Camera system

## Project Status

This project is currently in early development and serves as a personal learning project focused on understanding Vulkan and building a rendering engine from the ground up.
