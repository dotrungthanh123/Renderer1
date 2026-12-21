#pragma once
#include <vulkan/vulkan.h>
#include <cstdint>

struct Window;

Window* platform_createWindow(uint32_t width, uint32_t height, const char* title); // caller receives the window, caller must call platform_destroyWindow
void platform_destroyWindow(Window* window);
const char* const* platform_getInstanceExtensionNames(uint32_t* count); // take no vkInstance since they are required to make an instance, not gotten from one
                                                                        // caller receive the name list, platform release it
VkResult platform_createWindowSurface(const Window* window, VkInstance instance, VkSurfaceKHR* surface);
void platform_getFramebufferSize(const Window* window, uint32_t* width, uint32_t* height);
void platform_pollEvents();
bool platform_shouldWindowClose(const Window* window);