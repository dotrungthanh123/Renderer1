#include <vulkan/vulkan.h>
#include <cstdio>
#include <vector>
#include "platform.h"

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    VkApplicationInfo appInfo{};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.apiVersion = VK_API_VERSION_1_3;

    std::vector<const char *> layerNames = {"VK_LAYER_KHRONOS_validation"};
    uint32_t layerCount = layerNames.size();

    VkInstanceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    info.pApplicationInfo = &appInfo;
    info.enabledLayerCount = layerCount;
    info.ppEnabledLayerNames = layerNames.data();

    VkInstance instance;
    if (vkCreateInstance(&info, nullptr, &instance) != VK_SUCCESS)
    {
        std::puts("vkCreateInstance failed");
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
        VkPhysicalDeviceProperties p;
        vkGetPhysicalDeviceProperties(d, &p);
        std::printf("GPU: %s\n", p.deviceName);
        uint32_t famCount;
        vkGetPhysicalDeviceQueueFamilyProperties(d, &famCount, nullptr);
        std::vector<VkQueueFamilyProperties> queueFams(famCount);
        vkGetPhysicalDeviceQueueFamilyProperties(d, &famCount, queueFams.data());
        for (uint32_t i = 0; i < famCount; i++)
        {
            std::printf("    %u: %u queues, %u flags", i, queueFams[i].queueCount, queueFams[i].queueFlags);
            if ((queueFams[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0)
            {
                famIndex = i;
                targetGpuProp = p;
                targetGpu = d;
                break;
            }
            std::printf("\n");
        }
        std::printf("\n");
        if (targetGpuProp.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
        {
            break;
        }
    }
    VkDevice device;
    VkQueue queue;
    if (targetGpu == VK_NULL_HANDLE)
    {
        std::printf("No gpu\n");
        vkDestroyInstance(instance, nullptr);
        return 1;
    }
    std::printf("Gpu  %s can draw with queue family %i\n", targetGpuProp.deviceName, famIndex);
    float queuePriorities[] = {1.0f};
    VkDeviceQueueCreateInfo queueInfo{};
    queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueInfo.queueFamilyIndex = famIndex;
    queueInfo.queueCount = 1;
    queueInfo.pQueuePriorities = queuePriorities;

    VkDeviceCreateInfo deviceInfo{};
    deviceInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    deviceInfo.queueCreateInfoCount = 1;
    deviceInfo.pQueueCreateInfos = &queueInfo;

    VkResult res = vkCreateDevice(targetGpu, &deviceInfo, nullptr, &device);
    if (res != VK_SUCCESS)
    {
        std::printf("vkCreate error code %d\n", res);
        vkDestroyInstance(instance, nullptr);
        return 1;
    }

    vkGetDeviceQueue(device, famIndex, 0, &queue);

    vkDestroyDevice(device, nullptr);
    vkDestroyInstance(instance, nullptr);
    return 0;
}
