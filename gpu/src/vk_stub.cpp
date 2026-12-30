#include <gpu/vk.h>
#include <cstdio>

VulkanRenderer::~VulkanRenderer() { shutdown(); }

bool VulkanRenderer::init(const GpuConfig& cfg) {
    std::fprintf(stdout, "[gpu] Vulkan renderer stub init %ux%u vsync=%d\n", cfg.width, cfg.height, (int)cfg.vsync);
    std::fprintf(stdout, "[gpu] TODO: create instance/device/swapchain, translate RSX->Vulkan, SPIR-V shaders\n");
    initialized_ = true;
    return true;
}

void VulkanRenderer::shutdown() {
    if (!initialized_) return;
    std::fprintf(stdout, "[gpu] shutdown\n");
    initialized_ = false;
}

bool VulkanRenderer::frame() {
    if (!initialized_) return false;
    // TODO: RSX command buffer execution + present.
    return true;
}
