#include <iostream>

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <vulkan/vulkan.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

typedef struct Vertex
{
    float position[3];
    float color[3];
    float texCoords[2];

} Vertex;

typedef struct Matrix
{
    float data[4][4];
} Matrix;

void CheckError(VkResult result, std::string message);
const char* ReadFile(std::string file, long *size);
VkShaderModule CreateShader(VkDevice device, const char* code, long size);

uint32_t FindMemoryType(VkPhysicalDevice physicalDevice, uint32_t typeFilter, VkMemoryPropertyFlags properties);
void CreateAndAllocateBuffer(VkDevice device,VkPhysicalDevice physicalDevice, 
                  VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties,
                  VkBuffer* buffer, VkDeviceMemory* bufferMemory);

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

    stbi_set_flip_vertically_on_load(1);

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

    /*------------Depth Resources-------------*/
    VkFormat depthFormat = VK_FORMAT_D32_SFLOAT;  

    VkImage depthImage;
    VkImageCreateInfo depthImgInfo{};
    depthImgInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    depthImgInfo.imageType = VK_IMAGE_TYPE_2D;
    depthImgInfo.extent.width = spExtent.width;
    depthImgInfo.extent.height = spExtent.height;
    depthImgInfo.extent.depth = 1;
    depthImgInfo.mipLevels = 1;
    depthImgInfo.arrayLayers = 1;
    depthImgInfo.format = depthFormat;
    depthImgInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    depthImgInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    depthImgInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    depthImgInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    depthImgInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    vkCreateImage(device, &depthImgInfo, nullptr, &depthImage);

    VkMemoryRequirements depthMemReqs;
    vkGetImageMemoryRequirements(device, depthImage, &depthMemReqs);

    VkMemoryAllocateInfo depthAllocInfo{};
    depthAllocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    depthAllocInfo.allocationSize = depthMemReqs.size;
    depthAllocInfo.memoryTypeIndex = FindMemoryType(physicalDevice, depthMemReqs.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

    VkDeviceMemory depthImageMem;
    vkAllocateMemory(device, &depthAllocInfo, nullptr, &depthImageMem);
    vkBindImageMemory(device, depthImage, depthImageMem, 0);

    VkImageView depthImageView;
    VkImageViewCreateInfo depthViewInfo{};
    depthViewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    depthViewInfo.image = depthImage;
    depthViewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    depthViewInfo.format = depthFormat;
    depthViewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
    depthViewInfo.subresourceRange.baseMipLevel = 0;
    depthViewInfo.subresourceRange.levelCount = 1;
    depthViewInfo.subresourceRange.baseArrayLayer = 0;
    depthViewInfo.subresourceRange.layerCount = 1;
    vkCreateImageView(device, &depthViewInfo, nullptr, &depthImageView);

    //Render Pass
    VkAttachmentDescription colorAttachment = {};
    colorAttachment.format = surfaceFormat.format;
    colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
    colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    colorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

    VkAttachmentReference colorAttachRef = {};
    colorAttachRef.attachment = 0;
    colorAttachRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    VkAttachmentDescription depthAttachment{};
    depthAttachment.format = depthFormat;
    depthAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
    depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depthAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    depthAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depthAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    depthAttachment.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkAttachmentReference depthAttachRef{};
    depthAttachRef.attachment = 1; 
    depthAttachRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkAttachmentDescription attachments[2] = {colorAttachment, depthAttachment};

    VkSubpassDescription spDes = {};
    spDes.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    spDes.colorAttachmentCount = 1;
    spDes.pColorAttachments = &colorAttachRef;
    spDes.pDepthStencilAttachment = &depthAttachRef;

    VkSubpassDependency spDep = {};
    spDep.srcSubpass = VK_SUBPASS_EXTERNAL;
    spDep.dstSubpass = 0;
    spDep.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    spDep.srcAccessMask = 0;
    spDep.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    spDep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

    VkRenderPassCreateInfo rpCreateInfo = {};
    rpCreateInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    rpCreateInfo.attachmentCount = 2;
    rpCreateInfo.pAttachments = attachments;
    rpCreateInfo.subpassCount = 1;
    rpCreateInfo.pSubpasses = &spDes;
    rpCreateInfo.dependencyCount = 1;
    rpCreateInfo.pDependencies = &spDep;

    VkRenderPass renderPass;
    result = vkCreateRenderPass(device, &rpCreateInfo, nullptr, &renderPass);
    CheckError(result, "Create Render Pass");

    /*--------Frame Buffers---------*/
    VkFramebuffer frameBuffers[imagesNum];

    for (unsigned int i = 0; i < imagesNum; i++) {
        VkImageView attachments[] = {
            spImagesView[i],
            depthImageView
        };

        VkFramebufferCreateInfo framebufferInfo{};
        framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebufferInfo.renderPass = renderPass;
        framebufferInfo.attachmentCount = 2;
        framebufferInfo.pAttachments = attachments;
        framebufferInfo.width = spExtent.width;
        framebufferInfo.height = spExtent.height;
        framebufferInfo.layers = 1;

        result = vkCreateFramebuffer(device, &framebufferInfo, nullptr, &frameBuffers[i]);
        CheckError(result, "Create Framebuffer " + std::to_string(i));
    }

    /*----------------------------Vertices And Indices------------------------------------------------------*/
    Vertex vertices[4] = {
    {{-0.5f,  0.5f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}},
    {{ 0.5f,  0.5f, 0.0f}, {1.0f, 0.0f, 0.0f}, {1.0f, 0.0f}},
    {{ 0.5f, -0.5f, 0.0f}, {1.0f, 0.0f, 0.0f}, {1.0f, 1.0f}},
    {{-0.5f, -0.5f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 1.0f}}
    };

    unsigned int indices[6] = {
    0, 2, 1,
    0, 3, 2
    };

    VkDeviceSize verticesSize = 4 * sizeof(Vertex);
    VkDeviceSize indicesSize = 6 * sizeof(unsigned int);

    VkBuffer tempBuffer;
    VkDeviceMemory tempBufferMemory;

    //Temp Vertex Buffer
    CreateAndAllocateBuffer(device,physicalDevice, 
                  verticesSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                  &tempBuffer, &tempBufferMemory);

    void* data;
    vkMapMemory(device, tempBufferMemory, 0, verticesSize, 0, &data);
    memcpy(data, vertices, (size_t)verticesSize);
    vkUnmapMemory(device, tempBufferMemory);

    VkBuffer vertexBuffer;
    VkDeviceMemory vertexBufferMemory;

    //Vertex Buffer
    CreateAndAllocateBuffer(device,physicalDevice, 
                  verticesSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                  &vertexBuffer, &vertexBufferMemory);

    //Begin Copy Command
    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandPool = commandPool;
    allocInfo.commandBufferCount = 1;

    VkCommandBuffer tempCommandBuffer;
    vkAllocateCommandBuffers(device, &allocInfo, &tempCommandBuffer);

    VkCommandBufferBeginInfo tempBeginInfo{};
    tempBeginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    tempBeginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

    vkBeginCommandBuffer(tempCommandBuffer, &tempBeginInfo);

    VkBufferCopy copyRegion{};
    copyRegion.size = verticesSize;
    vkCmdCopyBuffer(tempCommandBuffer, tempBuffer, vertexBuffer, 1, &copyRegion);

    //End Copy Command
    vkEndCommandBuffer(tempCommandBuffer);

    VkSubmitInfo tempSubmitInfo{};
    tempSubmitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    tempSubmitInfo.commandBufferCount = 1;
    tempSubmitInfo.pCommandBuffers = &tempCommandBuffer;

    VkFence tempFence;
    VkFenceCreateInfo tempFenceInfo{};
    tempFenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    vkCreateFence(device, &tempFenceInfo, nullptr, &tempFence);

    vkQueueSubmit(graphicsQueue, 1, &tempSubmitInfo, tempFence);
    vkWaitForFences(device, 1, &tempFence, VK_TRUE, UINT64_MAX);

    vkDestroyFence(device, tempFence, nullptr);
    vkFreeCommandBuffers(device, commandPool, 1, &tempCommandBuffer);

    vkDestroyBuffer(device, tempBuffer, nullptr);
    vkFreeMemory(device, tempBufferMemory, nullptr);

    //Temp Index Buffer
    CreateAndAllocateBuffer(device,physicalDevice, 
                  indicesSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                  &tempBuffer, &tempBufferMemory);

    vkMapMemory(device, tempBufferMemory, 0, indicesSize, 0, &data);
    memcpy(data, indices, (size_t)indicesSize);
    vkUnmapMemory(device, tempBufferMemory);

    VkBuffer indexBuffer;
    VkDeviceMemory indexBufferMemory;

    //Index Buffer
    CreateAndAllocateBuffer(device,physicalDevice, 
                  indicesSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                  &indexBuffer, &indexBufferMemory);

    //Begin Copy Command
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandPool = commandPool;
    allocInfo.commandBufferCount = 1;

    vkAllocateCommandBuffers(device, &allocInfo, &tempCommandBuffer);

    tempBeginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    tempBeginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

    vkBeginCommandBuffer(tempCommandBuffer, &tempBeginInfo);

    copyRegion.size = indicesSize;
    vkCmdCopyBuffer(tempCommandBuffer, tempBuffer, indexBuffer, 1, &copyRegion);

    //End Copy Command
    vkEndCommandBuffer(tempCommandBuffer);

    tempSubmitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    tempSubmitInfo.commandBufferCount = 1;
    tempSubmitInfo.pCommandBuffers = &tempCommandBuffer;

    tempFenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    vkCreateFence(device, &tempFenceInfo, nullptr, &tempFence);

    vkQueueSubmit(graphicsQueue, 1, &tempSubmitInfo, tempFence);
    vkWaitForFences(device, 1, &tempFence, VK_TRUE, UINT64_MAX);

    vkDestroyFence(device, tempFence, nullptr);
    vkFreeCommandBuffers(device, commandPool, 1, &tempCommandBuffer);

    vkDestroyBuffer(device, tempBuffer, nullptr);
    vkFreeMemory(device, tempBufferMemory, nullptr);

    //-----------------------------Texture---------------------------------------- 
    int texWidth, texHeight, texChannels;
    stbi_uc* pixels = stbi_load("vulkan.jpeg", &texWidth, &texHeight, &texChannels, STBI_rgb_alpha);
    VkDeviceSize imageSize = texWidth * texHeight * 4;

    CreateAndAllocateBuffer(device, physicalDevice,
        imageSize,
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        &tempBuffer, &tempBufferMemory);

    vkMapMemory(device, tempBufferMemory, 0, imageSize, 0, &data);
    memcpy(data, pixels, (size_t)imageSize);
    vkUnmapMemory(device, tempBufferMemory);

    stbi_image_free(pixels);

    VkImage textureImage;
    VkImageCreateInfo imageInfo{};
    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.extent.width = static_cast<uint32_t>(texWidth);
    imageInfo.extent.height = static_cast<uint32_t>(texHeight);
    imageInfo.extent.depth = 1;
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.format = VK_FORMAT_R8G8B8A8_SRGB; // 匹配 stb 加载的 RGBA
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    imageInfo.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;

    result = vkCreateImage(device, &imageInfo, nullptr, &textureImage);
    CheckError(result, "Create Texture Image");

    VkMemoryRequirements texMemReqs;
    vkGetImageMemoryRequirements(device, textureImage, &texMemReqs);

    VkMemoryAllocateInfo texallocInfo{};
    texallocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    texallocInfo.allocationSize = texMemReqs.size;
    texallocInfo.memoryTypeIndex = FindMemoryType(physicalDevice, texMemReqs.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

    VkDeviceMemory textureImageMemory;
    result = vkAllocateMemory(device, &texallocInfo, nullptr, &textureImageMemory);
    CheckError(result, "Allocate Texture Memory");

    vkBindImageMemory(device, textureImage, textureImageMemory, 0);

    VkCommandBufferAllocateInfo textempAllocInfo{};
    textempAllocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    textempAllocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    textempAllocInfo.commandPool = commandPool;
    textempAllocInfo.commandBufferCount = 1;

    VkCommandBuffer textempCmdBuffer;
    vkAllocateCommandBuffers(device, &textempAllocInfo, &textempCmdBuffer);

    VkCommandBufferBeginInfo textempBegin{};
    textempBegin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    textempBegin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(textempCmdBuffer, &textempBegin);

    // UNDEFINED -> TRANSFER_DST_OPTIMAL
    VkImageMemoryBarrier barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = textureImage;
    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.baseMipLevel = 0;
    barrier.subresourceRange.levelCount = 1;
    barrier.subresourceRange.baseArrayLayer = 0;
    barrier.subresourceRange.layerCount = 1;
    barrier.srcAccessMask = 0;
    barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;

    vkCmdPipelineBarrier(textempCmdBuffer,
        VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        0, 0, nullptr, 0, nullptr, 1, &barrier);

    VkBufferImageCopy texregion{};
    texregion.bufferOffset = 0;
    texregion.bufferRowLength = 0;
    texregion.bufferImageHeight = 0;
    texregion.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    texregion.imageSubresource.mipLevel = 0;
    texregion.imageSubresource.baseArrayLayer = 0;
    texregion.imageSubresource.layerCount = 1;
    texregion.imageOffset = { 0, 0, 0 };
    texregion.imageExtent = { static_cast<uint32_t>(texWidth), static_cast<uint32_t>(texHeight), 1 };

    vkCmdCopyBufferToImage(textempCmdBuffer, tempBuffer, textureImage,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &texregion);

    // 4.3 TRANSFER_DST -> SHADER_READ_ONLY
    barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;

    vkCmdPipelineBarrier(textempCmdBuffer,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
        0, 0, nullptr, 0, nullptr, 1, &barrier);

    vkEndCommandBuffer(textempCmdBuffer);

    VkSubmitInfo texsubmitInfo{};
    texsubmitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    texsubmitInfo.commandBufferCount = 1;
    texsubmitInfo.pCommandBuffers = &textempCmdBuffer;

    VkFence textempFence;
    VkFenceCreateInfo texfenceInfo{};
    texfenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    vkCreateFence(device, &texfenceInfo, nullptr, &textempFence);

    vkQueueSubmit(graphicsQueue, 1, &texsubmitInfo, textempFence);
    vkWaitForFences(device, 1, &textempFence, VK_TRUE, UINT64_MAX);

    vkDestroyFence(device, textempFence, nullptr);
    vkFreeCommandBuffers(device, commandPool, 1, &textempCmdBuffer);
    vkDestroyBuffer(device, tempBuffer, nullptr);
    vkFreeMemory(device, tempBufferMemory, nullptr);

    VkImageView textureImageView;
    VkImageViewCreateInfo viewInfo{};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = textureImage;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = VK_FORMAT_R8G8B8A8_SRGB;
    viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    viewInfo.subresourceRange.baseMipLevel = 0;
    viewInfo.subresourceRange.levelCount = 1;
    viewInfo.subresourceRange.baseArrayLayer = 0;
    viewInfo.subresourceRange.layerCount = 1;

    result = vkCreateImageView(device, &viewInfo, nullptr, &textureImageView);
    CheckError(result, "Create Texture Image View");

    VkSampler textureSampler;
    VkSamplerCreateInfo samplerInfo{};
    samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    samplerInfo.magFilter = VK_FILTER_LINEAR;
    samplerInfo.minFilter = VK_FILTER_LINEAR;
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.anisotropyEnable = VK_FALSE;
    samplerInfo.maxAnisotropy = 1.0f;
    samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    samplerInfo.unnormalizedCoordinates = VK_FALSE;
    samplerInfo.compareEnable = VK_FALSE;
    samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
    samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    samplerInfo.mipLodBias = 0.0f;
    samplerInfo.minLod = 0.0f;
    samplerInfo.maxLod = 1.0f;

    result = vkCreateSampler(device, &samplerInfo, nullptr, &textureSampler);
    CheckError(result, "Create Texture Sampler");

    /*--------------------------Shader---------------------------------------------------------------*/

    long vertexSize, fragmentSize;

    const char* vertexCode = ReadFile("shaders/vert.spv", &vertexSize);
    const char* fragmentCode = ReadFile("shaders/frag.spv", &fragmentSize);

    VkShaderModule vertexMod = CreateShader(device, vertexCode, vertexSize);
    VkShaderModule fragmentMod = CreateShader(device, fragmentCode, fragmentSize);

    VkPipelineShaderStageCreateInfo vssInfo = {};
    vssInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    vssInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
    vssInfo.module = vertexMod;
    vssInfo.pName = "main";

    VkPipelineShaderStageCreateInfo fssInfo = {};
    fssInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    fssInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    fssInfo.module = fragmentMod;
    fssInfo.pName = "main";

    VkPipelineShaderStageCreateInfo shaderStages[2] = {vssInfo, fssInfo};

    /*---------------Uniform------------------*/
    Matrix transform;
    transform.data[0][0] = 1.0f;
    transform.data[0][1] = 0.0f;
    transform.data[0][2] = 0.0f;
    transform.data[0][3] = 0.0f;

    transform.data[1][0] = 0.0f;
    transform.data[1][1] = 1.0f;
    transform.data[1][2] = 0.0f;
    transform.data[1][3] = 0.0f;

    transform.data[2][0] = 0.0f;
    transform.data[2][1] = 0.0f;
    transform.data[2][2] = 1.0f;
    transform.data[2][3] = 0.0f;

    transform.data[3][0] = 0.5f;
    transform.data[3][1] = 0.0f;
    transform.data[3][2] = 0.0f;
    transform.data[3][3] = 1.0f;

    VkBuffer uniBuffer;
    VkDeviceMemory uniBufferMem;

    CreateAndAllocateBuffer(device, physicalDevice, sizeof(Matrix), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT, &uniBuffer, &uniBufferMem);

    vkMapMemory(device, uniBufferMem, 0, sizeof(Matrix), 0, &data);
    memcpy(data, &transform.data[0][0], sizeof(Matrix));
    vkUnmapMemory(device, uniBufferMem);

    VkDescriptorSetLayoutBinding layoutBinding[2] = {};
    layoutBinding[0].binding = 0;
    layoutBinding[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    layoutBinding[0].descriptorCount = 1;
    layoutBinding[0].stageFlags = VK_SHADER_STAGE_VERTEX_BIT;

    layoutBinding[1].binding = 1;
    layoutBinding[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    layoutBinding[1].descriptorCount = 1;
    layoutBinding[1].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayout descLayout;

    VkDescriptorSetLayoutCreateInfo layoutCreateInfo = {};
    layoutCreateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutCreateInfo.bindingCount = 2;
    layoutCreateInfo.pBindings = layoutBinding;  

    vkCreateDescriptorSetLayout(device, &layoutCreateInfo, nullptr, &descLayout);

    VkDescriptorPoolSize poolSize[2] = {};
    poolSize[0].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    poolSize[0].descriptorCount = 1;
    poolSize[1].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    poolSize[1].descriptorCount = 1;

    VkDescriptorPoolCreateInfo poolInfo = {};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.poolSizeCount = 2;
    poolInfo.pPoolSizes = poolSize;    
    poolInfo.maxSets = 1;

    VkDescriptorPool descPool;
    vkCreateDescriptorPool(device, &poolInfo, nullptr, &descPool);

    VkDescriptorSetAllocateInfo _allocInfo = {};
    _allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    _allocInfo.descriptorPool = descPool;       
    _allocInfo.descriptorSetCount = 1;          
    _allocInfo.pSetLayouts = &descLayout;     

    VkDescriptorSet descSet;
    vkAllocateDescriptorSets(device, &_allocInfo, &descSet);

    VkDescriptorBufferInfo bufferInfo = {};
    bufferInfo.buffer = uniBuffer;
    bufferInfo.offset = 0;
    bufferInfo.range = sizeof(Matrix);

    VkDescriptorImageInfo dimageInfo = {};
    dimageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    dimageInfo.imageView = textureImageView;
    dimageInfo.sampler = textureSampler;

    VkWriteDescriptorSet write[2] = {};
    write[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write[0].dstSet = descSet;       
    write[0].dstBinding = 0;      
    write[0].descriptorCount = 1; 
    write[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    write[0].pBufferInfo = &bufferInfo;

    write[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write[1].dstSet = descSet;
    write[1].dstBinding = 1;
    write[1].descriptorCount = 1;
    write[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write[1].pImageInfo = &dimageInfo;

    vkUpdateDescriptorSets(device, 2, write, 0, nullptr);

    /*-----------------------Pipeline---------------------------*/

    VkVertexInputBindingDescription bindingDesc{};
    bindingDesc.binding = 0;
    bindingDesc.stride = sizeof(Vertex);
    bindingDesc.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

    VkVertexInputAttributeDescription attrDescs[3];

    attrDescs[0].binding = 0;
    attrDescs[0].location = 0;          
    attrDescs[0].format = VK_FORMAT_R32G32B32_SFLOAT;
    attrDescs[0].offset = offsetof(Vertex, position);

    attrDescs[1].binding = 0;    
    attrDescs[1].location = 1;          
    attrDescs[1].format = VK_FORMAT_R32G32B32_SFLOAT;
    attrDescs[1].offset = offsetof(Vertex, color);

    attrDescs[2].binding = 0;    
    attrDescs[2].location = 2;          
    attrDescs[2].format = VK_FORMAT_R32G32_SFLOAT;
    attrDescs[2].offset = offsetof(Vertex, texCoords);
    
    VkPipelineVertexInputStateCreateInfo vertexInputCreateInfo = {};
    vertexInputCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInputCreateInfo.vertexBindingDescriptionCount = 1;
    vertexInputCreateInfo.pVertexBindingDescriptions = &bindingDesc;
    vertexInputCreateInfo.vertexAttributeDescriptionCount = 3;
    vertexInputCreateInfo.pVertexAttributeDescriptions = attrDescs;

    VkPipelineInputAssemblyStateCreateInfo inputAssembly = {};
    inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    inputAssembly.primitiveRestartEnable = VK_FALSE;

    VkDynamicState dynamicStates[] = {
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR
    };

    VkPipelineDynamicStateCreateInfo dynaStateCreateInfo = {};
    dynaStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynaStateCreateInfo.dynamicStateCount = sizeof(dynamicStates) / sizeof(dynamicStates[0]);
    dynaStateCreateInfo.pDynamicStates = dynamicStates;

    VkPipelineViewportStateCreateInfo viewportCreateInfo = {};
    viewportCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportCreateInfo.viewportCount = 1;
    viewportCreateInfo.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo rasterCreateInfo = {};
    rasterCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterCreateInfo.depthClampEnable = VK_FALSE;
    rasterCreateInfo.rasterizerDiscardEnable = VK_FALSE;
    rasterCreateInfo.polygonMode = VK_POLYGON_MODE_FILL;
    rasterCreateInfo.lineWidth = 1.0f;
    rasterCreateInfo.cullMode = VK_CULL_MODE_BACK_BIT;
    rasterCreateInfo.frontFace = VK_FRONT_FACE_CLOCKWISE;
    rasterCreateInfo.depthBiasEnable = VK_FALSE;

    VkPipelineMultisampleStateCreateInfo multisampleCreateInfo = {};
    multisampleCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampleCreateInfo.sampleShadingEnable = VK_FALSE;
    multisampleCreateInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineColorBlendAttachmentState colorBlendAttachment{};
    colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                          VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    colorBlendAttachment.blendEnable = VK_FALSE;

    VkPipelineColorBlendStateCreateInfo colorBlending{};
    colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.logicOpEnable = VK_FALSE;
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments = &colorBlendAttachment;

    VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
    pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutInfo.setLayoutCount = 1;                        
    pipelineLayoutInfo.pSetLayouts = &descLayout;                   
    pipelineLayoutInfo.pushConstantRangeCount = 0;

    VkPipelineLayout pipelineLayout;
    result = vkCreatePipelineLayout(device, &pipelineLayoutInfo, nullptr, &pipelineLayout);
    CheckError(result, "Create Pipeline Layout");

    VkPipelineDepthStencilStateCreateInfo depthStencil{};
    depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthStencil.depthTestEnable = VK_TRUE;   
    depthStencil.depthWriteEnable = VK_TRUE;    
    depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;
    depthStencil.depthBoundsTestEnable = VK_FALSE;
    depthStencil.stencilTestEnable = VK_FALSE;

    VkGraphicsPipelineCreateInfo pipelineInfo{};
    pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineInfo.stageCount = 2;
    pipelineInfo.pStages = shaderStages;
    pipelineInfo.pVertexInputState = &vertexInputCreateInfo;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState = &viewportCreateInfo;
    pipelineInfo.pRasterizationState = &rasterCreateInfo;
    pipelineInfo.pMultisampleState = &multisampleCreateInfo;
    pipelineInfo.pDepthStencilState = &depthStencil;
    pipelineInfo.pColorBlendState = &colorBlending;
    pipelineInfo.pDynamicState = &dynaStateCreateInfo;
    pipelineInfo.layout = pipelineLayout;
    pipelineInfo.renderPass = renderPass;
    pipelineInfo.subpass = 0;

    VkPipeline graphicsPipeline;
    result = vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &graphicsPipeline);
    CheckError(result, "Create Graphics Pipeline");


    vkDestroyShaderModule(device, vertexMod, nullptr);
    vkDestroyShaderModule(device, fragmentMod, nullptr);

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

        VkRenderPassBeginInfo renderPassInfo{};
        renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        renderPassInfo.renderPass = renderPass;
        renderPassInfo.framebuffer = frameBuffers[imageIndex];
        renderPassInfo.renderArea.offset = { 0, 0 };
        renderPassInfo.renderArea.extent = spExtent;

        VkClearValue clearValues[2];
        clearValues[0].color = {{0.0f, 0.0f, 0.0f, 1.0f}}; 
        clearValues[1].depthStencil = {1.0f, 0}; 

        renderPassInfo.clearValueCount = 2;
        renderPassInfo.pClearValues = clearValues;

        vkCmdBeginRenderPass(commandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);

        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, graphicsPipeline);

        VkViewport viewport{};
        viewport.x = 0.0f;
        viewport.y = 0.0f;
        viewport.width = static_cast<float>(spExtent.width);
        viewport.height = static_cast<float>(spExtent.height);
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;
        vkCmdSetViewport(commandBuffer, 0, 1, &viewport);

        VkRect2D scissor{};
        scissor.offset = { 0, 0 };
        scissor.extent = spExtent;
        vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

        VkBuffer vertexBuffers[] = { vertexBuffer };
        VkDeviceSize offsets[] = { 0 };
        vkCmdBindVertexBuffers(commandBuffer, 0, 1, vertexBuffers, offsets);
        vkCmdBindIndexBuffer(commandBuffer, indexBuffer, 0, VK_INDEX_TYPE_UINT32);

        vkCmdBindDescriptorSets(commandBuffer, 
                        VK_PIPELINE_BIND_POINT_GRAPHICS,
                        pipelineLayout,
                        0,             
                        1, &descSet,
                        0, nullptr);

         vkCmdDrawIndexed(commandBuffer, 6, 1, 0, 0, 0);

        vkCmdEndRenderPass(commandBuffer);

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

    vkDestroySampler(device, textureSampler, nullptr);
    vkDestroyImageView(device, textureImageView, nullptr);
    vkDestroyImage(device, textureImage, nullptr);
    vkFreeMemory(device, textureImageMemory, nullptr);

    vkDestroyImageView(device, depthImageView, nullptr);
    vkDestroyImage(device, depthImage, nullptr);
    vkFreeMemory(device, depthImageMem, nullptr);
    
    vkDestroyDescriptorPool(device, descPool, nullptr);

    vkDestroyDescriptorSetLayout(device, descLayout, nullptr);

    vkDestroyBuffer(device, uniBuffer, nullptr);
    vkFreeMemory(device, uniBufferMem, nullptr);

    vkDestroyBuffer(device, vertexBuffer, nullptr);
    vkFreeMemory(device, vertexBufferMemory, nullptr);

    vkDestroyBuffer(device, indexBuffer, nullptr);
    vkFreeMemory(device, indexBufferMemory, nullptr);

    for (auto framebuffer : frameBuffers) {
        vkDestroyFramebuffer(device, framebuffer, nullptr);
    }

    vkDestroyPipeline(device, graphicsPipeline, nullptr);
    vkDestroyPipelineLayout(device, pipelineLayout, nullptr);

    vkDestroyRenderPass(device, renderPass, nullptr);

    free((void*)vertexCode);
    free((void*)fragmentCode);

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

const char* ReadFile(std::string file, long *outSize) {
    FILE *fp = fopen(file.c_str(), "rb");
    if (!fp) {
        std::cout << "Failed to open file: " << file << std::endl;
        return NULL;
    }

    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    rewind(fp);

    void* buffer = malloc(size);

    size_t read_count = fread(buffer, 1, size, fp);

    *outSize = size;

    fclose(fp);
    return (const char*)buffer;
}

VkShaderModule CreateShader(VkDevice device, const char* code, long size) {
    VkShaderModuleCreateInfo smCreateInfo = {};
    smCreateInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    smCreateInfo.codeSize = size;
    smCreateInfo.pCode = reinterpret_cast<const uint32_t*>(code);

    VkShaderModule shaderMod;

    VkResult result = vkCreateShaderModule(device, &smCreateInfo, nullptr, &shaderMod);
    CheckError(result, "Create Shader Module, Size: " + std::to_string(size));

    return shaderMod;
}

uint32_t FindMemoryType(VkPhysicalDevice physicalDevice, uint32_t typeFilter, VkMemoryPropertyFlags properties)
{
    VkPhysicalDeviceMemoryProperties memProperties;
    vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memProperties);

    for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
        if ((typeFilter & (1 << i)) && 
            (memProperties.memoryTypes[i].propertyFlags & properties) == properties) {
            return i;
        }
    }
    throw std::runtime_error("No suitable memory type found!");
}

void CreateAndAllocateBuffer(VkDevice device,VkPhysicalDevice physicalDevice, 
                  VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties,
                  VkBuffer* buffer, VkDeviceMemory* bufferMemory)
{
    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = size;                
    bufferInfo.usage = usage; 
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;  

    VkResult result = vkCreateBuffer(device, &bufferInfo, nullptr, buffer);
    CheckError(result, "Create Buffer");

    VkMemoryRequirements memRequirements;
    vkGetBufferMemoryRequirements(device, *buffer, &memRequirements);

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = FindMemoryType(physicalDevice, memRequirements.memoryTypeBits, properties);

    result = vkAllocateMemory(device, &allocInfo, nullptr, bufferMemory);
    CheckError(result, "Allocate Memory");

    vkBindBufferMemory(device, *buffer, *bufferMemory, 0);

}

