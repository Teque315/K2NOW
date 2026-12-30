#pragma once
#include <cstdint>
// Vulkan renderer interface (scaffold). The real implementation translates RSX command
// buffers and the game's shader programs to Vulkan/SPIR-V. No AVX2 code.

struct GpuConfig {
    uint32_t width = 1280;
    uint32_t height = 720;
    bool vsync = true;
};

class VulkanRenderer {
public:
    VulkanRenderer() = default;
    ~VulkanRenderer();
    bool init(const GpuConfig& cfg);
    void shutdown();
    bool frame(); // placeholder: acquire/present
    const char* backend_name() const { return "vulkan-stub"; }
private:
    bool initialized_ = false;
};
