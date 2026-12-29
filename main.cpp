#include <vulkan/vulkan.h>
#include <cstdio>
#include <vector>
#include <cstring>
#include <algorithm>
#include "platform.h"

bool getDeviceSpecifications(VkPhysicalDevice device, VkSurfaceKHR surface, VkSurfaceCapabilitiesKHR *capability, std::vector<VkSurfaceFormatKHR> *colorFormats, std::vector<VkPresentModeKHR> *presentModes)
{
    VkResult getCapabilityRes = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface, capability);

    uint32_t colorFormatCount;
    VkResult getColorFormatRes = vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &colorFormatCount, nullptr);
    colorFormats->resize(colorFormatCount);
    VkResult setColorFormatRes = vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &colorFormatCount, colorFormats->data());

    uint32_t presentFormatCount;
    VkResult getPresentFormatRes = vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentFormatCount, nullptr);
    presentModes->resize(presentFormatCount);
    getPresentFormatRes = vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentFormatCount, presentModes->data());
    return (getCapabilityRes | getColorFormatRes | getPresentFormatRes | setColorFormatRes) == VK_SUCCESS;
}

void printSpecifications(VkSurfaceCapabilitiesKHR *capability, std::vector<VkSurfaceFormatKHR> *colorFormats, std::vector<VkPresentModeKHR> *presentModes)
{
    std::printf("Min image count: %u\n", capability->minImageCount);
    std::printf("Max image count: %u\n", capability->maxImageCount);
    std::printf("Current extent: width %u - height %u\n", capability->currentExtent.width, capability->currentExtent.height);
    std::printf("Max image extent: width %u - height %u\n", capability->maxImageExtent.width, capability->maxImageExtent.height);
    std::printf("Min image extent: width %u - height %u\n", capability->minImageExtent.width, capability->minImageExtent.height);
    for (VkSurfaceFormatKHR format : *colorFormats)
    {
        std::printf("Format: %d, Color space: %d\n", format.format, format.colorSpace);
    }
    for (VkPresentModeKHR mode : *presentModes)
    {
        std::printf("Present mode: %d\n", mode);
    }
}

VkExtent2D getSwapchainExtent(Window *window, VkSurfaceCapabilitiesKHR *capability)
{
    if (capability->currentExtent.width == 0xFFFFFFFF)
    {
        uint32_t frameBufferWidth, frameBufferHeight;
        platform_getFramebufferSize(window, &frameBufferWidth, &frameBufferHeight);
        VkExtent2D extent;
        extent.width = std::clamp(frameBufferWidth, capability->minImageExtent.width, capability->maxImageExtent.width);
        extent.height = std::clamp(frameBufferHeight, capability->minImageExtent.height, capability->maxImageExtent.height);
        return extent;
    }
    return capability->currentExtent;
}

VkSurfaceFormatKHR getColorFormat(const std::vector<VkSurfaceFormatKHR> *colorFormats, VkFormat prefColorFormat, VkColorSpaceKHR prefColorSpace)
{
    for (VkSurfaceFormatKHR colorFormat : *colorFormats)
        if (colorFormat.format == prefColorFormat && colorFormat.colorSpace == prefColorSpace)
            return colorFormat;
    return colorFormats->at(0);
}

VkPresentModeKHR getPresentMode(const std::vector<VkPresentModeKHR> *presentModes, VkPresentModeKHR prefPresentMode, VkPresentModeKHR fallbackMode)
{
    for (VkPresentModeKHR mode : *presentModes)
        if (mode == prefPresentMode)
            return mode;
    return fallbackMode;
}

uint32_t getImageCount(uint32_t minImageCount, uint32_t maxImageCount)
{
    return (maxImageCount == 0 || minImageCount < maxImageCount) ? minImageCount + 1 : maxImageCount;
}

std::vector<VkExtensionProperties> getDeviceExtensionNames(VkPhysicalDevice device)
{
    uint32_t extensionPropertyCount;
    vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionPropertyCount, nullptr);
    std::vector<VkExtensionProperties> deviceExtensionProperties(extensionPropertyCount);
    vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionPropertyCount, deviceExtensionProperties.data());
    return deviceExtensionProperties;
}

std::vector<VkImage> getSwapchainImages(VkDevice device, VkSwapchainKHR swapchain)
{
    uint32_t swapchainImageCount;
    vkGetSwapchainImagesKHR(device, swapchain, &swapchainImageCount, nullptr);
    std::vector<VkImage> swapchainImages(swapchainImageCount);
    vkGetSwapchainImagesKHR(device, swapchain, &swapchainImageCount, swapchainImages.data());
    return swapchainImages;
}

bool doesDeviceSupportSwapchain(VkPhysicalDevice device)
{
    std::vector<VkExtensionProperties> deviceExtensionProperties = getDeviceExtensionNames(device);
    for (VkExtensionProperties prop : deviceExtensionProperties)
        if (std::strcmp(prop.extensionName, VK_KHR_SWAPCHAIN_EXTENSION_NAME) == 0)
            return true;
    return false;
}

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    VkApplicationInfo appInfo{};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.apiVersion = VK_API_VERSION_1_3;

    std::vector<const char *> layerNames = {"VK_LAYER_KHRONOS_validation"};
    uint32_t layerCount = layerNames.size();

    Window *window = platform_createWindow(100, 100, "SIUU");

    if (window == nullptr)
    {
        std::puts("platform_createWindow failed");
        return 1;
    }

    uint32_t instanceExtensionNameCount;
    const char *const *names = platform_getInstanceExtensionNames(&instanceExtensionNameCount);
    std::vector<const char *> instanceExtensionNames(names, names + instanceExtensionNameCount);
    VkInstanceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    info.pApplicationInfo = &appInfo;
    info.enabledLayerCount = layerCount;
    info.ppEnabledLayerNames = layerNames.data();
    info.enabledExtensionCount = instanceExtensionNameCount;
    info.ppEnabledExtensionNames = instanceExtensionNames.data();

    VkInstance instance;
    if (vkCreateInstance(&info, nullptr, &instance) != VK_SUCCESS)
    {
        platform_destroyWindow(window);
        std::puts("vkCreateInstance failed");
        return 1;
    }

    VkSurfaceKHR surface;
    VkResult createSurfaceRes = platform_createWindowSurface(window, instance, &surface);
    if (createSurfaceRes != VK_SUCCESS)
    {
        std::puts("platform_createWindowSurface failed");
        vkDestroyInstance(instance, nullptr);
        platform_destroyWindow(window);
        return 1;
    }

    uint32_t count = 0;
    vkEnumeratePhysicalDevices(instance, &count, nullptr);
    std::vector<VkPhysicalDevice> devices(count);
    vkEnumeratePhysicalDevices(instance, &count, devices.data());
    VkPhysicalDeviceProperties targetGpuProp{};
    VkPhysicalDevice targetGpu = VK_NULL_HANDLE;
    int famIndex = -1;
    for (VkPhysicalDevice d : devices)
    {
        if (!doesDeviceSupportSwapchain(d))
            continue;
        VkPhysicalDeviceProperties p;
        vkGetPhysicalDeviceProperties(d, &p);
        std::printf("GPU: %s\n", p.deviceName);
        uint32_t famCount;
        vkGetPhysicalDeviceQueueFamilyProperties(d, &famCount, nullptr);
        std::vector<VkQueueFamilyProperties> queueFams(famCount);
        vkGetPhysicalDeviceQueueFamilyProperties(d, &famCount, queueFams.data());
        for (uint32_t i = 0; i < famCount; i++)
        {
            VkBool32 isFamSupport = VK_FALSE;
            vkGetPhysicalDeviceSurfaceSupportKHR(d, i, surface, &isFamSupport); // suitable with surface
            if ((queueFams[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0 &&       // can draw
                isFamSupport                                                    // suitable with surface
            )
            {
                famIndex = i;
                targetGpuProp = p;
                targetGpu = d;
                break;
            }
        }
        if (targetGpuProp.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
            break;
    }
    VkDevice device;
    VkQueue queue;
    if (targetGpu == VK_NULL_HANDLE)
    {
        vkDestroySurfaceKHR(instance, surface, nullptr);
        platform_destroyWindow(window);
        vkDestroyInstance(instance, nullptr);
        std::printf("No gpu\n");
        return 1;
    }
    float queuePriorities[] = {1.0f};
    VkDeviceQueueCreateInfo queueInfo{};
    queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueInfo.queueFamilyIndex = famIndex;
    queueInfo.queueCount = 1;
    queueInfo.pQueuePriorities = queuePriorities;

    std::vector<const char *> enabledExtensionNames = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};

    VkDeviceCreateInfo deviceCreateInfo{};
    deviceCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    deviceCreateInfo.queueCreateInfoCount = 1;
    deviceCreateInfo.pQueueCreateInfos = &queueInfo;
    deviceCreateInfo.enabledExtensionCount = enabledExtensionNames.size();
    deviceCreateInfo.ppEnabledExtensionNames = enabledExtensionNames.data();

    VkResult createDeviceRes = vkCreateDevice(targetGpu, &deviceCreateInfo, nullptr, &device);
    if (createDeviceRes != VK_SUCCESS)
    {
        vkDestroySurfaceKHR(instance, surface, nullptr);
        platform_destroyWindow(window);
        vkDestroyInstance(instance, nullptr);
        std::printf("vkCreate error code %d\n", createDeviceRes);
        return 1;
    }

    vkGetDeviceQueue(device, famIndex, 0, &queue);

    VkSurfaceCapabilitiesKHR capability;
    std::vector<VkSurfaceFormatKHR> colorFormats;
    std::vector<VkPresentModeKHR> presentModes;
    bool getSpecRes = getDeviceSpecifications(targetGpu, surface, &capability, &colorFormats, &presentModes);
    if (getSpecRes)
    {
        printSpecifications(&capability, &colorFormats, &presentModes);
    }
    else
    {
        // cleanup
        return 1;
    }
    VkExtent2D swapchainExtent = getSwapchainExtent(window, &capability);

    VkSurfaceFormatKHR colorFormat = getColorFormat(&colorFormats, VK_FORMAT_B8G8R8A8_SRGB, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR);
    VkPresentModeKHR presentMode = getPresentMode(&presentModes, VK_PRESENT_MODE_MAILBOX_KHR, VK_PRESENT_MODE_FIFO_KHR);
    uint32_t imageCount = getImageCount(capability.minImageCount, capability.maxImageCount);

    VkSwapchainCreateInfoKHR swapchainInfo{};
    swapchainInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    swapchainInfo.imageArrayLayers = 1;                               // one picture per image
    swapchainInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;       // one queue family using the images at a time
    swapchainInfo.preTransform = capability.currentTransform;         // not rotate picture
    swapchainInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; // window is not see through
    swapchainInfo.clipped = VK_TRUE;                                  // pixes behind other windows aren't drawn
    swapchainInfo.oldSwapchain = VK_NULL_HANDLE;                      // previous swapchain if this is created due to window resizing
    swapchainInfo.surface = surface;
    swapchainInfo.minImageCount = imageCount;
    swapchainInfo.imageFormat = colorFormat.format;
    swapchainInfo.imageColorSpace = colorFormat.colorSpace;
    swapchainInfo.presentMode = presentMode;
    swapchainInfo.imageExtent = swapchainExtent;
    swapchainInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

    VkSwapchainKHR swapchain;
    VkResult createSwapchainRes = vkCreateSwapchainKHR(device, &swapchainInfo, nullptr, &swapchain);
    if (createSwapchainRes != VK_SUCCESS)
        return 1;

    std::vector<VkImage> swapchainImages = getSwapchainImages(device, swapchain);

    VkCommandPoolCreateInfo commandPoolCreateInfo{};
    commandPoolCreateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    commandPoolCreateInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    commandPoolCreateInfo.queueFamilyIndex = famIndex;

    VkCommandPool commandPool;
    VkResult createCommandPoolRes = vkCreateCommandPool(device, &commandPoolCreateInfo, nullptr, &commandPool);
    if (createCommandPoolRes != VK_SUCCESS)
        return 1;

    std::vector<VkCommandBuffer> commandBuffers(1);
    VkCommandBufferAllocateInfo commandBufferAllocateInfo{};
    commandBufferAllocateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    commandBufferAllocateInfo.commandPool = commandPool;
    commandBufferAllocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    commandBufferAllocateInfo.commandBufferCount = 1;

    VkResult allocateBufferRes = vkAllocateCommandBuffers(device, &commandBufferAllocateInfo, commandBuffers.data());
    if (allocateBufferRes != VK_SUCCESS)
        return 1;

    VkFenceCreateInfo fenceCreateInfo{};
    fenceCreateInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceCreateInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    VkFence fence;
    VkResult fenceCreateRes = vkCreateFence(device, &fenceCreateInfo, nullptr, &fence);
    if (fenceCreateRes != VK_SUCCESS)
        return 1;

    VkSemaphoreCreateInfo semaphoreCreateInfo{};
    semaphoreCreateInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    VkSemaphore acquireImageSemaphore;
    vkCreateSemaphore(device, &semaphoreCreateInfo, nullptr, &acquireImageSemaphore);

    std::vector<VkSemaphore> queueSubmitSemaphores(swapchainImages.size());
    for (size_t i = 0; i < swapchainImages.size(); i++)
        vkCreateSemaphore(device, &semaphoreCreateInfo, nullptr, &queueSubmitSemaphores.at(i));

    while (!platform_windowShouldClose(window))
    {
        platform_pollEvents();

        vkWaitForFences(device, 1, &fence, VK_TRUE, UINT64_MAX);
        vkResetFences(device, 1, &fence);

        uint32_t acquireImageIndex;
        vkAcquireNextImageKHR(device, swapchain, UINT64_MAX, acquireImageSemaphore, VK_NULL_HANDLE, &acquireImageIndex);

        VkCommandBufferBeginInfo commandBufferBeginInfo{};
        commandBufferBeginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        commandBufferBeginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        VkResult beginCommandBufferRes = vkBeginCommandBuffer(commandBuffers[0], &commandBufferBeginInfo);
        if (beginCommandBufferRes != VK_SUCCESS)
            return 1;

        VkResult endCommandBufferRes = vkEndCommandBuffer(commandBuffers[0]);
        if (endCommandBufferRes != VK_SUCCESS)
            return 1;

        VkSubmitInfo submitInfo{};
        VkPipelineStageFlags pipelineStageFlag = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = commandBuffers.data();
        submitInfo.waitSemaphoreCount = 1;
        submitInfo.pWaitSemaphores = &acquireImageSemaphore;
        submitInfo.pWaitDstStageMask = &pipelineStageFlag;
        submitInfo.signalSemaphoreCount = 1;
        submitInfo.pSignalSemaphores = &queueSubmitSemaphores.at(acquireImageIndex);

        VkResult queueSubmitRes = vkQueueSubmit(queue, 1, &submitInfo, fence);
        if (queueSubmitRes != VK_SUCCESS)
            return 1;
        
        VkPresentInfoKHR queuePresentInfo{};
        queuePresentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        queuePresentInfo.waitSemaphoreCount = 1;
        queuePresentInfo.pWaitSemaphores = &queueSubmitSemaphores.at(acquireImageIndex);
        queuePresentInfo.swapchainCount = 1;
        queuePresentInfo.pSwapchains = &swapchain;
        queuePresentInfo.pImageIndices = &acquireImageIndex;

        vkQueuePresentKHR(queue, &queuePresentInfo);
    }

    vkDeviceWaitIdle(device);
    vkDestroyFence(device, fence, nullptr);
    vkDestroySemaphore(device, acquireImageSemaphore, nullptr);
    for (VkSemaphore semaphore : queueSubmitSemaphores)
        vkDestroySemaphore(device, semaphore, nullptr);

    vkDestroyCommandPool(device, commandPool, nullptr);
    vkDestroySwapchainKHR(device, swapchain, nullptr);
    vkDestroyDevice(device, nullptr);
    vkDestroySurfaceKHR(instance, surface, nullptr);
    platform_destroyWindow(window);
    vkDestroyInstance(instance, nullptr);
    return 0;
}
