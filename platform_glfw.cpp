#include "platform.h"
#include <GLFW/glfw3.h>

struct Window
{
    GLFWwindow* handle;
};

Window* platform_createWindow(uint32_t width, uint32_t height, const char* title)
{
    int initRes = glfwInit();
    if (initRes != GLFW_TRUE)
        return nullptr;
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    GLFWwindow* handle = glfwCreateWindow(static_cast<int>(width), static_cast<int>(height), title, nullptr, nullptr);
    if (handle == nullptr)
    {
        glfwTerminate();
        return nullptr;
    }
    Window* window = new Window;
    window->handle = handle;
    return window;
}

void platform_destroyWindow(Window* window)
{
    glfwDestroyWindow(window->handle);
    delete window;
    glfwTerminate();
}

const char* const* platform_getInstanceExtensionNames(uint32_t* count)
{
    return glfwGetRequiredInstanceExtensions(count);
}

VkResult platform_createWindowSurface(const Window* window, VkInstance instance, VkSurfaceKHR* surface)
{
    return glfwCreateWindowSurface(instance, window->handle, nullptr, surface);
}

void platform_getFramebufferSize(const Window* window, uint32_t* width, uint32_t* height)
{
    int w, h;
    glfwGetFramebufferSize(window->handle, &w, &h);
    *width = static_cast<uint32_t>(w);
    *height = static_cast<uint32_t>(h);
}

void platform_pollEvents()
{
    glfwPollEvents();
}

bool platform_windowShouldClose(const Window* window)
{
    int closeRes = glfwWindowShouldClose(window->handle);
    return closeRes == GLFW_FALSE;
}