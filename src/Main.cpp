#include <iostream>

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <vulkan/vulkan.h>

void CheckError(VkResult result, std::string message);

int main(int argc, char* argv[]) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL_Init Error: " << SDL_GetError() << std::endl;
        return -1;
    }

    SDL_Window* window = SDL_CreateWindow("MDPVI", 800, 600, SDL_WINDOW_VULKAN);
    if (!window) {
        std::cerr << "SDL_CreateWindow Error: " << SDL_GetError() << std::endl;
        SDL_Quit();
        return -1;
    }
    SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);

    int window_width, window_height;
    SDL_GetWindowSizeInPixels(window, &window_width, &window_height);

    unsigned int extensionCount;
    const char* const* extensionNames = SDL_Vulkan_GetInstanceExtensions(&extensionCount);

    const char* validation = "VK_LAYER_KHRONOS_validation";
    const char* const* validationNames = &validation;

    VkResult result;

    /*----------------------------Vulkan Instance and Surface-------------------------------------------*/
    VkInstance instance;
    VkApplicationInfo appInfo = {};
    appInfo.apiVersion = VK_API_VERSION_1_3;
    appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.pApplicationName = "MDPVI";
    appInfo.pEngineName = "MDPVI Engine";
    appInfo.pNext = nullptr;
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;

    VkInstanceCreateInfo instanceCreateInfo = {};
    instanceCreateInfo.pNext = nullptr;
    instanceCreateInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instanceCreateInfo.flags = 0;
    instanceCreateInfo.pApplicationInfo = &appInfo;
    instanceCreateInfo.enabledExtensionCount = extensionCount;
    instanceCreateInfo.enabledLayerCount = 1;
    instanceCreateInfo.ppEnabledExtensionNames = extensionNames;
    instanceCreateInfo.ppEnabledLayerNames = validationNames;

    result = vkCreateInstance(&instanceCreateInfo, nullptr, &instance);
    CheckError(result, "Create Instance");

    VkSurfaceKHR surface = VK_NULL_HANDLE;
    if (SDL_Vulkan_CreateSurface(window, instance, nullptr, &surface)) {
        std::cout << "Create Surface" << std::endl;
    }

    /*-----------------Vulkan Device-----------------------------------------*/
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;

    unsigned int deviceCount;
    vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);

    const unsigned int devicesNum = deviceCount;
    VkPhysicalDevice devices[devicesNum];
    vkEnumeratePhysicalDevices(instance, &deviceCount, devices);

    unsigned int graphicsIndex = -1;
    unsigned int presentIndex = -1;

    for (unsigned int i = 0; i < deviceCount; i++) {
        VkPhysicalDeviceProperties deviceProperties;
        vkGetPhysicalDeviceProperties(devices[i], &deviceProperties);

        std::cout << "GPU " << i << ": " << deviceProperties.deviceName << std::endl;

        unsigned int queueFamilyCount;
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &queueFamilyCount, nullptr);

        const unsigned int queueFamiliesNum = queueFamilyCount;
        VkQueueFamilyProperties queueFamilies[queueFamiliesNum];
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &queueFamilyCount, queueFamilies);

        for (unsigned int j = 0; j < queueFamilyCount; j++) {
            if (queueFamilies[j].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
                graphicsIndex = j;
            }

            VkBool32 supported = false;
            vkGetPhysicalDeviceSurfaceSupportKHR(devices[i], j, surface, &supported);
            if (supported) {
                presentIndex = j;
            }

            if ((graphicsIndex != -1) && (presentIndex != -1)) {
                physicalDevice = devices[i];
                std::cout << "Selected GPU " << i << ": " << deviceProperties.deviceName << std::endl;
            }
        }

        if (physicalDevice != VK_NULL_HANDLE) {
            break;
        }
    }

    if (physicalDevice == VK_NULL_HANDLE) {
        std::cout << "Filed to find a suitable GPU" << std::endl;
    }

    std::cout << "Graphics Index: " << graphicsIndex << std::endl;
    std::cout << "Present Index: " << presentIndex << std::endl;

    VkDevice device;
    VkDeviceQueueCreateInfo dqCreateInfo[2];//0: Graphics 1: Present
    float queuePriority = 1.0f;

    for (unsigned int i = 0; i < 2; i++) {
        dqCreateInfo[i].pNext = nullptr;
        dqCreateInfo[i].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        dqCreateInfo[i].flags = 0;
        dqCreateInfo[i].pQueuePriorities = &queuePriority;
        dqCreateInfo[i].queueCount = 1;
    }

    dqCreateInfo[0].queueFamilyIndex = graphicsIndex;
    dqCreateInfo[1].queueFamilyIndex = presentIndex;

    const char* deviceExtensions[] = {
        VK_KHR_SWAPCHAIN_EXTENSION_NAME
    };

    VkPhysicalDeviceFeatures deviceFeatures = {};

    VkDeviceCreateInfo dCreateInfo;
    dCreateInfo.pNext = nullptr;
    dCreateInfo.enabledExtensionCount = sizeof(deviceExtensions) / sizeof(deviceExtensions[0]);
    dCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    dCreateInfo.enabledLayerCount = 0;
    dCreateInfo.flags = 0;
    dCreateInfo.ppEnabledExtensionNames = deviceExtensions;
    dCreateInfo.ppEnabledLayerNames = nullptr;
    dCreateInfo.pEnabledFeatures = &deviceFeatures;

    if (graphicsIndex == presentIndex) {
        dCreateInfo.pQueueCreateInfos = &dqCreateInfo[0];
        dCreateInfo.queueCreateInfoCount = 1;
    }
    else {
        dCreateInfo.pQueueCreateInfos = dqCreateInfo;
        dCreateInfo.queueCreateInfoCount = 2;
    }

    result = vkCreateDevice(physicalDevice, &dCreateInfo, nullptr, &device);
    CheckError(result, "Create Logical Device");

    VkQueue graphicsQueue;
    VkQueue presentQueue;

    vkGetDeviceQueue(device, graphicsIndex, 0, &graphicsQueue);
    vkGetDeviceQueue(device, presentIndex, 0, &presentQueue);

    /*SwapChain and ImageView---------------------------------------------------------------------------------*/
    VkSurfaceCapabilitiesKHR capabilities;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &capabilities);

    //Format
    unsigned int formatCount;
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, nullptr);

    const unsigned int formatsNum = formatCount;
    VkSurfaceFormatKHR formats[formatsNum];
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, formats);

    VkSurfaceFormatKHR surfaceFormat = formats[0];
    for (unsigned int i = 0; i < formatCount; i++) {
        if (formats[i].format == VK_FORMAT_R8G8B8A8_SRGB &&
            formats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            surfaceFormat = formats[i];
        }
    }

    //Present Mode
    unsigned int presentModeCount;
    vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &presentModeCount, nullptr);

    const unsigned int presentModesNum = presentModeCount;
    VkPresentModeKHR presentModes[presentModesNum];
    vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &presentModeCount, presentModes);

    VkPresentModeKHR surfacePresentMode = VK_PRESENT_MODE_IMMEDIATE_KHR;
    for (unsigned int i = 0;i < presentModeCount; i++) {
        if (presentModes[i] == VK_PRESENT_MODE_MAILBOX_KHR) {
            surfacePresentMode = presentModes[i];
        }
    }

    //Extent
    VkExtent2D spExtent = capabilities.currentExtent;
    spExtent.width = window_width;
    spExtent.height = window_height;

    unsigned int imageCount = capabilities.minImageCount + 1;
    if (capabilities.maxImageCount > 0 && imageCount > capabilities.maxImageCount) {
        imageCount = capabilities.maxImageCount;
    }

    //SwapChain
    VkSwapchainCreateInfoKHR spCreateInfo;
    spCreateInfo.pNext = nullptr;
    spCreateInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    spCreateInfo.flags = 0;
    spCreateInfo.minImageCount = imageCount;
    spCreateInfo.clipped = VK_TRUE;
    spCreateInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    spCreateInfo.imageArrayLayers = 1;
    spCreateInfo.imageColorSpace = surfaceFormat.colorSpace;
    spCreateInfo.imageExtent = spExtent;
    spCreateInfo.imageFormat = surfaceFormat.format;

    uint32_t queueFamilyIndices[2] = {graphicsIndex, presentIndex};
    if (graphicsIndex != presentIndex) {
        spCreateInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        spCreateInfo.queueFamilyIndexCount = 2;
        spCreateInfo.pQueueFamilyIndices = queueFamilyIndices;
    }
    else {
        spCreateInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }

    spCreateInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    spCreateInfo.oldSwapchain = VK_NULL_HANDLE;
    spCreateInfo.presentMode = surfacePresentMode;
    spCreateInfo.preTransform = capabilities.currentTransform;
    spCreateInfo.surface = surface;

    VkSwapchainKHR swapChain;
    result = vkCreateSwapchainKHR(device, &spCreateInfo, nullptr, &swapChain);
    CheckError(result, "Create Swap Chain");

    /*Image View*/
    vkGetSwapchainImagesKHR(device, swapChain, &imageCount, nullptr);

    const unsigned int imagesNum = imageCount;
    VkImage spImages[imagesNum];
    vkGetSwapchainImagesKHR(device, swapChain, &imageCount, spImages);

    VkImageView spImagesView[imagesNum];
    for (unsigned int i = 0;i < imageCount; i++) {
        VkImageViewCreateInfo ivCreateInfo;
        ivCreateInfo.pNext = nullptr;
        ivCreateInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        ivCreateInfo.flags = 0;
        ivCreateInfo.format = surfaceFormat.format;
        ivCreateInfo.image = spImages[i];
        ivCreateInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;

        ivCreateInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        ivCreateInfo.subresourceRange.baseMipLevel = 0;
        ivCreateInfo.subresourceRange.levelCount = 1;
        ivCreateInfo.subresourceRange.baseArrayLayer = 0;
        ivCreateInfo.subresourceRange.layerCount = 1;

        ivCreateInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
        ivCreateInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
        ivCreateInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
        ivCreateInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;

        result = vkCreateImageView(device, &ivCreateInfo, nullptr, &spImagesView[i]);
        CheckError(result, "Create Swap Chain Image View " + std::to_string(i));
    }

    /*Command Pool*/
    VkCommandPool commandPool;

    VkCommandPoolCreateInfo cpCreateInfo;
    cpCreateInfo.pNext = nullptr;
    cpCreateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    cpCreateInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    cpCreateInfo.queueFamilyIndex = graphicsIndex;

    result = vkCreateCommandPool(device, &cpCreateInfo, nullptr, &commandPool);
    CheckError(result, "Create Command Pool");

    VkCommandBuffer commandBuffer;

    VkCommandBufferAllocateInfo cbaInfo;
    cbaInfo.pNext = nullptr;
    cbaInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cbaInfo.commandBufferCount = 1;
    cbaInfo.commandPool = commandPool;
    cbaInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;

    result = vkAllocateCommandBuffers(device, &cbaInfo, &commandBuffer);
    CheckError(result, "Create Command Buffer");

    /*CPU and GPU Semaphore, Fence*/
    VkSemaphore imageSem, renderSem;
    VkFence flightFen;

    VkSemaphoreCreateInfo semCreateInfo;
    semCreateInfo.pNext = nullptr;
    semCreateInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    semCreateInfo.flags = 0;

    VkFenceCreateInfo fenCreateInfo;
    fenCreateInfo.pNext = nullptr;
    fenCreateInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenCreateInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    result = vkCreateSemaphore(device, &semCreateInfo, nullptr, &imageSem);
    CheckError(result, "Create ImageSem");

    result = vkCreateSemaphore(device, &semCreateInfo, nullptr, &renderSem);
    CheckError(result, "Create renderSem");

    result = vkCreateFence(device, &fenCreateInfo, nullptr, &flightFen);
    CheckError(result, "Create flightFen");

    auto transitionImageLayout = [](VkCommandBuffer cmd, VkImage img, VkImageLayout oldLayout, VkImageLayout newLayout) {
        VkImageMemoryBarrier barrier = {};
        barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        barrier.oldLayout = oldLayout;
        barrier.newLayout = newLayout;
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.image = img;
        barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        barrier.subresourceRange.baseMipLevel = 0;
        barrier.subresourceRange.levelCount = 1;
        barrier.subresourceRange.baseArrayLayer = 0;
        barrier.subresourceRange.layerCount = 1;

        VkPipelineStageFlags srcStage = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
        VkPipelineStageFlags dstStage = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;

        if (oldLayout == VK_IMAGE_LAYOUT_UNDEFINED && newLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL) {
            barrier.srcAccessMask = 0;
            barrier.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
            srcStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
            dstStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        } else if (oldLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL && newLayout == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR) {
            barrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
            barrier.dstAccessMask = 0;
            srcStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
            dstStage = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;
        }

        vkCmdPipelineBarrier(cmd, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
    };

    SDL_Event event;
    bool run = true;
    while (run) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                run = false;
            }
        }

        vkWaitForFences(device, 1, &flightFen, VK_TRUE, UINT64_MAX);
        vkResetFences(device, 1, &flightFen);

        uint32_t imageIndex;
        vkAcquireNextImageKHR(device, swapChain, UINT64_MAX, imageSem, VK_NULL_HANDLE, &imageIndex);

        vkResetCommandBuffer(commandBuffer, 0);

        VkCommandBufferBeginInfo cbbInfo = {};
        cbbInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        vkBeginCommandBuffer(commandBuffer, &cbbInfo);

        transitionImageLayout(commandBuffer, spImages[imageIndex], VK_IMAGE_LAYOUT_UNDEFINED,
                                                                  VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);

        vkEndCommandBuffer(commandBuffer);

        VkSemaphore waitSem[1] = {imageSem};
        VkSemaphore signalSem[1] = { renderSem };
        VkPipelineStageFlags waitStages[1] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};

        VkSubmitInfo submitInfo = {};
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submitInfo.waitSemaphoreCount = 1;
        submitInfo.pWaitSemaphores = waitSem;
        submitInfo.pWaitDstStageMask = waitStages;
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &commandBuffer;
        submitInfo.signalSemaphoreCount = 1;
        submitInfo.pSignalSemaphores = signalSem;

        if (vkQueueSubmit(graphicsQueue, 1, &submitInfo, flightFen) != VK_SUCCESS) {
            std::cout << "Failed to queue submit" << std::endl;
        }

        VkSwapchainKHR swapchains[1] = {swapChain};
        VkPresentInfoKHR presentInfo = {};
        presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        presentInfo.waitSemaphoreCount = 1;
        presentInfo.pWaitSemaphores = signalSem;

        presentInfo.swapchainCount = 1;
        presentInfo.pSwapchains = swapchains;

        presentInfo.pImageIndices = &imageIndex;

        vkQueuePresentKHR(presentQueue, &presentInfo);
    }

    vkDeviceWaitIdle(device);

    vkDestroySemaphore(device, imageSem, nullptr);
    vkDestroySemaphore(device, renderSem, nullptr);
    vkDestroyFence(device, flightFen, nullptr);
    vkDestroyCommandPool(device, commandPool, nullptr);

    for (auto imageView : spImagesView) {
        vkDestroyImageView(device, imageView, nullptr);
    }

    vkDestroySwapchainKHR(device, swapChain, nullptr);
    vkDestroyDevice(device, nullptr);
    SDL_Vulkan_DestroySurface(instance, surface, nullptr);
    vkDestroyInstance(instance, nullptr);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}

void CheckError(VkResult result, std::string message) {
    if (result != VK_SUCCESS) {
        std::cout << "Failed to " << message << "!" << std::endl;
    }
    else {
        std::cout << message << " Successfully!" << std::endl;
    }
}