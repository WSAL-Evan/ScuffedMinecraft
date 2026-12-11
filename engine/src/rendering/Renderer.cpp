#include <wv/rendering/Renderer.h>

#include <wv/ecs/Position.h>
#include <wv/ecs/Rotation.h>
#include <wv/ecs/EntityView.h>
#include <wv/rendering/Camera.h>
#include <wv/rendering/MeshRenderer.h>

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan.hpp>
#include <spirv_reflect.h>

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_vulkan.h>

#include <vk_mem_alloc.h>

#include <wv/Logger.h>
#include <map>

const std::vector<const char*> validationLayers = {
    "VK_LAYER_KHRONOS_validation"
};

#ifdef NDEBUG
constexpr bool enableValidationLayers = false;
#else
constexpr bool enableValidationLayers = true;
#endif

constexpr int MAX_FRAMES_IN_FLIGHT = 2;

constexpr uint32_t MAX_SETS = 64;

std::vector<const char*> requiredDeviceExtensions = { vk::KHRSwapchainExtensionName, vk::EXTMemoryBudgetExtensionName };

namespace WillowVox
{
    static vk::VertexInputBindingDescription GetVertexBindingDescription()
    {
        return { .binding = 0, .stride = sizeof(Vertex), .inputRate = vk::VertexInputRate::eVertex };
    }

    static std::array<vk::VertexInputAttributeDescription, 2> GetVertexAttributeDescriptions()
    {
        return { {
            {.location = 0, .binding = 0, .format = vk::Format::eR32G32B32Sfloat, .offset = offsetof(Vertex, pos)},
            {.location = 1, .binding = 0, .format = vk::Format::eR32G32Sfloat, .offset = offsetof(Vertex, texCoord)}
        } };
    }

    struct ResourceCreationContext
    {
        vk::CommandPool commandPool;
        vk::CommandBuffer commandBuffer;
        vk::Fence fence;

        ResourceCreationContext(vk::CommandPool cmdp, vk::CommandBuffer cmdb, vk::Fence fence)
            : commandPool(cmdp), commandBuffer(cmdb), fence(fence) {}
    };

    class DeletionQueue
    {
    public:
        void Push(int frameIndex, std::function<void()> destroyFunction)
        {
            std::lock_guard<std::mutex> lock(_mutex);
            _queues[frameIndex].push_back(std::move(destroyFunction));
        }

        void Delete(int frameIndex)
        {
            std::vector<std::function<void()>> resourcesToDelete;
            {
                std::lock_guard<std::mutex> lock(_mutex);
                resourcesToDelete.swap(_queues[frameIndex]);
            }
            for (auto& fn : resourcesToDelete) fn();
        }

    private:
        std::mutex _mutex;
        std::vector<std::function<void()>> _queues[MAX_FRAMES_IN_FLIGHT];
    };

    struct GatherRenderSourceHookIdFunc
    {
        int id;
        GatherRenderSourceFunc func;
    };

    struct DebugUIHookIdFunc
    {
        int id;
        DebugUIFunc func;
    };

    struct Renderer::Impl
    {
        DeletionQueue deletionQueue;

        // Primary resources
        Window* window = nullptr;

        vk::Instance instance = nullptr;
        vk::PhysicalDevice physicalDevice = nullptr;
        vk::Device device = nullptr;

        VmaAllocator allocator;

        // Render variables
        std::mutex queueMutex;
        vk::Queue queue = nullptr;
        uint32_t queueIndex = 0;

        vk::SurfaceKHR surface = nullptr;

        vk::Extent2D swapChainExtent;
        vk::SurfaceFormatKHR swapChainSurfaceFormat;
        vk::SwapchainKHR swapChain = nullptr;
        std::vector<vk::Image> swapChainImages;
        std::vector<vk::ImageView> swapChainImageViews;

        vk::DescriptorPool descriptorPool = nullptr;

        vk::CommandPool renderCommandPool = nullptr;
        std::vector<vk::CommandBuffer> renderCommandBuffers;

        std::vector<vk::Semaphore> presentCompleteSemaphores;
        std::vector<vk::Semaphore> renderFinishedSemaphores;
        std::vector<vk::Fence> drawFences;

        vk::Image depthImage = nullptr;
        VmaAllocation depthImageAlloc = nullptr;
        vk::ImageView depthImageView = nullptr;

        std::atomic<uint32_t> frameIndex = 0;
        uint32_t currentImageIndex = 0;

        vk::ClearValue clearColor = vk::ClearColorValue(0.015f, 0.015f, 0.015f, 1.0f);

        // Resource management variables
        std::shared_mutex resourceMapMutex;
        std::unordered_map<std::thread::id, ResourceCreationContext> resourceCreationContexts;

        vk::Sampler textureSampler = nullptr;

        std::vector<UniformBuffer> cameraUniformBuffers;
        RenderList renderList;

        uint32_t pipelineCount = 0;
        uint32_t drawCount[renderStageCount];

        int gatherRenderSourceHookIdCounter = 0;
        std::vector<GatherRenderSourceHookIdFunc> gatherRenderSourceHooks;
        int debugUIHookIdCounter = 0;
        std::vector<DebugUIHookIdFunc> debugUIHooks;

        // Primary resource functions
        void InitVulkan();
        void CreateSurface();
        void PickPhysicalDevice();
        bool IsDeviceSuitable(const vk::PhysicalDevice& device);
        void CreateLogicalDevice();
        void CreateVmaAllocator();

        // Render variable initialization
        vk::Extent2D ChooseSwapExtent(const vk::SurfaceCapabilitiesKHR& capabilities) const;
        void CreateSwapChain();
        void CreateImageViews();
        void CreateDescriptorPool();
        void CreateCommandPool();
        void CreateDepthResources();
        void CreateTextureSampler();
        void CreateCommandBuffers();
        void CreateSyncObjects();

        void InitImGui();

        // Render functions
        void TransitionSwapChainImageLayout(vk::Image image, vk::ImageLayout oldLayout, vk::ImageLayout newLayout, vk::AccessFlags2 srcAccessMask, vk::AccessFlags2 dstAccessMask, vk::PipelineStageFlags2 srcStageMask, vk::PipelineStageFlags2 dstStageMask, vk::ImageAspectFlags imageAspectFlags);
        void StartRecordCommandBuffer(uint32_t imageIndex);
        void EndRecordCommandBuffer(uint32_t imageIndex);

        void CleanupSwapChain();
        void RecreateSwapChain();

        // Resource management functions
        ResourceCreationContext& GetThreadResourceCreationContext();
    };

    static inline vk::ShaderStageFlags ShaderStagesToVulkan(ShaderStage shaderStages)
    {
        vk::ShaderStageFlags flags;
        if (HasStage(shaderStages, ShaderStage::Vertex))
            flags |= vk::ShaderStageFlagBits::eVertex;
        if (HasStage(shaderStages, ShaderStage::Fragment))
            flags |= vk::ShaderStageFlagBits::eFragment;
        return flags;
    }

    static inline vk::DescriptorType ShaderBindingTypeToVulkan(ShaderBindingType type)
    {
        switch (type)
        {
        case ShaderBindingType::UniformBuffer:
            return vk::DescriptorType::eUniformBuffer;
        case ShaderBindingType::Texture:
            return vk::DescriptorType::eCombinedImageSampler;
        }
        throw std::runtime_error("Unknown shader binding type!");
    }

    static std::vector<vk::DescriptorSetLayoutBinding> ConvertShaderBindingsToVulkan(const std::vector<ShaderBinding>& bindings)
    {
        std::vector<vk::DescriptorSetLayoutBinding> vulkanBindings;
        for (auto& b : bindings)
        {
            vk::DescriptorType type;
            switch (b.type)
            {
            case ShaderBindingType::UniformBuffer:
                type = vk::DescriptorType::eUniformBuffer;
                break;
            case ShaderBindingType::Texture:
                type = vk::DescriptorType::eCombinedImageSampler;
                break;
            }

            vk::ShaderStageFlags stages;
            if (HasStage(b.stages, ShaderStage::Vertex))
                stages |= vk::ShaderStageFlagBits::eVertex;
            if (HasStage(b.stages, ShaderStage::Fragment))
                stages |= vk::ShaderStageFlagBits::eFragment;

            vulkanBindings.push_back({ .binding = b.index, .descriptorType = type, .descriptorCount = 1, .stageFlags = stages });
        }

        return vulkanBindings;
    }

    static inline vk::DescriptorSetLayout CreateDescriptorSetLayout(vk::Device device, const std::vector<ShaderBinding>& bindings)
    {
        std::vector<vk::DescriptorSetLayoutBinding> vulkanBindings;
        for (auto& b : bindings)
        {
            vulkanBindings.push_back(vk::DescriptorSetLayoutBinding{
                .binding = b.index,
                .descriptorType = ShaderBindingTypeToVulkan(b.type),
                .descriptorCount = 1,
                .stageFlags = ShaderStagesToVulkan(b.stages)
            });
        }

        vk::DescriptorSetLayoutCreateInfo layoutInfo{ .bindingCount = static_cast<uint32_t>(vulkanBindings.size()), .pBindings = vulkanBindings.data() };
        return device.createDescriptorSetLayout(layoutInfo);
    }

    Renderer::Renderer(Window* window)
    {
        LOG_INFO("Initializing renderer...");
        if (enableValidationLayers)
            LOG_INFO("Vulkan validation layers enabled");

        _impl = std::make_unique<Impl>();

        _impl->window = window;

        _impl->InitVulkan();
        _impl->CreateSurface();
        _impl->PickPhysicalDevice();
        _impl->CreateLogicalDevice();
        _impl->CreateVmaAllocator();
        _impl->CreateSwapChain();
        _impl->CreateImageViews();
        _impl->CreateCommandPool();
        _impl->CreateDepthResources();
        _impl->CreateTextureSampler();
        _impl->CreateDescriptorPool();
        _impl->CreateCommandBuffers();
        _impl->CreateSyncObjects();

        _impl->InitImGui();

        LOG_SUCCESS("Successfully initialized renderer");
    }

    void Renderer::Impl::InitVulkan()
    {
        constexpr vk::ApplicationInfo appInfo{ .pApplicationName = "Scuffed Minecraft",
                                        .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
                                        .pEngineName = "WillowVox Engine",
                                        .engineVersion = VK_MAKE_VERSION(1, 0, 0),
                                        .apiVersion = vk::ApiVersion14 };

        // Get required layers
        std::vector<const char*> requiredLayers;
        if (enableValidationLayers)
            requiredLayers.assign(validationLayers.begin(), validationLayers.end());

        // Check if required layers are supported by the Vulkan implementation
        auto layerProperties = vk::enumerateInstanceLayerProperties();
        auto unsupportedLayerIt = std::ranges::find_if(requiredLayers,
            [&layerProperties](const auto& requiredLayer) {
                return std::ranges::none_of(layerProperties,
                    [requiredLayer](const auto& layerProperty) {
                        return strcmp(layerProperty.layerName, requiredLayer) == 0;
                    });
            });

        if (unsupportedLayerIt != requiredLayers.end())
            throw std::runtime_error("Required layer not supported: " + std::string(*unsupportedLayerIt));

        // Get required extensions from GLFW
        uint32_t glfwExtensionCount = 0;
        auto glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

        // Check if required GLFW extensions are supported by the Vulkan implementation
        auto extensionProperties = vk::enumerateInstanceExtensionProperties();
        for (uint32_t i = 0; i < glfwExtensionCount; ++i)
        {
            if (std::ranges::none_of(extensionProperties,
                [glfwExtension = glfwExtensions[i]](const auto& extensionProperty)
                { return strcmp(extensionProperty.extensionName, glfwExtension) == 0; }))
            {
                throw std::runtime_error("Required GLFW extension not supported: " + std::string(glfwExtensions[i]));
            }
        }

        vk::InstanceCreateInfo createInfo{
            .pApplicationInfo = &appInfo,
            .enabledLayerCount = static_cast<uint32_t>(requiredLayers.size()),
            .ppEnabledLayerNames = requiredLayers.data(),
            .enabledExtensionCount = glfwExtensionCount,
            .ppEnabledExtensionNames = glfwExtensions
        };

        instance = vk::createInstance(createInfo);
    }

    void Renderer::Impl::CreateSurface()
    {
        VkSurfaceKHR _surface;
        if (glfwCreateWindowSurface(instance, static_cast<GLFWwindow*>(window->GetNativeWindow()), nullptr, &_surface) != 0)
            throw std::runtime_error("Failed to create window surface!");

        surface = _surface;

        LOG_INFO("Created window surface");
    }

    void Renderer::Impl::PickPhysicalDevice()
    {
        // Get all supported GPUs
        auto physicalDevices = instance.enumeratePhysicalDevices();
        if (physicalDevices.empty())
            throw std::runtime_error("Failed to find GPUs with Vulkan support!");

        // Score the GPUs based on their features
        std::multimap<int, vk::PhysicalDevice> candidates;
        for (auto pd : physicalDevices)
        {
            if (!IsDeviceSuitable(pd)) continue;

            auto deviceProperties = pd.getProperties();
            auto deviceFeatures = pd.getFeatures();
            int score = 1;


            LOG_INFO("Found suitable GPU: %s", deviceProperties.deviceName.data());
            LOG_INFO("Max Allocation Count: %d", deviceProperties.limits.maxMemoryAllocationCount);

            // Score discrete GPUs higher than integrated ones
            if (deviceProperties.deviceType == vk::PhysicalDeviceType::eDiscreteGpu)
                score += 1000;

            candidates.insert(std::make_pair(score, pd));
        }
        
        // Pick the best GPU
        if (!candidates.empty() && candidates.rbegin()->first > 0)
            physicalDevice = candidates.rbegin()->second;
        else
            throw std::runtime_error("Failed to find a suitable GPU!");

        LOG_INFO("Using '%s' for rendering", physicalDevice.getProperties().deviceName.data());
    }

    bool Renderer::Impl::IsDeviceSuitable(const vk::PhysicalDevice& device)
    {
        auto deviceProperties = device.getProperties();
        auto deviceFeatures = device.getFeatures();

        // Check to see if the device is suitable for the application
        if (deviceProperties.apiVersion < vk::ApiVersion13) // Minimum Vulkan 1.3 support
            return false;

        // Must support graphics commands
        auto queueFamilies = device.getQueueFamilyProperties();
        bool supportsGraphics = std::ranges::any_of(queueFamilies, [](const auto& qfp) { return !!(qfp.queueFlags & vk::QueueFlagBits::eGraphics); });
        if (!supportsGraphics) return false;

        // Must support required extensions
        auto availableDeviceExtensions = device.enumerateDeviceExtensionProperties();
        bool supportsAllRequiredExtensions = std::ranges::all_of(requiredDeviceExtensions,
            [&availableDeviceExtensions](const auto& requiredDeviceExtension)
            {
                return std::ranges::any_of(availableDeviceExtensions,
                    [requiredDeviceExtension](const auto& availableDeviceExtension)
                    { return strcmp(availableDeviceExtension.extensionName, requiredDeviceExtension) == 0; });
            });
        if (!supportsAllRequiredExtensions) return false;

        // Must support features required by the application
        auto features = device.template getFeatures2<
            vk::PhysicalDeviceFeatures2,
            vk::PhysicalDeviceVulkan11Features,
            vk::PhysicalDeviceVulkan13Features,
            vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>();

        bool supportsRequiredFeatures = features.template get<vk::PhysicalDeviceFeatures2>().features.samplerAnisotropy &&
                                        features.template get<vk::PhysicalDeviceVulkan11Features>().shaderDrawParameters &&
                                        features.template get<vk::PhysicalDeviceVulkan13Features>().dynamicRendering &&
                                        features.template get<vk::PhysicalDeviceVulkan13Features>().synchronization2 &&
                                        features.template get<vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>().extendedDynamicState;
        if (!supportsRequiredFeatures) return false;

        return true;
    }

    void Renderer::Impl::CreateLogicalDevice()
    {
        // Queues to be created
        std::vector<vk::QueueFamilyProperties> queueFamilyProperties = physicalDevice.getQueueFamilyProperties();

        // Get the first queue family that supports both graphics and present for the render queue
        queueIndex = ~0;
        for (uint32_t qfpIndex = 0; qfpIndex < queueFamilyProperties.size(); qfpIndex++)
        {
            if ((queueFamilyProperties[qfpIndex].queueFlags & vk::QueueFlagBits::eGraphics) &&
                physicalDevice.getSurfaceSupportKHR(qfpIndex, surface))
            {
                // Found a valid queue family
                queueIndex = qfpIndex;
                break;
            }
        }
        if (queueIndex == ~0)
            throw std::runtime_error("Could not find a queue for graphics and present!");

        // Device features to use
        vk::StructureChain< vk::PhysicalDeviceFeatures2,
                            vk::PhysicalDeviceVulkan11Features,
                            vk::PhysicalDeviceVulkan13Features,
                            vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>
            featureChain = {
                { .features = {.samplerAnisotropy = true } },
                { .shaderDrawParameters = true },
                { .synchronization2 = true, .dynamicRendering = true },
                { .extendedDynamicState = true }
        };

        // Create logical device
        float queuePriority = 0.5f;
        vk::DeviceQueueCreateInfo deviceQueueCreateInfo{ .queueFamilyIndex = queueIndex, .queueCount = 1, .pQueuePriorities = &queuePriority };
        vk::DeviceCreateInfo deviceCreateInfo{
            .pNext = &featureChain.get<vk::PhysicalDeviceFeatures2>(),
            .queueCreateInfoCount = 1,
            .pQueueCreateInfos = &deviceQueueCreateInfo,
            .enabledExtensionCount = static_cast<uint32_t>(requiredDeviceExtensions.size()),
            .ppEnabledExtensionNames = requiredDeviceExtensions.data()
        };

        device = physicalDevice.createDevice(deviceCreateInfo);

        queue = device.getQueue(queueIndex, 0);

        LOG_INFO("Created logical device");
    }

    void Renderer::Impl::CreateVmaAllocator()
    {
        VmaVulkanFunctions vulkanFunctions = {};
        vulkanFunctions.vkGetInstanceProcAddr = &vkGetInstanceProcAddr;
        vulkanFunctions.vkGetDeviceProcAddr = &vkGetDeviceProcAddr;

        VmaAllocatorCreateInfo allocatorCreateInfo = {};
        allocatorCreateInfo.flags = VMA_ALLOCATOR_CREATE_EXT_MEMORY_BUDGET_BIT;
        allocatorCreateInfo.vulkanApiVersion = VK_API_VERSION_1_3;
        allocatorCreateInfo.physicalDevice = physicalDevice;
        allocatorCreateInfo.device = device;
        allocatorCreateInfo.instance = instance;
        allocatorCreateInfo.pVulkanFunctions = &vulkanFunctions;

        vmaCreateAllocator(&allocatorCreateInfo, &allocator);
    }

    vk::SurfaceFormatKHR ChooseSwapSurfaceFormat(const std::vector<vk::SurfaceFormatKHR>& availableFormats)
    {
        assert(!availableFormats.empty());

        const auto formatIt = std::ranges::find_if(
            availableFormats,
            [](const auto& format) { return format.format == vk::Format::eB8G8R8A8Srgb && format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear; });
        return formatIt != availableFormats.end() ? *formatIt : availableFormats[0];
    }

    vk::PresentModeKHR ChooseSwapPresentMode(const std::vector<vk::PresentModeKHR>& availablePresentModes)
    {
        assert(std::ranges::any_of(availablePresentModes, [](auto presentMode) { return presentMode == vk::PresentModeKHR::eFifo; }));
        return std::ranges::any_of(availablePresentModes,
            [](const vk::PresentModeKHR value) { return vk::PresentModeKHR::eMailbox == value; }) ?
            vk::PresentModeKHR::eMailbox :
            vk::PresentModeKHR::eFifo;
    }

    vk::Extent2D Renderer::Impl::ChooseSwapExtent(const vk::SurfaceCapabilitiesKHR& capabilities) const
    {
        if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max())
        {
            return capabilities.currentExtent;
        }

        int width, height;
        glfwGetFramebufferSize(static_cast<GLFWwindow*>(window->GetNativeWindow()), &width, &height);

        return {
            std::clamp<uint32_t>(width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width),
            std::clamp<uint32_t>(height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height)
        };
    }

    uint32_t ChooseSwapMinImageCount(const vk::SurfaceCapabilitiesKHR& surfaceCapabilities)
    {
        auto minImageCount = std::max(3u, surfaceCapabilities.minImageCount);
        if ((0 < surfaceCapabilities.maxImageCount) && (surfaceCapabilities.maxImageCount < minImageCount))
            minImageCount = surfaceCapabilities.maxImageCount;

        return minImageCount;
    }

    void Renderer::Impl::CreateSwapChain()
    {
        auto surfaceCapabilities = physicalDevice.getSurfaceCapabilitiesKHR(surface);
        swapChainExtent = ChooseSwapExtent(surfaceCapabilities);
        uint32_t minImageCount = ChooseSwapMinImageCount(surfaceCapabilities);

        auto availableFormats = physicalDevice.getSurfaceFormatsKHR(surface);
        swapChainSurfaceFormat = ChooseSwapSurfaceFormat(availableFormats);

        auto availablePresentModes = physicalDevice.getSurfacePresentModesKHR(surface);

        vk::SwapchainCreateInfoKHR swapChainCreateInfo{
            .surface = surface,
            .minImageCount = minImageCount,
            .imageFormat = swapChainSurfaceFormat.format,
            .imageColorSpace = swapChainSurfaceFormat.colorSpace,
            .imageExtent = swapChainExtent,
            .imageArrayLayers = 1,
            .imageUsage = vk::ImageUsageFlagBits::eColorAttachment,
            .imageSharingMode = vk::SharingMode::eExclusive,
            .preTransform = surfaceCapabilities.currentTransform,
            .compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque,
            .presentMode = ChooseSwapPresentMode(availablePresentModes),
            .clipped = true
        };

        swapChain = device.createSwapchainKHR(swapChainCreateInfo);
        swapChainImages = device.getSwapchainImagesKHR(swapChain);

        LOG_INFO("Created swap chain");
    }

    static inline vk::ImageView CreateImageView(vk::Device device, vk::Image image, vk::Format format, vk::ImageAspectFlags aspectFlags)
    {
        vk::ImageViewCreateInfo viewInfo{
            .image = image,
            .viewType = vk::ImageViewType::e2D,
            .format = format,
            .subresourceRange = {.aspectMask = aspectFlags, .baseMipLevel = 0, .levelCount = 1, .baseArrayLayer = 0, .layerCount = 1}
        };
        return device.createImageView(viewInfo);
    }

    void Renderer::Impl::CreateImageViews()
    {
        assert(swapChainImageViews.empty());

        swapChainImageViews.reserve(swapChainImages.size());
        for (auto& image : swapChainImages)
        {
            swapChainImageViews.push_back(CreateImageView(device, image, swapChainSurfaceFormat.format, vk::ImageAspectFlagBits::eColor));
        }

        LOG_INFO("Created %d image views", swapChainImageViews.size());
    }

    static inline vk::Format FindSupportedFormat(vk::PhysicalDevice physicalDevice, const std::vector<vk::Format>& candidates, vk::ImageTiling tiling, vk::FormatFeatureFlags features)
    {
        for (const auto format : candidates)
        {
            vk::FormatProperties props = physicalDevice.getFormatProperties(format);
            if (((tiling == vk::ImageTiling::eLinear) && ((props.linearTilingFeatures & features) == features)) ||
                ((tiling == vk::ImageTiling::eOptimal) && ((props.optimalTilingFeatures & features) == features)))
            {
                return format;
            }
        }

        throw std::runtime_error("Failed to find supported format!");
    }

    static inline vk::Format FindDepthFormat(vk::PhysicalDevice physicalDevice)
    {
        return FindSupportedFormat(physicalDevice, { vk::Format::eD32Sfloat, vk::Format::eD32SfloatS8Uint, vk::Format::eD24UnormS8Uint },
            vk::ImageTiling::eOptimal,
            vk::FormatFeatureFlagBits::eDepthStencilAttachment);
    }

    void Renderer::Impl::CreateCommandPool()
    {
        vk::CommandPoolCreateInfo poolInfo{
            .flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
            .queueFamilyIndex = queueIndex
        };

        renderCommandPool = device.createCommandPool(poolInfo);
        
        LOG_INFO("Created command pool");
    }

    static inline void BeginSingleTimeCommands(vk::Device device, ResourceCreationContext& context)
    {
        vk::CommandBufferBeginInfo beginInfo{ .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit };
        context.commandBuffer.begin(beginInfo);
    }

    static inline void EndSingleTimeCommands(vk::Device device, ResourceCreationContext& context, vk::Queue queue, std::mutex& queueMutex)
    {
        context.commandBuffer.end();

        vk::SubmitInfo submitInfo{ .commandBufferCount = 1, .pCommandBuffers = &context.commandBuffer };
        {
            std::lock_guard<std::mutex> lock(queueMutex);
            queue.submit(submitInfo, context.fence);
        }

        device.waitForFences(context.fence, vk::True, UINT64_MAX);
        device.resetFences(context.fence);
    }

    static inline uint32_t FindMemoryType(vk::PhysicalDevice physicalDevice, uint32_t typeFilter, vk::MemoryPropertyFlags properties)
    {
        vk::PhysicalDeviceMemoryProperties memProperties = physicalDevice.getMemoryProperties();
        for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++)
        {
            if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags & properties) == properties)
                return i;
        }

        throw std::runtime_error("Failed to find suitable memory type!");
    }

    static inline std::pair<vk::Image, VmaAllocation> CreateImage(VmaAllocator allocator, uint32_t width, uint32_t height,
        vk::Format format, vk::ImageTiling tiling, vk::ImageUsageFlags usage)
    {
        vk::ImageCreateInfo imageInfo{
            .imageType = vk::ImageType::e2D,
            .format = format,
            .extent = { width, height, 1 },
            .mipLevels = 1,
            .arrayLayers = 1,
            .samples = vk::SampleCountFlagBits::e1,
            .tiling = tiling,
            .usage = usage,
            .sharingMode = vk::SharingMode::eExclusive
        };

        VmaAllocationCreateInfo allocInfo{};
        allocInfo.usage = VMA_MEMORY_USAGE_AUTO;

        VkImage image;
        VmaAllocation allocation;
        VkResult result = vmaCreateImage(allocator, reinterpret_cast<VkImageCreateInfo*>(&imageInfo), &allocInfo, &image, &allocation, nullptr);

        if (result != VK_SUCCESS)
        {
            LOG_ERROR("Error creating image: %d", result);
            throw std::runtime_error("Error creating image!");
        }

        return { vk::Image(image), allocation };
    }

    static inline void TransitionImageLayout(vk::CommandBuffer commandBuffer, vk::Image image, vk::ImageLayout oldLayout, vk::ImageLayout newLayout)
    {
        vk::ImageMemoryBarrier barrier{
            .oldLayout = oldLayout,
            .newLayout = newLayout,
            .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
            .dstQueueFamilyIndex = vk::QueueFamilyIgnored,
            .image = image,
            .subresourceRange = {.aspectMask = vk::ImageAspectFlagBits::eColor, .levelCount = 1, .layerCount = 1 }
        };

        vk::PipelineStageFlags sourceStage;
        vk::PipelineStageFlags destinationStage;

        if (oldLayout == vk::ImageLayout::eUndefined && newLayout == vk::ImageLayout::eTransferDstOptimal)
        {
            barrier.srcAccessMask = {};
            barrier.dstAccessMask = vk::AccessFlagBits::eTransferWrite;

            sourceStage = vk::PipelineStageFlagBits::eTopOfPipe;
            destinationStage = vk::PipelineStageFlagBits::eTransfer;
        }
        else if (oldLayout == vk::ImageLayout::eTransferDstOptimal && newLayout == vk::ImageLayout::eShaderReadOnlyOptimal)
        {
            barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
            barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

            sourceStage = vk::PipelineStageFlagBits::eTransfer;
            destinationStage = vk::PipelineStageFlagBits::eFragmentShader;
        }
        else
        {
            throw std::invalid_argument("unsupported layout transition!");
        }

        commandBuffer.pipelineBarrier(sourceStage, destinationStage, {}, {}, {}, barrier);
    }

    enum class BufferAccessType
    {
        GpuOnly,
        CpuAccessible,
        Temporary
    };

    static inline std::pair<vk::Buffer, VmaAllocation> CreateBuffer(VmaAllocator allocator,
        vk::DeviceSize size, vk::BufferUsageFlags usage, BufferAccessType accessType, VmaAllocationInfo* resultAllocInfo = nullptr)
    {
        vk::BufferCreateInfo bufferInfo{ .size = size, .usage = usage, .sharingMode = vk::SharingMode::eExclusive };

        VmaAllocationCreateInfo allocInfo{};
        allocInfo.usage = VMA_MEMORY_USAGE_AUTO;

        switch (accessType)
        {
        case BufferAccessType::GpuOnly:
            break;
        case BufferAccessType::CpuAccessible:
            allocInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT
                | VMA_ALLOCATION_CREATE_MAPPED_BIT;
            break;
        case BufferAccessType::Temporary:
            allocInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;
            break;
        }

        VkBuffer buffer;
        VmaAllocation allocation;
        VmaAllocationInfo resultInfo;
        auto result = vmaCreateBuffer(allocator, reinterpret_cast<VkBufferCreateInfo*>(&bufferInfo), &allocInfo, &buffer, &allocation, &resultInfo);
        if (result != VK_SUCCESS)
        {
            LOG_ERROR("Error creating buffer: %d", result);
            throw std::runtime_error("Error creating buffer!");
        }

        if (resultAllocInfo)
            *resultAllocInfo = resultInfo;
        return { vk::Buffer(buffer), allocation };
    }

    void Renderer::Impl::CreateDepthResources()
    {
        if (depthImageView)
            device.destroyImageView(depthImageView);
        if (depthImage)
            vmaDestroyImage(allocator, depthImage, depthImageAlloc);

        vk::Format depthFormat = FindDepthFormat(physicalDevice);

        std::tie(depthImage, depthImageAlloc) = CreateImage(allocator, swapChainExtent.width, swapChainExtent.height, depthFormat, vk::ImageTiling::eOptimal, vk::ImageUsageFlagBits::eDepthStencilAttachment);
        depthImageView = CreateImageView(device, depthImage, depthFormat, vk::ImageAspectFlagBits::eDepth);

        LOG_INFO("Created depth resources");
    }

    void Renderer::Impl::CreateTextureSampler()
    {
        vk::PhysicalDeviceProperties properties = physicalDevice.getProperties();
        vk::SamplerCreateInfo samplerInfo{ 
            .magFilter = vk::Filter::eNearest, 
            .minFilter = vk::Filter::eNearest,
            .mipmapMode = vk::SamplerMipmapMode::eLinear,
            .addressModeU = vk::SamplerAddressMode::eRepeat,
            .addressModeV = vk::SamplerAddressMode::eRepeat,
            .addressModeW = vk::SamplerAddressMode::eRepeat,
            .anisotropyEnable = vk::False,
            .maxAnisotropy = properties.limits.maxSamplerAnisotropy,
            .compareEnable = vk::False,
            .compareOp = vk::CompareOp::eAlways,
            .borderColor = vk::BorderColor::eIntOpaqueBlack,
            .unnormalizedCoordinates = vk::False
        };
        samplerInfo.mipLodBias = 0.0f;
        samplerInfo.minLod = 0.0f;
        samplerInfo.maxLod = 0.0f;

        textureSampler = device.createSampler(samplerInfo);

        LOG_INFO("Created texture sampler");
    }

    static inline void CopyBuffer(vk::Device device, ResourceCreationContext context, vk::Queue queue, std::mutex& queueMutex, vk::Buffer srcBuffer, vk::Buffer dstBuffer, vk::DeviceSize size)
    {
        BeginSingleTimeCommands(device, context);
        context.commandBuffer.copyBuffer(srcBuffer, dstBuffer, vk::BufferCopy(0, 0, size));
        EndSingleTimeCommands(device, context, queue, queueMutex);
    }

    void Renderer::Impl::CreateDescriptorPool()
    {
        std::array<vk::DescriptorPoolSize, 2> poolSize{
            {{.type = vk::DescriptorType::eUniformBuffer, .descriptorCount = MAX_SETS},
            {.type = vk::DescriptorType::eCombinedImageSampler, .descriptorCount = MAX_SETS}}
        };
        vk::DescriptorPoolCreateInfo poolInfo{
            .flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet,
            .maxSets = MAX_SETS,
            .poolSizeCount = static_cast<uint32_t>(poolSize.size()),
            .pPoolSizes = poolSize.data()
        };

        descriptorPool = device.createDescriptorPool(poolInfo);

        LOG_INFO("Created descriptor pool");
    }

    void Renderer::Impl::CreateCommandBuffers()
    {
        vk::CommandBufferAllocateInfo allocInfo{
            .commandPool = renderCommandPool,
            .level = vk::CommandBufferLevel::ePrimary,
            .commandBufferCount = MAX_FRAMES_IN_FLIGHT
        };

        renderCommandBuffers = device.allocateCommandBuffers(allocInfo);

        LOG_INFO("Created command buffer");
    }

    void Renderer::Impl::TransitionSwapChainImageLayout(
        vk::Image image,
        vk::ImageLayout oldLayout,
        vk::ImageLayout newLayout,
        vk::AccessFlags2 srcAccessMask,
        vk::AccessFlags2 dstAccessMask,
        vk::PipelineStageFlags2 srcStageMask,
        vk::PipelineStageFlags2 dstStageMask,
        vk::ImageAspectFlags imageAspectFlags)
    {
        vk::ImageMemoryBarrier2 barrier = {
            .srcStageMask = srcStageMask,
            .srcAccessMask = srcAccessMask,
            .dstStageMask = dstStageMask,
            .dstAccessMask = dstAccessMask,
            .oldLayout = oldLayout,
            .newLayout = newLayout,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = image,
            .subresourceRange = {
                .aspectMask = imageAspectFlags,
                .baseMipLevel = 0,
                .levelCount = 1,
                .baseArrayLayer = 0,
                .layerCount = 1
            }
        };

        vk::DependencyInfo dependencyInfo = {
            .dependencyFlags = {},
            .imageMemoryBarrierCount = 1,
            .pImageMemoryBarriers = &barrier
        };

        renderCommandBuffers[frameIndex.load()].pipelineBarrier2(dependencyInfo);
    }

    void Renderer::Impl::StartRecordCommandBuffer(uint32_t imageIndex)
    {
        auto& commandBuffer = renderCommandBuffers[frameIndex.load()];

        vk::CommandBufferBeginInfo beginInfo{};
        commandBuffer.begin(beginInfo);

        // Before starting rendering, transition the swapchain image to vk::ImageLayout::eColorAttachmentOptimal
        TransitionSwapChainImageLayout(
            swapChainImages[imageIndex],
            vk::ImageLayout::eUndefined,
            vk::ImageLayout::eColorAttachmentOptimal,
            {},
            vk::AccessFlagBits2::eColorAttachmentWrite,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::ImageAspectFlagBits::eColor
        );

        TransitionSwapChainImageLayout(
            depthImage,
            vk::ImageLayout::eUndefined,
            vk::ImageLayout::eDepthAttachmentOptimal,
            vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
            vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
            vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
            vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
            vk::ImageAspectFlagBits::eDepth
        );

        vk::ClearValue clearDepth = vk::ClearDepthStencilValue(1.0f, 0);

        vk::RenderingAttachmentInfo attachmentInfo = {
            .imageView = swapChainImageViews[imageIndex],
            .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
            .loadOp = vk::AttachmentLoadOp::eClear,
            .storeOp = vk::AttachmentStoreOp::eStore,
            .clearValue = clearColor
        };

        vk::RenderingAttachmentInfo depthAttachmentInfo = {
            .imageView = depthImageView,
            .imageLayout = vk::ImageLayout::eDepthAttachmentOptimal,
            .loadOp = vk::AttachmentLoadOp::eClear,
            .storeOp = vk::AttachmentStoreOp::eDontCare,
            .clearValue = clearDepth
        };

        vk::RenderingInfo renderingInfo = {
            .renderArea = { .offset = { 0, 0 }, .extent = swapChainExtent },
            .layerCount = 1,
            .colorAttachmentCount = 1,
            .pColorAttachments = &attachmentInfo,
            .pDepthAttachment = &depthAttachmentInfo
        };

        commandBuffer.beginRendering(renderingInfo);
    }

    void Renderer::Impl::EndRecordCommandBuffer(uint32_t imageIndex)
    {
        auto& commandBuffer = renderCommandBuffers[frameIndex.load()];

        commandBuffer.endRendering();

        // After rendering, transition the swapchain image to vk::ImageLayout::ePresentSrcKHR
        TransitionSwapChainImageLayout(
            swapChainImages[imageIndex],
            vk::ImageLayout::eColorAttachmentOptimal,
            vk::ImageLayout::ePresentSrcKHR,
            vk::AccessFlagBits2::eColorAttachmentWrite,
            {},
            vk::PipelineStageFlagBits2::eColorAttachmentOutput,
            vk::PipelineStageFlagBits2::eBottomOfPipe,
            vk::ImageAspectFlagBits::eColor
        );

        commandBuffer.end();
    }

    void Renderer::Impl::CreateSyncObjects()
    {
        assert(presentCompleteSemaphores.empty() && renderFinishedSemaphores.empty() && drawFences.empty());

        for (size_t i = 0; i < swapChainImages.size(); i++)
            renderFinishedSemaphores.push_back(device.createSemaphore(vk::SemaphoreCreateInfo()));

        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
        {

            presentCompleteSemaphores.push_back(device.createSemaphore(vk::SemaphoreCreateInfo()));
            drawFences.push_back(device.createFence({.flags = vk::FenceCreateFlagBits::eSignaled}));
        }

        LOG_INFO("Sync objects created");
    }

    void Renderer::Impl::InitImGui()
    {
        ImGui::CreateContext();

        ImGui_ImplGlfw_InitForVulkan(static_cast<GLFWwindow*>(window->GetNativeWindow()), true);

        ImGui_ImplVulkan_InitInfo initInfo = {};
        initInfo.Instance = instance;
        initInfo.PhysicalDevice = physicalDevice;
        initInfo.Device = device;
        initInfo.QueueFamily = queueIndex;
        initInfo.Queue = queue;
        initInfo.DescriptorPoolSize = 8;
        initInfo.MinImageCount = 2;
        initInfo.ImageCount = MAX_FRAMES_IN_FLIGHT;
        initInfo.ApiVersion = VK_API_VERSION_1_3;
        initInfo.UseDynamicRendering = true;

        ImGui_ImplVulkan_PipelineInfo pipelineInfo = {};
        pipelineInfo.PipelineRenderingCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR,
            .colorAttachmentCount = 1,
            .pColorAttachmentFormats = reinterpret_cast<const VkFormat*>(&swapChainSurfaceFormat.format),
            .depthAttachmentFormat = static_cast<VkFormat>(FindDepthFormat(physicalDevice)),
            .stencilAttachmentFormat = VK_FORMAT_UNDEFINED
        };
        initInfo.PipelineInfoMain = pipelineInfo;

        ImGui_ImplVulkan_Init(&initInfo);

        LOG_INFO("ImGui Initialized");
    }

    bool Renderer::BeginRendering()
    {
        uint32_t newFrameIndex = (_impl->frameIndex.load() + 1) % MAX_FRAMES_IN_FLIGHT;
        auto fenceResult = _impl->device.waitForFences(_impl->drawFences[newFrameIndex], vk::True, UINT64_MAX);
        if (fenceResult != vk::Result::eSuccess)
            throw std::runtime_error("Failed to wait for fence!");

        // Delete all resources in deletion queue
        _impl->deletionQueue.Delete(newFrameIndex);
        _impl->frameIndex = newFrameIndex;

        auto [result, imageIndex] = _impl->device.acquireNextImageKHR(_impl->swapChain, UINT64_MAX, _impl->presentCompleteSemaphores[_impl->frameIndex.load()], nullptr);
        _impl->currentImageIndex = imageIndex;

        if (result == vk::Result::eErrorOutOfDateKHR)
        {
            _impl->RecreateSwapChain();
            return false;
        }
        if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR)
        {
            assert(result == vk::Result::eTimeout || result == vk::Result::eNotReady);
            throw std::runtime_error("Failed to acquire swap chain image!");
        }

        _impl->device.resetFences(_impl->drawFences[_impl->frameIndex.load()]);

        _impl->renderCommandBuffers[_impl->frameIndex.load()].reset();
        _impl->StartRecordCommandBuffer(imageIndex);

        return true;
    }

    void Renderer::BeginDebugUI()
    {
        ImGui_ImplVulkan_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
    }

    void Renderer::EndRendering()
    {
        ImDrawData* drawData = ImGui::GetDrawData();

        {
            std::lock_guard<std::mutex> lock(_impl->queueMutex);
            ImGui_ImplVulkan_RenderDrawData(drawData, _impl->renderCommandBuffers[_impl->frameIndex.load()]);
        }

        _impl->EndRecordCommandBuffer(_impl->currentImageIndex);

        vk::PipelineStageFlags waitDestinationStageMask(vk::PipelineStageFlagBits::eColorAttachmentOutput);
        const vk::SubmitInfo submitInfo{
            .waitSemaphoreCount = 1,
            .pWaitSemaphores = &_impl->presentCompleteSemaphores[_impl->frameIndex.load()],
            .pWaitDstStageMask = &waitDestinationStageMask,
            .commandBufferCount = 1,
            .pCommandBuffers = &_impl->renderCommandBuffers[_impl->frameIndex.load()],
            .signalSemaphoreCount = 1,
            .pSignalSemaphores = &_impl->renderFinishedSemaphores[_impl->currentImageIndex]
        };

        const vk::PresentInfoKHR presentInfoKHR{
            .waitSemaphoreCount = 1,
            .pWaitSemaphores = &_impl->renderFinishedSemaphores[_impl->currentImageIndex],
            .swapchainCount = 1,
            .pSwapchains = &_impl->swapChain,
            .pImageIndices = &_impl->currentImageIndex
        };

        vk::Result result;
        {
            std::lock_guard<std::mutex> lock(_impl->queueMutex);
            _impl->queue.submit(submitInfo, _impl->drawFences[_impl->frameIndex.load()]);
            result = _impl->queue.presentKHR(presentInfoKHR);
        }
        if (result == vk::Result::eSuboptimalKHR || result == vk::Result::eErrorOutOfDateKHR || _impl->window->windowResized)
        {
            _impl->window->windowResized = false;
            _impl->RecreateSwapChain();
        }
        else
            assert(result == vk::Result::eSuccess);
    }

    struct CameraUniformBuffer
    {
        glm::mat4 view;
        glm::mat4 proj;
    };

    void Renderer::Render(EntityManager& entities, float tickPercent)
    {
        for (int i = 0; i < renderStageCount; i++)
            _impl->drawCount[i] = 0;

        bool frameStarted = BeginRendering();
        if (!frameStarted) return;

        // Render from all cameras
        int cameraI = 0;
        for (auto [camEnt, pos, rot, cam] : entities.View<Position, Rotation, Camera>())
        {
            _impl->renderList.StartFrame(tickPercent);

            // Create camera uniform buffer values
            CameraUniformBuffer camUB{
                .view = cam.GetViewMatrix(pos, rot, tickPercent),
                .proj = cam.GetProjMatrix(_impl->window->GetSize())
            };

            // Update correct uniform buffer
            if (cameraI >= _impl->cameraUniformBuffers.size())
                _impl->cameraUniformBuffers.push_back(std::move(CreateUniformBuffer<CameraUniformBuffer>(ShaderStage::Vertex)));
            UniformBuffer& ub = _impl->cameraUniformBuffers[cameraI];
            UpdateUniformBuffer<CameraUniformBuffer>(ub, camUB);

            // Gather all mesh renderers
            for (auto [meshEnt, pos, rot, meshRenderer] : entities.View<Position, Rotation, MeshRenderer>())
                _impl->renderList.Add(meshRenderer, pos, rot);

            for (auto& hook : _impl->gatherRenderSourceHooks)
            {
                hook.func(camUB.view, camUB.proj, tickPercent, _impl->renderList);
            }

            // Bind camera uniform buffer and draw
            for (RenderStage stage : renderStages)
            {
                for (auto& entry : _impl->renderList.GetList(stage))
                {
                    const Shader& shader = *entry.material.GetShader();

                    BindUniformBuffer(shader, ub, 0);
                    if (!entry.values.empty())
                        SetPushConstants(shader, entry.values.data(), entry.values.size());
                    RenderMesh(entry.material, entry.mesh);
                    _impl->drawCount[(int)stage]++;
                }
            }

            cameraI++;
        }

        // Draw Debug UI
        BeginDebugUI();
        
        for (auto& hook : _impl->debugUIHooks)
            hook.func(tickPercent);

        ImGui::Render();
        EndRendering();
    }

    void Renderer::BindUniformBuffer(const Shader& shader, const UniformBuffer& buffer, uint32_t set)
    {
        uint32_t frame = _impl->frameIndex.load();
        vk::DescriptorSet descriptorSet = *static_cast<vk::DescriptorSet*>(buffer.GetDescriptorSet(frame));

        _impl->renderCommandBuffers[frame].bindDescriptorSets(vk::PipelineBindPoint::eGraphics, *static_cast<vk::PipelineLayout*>(shader.GetPipelineLayout()), set, descriptorSet, nullptr);
    }

    void Renderer::BindTexture(const Shader& shader, const Texture& texture, uint32_t set)
    {
        vk::DescriptorSet descriptorSet = *static_cast<vk::DescriptorSet*>(texture.GetDescriptorSet());

        _impl->renderCommandBuffers[_impl->frameIndex.load()].bindDescriptorSets(vk::PipelineBindPoint::eGraphics, *static_cast<vk::PipelineLayout*>(shader.GetPipelineLayout()), set, descriptorSet, nullptr);
    }

    void Renderer::UpdateUniformBuffer(UniformBuffer& buffer, const void* data, uint32_t size)
    {
        assert(size <= buffer.GetSize());

        uint32_t frame = _impl->frameIndex.load();
        memcpy(buffer.GetMappedData(frame), data, size);
        vmaFlushAllocation(_impl->allocator, *static_cast<VmaAllocation*>(buffer.GetAllocation(frame)), 0, size);
    }

    void Renderer::SetPushConstants(const Shader& shader, const void* data, uint32_t size)
    {
        const ShaderPushConstants& pushConstants = shader.GetPushConstants();
        assert(size == pushConstants.size);

        _impl->renderCommandBuffers[_impl->frameIndex.load()].pushConstants(
            *static_cast<vk::PipelineLayout*>(shader.GetPipelineLayout()),
            ShaderStagesToVulkan(pushConstants.stages),
            0,
            size,
            data
        );
    }

    GatherRenderSourceHook Renderer::AddGatherRenderSourceHook(GatherRenderSourceFunc func)
    {
        int id = _impl->gatherRenderSourceHookIdCounter++;
        _impl->gatherRenderSourceHooks.emplace_back(id, std::move(func));
        return GatherRenderSourceHook(id, this);
    }

    DebugUIHook Renderer::AddDebugUIHook(DebugUIFunc func)
    {
        int id = _impl->debugUIHookIdCounter++;
        _impl->debugUIHooks.emplace_back(id, std::move(func));
        return DebugUIHook(id, this);
    }

    void Renderer::RemoveGatherRenderSourceHook(GatherRenderSourceHook& hook)
    {
        std::erase_if(_impl->gatherRenderSourceHooks, [id = hook._id](GatherRenderSourceHookIdFunc& h) {
            return h.id == id;
        });
    }

    void Renderer::RemoveDebugUIHook(DebugUIHook& hook)
    {
        std::erase_if(_impl->debugUIHooks, [id = hook._id](DebugUIHookIdFunc& h) {
            return h.id == id;
        });
    }

    void Renderer::SetClearColor(const glm::vec4& color)
    {
        _impl->clearColor = vk::ClearColorValue(color.r, color.g, color.b, color.a);
    }

    void Renderer::Impl::CleanupSwapChain()
    {
        for (auto imageView : swapChainImageViews)
            device.destroyImageView(imageView);
        swapChainImageViews.clear();
        device.destroySwapchainKHR(swapChain);
        swapChain = nullptr;
    }

    void Renderer::Impl::RecreateSwapChain()
    {
        auto size = window->GetSize();
        while (size.x == 0 || size.y == 0)
        {
            size = window->GetSize();
            glfwWaitEvents();
        }

        {
            std::lock_guard<std::mutex> lock(queueMutex);
            device.waitIdle();
        }

        CleanupSwapChain();

        CreateSwapChain();
        CreateImageViews();
        CreateDepthResources();
    }

    ResourceCreationContext& Renderer::Impl::GetThreadResourceCreationContext()
    {
        std::thread::id threadId = std::this_thread::get_id();
        // Get existing resources
        {
            std::shared_lock<std::shared_mutex> lock(resourceMapMutex);
            auto it = resourceCreationContexts.find(threadId);
            if (it != resourceCreationContexts.end())
                return it->second;
        }

        // Resources don't exist yet. Create the
        vk::CommandPoolCreateInfo poolInfo{
            .flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
            .queueFamilyIndex = queueIndex
        };
        vk::CommandPool commandPool = device.createCommandPool(poolInfo);

        vk::CommandBufferAllocateInfo allocInfo{
            .commandPool = commandPool,
            .level = vk::CommandBufferLevel::ePrimary,
            .commandBufferCount = 1
        };
        std::vector<vk::CommandBuffer> commandBuffers = device.allocateCommandBuffers(allocInfo);

        vk::Fence fence = device.createFence({});

        std::lock_guard<std::shared_mutex> createLock(resourceMapMutex);
        auto [it, result] = resourceCreationContexts.emplace(std::piecewise_construct, std::forward_as_tuple(threadId), std::forward_as_tuple(commandPool, commandBuffers[0], fence));
        return it->second;
    }

    Renderer::~Renderer()
    {
        if (!_impl) return;

        {
            std::lock_guard<std::mutex> lock(_impl->queueMutex);
            _impl->device.waitIdle();
        }

        // Delete uniform buffers
        _impl->cameraUniformBuffers.clear();

        ImGui_ImplVulkan_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();

        // Destroy command resource creation contexts
        {
            std::lock_guard<std::shared_mutex> lock(_impl->resourceMapMutex);
            for (auto& [id, context] : _impl->resourceCreationContexts)
            {
                _impl->device.destroyFence(context.fence);
                _impl->device.destroyCommandPool(context.commandPool);
            }
        }

        // Destroy everything in deletion queue
        for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
        {
            _impl->deletionQueue.Delete(i);
        }

        // Destroy render resources
        for (auto semaphore : _impl->presentCompleteSemaphores)
            _impl->device.destroySemaphore(semaphore);
        for (auto semaphore : _impl->renderFinishedSemaphores)
            _impl->device.destroySemaphore(semaphore);
        for (auto fence : _impl->drawFences)
            _impl->device.destroyFence(fence);

        if (_impl->depthImageView)
            _impl->device.destroyImageView(_impl->depthImageView);
        if (_impl->depthImage)
            vmaDestroyImage(_impl->allocator, _impl->depthImage, _impl->depthImageAlloc);

        if (_impl->textureSampler)
            _impl->device.destroySampler(_impl->textureSampler);

        if (_impl->renderCommandPool)
            _impl->device.destroyCommandPool(_impl->renderCommandPool);

        if (_impl->descriptorPool)
            _impl->device.destroyDescriptorPool(_impl->descriptorPool);

        for (auto imageView : _impl->swapChainImageViews) 
            _impl->device.destroyImageView(imageView);
        if (_impl->swapChain)
            _impl->device.destroySwapchainKHR(_impl->swapChain);

        // Destroy primary resources
        if (_impl->allocator)
            vmaDestroyAllocator(_impl->allocator);

        if (_impl->device)
            _impl->device.destroy();

        if (_impl->surface)
            _impl->instance.destroySurfaceKHR(_impl->surface);
        if (_impl->instance)
            _impl->instance.destroy();

        LOG_INFO("Successfully cleaned up rendering resources");
    }

    static std::vector<vk::VertexInputAttributeDescription> ConvertVertexAttributesToVulkan(const std::vector<VertexAttribute>& attributes)
    {
        std::vector<vk::VertexInputAttributeDescription> vulkanAttributes;
        for (auto& a : attributes)
        {
            vk::Format format;
            switch (a.format)
            {
            case VertexAttributeType::FLOAT32:
                format = vk::Format::eR32Sfloat;
                break;
            case VertexAttributeType::FLOAT32_2:
                format = vk::Format::eR32G32Sfloat;
                break;
            case VertexAttributeType::FLOAT32_3:
                format = vk::Format::eR32G32B32Sfloat;
                break;
            case VertexAttributeType::FLOAT32_4:
                format = vk::Format::eR32G32B32A32Sfloat;
                break;

            case VertexAttributeType::INT32:
                format = vk::Format::eR32Sint;
                break;
            case VertexAttributeType::INT32_2:
                format = vk::Format::eR32G32Sint;
                break;
            case VertexAttributeType::INT32_3:
                format = vk::Format::eR32G32B32Sint;
                break;
            case VertexAttributeType::INT32_4:
                format = vk::Format::eR32G32B32A32Sint;
                break;

            case VertexAttributeType::UINT32:
                format = vk::Format::eR32Uint;
                break;
            case VertexAttributeType::UINT32_2:
                format = vk::Format::eR32G32Uint;
                break;
            case VertexAttributeType::UINT32_3:
                format = vk::Format::eR32G32B32Uint;
                break;
            case VertexAttributeType::UINT32_4:
                format = vk::Format::eR32G32B32A32Uint;
                break;

            case VertexAttributeType::INT16:
                format = vk::Format::eR16Sint;
                break;
            case VertexAttributeType::INT16_2:
                format = vk::Format::eR16G16Sint;
                break;
            case VertexAttributeType::INT16_3:
                format = vk::Format::eR16G16B16Sint;
                break;
            case VertexAttributeType::INT16_4:
                format = vk::Format::eR16G16B16A16Sint;
                break;

            case VertexAttributeType::UINT16:
                format = vk::Format::eR16Uint;
                break;
            case VertexAttributeType::UINT16_2:
                format = vk::Format::eR16G16Uint;
                break;
            case VertexAttributeType::UINT16_3:
                format = vk::Format::eR16G16B16Uint;
                break;
            case VertexAttributeType::UINT16_4:
                format = vk::Format::eR16G16B16A16Uint;
                break;

            case VertexAttributeType::INT8:
                format = vk::Format::eR8Sint;
                break;
            case VertexAttributeType::INT8_2:
                format = vk::Format::eR8G8Sint;
                break;
            case VertexAttributeType::INT8_3:
                format = vk::Format::eR8G8B8Sint;
                break;
            case VertexAttributeType::INT8_4:
                format = vk::Format::eR8G8B8A8Sint;
                break;

            case VertexAttributeType::UINT8:
                format = vk::Format::eR8Uint;
                break;
            case VertexAttributeType::UINT8_2:
                format = vk::Format::eR8G8Uint;
                break;
            case VertexAttributeType::UINT8_3:
                format = vk::Format::eR8G8B8Uint;
                break;
            case VertexAttributeType::UINT8_4:
                format = vk::Format::eR8G8B8A8Uint;
                break;

            default:
                format = vk::Format::eR32G32B32Sfloat;
                break;
            }

            vulkanAttributes.push_back({
                .location = a.location,
                .binding = 0,
                .format = format,
                .offset = a.offset
                });
        }

        return vulkanAttributes;
    }

    UniformBuffer Renderer::CreateUniformBuffer(uint32_t size, ShaderStage stages)
    {
        std::vector<vk::Buffer> buffers;
        std::vector<VmaAllocation> allocations;
        std::vector<void*> mappedData;

        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
        {
            VmaAllocationInfo allocInfo;
            auto [buffer, allocation] = CreateBuffer(_impl->allocator, size,
                vk::BufferUsageFlagBits::eUniformBuffer, BufferAccessType::CpuAccessible, &allocInfo);
            buffers.push_back(buffer);
            allocations.push_back(allocation);
            mappedData.push_back(allocInfo.pMappedData);
        }

        vk::DescriptorSetLayout setLayout = CreateDescriptorSetLayout(_impl->device, std::vector<ShaderBinding>{
            {.index = 0, .type = ShaderBindingType::UniformBuffer, .stages = stages}
            });

        std::vector<vk::DescriptorSetLayout> layouts(MAX_FRAMES_IN_FLIGHT, setLayout);
        vk::DescriptorSetAllocateInfo setAllocInfo{
            .descriptorPool = _impl->descriptorPool,
            .descriptorSetCount = static_cast<uint32_t>(layouts.size()),
            .pSetLayouts = layouts.data()
        };
        std::vector<vk::DescriptorSet> sets = _impl->device.allocateDescriptorSets(setAllocInfo);

        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
        {
            vk::DescriptorBufferInfo bufferInfo{ .buffer = buffers[i], .offset = 0, .range = size };
            vk::WriteDescriptorSet write{
                .dstSet = sets[i],
                .dstBinding = 0,
                .dstArrayElement = 0,
                .descriptorCount = 1,
                .descriptorType = vk::DescriptorType::eUniformBuffer,
                .pBufferInfo = &bufferInfo
            };
            _impl->device.updateDescriptorSets(write, {});
        }

        LOG_INFO("Created uniform buffer (%u bytes)", size);
        return UniformBuffer(this, &_impl->device, &_impl->allocator, &_impl->descriptorPool, size, &buffers, &allocations, mappedData, &setLayout, &sets);
    }

    static ShaderBindingType GetShaderBindingType(SpvReflectDescriptorType type)
    {
        switch (type)
        {
        case SpvReflectDescriptorType::SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_BUFFER:
            return ShaderBindingType::UniformBuffer;
        case SpvReflectDescriptorType::SPV_REFLECT_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER:
            return ShaderBindingType::Texture;
        }

        LOG_ERROR("Descriptor type %d not supported!", (int)type);
        throw std::runtime_error("Descriptor type not supported!");
    }

    Shader Renderer::CreateShader(std::span<const uint32_t> spirv)
    {
        // Check if shader code is valid SPIR-V
        if (spirv.size() < 5 || spirv[0] != 0x07230203)
        {
            LOG_ERROR("Not valid SPIR-V!");
            throw std::runtime_error("Not valid SPIR-V!");
        }


        // Generate reflection data
        spv_reflect::ShaderModule spvModule(spirv.size_bytes(), spirv.data());
        if (spvModule.GetResult() != SPV_REFLECT_RESULT_SUCCESS)
        {
            LOG_ERROR("Could not read SPIR-V!");
            throw std::runtime_error("Could not read SPIR-V!");
        }

        // Enumerate shader's descriptor bindings
        uint32_t descriptorCount = 0;
        spvModule.EnumerateDescriptorBindings(&descriptorCount, nullptr);
        std::vector<SpvReflectDescriptorBinding*> spvBindings(descriptorCount);
        spvModule.EnumerateDescriptorBindings(&descriptorCount, spvBindings.data());

        std::vector<ShaderBinding> bindings;
        MaterialLayout materialLayout;
        for (const auto* b : spvBindings)
        {
            ShaderBindingType type = GetShaderBindingType(b->descriptor_type);
            bindings.push_back(ShaderBinding{
                .set = b->set,
                .index = b->binding,
                .type = type,
                .stages = ShaderStage{}
            });

            if (b->set != 1)
                continue;

            if (type == ShaderBindingType::Texture)
                materialLayout.textures.push_back(TextureBinding{ .name = std::string(b->name), .binding = b->binding });
            else
            {
                MatValueBindings values{ .binding = b->binding, .size = b->block.padded_size };
                for (uint32_t i = 0; i < b->block.member_count; i++)
                {
                    const SpvReflectBlockVariable& member = b->block.members[i];
                    values.members.push_back(LayoutValue{ .name = member.name, .offset = member.offset, .size = member.size });
                }
                materialLayout.values = std::move(values);
            }
        }
        
        for (const auto& t : materialLayout.textures)
            LOG_INFO("Set 1 texture %s at binding %u", t.name.c_str(), t.binding);
        if (materialLayout.values.size > 0)
            for (const auto& m : materialLayout.values.members)
                LOG_INFO("Set 1 value %s at binding %u: offset %u, %u bytes", m.name.c_str(), materialLayout.values.binding, m.offset, m.size);

        // Enumerate push constants blocks
        uint32_t pushConstantBlockCount = 0;
        spvModule.EnumeratePushConstantBlocks(&pushConstantBlockCount, nullptr);
        std::vector<SpvReflectBlockVariable*> spvPushConstantBlocks(pushConstantBlockCount);
        spvModule.EnumeratePushConstantBlocks(&pushConstantBlockCount, spvPushConstantBlocks.data());

        ShaderPushConstants pushConstants;
        for (const auto* b : spvPushConstantBlocks)
        {
            for (uint32_t i = 0; i < b->member_count; i++)
            {
                const SpvReflectBlockVariable& member = b->members[i];
                pushConstants.members.push_back(LayoutValue{ .name = member.name, .offset = member.offset, .size = member.size });
            }
        }

        for (const auto& m : pushConstants.members)
            LOG_INFO("Push constants member %s: offset %u, %u bytes", m.name.c_str(), m.offset, m.size);

        // Loop through the entry points to get their bindings and push constants
        struct EntryPoint { const char* name; ShaderStage stage; };
        for (EntryPoint entry : { EntryPoint{ "vertMain", ShaderStage::Vertex },
                                  EntryPoint{ "fragMain", ShaderStage::Fragment } })
        {
            // Get the bindings this entry point uses
            uint32_t count = 0;
            if (spvModule.EnumerateEntryPointDescriptorBindings(entry.name, &count, nullptr) != SPV_REFLECT_RESULT_SUCCESS)
            {
                LOG_ERROR("Shader has no %s!", entry.name);
                throw std::runtime_error(std::string("Shader has no ") + entry.name + "!");
            }

            std::vector<SpvReflectDescriptorBinding*> used(count);
            spvModule.EnumerateEntryPointDescriptorBindings(entry.name, &count, used.data());

            for (const auto* u : used)
            {
                for (auto& b : bindings)
                {
                    if (b.set == u->set && b.index == u->binding)
                        b.stages = b.stages | entry.stage;
                }
            }

            // Get the push constants this entry point uses
            count = 0;
            spvModule.EnumerateEntryPointPushConstantBlocks(entry.name, &count, nullptr);
            std::vector<SpvReflectBlockVariable*> blocks(count);
            spvModule.EnumerateEntryPointPushConstantBlocks(entry.name, &count, blocks.data());

            for (const auto* block : blocks)
            {
                pushConstants.size = std::max(pushConstants.size, block->size);
                pushConstants.stages = pushConstants.stages | entry.stage;
            }
        }

        // Get the vertex stage's inputs
        uint32_t inputCount = 0;
        spvModule.EnumerateEntryPointInputVariables("vertMain", &inputCount, nullptr);
        std::vector<SpvReflectInterfaceVariable*> spvInputs(inputCount);
        spvModule.EnumerateEntryPointInputVariables("vertMain", &inputCount, spvInputs.data());

        std::vector<ShaderInput> inputs;
        for (const auto* input : spvInputs)
        {
            if (input->decoration_flags & SPV_REFLECT_DECORATION_BUILT_IN)
                continue; // Not mesh data

            ShaderInputType type = ShaderInputType::UInt;
            if (input->type_description->type_flags & SPV_REFLECT_TYPE_FLAG_FLOAT)
                type = ShaderInputType::Float;
            else if (input->numeric.scalar.signedness)
                type = ShaderInputType::SInt;

            inputs.push_back(ShaderInput{ .location = input->location, .type = type });
        }

        uint32_t maxPushConstantsSize = _impl->physicalDevice.getProperties().limits.maxPushConstantsSize;
        if (pushConstants.size % 4 != 0 || pushConstants.size > maxPushConstantsSize)
            throw std::runtime_error("Invalid push constant size!");

        // Create shader module
        vk::ShaderModuleCreateInfo createInfo{
            .codeSize = spirv.size_bytes(),
            .pCode = spirv.data()
        };

        vk::ShaderModule shaderModule = _impl->device.createShaderModule(createInfo);

        vk::PushConstantRange pushConstantRange{
            .stageFlags = ShaderStagesToVulkan(pushConstants.stages),
            .offset = 0,
            .size = pushConstants.size
        };

        // Create pipeline layout
        uint32_t setCount = 0;
        for (const auto& b : bindings)
            if (b.set + 1u > setCount) setCount = b.set + 1u;

        std::vector<vk::DescriptorSetLayout> setLayouts;
        for (uint32_t set = 0; set < setCount; set++)
        {
            std::vector<ShaderBinding> setBindings;
            for (const auto& b : bindings)
                if (b.set == set) setBindings.push_back(b);
            setLayouts.push_back(CreateDescriptorSetLayout(_impl->device, setBindings));
        }

        vk::PipelineLayoutCreateInfo pipelineLayoutInfo{
            .setLayoutCount = static_cast<uint32_t>(setLayouts.size()),
            .pSetLayouts = setLayouts.data(),
            .pushConstantRangeCount = pushConstants.size == 0 ? 0u : 1u,
            .pPushConstantRanges = &pushConstantRange };
        vk::PipelineLayout pipelineLayout = _impl->device.createPipelineLayout(pipelineLayoutInfo);

        LOG_INFO("Created shader (%zu sets)", setLayouts.size());

        return Shader(this, &_impl->device, &setLayouts, &pipelineLayout, &shaderModule, inputs, pushConstants, materialLayout);
    }

    void Renderer::CreatePipeline(const MaterialSettings& settings, const VertexLayout& vertexLayout, const void* pipelineLayout, const void* shaderModule, void* outPipeline)
    {
        // Create pipeline
        vk::Format depthFormat = FindDepthFormat(_impl->physicalDevice);

        // Define shader stages
        vk::ShaderModule module = *static_cast<const vk::ShaderModule*>(shaderModule);
        vk::PipelineShaderStageCreateInfo vertShaderStageInfo{
            .stage = vk::ShaderStageFlagBits::eVertex,
            .module = module,
            .pName = "vertMain"
        };
        vk::PipelineShaderStageCreateInfo fragShaderStageInfo{
            .stage = vk::ShaderStageFlagBits::eFragment,
            .module = module,
            .pName = "fragMain"
        };
        vk::PipelineShaderStageCreateInfo shaderStages[] = { vertShaderStageInfo, fragShaderStageInfo };

        // Define vertex info
        vk::VertexInputBindingDescription bindingDescription = {
            .binding = 0,
            .stride = vertexLayout.stride,
            .inputRate = vk::VertexInputRate::eVertex
        };
        auto vertexAttributes = ConvertVertexAttributesToVulkan(vertexLayout.attributes);
        vk::PipelineVertexInputStateCreateInfo vertexInputInfo{
            .vertexBindingDescriptionCount = 1,
            .pVertexBindingDescriptions = &bindingDescription,
            .vertexAttributeDescriptionCount = static_cast<uint32_t>(vertexAttributes.size()),
            .pVertexAttributeDescriptions = vertexAttributes.data()
        };

        vk::PipelineInputAssemblyStateCreateInfo inputAssembly{ .topology = vk::PrimitiveTopology::eTriangleList };

        vk::PipelineViewportStateCreateInfo viewportState{ .viewportCount = 1, .scissorCount = 1 };
            
        vk::PipelineRasterizationStateCreateInfo rasterizer{
            .depthClampEnable = vk::False,
            .rasterizerDiscardEnable = vk::False,
            .polygonMode = vk::PolygonMode::eFill,
            .cullMode = settings.cull == CullMode::Back ? vk::CullModeFlagBits::eBack : vk::CullModeFlagBits::eNone,
            .frontFace = vk::FrontFace::eClockwise,
            .depthBiasEnable = vk::False,
            .lineWidth = 1.0f
        };

        vk::PipelineMultisampleStateCreateInfo multisampling{
            .rasterizationSamples = vk::SampleCountFlagBits::e1,
            .sampleShadingEnable = vk::False
        };

        bool blendEnabled = settings.blend == BlendMode::None ? false : true;
        vk::BlendFactor srcColorBlend;
        vk::BlendFactor dstColorBlend;
        vk::BlendOp blendOp;
        switch (settings.blend)
        {
        case BlendMode::Invert:
            srcColorBlend = vk::BlendFactor::eOneMinusDstColor;
            dstColorBlend = vk::BlendFactor::eZero;
            blendOp = vk::BlendOp::eAdd;
            break;
        default:
            srcColorBlend = vk::BlendFactor::eSrcAlpha;
            dstColorBlend = vk::BlendFactor::eOneMinusSrcAlpha;
            blendOp = vk::BlendOp::eAdd;
            break;
        }

        vk::PipelineDepthStencilStateCreateInfo depthStencil{
            .depthTestEnable = settings.depthTest ? vk::True : vk::False,
            .depthWriteEnable = settings.depthWrite ? vk::True : vk::False,
            .depthCompareOp = vk::CompareOp::eLess,
            .depthBoundsTestEnable = vk::False,
            .stencilTestEnable = vk::False
        };

        vk::PipelineColorBlendAttachmentState colorBlendAttachment{
            .blendEnable = blendEnabled ? vk::True : vk::False,
            .srcColorBlendFactor = srcColorBlend,
            .dstColorBlendFactor = dstColorBlend,
            .colorBlendOp = blendOp,
            .srcAlphaBlendFactor = vk::BlendFactor::eOne,
            .dstAlphaBlendFactor = vk::BlendFactor::eOneMinusSrcAlpha,
            .alphaBlendOp = vk::BlendOp::eAdd,
            .colorWriteMask = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA
        };

        vk::PipelineColorBlendStateCreateInfo colorBlending{
            .logicOpEnable = vk::False,
            .logicOp = vk::LogicOp::eCopy,
            .attachmentCount = 1,
            .pAttachments = &colorBlendAttachment
        };

        std::vector<vk::DynamicState> dynamicStates = { vk::DynamicState::eViewport, vk::DynamicState::eScissor };
        vk::PipelineDynamicStateCreateInfo dynamicState{ .dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()), .pDynamicStates = dynamicStates.data() };

        vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo> pipelineCreateInfoChain = {
            {
                .stageCount = 2,
                .pStages = shaderStages,
                .pVertexInputState = &vertexInputInfo,
                .pInputAssemblyState = &inputAssembly,
                .pViewportState = &viewportState,
                .pRasterizationState = &rasterizer,
                .pMultisampleState = &multisampling,
                .pDepthStencilState = &depthStencil,
                .pColorBlendState = &colorBlending,
                .pDynamicState = &dynamicState,
                .layout = *static_cast<const vk::PipelineLayout*>(pipelineLayout),
                .renderPass = nullptr
            },
            {
                .colorAttachmentCount = 1,
                .pColorAttachmentFormats = &_impl->swapChainSurfaceFormat.format,
                .depthAttachmentFormat = depthFormat
            }
        };

        *static_cast<vk::Pipeline*>(outPipeline) = _impl->device.createGraphicsPipeline(nullptr, pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>()).value;

        _impl->pipelineCount++;
    }

    Mesh Renderer::CreateMesh(const void* vertices, uint32_t verticesSize, const VertexLayout& vertexLayout, std::span<const uint32_t> indices)
    {
        if (verticesSize == 0 || indices.size() == 0)
        {
            return Mesh(this, nullptr, {}, nullptr, nullptr, nullptr, nullptr, 0);
        }

        auto& creationContext = _impl->GetThreadResourceCreationContext();

        // Create vertex buffer
        vk::DeviceSize vertexBufferSize = verticesSize;

        auto [vertexStagingBufer, vertexStagingBufferAlloc] =
            CreateBuffer(_impl->allocator, vertexBufferSize, vk::BufferUsageFlagBits::eTransferSrc, BufferAccessType::Temporary);

        void* vertexDataStaging;
        vmaMapMemory(_impl->allocator, vertexStagingBufferAlloc, &vertexDataStaging);
        memcpy(vertexDataStaging, vertices, vertexBufferSize);
        vmaUnmapMemory(_impl->allocator, vertexStagingBufferAlloc);
        vmaFlushAllocation(_impl->allocator, vertexStagingBufferAlloc, 0, vertexBufferSize);

        auto [vertexBuffer, vertexBufferAlloc] =
            CreateBuffer(_impl->allocator, vertexBufferSize, vk::BufferUsageFlagBits::eVertexBuffer | vk::BufferUsageFlagBits::eTransferDst, BufferAccessType::GpuOnly);

        CopyBuffer(_impl->device, creationContext, _impl->queue, _impl->queueMutex, vertexStagingBufer, vertexBuffer, vertexBufferSize);

        vmaDestroyBuffer(_impl->allocator, vertexStagingBufer, vertexStagingBufferAlloc);

        // Create index buffer
        vk::DeviceSize indexBufferSize = indices.size_bytes();

        auto [indexStagingBufer, indexStagingBufferAlloc] =
            CreateBuffer(_impl->allocator, indexBufferSize, vk::BufferUsageFlagBits::eTransferSrc, BufferAccessType::Temporary);

        void* indexDataStaging;
        vmaMapMemory(_impl->allocator, indexStagingBufferAlloc, &indexDataStaging);
        memcpy(indexDataStaging, indices.data(), indexBufferSize);
        vmaUnmapMemory(_impl->allocator, indexStagingBufferAlloc);
        vmaFlushAllocation(_impl->allocator, indexStagingBufferAlloc, 0, indexBufferSize);

        auto [indexBuffer, indexBufferAlloc] =
            CreateBuffer(_impl->allocator, indexBufferSize, vk::BufferUsageFlagBits::eIndexBuffer | vk::BufferUsageFlagBits::eTransferDst, BufferAccessType::GpuOnly);

        CopyBuffer(_impl->device, creationContext, _impl->queue, _impl->queueMutex, indexStagingBufer, indexBuffer, indexBufferSize);

        vmaDestroyBuffer(_impl->allocator, indexStagingBufer, indexStagingBufferAlloc);

        // Create mesh
        return Mesh(this, &_impl->allocator, vertexLayout, &vertexBuffer, &vertexBufferAlloc, &indexBuffer, &indexBufferAlloc, indices.size());
    }

    Texture Renderer::CreateTexture(const void* pixels, uint32_t width, uint32_t height, TextureFormat format, ShaderStage stages)
    {
        if (!pixels)
        {
            LOG_ERROR("Texture data is nullptr!");
            throw std::runtime_error("Texture data is nullptr!");
        }
        if (width == 0 || height == 0)
        {
            LOG_ERROR("Width and height must not be 0!");
            throw std::runtime_error("Width and height must not be 0!");
        }

        vk::DeviceSize imageSize = width * height;
        switch (format)
        {
        case TextureFormat::RGBA8:
            imageSize *= 4;
            break;
        }

        VmaAllocationInfo resultInfo;
        auto [stagingBuffer, stagingBufferAlloc] =
            CreateBuffer(_impl->allocator, imageSize, vk::BufferUsageFlagBits::eTransferSrc, BufferAccessType::Temporary, &resultInfo);

        void* data;
        vmaMapMemory(_impl->allocator, stagingBufferAlloc, &data);
        memcpy(data, pixels, imageSize);
        vmaUnmapMemory(_impl->allocator, stagingBufferAlloc);
        vmaFlushAllocation(_impl->allocator, stagingBufferAlloc, 0, imageSize);

        vk::Format vkFormat;
        switch (format)
        {
        case TextureFormat::RGBA8:
            vkFormat = vk::Format::eR8G8B8A8Srgb;
            break;
        }
        auto [image, allocation] = CreateImage(_impl->allocator,
            width, height,
            vkFormat,
            vk::ImageTiling::eOptimal,
            vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled);

        auto& creationContext = _impl->GetThreadResourceCreationContext();
        BeginSingleTimeCommands(_impl->device, creationContext);
        TransitionImageLayout(creationContext.commandBuffer, image, vk::ImageLayout::eUndefined, vk::ImageLayout::eTransferDstOptimal);

        vk::BufferImageCopy region{
            .bufferOffset = 0,
            .bufferRowLength = 0,
            .bufferImageHeight = 0,
            .imageSubresource = {.aspectMask = vk::ImageAspectFlagBits::eColor, .mipLevel = 0, .baseArrayLayer = 0, .layerCount = 1 },
            .imageOffset = { 0, 0, 0 },
            .imageExtent = { width, height, 1 }
        };

        creationContext.commandBuffer.copyBufferToImage(stagingBuffer, image, vk::ImageLayout::eTransferDstOptimal, region);

        TransitionImageLayout(creationContext.commandBuffer, image, vk::ImageLayout::eTransferDstOptimal, vk::ImageLayout::eShaderReadOnlyOptimal);
        EndSingleTimeCommands(_impl->device, creationContext, _impl->queue, _impl->queueMutex);

        vmaDestroyBuffer(_impl->allocator, stagingBuffer, stagingBufferAlloc);

        vk::ImageView view = CreateImageView(_impl->device, image, vk::Format::eR8G8B8A8Srgb, vk::ImageAspectFlagBits::eColor);

        vk::DescriptorSetLayout setLayout = CreateDescriptorSetLayout(_impl->device, std::vector<ShaderBinding>{
            { .index = 0, .type = ShaderBindingType::Texture, .stages = stages }
        });

        vk::DescriptorSetAllocateInfo setAllocInfo{
            .descriptorPool = _impl->descriptorPool,
            .descriptorSetCount = 1,
            .pSetLayouts = &setLayout
        };
        vk::DescriptorSet set = _impl->device.allocateDescriptorSets(setAllocInfo).front();

        vk::DescriptorImageInfo imageInfo{ .sampler = _impl->textureSampler, .imageView = view, .imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal };
        vk::WriteDescriptorSet write{
            .dstSet = set,
            .dstBinding = 0,
            .dstArrayElement = 0,
            .descriptorCount = 1,
            .descriptorType = vk::DescriptorType::eCombinedImageSampler,
            .pImageInfo = &imageInfo
        };
        _impl->device.updateDescriptorSets(write, {});

        LOG_INFO("Created texture (%dx%d)", width, height);
        
        return Texture(this, &_impl->device, &_impl->allocator, &_impl->descriptorPool, &image, &allocation, &view, &setLayout, &set);
    }

    Material Renderer::CreateMaterial(const Shader& shader, const MaterialSettings& settings)
    {
        auto& layout = shader.GetMaterialLayout();
        auto* setLayout = static_cast<vk::DescriptorSetLayout*>(shader.GetSetLayout(1));

        vk::DescriptorSet set = nullptr;
        vk::Buffer buffer = nullptr;
        VmaAllocation allocation = nullptr;
        VmaAllocationInfo allocInfo{};

        if (setLayout)
        {
            vk::DescriptorSetAllocateInfo setAllocInfo{
                .descriptorPool = _impl->descriptorPool,
                .descriptorSetCount = 1,
                .pSetLayouts = setLayout
            };
            set = _impl->device.allocateDescriptorSets(setAllocInfo).front();

            if (layout.values.size > 0)
            {
                std::tie(buffer, allocation) = CreateBuffer(_impl->allocator, layout.values.size, vk::BufferUsageFlagBits::eUniformBuffer, BufferAccessType::CpuAccessible, &allocInfo);
                memset(allocInfo.pMappedData, 0, layout.values.size);
                vmaFlushAllocation(_impl->allocator, allocation, 0, layout.values.size);

                vk::DescriptorBufferInfo bufferInfo{
                    .buffer = buffer,
                    .offset = 0,
                    .range = layout.values.size
                };
                vk::WriteDescriptorSet write{
                    .dstSet = set,
                    .dstBinding = layout.values.binding,
                    .dstArrayElement = 0,
                    .descriptorCount = 1,
                    .descriptorType = vk::DescriptorType::eUniformBuffer,
                    .pBufferInfo = &bufferInfo
                };
                _impl->device.updateDescriptorSets(write, {});
            }
        }

        RenderStage stage;
        if (settings.blend != BlendMode::None)
            stage = RenderStage::Transparent;
        else if (settings.cutout)
            stage = RenderStage::Cutout;
        else stage = RenderStage::Opaque;
        return Material(this, &shader, &_impl->device, &_impl->allocator, &_impl->descriptorPool, &_impl->textureSampler, &set, &buffer, &allocation, allocInfo.pMappedData, settings, stage);
    }

    void Renderer::QueueDeletion(std::function<void()> func)
    {
        _impl->deletionQueue.Push(_impl->frameIndex.load(), func);
    }

    void Renderer::DestroyPipeline(const void* pipeline)
    {
        _impl->pipelineCount--;
        QueueDeletion([device = _impl->device, pipeline = *static_cast<const vk::Pipeline*>(pipeline)] {
            device.destroyPipeline(pipeline);
        });
    }

    void Renderer::RenderMesh(const Shader& shader, const MaterialSettings& settings, const Mesh& mesh)
    {
        if (mesh.GetIndexCount() == 0) return;

        auto& commandBuffer = _impl->renderCommandBuffers[_impl->frameIndex.load()];

        commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, *static_cast<const vk::Pipeline*>(shader.GetPipeline(settings, mesh.GetLayout())));

        commandBuffer.bindVertexBuffers(0, *static_cast<vk::Buffer*>(mesh.GetVertexBuffer()), { 0 });
        commandBuffer.bindIndexBuffer(*static_cast<vk::Buffer*>(mesh.GetIndexBuffer()), 0, vk::IndexType::eUint32);

        commandBuffer.setViewport(0, vk::Viewport(0.0f, 0.0f, static_cast<float>(_impl->swapChainExtent.width), static_cast<float>(_impl->swapChainExtent.height), 0.0f, 1.0f));
        commandBuffer.setScissor(0, vk::Rect2D(vk::Offset2D(0, 0), _impl->swapChainExtent));

        commandBuffer.drawIndexed(mesh.GetIndexCount(), 1, 0, 0, 0);
    }

    void Renderer::RenderMesh(const Shader& shader, const Mesh& mesh)
    {
        RenderMesh(shader, MaterialSettings{}, mesh);
    }

    void Renderer::RenderMesh(const Material& material, const Mesh& mesh)
    {
        const Shader& shader = *material.GetShader();
        
        if (material.HasSet())
        {
            auto& commandBuffer = _impl->renderCommandBuffers[_impl->frameIndex.load()];
            commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, *static_cast<vk::PipelineLayout*>(shader.GetPipelineLayout()), 1, *static_cast<const vk::DescriptorSet*>(material.GetSet()), nullptr);
        }

        RenderMesh(shader, material.GetSettings(), mesh);
    }

    void Renderer::Stop()
    {
        {
            std::lock_guard<std::mutex> lock(_impl->queueMutex);
            _impl->device.waitIdle();
        }
    }

    uint32_t Renderer::GetDrawCount(RenderStage stage) const
    {
        return _impl->drawCount[(int)stage];
    }

    uint32_t Renderer::GetDrawCount() const
    {
        int total = 0;
        for (int i = 0; i < renderStageCount; i++)
            total += _impl->drawCount[i];
        return total;
    }
}