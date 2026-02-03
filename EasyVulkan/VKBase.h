#pragma once
#include "EasyVKStart.h"
// 定义vulkan命名空间，把Vulkan中一些基本对象的封装写在其中
namespace vulkan {

    //全局常量用constexpr修饰定义在类外：
    constexpr VkExtent2D defaultWindowSize = { 1280, 720 };

#ifndef NDEBUG
#define ENABLE_DEBUG_MESSENGER true
#else
#define ENABLE_DEBUG_MESSENGER false
#endif

    // 用于析构器中销毁Vulkan对象的宏，该宏调用相应Destroy函数后将handle设置为VK_NULL_HANDLE，以防止重复析构
#define DestroyHandleBy(Func) if (handle) { Func(graphicsBase::Base().Device(), handle, nullptr); handle = VK_NULL_HANDLE; }
    // 用于移动构造器中的宏，该宏复制来自另一对象的handle后，将另一对象的handle设置为VK_NULL_HANDLE，转移析构权限
#define MoveHandle handle = other.handle; other.handle = VK_NULL_HANDLE;

#define DefineMoveAssignmentOperator(type) type& operator=(type&& other) { this->~type(); MoveHandle; return *this; }

    // 该宏定义转换函数，通过返回handle将封装类型对象隐式转换到被封装handle的原始类型：
#define DefineHandleTypeOperator operator decltype(handle)() const { return handle; }
    // 该宏定义转换函数，用于取得被封装handle的地址
#define DefineAddressFunction const decltype(handle)* Address() const { return &handle; }
    // 这个宏用来把函数分割成能被多次执行，以及只执行一次的两个部分
#define ExecuteOnce(...) { static bool executed = false; if (executed) return __VA_ARGS__; executed = true; }
    // 将std::cout替换成outStream方便你把错误信息输出到自定义的位置
    inline auto& outStream = std::cout; //不是constexpr，因为std::cout具有外部链接

    // 定义一个单例类graphicsBase，该类将被用于管理Vulkan中那些最基础的对象和行为
    class graphicsBase {

        // vk version
        uint32_t apiVersion = VK_API_VERSION_1_0;


        //静态变量
        static graphicsBase singleton;
        //--------------------
        graphicsBase() = default;
        graphicsBase(graphicsBase&&) = delete;
        ~graphicsBase() {
            /*待Ch1-4填充*/
        }
        //单例类对象是静态的，未设定初始值亦无构造函数的成员会被零初始化
        VkInstance instance;
        std::vector<const char*> instanceLayers;
        std::vector<const char*> instanceExtensions;

        //该函数用于向instanceLayers或instanceExtensions容器中添加字符串指针，并确保不重复
        static void AddLayerOrExtension(std::vector<const char*>& container, const char* name) {
            for (auto& i : container)
                if (!strcmp(name, i)) //strcmp(...)在字符串匹配时返回0
                    return;           //如果层/扩展的名称已在容器中，直接返回
            container.push_back(name);
        }


        // debug messenger
        VkDebugUtilsMessengerEXT debugMessenger;

        VkResult CreateDebugMessenger() {
            static PFN_vkDebugUtilsMessengerCallbackEXT DebugUtilsMessengerCallback = [](
                VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
                VkDebugUtilsMessageTypeFlagsEXT messageTypes,
                const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
                void* pUserData)->VkBool32 {
                    std::cout << std::format("{}\n\n", pCallbackData->pMessage);
                    return VK_FALSE;
                };
            VkDebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfo = {
                .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
                .messageSeverity =
                    VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                    VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
                .messageType =
                    VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                    VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                    VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
                .pfnUserCallback = DebugUtilsMessengerCallback
            };
            PFN_vkCreateDebugUtilsMessengerEXT vkCreateDebugUtilsMessenger =
                reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
            if (vkCreateDebugUtilsMessenger) {
                VkResult result = vkCreateDebugUtilsMessenger(instance, &debugUtilsMessengerCreateInfo, nullptr, &debugMessenger);
                if (result)
                    std::cout << std::format("[ graphicsBase ] ERROR\nFailed to create a debug messenger!\nError code: {}\n", int32_t(result));
                return result;
            }
            std::cout << std::format("[ graphicsBase ] ERROR\nFailed to get the function pointer of vkCreateDebugUtilsMessengerEXT!\n");
            return VK_RESULT_MAX_ENUM;
        }


        // window surface
        VkSurfaceKHR surface;


        // device
        VkPhysicalDevice physicalDevice;
        VkPhysicalDeviceProperties physicalDeviceProperties;
        VkPhysicalDeviceMemoryProperties physicalDeviceMemoryProperties;
        std::vector<VkPhysicalDevice> availablePhysicalDevices;

        // 回调函数
        std::vector<void(*)()> callbacks_createDevice;
        std::vector<void(*)()> callbacks_destroyDevice;

        VkDevice device;
        //有效的索引从0开始，因此使用特殊值VK_QUEUE_FAMILY_IGNORED（为UINT32_MAX）为队列族索引的默认值
        uint32_t queueFamilyIndex_graphics = VK_QUEUE_FAMILY_IGNORED;
        uint32_t queueFamilyIndex_presentation = VK_QUEUE_FAMILY_IGNORED;
        uint32_t queueFamilyIndex_compute = VK_QUEUE_FAMILY_IGNORED;
        VkQueue queue_graphics;
        VkQueue queue_presentation;
        VkQueue queue_compute;

        std::vector<const char*> deviceExtensions;

        //该函数被DeterminePhysicalDevice(...)调用，用于检查物理设备是否满足所需的队列族类型，并将对应的队列族索引返回到queueFamilyIndices，执行成功时直接将索引写入相应成员变量
        VkResult GetQueueFamilyIndices(VkPhysicalDevice physicalDevice, bool enableGraphicsQueue, bool enableComputeQueue, uint32_t(&queueFamilyIndices)[3]) {
            uint32_t queueFamilyCount = 0;
            vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, nullptr);
            if (!queueFamilyCount)
                return VK_RESULT_MAX_ENUM;
            std::vector<VkQueueFamilyProperties> queueFamilyPropertieses(queueFamilyCount);
            vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, queueFamilyPropertieses.data());
            auto& [ig, ip, ic] = queueFamilyIndices;
            ig = ip = ic = VK_QUEUE_FAMILY_IGNORED;
            for (uint32_t i = 0; i < queueFamilyCount; i++) {
                //这三个VkBool32变量指示是否可获取（指应该被获取且能获取）相应队列族索引
                VkBool32
                    //只在enableGraphicsQueue为true时获取支持图形操作的队列族的索引
                    supportGraphics = enableGraphicsQueue && queueFamilyPropertieses[i].queueFlags & VK_QUEUE_GRAPHICS_BIT,
                    supportPresentation = false,
                    //只在enableComputeQueue为true时获取支持计算的队列族的索引
                    supportCompute = enableComputeQueue && queueFamilyPropertieses[i].queueFlags & VK_QUEUE_COMPUTE_BIT;
                //只在创建了window surface时获取支持呈现的队列族的索引
                if (surface)
                    if (VkResult result = vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice, i, surface, &supportPresentation)) {
                        std::cout << std::format("[ graphicsBase ] ERROR\nFailed to determine if the queue family supports presentation!\nError code: {}\n", int32_t(result));
                        return result;
                    }
                //若某队列族同时支持图形操作和计算
                if (supportGraphics && supportCompute) {
                    //若需要呈现，最好是三个队列族索引全部相同
                    if (supportPresentation) {
                        ig = ip = ic = i;
                        break;
                    }
                    //除非ig和ic都已取得且相同，否则将它们的值覆写为i，以确保两个队列族索引相同
                    if (ig != ic ||
                        ig == VK_QUEUE_FAMILY_IGNORED)
                        ig = ic = i;
                    //如果不需要呈现，那么已经可以break了
                    if (!surface)
                        break;
                }
                //若任何一个队列族索引可以被取得但尚未被取得，将其值覆写为i
                if (supportGraphics &&
                    ig == VK_QUEUE_FAMILY_IGNORED)
                    ig = i;
                if (supportPresentation &&
                    ip == VK_QUEUE_FAMILY_IGNORED)
                    ip = i;
                if (supportCompute &&
                    ic == VK_QUEUE_FAMILY_IGNORED)
                    ic = i;
            }
            if (ig == VK_QUEUE_FAMILY_IGNORED && enableGraphicsQueue ||
                ip == VK_QUEUE_FAMILY_IGNORED && surface ||
                ic == VK_QUEUE_FAMILY_IGNORED && enableComputeQueue)
                return VK_RESULT_MAX_ENUM;
            queueFamilyIndex_graphics = ig;
            queueFamilyIndex_presentation = ip;
            queueFamilyIndex_compute = ic;
            return VK_SUCCESS;
        }


        // swapchain
        std::vector <VkSurfaceFormatKHR> availableSurfaceFormats;

        VkSwapchainKHR swapchain;
        std::vector <VkImage> swapchainImages;
        std::vector <VkImageView> swapchainImageViews;

        //当前取得的交换链图像索引
        uint32_t currentImageIndex = 0;

        // 回调函数
        std::vector<void(*)()> callbacks_createSwapchain;
        std::vector<void(*)()> callbacks_destroySwapchain;

        //保存交换链的创建信息以便重建交换链
        VkSwapchainCreateInfoKHR swapchainCreateInfo = {};

        //该函数被CreateSwapchain(...)和RecreateSwapchain()调用
        VkResult CreateSwapchain_Internal() {
            if (VkResult result = vkCreateSwapchainKHR(device, &swapchainCreateInfo, nullptr, &swapchain))
            {
                std::cout << std::format("[ graphicsBase ] ERROR\nFailed to create a swapchain!\nError code: {}\n", int32_t(result));
                return result;
            }
            // 相同的方式，先获取count，再获取image handle
            uint32_t swapchainImageCount;
            if (VkResult result = vkGetSwapchainImagesKHR(device, swapchain, &swapchainImageCount, nullptr)) 
            {
                std::cout << std::format("[ graphicsBase ] ERROR\nFailed to get the count of swapchain images!\nError code: {}\n", int32_t(result));
                return result;
            }
            swapchainImages.resize(swapchainImageCount);
            if (VkResult result = vkGetSwapchainImagesKHR(device, swapchain, &swapchainImageCount, swapchainImages.data())) 
            {
                std::cout << std::format("[ graphicsBase ] ERROR\nFailed to get swapchain images!\nError code: {}\n", int32_t(result));
                return result;
            }
            // 创建image view
            swapchainImageViews.resize(swapchainImageCount);
            VkImageViewCreateInfo imageViewCreateInfo = 
            {
                .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
                .viewType = VK_IMAGE_VIEW_TYPE_2D,
                .format = swapchainCreateInfo.imageFormat,
                //.components = {}, //四个成员皆为VK_COMPONENT_SWIZZLE_IDENTITY
                .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }
            };
            for (size_t i = 0; i < swapchainImageCount; i++) 
            {
                imageViewCreateInfo.image = swapchainImages[i];
                if (VkResult result = vkCreateImageView(device, &imageViewCreateInfo, nullptr, &swapchainImageViews[i])) 
                {
                    std::cout << std::format("[ graphicsBase ] ERROR\nFailed to create a swapchain image view!\nError code: {}\n", int32_t(result));
                    return result;
                }
            }
            return VK_SUCCESS;
        }

        // 安全的执行回调函数
        static void ExecuteCallbacks(std::vector<void(*)()> callbacks) 
        {
            for (size_t size = callbacks.size(), i = 0; i < size; i++)
                callbacks[i]();
        }

    public:
        //静态函数
        //该函数用于访问单例
        static graphicsBase& Base() {
            return singleton;
        }

        //Getter
        VkInstance Instance() const {
            return instance;
        }
        const std::vector<const char*>& InstanceLayers() const {
            return instanceLayers;
        }
        const std::vector<const char*>& InstanceExtensions() const {
            return instanceExtensions;
        }

        // 以下函数用于创建Vulkan实例前
        void AddInstanceLayer(const char* layerName) {
            AddLayerOrExtension(instanceLayers, layerName);
        }
        void AddInstanceExtension(const char* extensionName) {
            AddLayerOrExtension(instanceExtensions, extensionName);
        }

        // 该函数用于创建Vulkan实例
        result_t CreateInstance(VkInstanceCreateFlags flags = 0) {
            if constexpr (ENABLE_DEBUG_MESSENGER)
                AddInstanceLayer("VK_LAYER_KHRONOS_validation"),
                AddInstanceExtension(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
            VkApplicationInfo applicationInfo = {
                .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
                .apiVersion = apiVersion
            };
            VkInstanceCreateInfo instanceCreateInfo = {
                .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
                .flags = flags,
                .pApplicationInfo = &applicationInfo,
                .enabledLayerCount = uint32_t(instanceLayers.size()),
                .ppEnabledLayerNames = instanceLayers.data(),
                .enabledExtensionCount = uint32_t(instanceExtensions.size()),
                .ppEnabledExtensionNames = instanceExtensions.data()
            };
            if (VkResult result = vkCreateInstance(&instanceCreateInfo, nullptr, &instance)) {
                std::cout << std::format("[ graphicsBase ] ERROR\nFailed to create a vulkan instance!\nError code: {}\n", int32_t(result));
                return result;
            }
            std::cout << std::format(
                "Vulkan API Version: {}.{}.{}\n",
                VK_API_VERSION_MAJOR(apiVersion),
                VK_API_VERSION_MINOR(apiVersion),
                VK_API_VERSION_PATCH(apiVersion));
            if constexpr (ENABLE_DEBUG_MESSENGER)
                CreateDebugMessenger();
            return VK_SUCCESS;
        }

        // 检查Instance的Layers是否可用
        VkResult CheckInstanceLayers(std::span<const char*> layersToCheck) {
            uint32_t layerCount;
            std::vector<VkLayerProperties> availableLayers;

            // 参数1：pPropertyCount，参数2：pProperties
            // 若2为null，则将可用层的数量返回到*1
            // 若2不为null，则由*1指定所需获取的VkLayerProperties的数量
            // 若传入的*1等于所有可用层的总数，函数成功时返回VK_SUCCESS，若传入的*1小于可用层总数，返回VK_INCOMPLETE。
            if (VkResult result = vkEnumerateInstanceLayerProperties(&layerCount, nullptr)) {
                std::cout << std::format("[ graphicsBase ] ERROR\nFailed to get the count of instance layers!\n");
                return result;
            }

            if (layerCount) {
                availableLayers.resize(layerCount);

                // 若2非nullptr，则将*1个可用层的VkLayerProperties返回到*2
                if (VkResult result = vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data())) {
                    std::cout << std::format("[ graphicsBase ] ERROR\nFailed to enumerate instance layer properties!\nError code: {}\n", int32_t(result));
                    return result;
                }
                for (auto& i : layersToCheck) {
                    bool found = false;
                    for (auto& j : availableLayers)
                        if (!strcmp(i, j.layerName)) {
                            found = true;
                            break;
                        }
                    if (!found)
                        i = nullptr;
                }
            }
            else
                for (auto& i : layersToCheck)
                    i = nullptr;
            //一切顺利则返回VK_SUCCESS
            return VK_SUCCESS;
        }
        void InstanceLayers(const std::vector<const char*>& layerNames) {
            instanceLayers = layerNames;
        }
        VkResult CheckInstanceExtensions(std::span<const char*> extensionsToCheck, const char* layerName) const {
            uint32_t extensionCount;
            std::vector<VkExtensionProperties> availableExtensions;
            // 和CheckInstanceLayers基本一致，多了一个layerName参数，就是指定取得哪一层的extensions
            // 因有些扩展隶属于特定的层，在此填入层的名称，若为nullptr，则取得所有默认提供或隐式开启的层的扩展
            if (VkResult result = vkEnumerateInstanceExtensionProperties(layerName, &extensionCount, nullptr)) 
            {
                layerName ?
                    std::cout << std::format("[ graphicsBase ] ERROR\nFailed to get the count of instance extensions!\nLayer name:{}\n", layerName) :
                    std::cout << std::format("[ graphicsBase ] ERROR\nFailed to get the count of instance extensions!\n");
                return result;
            }
            if (extensionCount) 
            {
                availableExtensions.resize(extensionCount);
                if (VkResult result = vkEnumerateInstanceExtensionProperties(layerName, &extensionCount, availableExtensions.data())) 
                {
                    std::cout << std::format("[ graphicsBase ] ERROR\nFailed to enumerate instance extension properties!\nError code: {}\n", int32_t(result));
                    return result;
                }
                for (auto& i : extensionsToCheck) 
                {
                    bool found = false;
                    for (auto& j : availableExtensions)
                        if (!strcmp(i, j.extensionName)) 
                        {
                            found = true;
                            break;
                        }
                    if (!found)
                        i = nullptr;
                }
            }
            else
                for (auto& i : extensionsToCheck)
                    i = nullptr;
            return VK_SUCCESS;
        }
        void InstanceExtensions(const std::vector<const char*>& extensionNames) {
            instanceExtensions = extensionNames;
        }

        // window surface 
        //Getter
        VkSurfaceKHR Surface() const {
            return surface;
        }

        //该函数用于选择物理设备前
        void Surface(VkSurfaceKHR surface) {
            if (!this->surface)
                this->surface = surface;
        }

        // device
        // Getter
        VkPhysicalDevice PhysicalDevice() const {
            return physicalDevice;
        }
        const VkPhysicalDeviceProperties& PhysicalDeviceProperties() const {
            return physicalDeviceProperties;
        }
        const VkPhysicalDeviceMemoryProperties& PhysicalDeviceMemoryProperties() const {
            return physicalDeviceMemoryProperties;
        }
        VkPhysicalDevice AvailablePhysicalDevice(uint32_t index) const {
            return availablePhysicalDevices[index];
        }
        uint32_t AvailablePhysicalDeviceCount() const {
            return uint32_t(availablePhysicalDevices.size());
        }

        VkDevice Device() const {
            return device;
        }

        // 回调函数
        void AddCallback_CreateDevice(void(*function)()) {
            callbacks_createDevice.push_back(function);
        }
        void AddCallback_DestroyDevice(void(*function)()) {
            callbacks_destroyDevice.push_back(function);
        }


        uint32_t QueueFamilyIndex_Graphics() const {
            return queueFamilyIndex_graphics;
        }
        uint32_t QueueFamilyIndex_Presentation() const {
            return queueFamilyIndex_presentation;
        }
        uint32_t QueueFamilyIndex_Compute() const {
            return queueFamilyIndex_compute;
        }
        VkQueue Queue_Graphics() const {
            return queue_graphics;
        }
        VkQueue Queue_Presentation() const {
            return queue_presentation;
        }
        VkQueue Queue_Compute() const {
            return queue_compute;
        }

        const std::vector<const char*>& DeviceExtensions() const 
        {
            return deviceExtensions;
        }

        // 用vkDeviceWaitIdle(...)等待逻辑设备空闲
        // Vulkan中粒度最粗最省事的同步手段，常用于销毁逻辑设备，或销毁由逻辑设备分配的Vulkan对象前，以确保相关资源已不被使用
        VkResult WaitIdle() const 
        {
            VkResult result = vkDeviceWaitIdle(device);
            if (result)
                std::cout << std::format("[ graphicsBase ] ERROR\nFailed to wait for the device to be idle!\nError code: {}\n", int32_t(result));
            return result;
        }

        //该函数用于创建逻辑设备前
        void AddDeviceExtension(const char* extensionName) {
            AddLayerOrExtension(deviceExtensions, extensionName);
        }
        //该函数用于获取物理设备
        VkResult GetPhysicalDevices() {
            uint32_t deviceCount;
            if (VkResult result = vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr)) {
                std::cout << std::format("[ graphicsBase ] ERROR\nFailed to get the count of physical devices!\nError code: {}\n", int32_t(result));
                return result;
            }
            // 0个物理设备，直接abort
            if (!deviceCount)
                std::cout << std::format("[ graphicsBase ] ERROR\nFailed to find any physical device supports vulkan!\n"),
                abort();
            availablePhysicalDevices.resize(deviceCount);
            VkResult result = vkEnumeratePhysicalDevices(instance, &deviceCount, availablePhysicalDevices.data());
            if (result)
                std::cout << std::format("[ graphicsBase ] ERROR\nFailed to enumerate physical devices!\nError code: {}\n", int32_t(result));
            return result;
        }
        //该函数用于指定所用物理设备并调用GetQueueFamilyIndices(...)取得队列族索引
        VkResult DeterminePhysicalDevice(uint32_t deviceIndex = 0, bool enableGraphicsQueue = true, bool enableComputeQueue = true) {
            //定义一个特殊值用于标记一个队列族索引已被找过但未找到
            static constexpr uint32_t notFound = INT32_MAX; //== VK_QUEUE_FAMILY_IGNORED & INT32_MAX
            //定义队列族索引组合的结构体
            struct queueFamilyIndexCombination {
                uint32_t graphics = VK_QUEUE_FAMILY_IGNORED;
                uint32_t presentation = VK_QUEUE_FAMILY_IGNORED;
                uint32_t compute = VK_QUEUE_FAMILY_IGNORED;
            };
            //queueFamilyIndexCombinations用于为各个物理设备保存一份队列族索引组合
            static std::vector<queueFamilyIndexCombination> queueFamilyIndexCombinations(availablePhysicalDevices.size());
            auto& [ig, ip, ic] = queueFamilyIndexCombinations[deviceIndex];

            //如果有任何队列族索引已被找过但未找到，返回VK_RESULT_MAX_ENUM
            if (ig == notFound && enableGraphicsQueue ||
                ip == notFound && surface ||
                ic == notFound && enableComputeQueue)
                return VK_RESULT_MAX_ENUM;

            //如果有任何队列族索引应被获取但还未被找过
            if (ig == VK_QUEUE_FAMILY_IGNORED && enableGraphicsQueue ||
                ip == VK_QUEUE_FAMILY_IGNORED && surface ||
                ic == VK_QUEUE_FAMILY_IGNORED && enableComputeQueue) {
                uint32_t indices[3];
                VkResult result = GetQueueFamilyIndices(availablePhysicalDevices[deviceIndex], enableGraphicsQueue, enableComputeQueue, indices);
                //若GetQueueFamilyIndices(...)返回VK_SUCCESS或VK_RESULT_MAX_ENUM（vkGetPhysicalDeviceSurfaceSupportKHR(...)执行成功但没找齐所需队列族），
                //说明对所需队列族索引已有结论，保存结果到queueFamilyIndexCombinations[deviceIndex]中相应变量
                //应被获取的索引若仍为VK_QUEUE_FAMILY_IGNORED，说明未找到相应队列族，VK_QUEUE_FAMILY_IGNORED（~0u）与INT32_MAX做位与得到的数值等于notFound
                if (result == VK_SUCCESS ||
                    result == VK_RESULT_MAX_ENUM) {
                    if (enableGraphicsQueue)
                        ig = indices[0] & INT32_MAX;
                    if (surface)
                        ip = indices[1] & INT32_MAX;
                    if (enableComputeQueue)
                        ic = indices[2] & INT32_MAX;
                }
                //如果GetQueueFamilyIndices(...)执行失败，return
                if (result)
                    return result;
            }

            //若以上两个if分支皆不执行，则说明所需的队列族索引皆已被获取，从queueFamilyIndexCombinations[deviceIndex]中取得索引
            else {
                queueFamilyIndex_graphics = enableGraphicsQueue ? ig : VK_QUEUE_FAMILY_IGNORED;
                queueFamilyIndex_presentation = surface ? ip : VK_QUEUE_FAMILY_IGNORED;
                queueFamilyIndex_compute = enableComputeQueue ? ic : VK_QUEUE_FAMILY_IGNORED;
            }
            physicalDevice = availablePhysicalDevices[deviceIndex];
            return VK_SUCCESS;
        }
        //该函数用于创建逻辑设备，并取得队列
        VkResult CreateDevice(VkDeviceCreateFlags flags = 0) {
            float queuePriority = 1.f;
            // graphics，presentation，compute
            // presentation到底干啥用的？？
            VkDeviceQueueCreateInfo queueCreateInfos[3] = {
                {
                    .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
                    .queueCount = 1,
                    .pQueuePriorities = &queuePriority },
                {
                    .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
                    .queueCount = 1,
                    .pQueuePriorities = &queuePriority },
                {
                    .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
                    .queueCount = 1,
                    .pQueuePriorities = &queuePriority } };
            uint32_t queueCreateInfoCount = 0;
            if (queueFamilyIndex_graphics != VK_QUEUE_FAMILY_IGNORED)
            {
                queueCreateInfos[queueCreateInfoCount++].queueFamilyIndex = queueFamilyIndex_graphics;
            }
            if (queueFamilyIndex_presentation != VK_QUEUE_FAMILY_IGNORED &&
                queueFamilyIndex_presentation != queueFamilyIndex_graphics)
            {
                queueCreateInfos[queueCreateInfoCount++].queueFamilyIndex = queueFamilyIndex_presentation;
            }
            if (queueFamilyIndex_compute != VK_QUEUE_FAMILY_IGNORED &&
                queueFamilyIndex_compute != queueFamilyIndex_graphics &&
                queueFamilyIndex_compute != queueFamilyIndex_presentation)
            {
                queueCreateInfos[queueCreateInfoCount++].queueFamilyIndex = queueFamilyIndex_compute;
            }
            VkPhysicalDeviceFeatures physicalDeviceFeatures;
            vkGetPhysicalDeviceFeatures(physicalDevice, &physicalDeviceFeatures);

            // 填写deviceCreateInfo
            VkDeviceCreateInfo deviceCreateInfo = {
                .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
                .flags = flags,
                .queueCreateInfoCount = queueCreateInfoCount,
                .pQueueCreateInfos = queueCreateInfos,
                .enabledExtensionCount = uint32_t(deviceExtensions.size()),
                .ppEnabledExtensionNames = deviceExtensions.data(),
                .pEnabledFeatures = &physicalDeviceFeatures
            };

            // 调用vkCreateDevice
            if (VkResult result = vkCreateDevice(physicalDevice, &deviceCreateInfo, nullptr, &device)) 
            {
                std::cout << std::format("[ graphicsBase ] ERROR\nFailed to create a vulkan logical device!\nError code: {}\n", int32_t(result));
                return result;
            }
            // 取得devicequeue
            if (queueFamilyIndex_graphics != VK_QUEUE_FAMILY_IGNORED)
                vkGetDeviceQueue(device, queueFamilyIndex_graphics, 0, &queue_graphics);
            if (queueFamilyIndex_presentation != VK_QUEUE_FAMILY_IGNORED)
                vkGetDeviceQueue(device, queueFamilyIndex_presentation, 0, &queue_presentation);
            if (queueFamilyIndex_compute != VK_QUEUE_FAMILY_IGNORED)
                vkGetDeviceQueue(device, queueFamilyIndex_compute, 0, &queue_compute);

            vkGetPhysicalDeviceProperties(physicalDevice, &physicalDeviceProperties);
            vkGetPhysicalDeviceMemoryProperties(physicalDevice, &physicalDeviceMemoryProperties);
            //输出所用的物理设备名称
            std::cout << std::format("Renderer: {}\n", physicalDeviceProperties.deviceName);

            ExecuteCallbacks(callbacks_createDevice);

            return VK_SUCCESS;
        }
        //以下函数用于创建逻辑设备失败后
        VkResult CheckDeviceExtensions(std::span<const char*> extensionsToCheck, const char* layerName = nullptr) const {
            /*待Ch1-3填充*/
        }
        void DeviceExtensions(const std::vector<const char*>& extensionNames) {
            deviceExtensions = extensionNames;
        }

        // swapchain
        public:
            //Getter
            const VkFormat& AvailableSurfaceFormat(uint32_t index) const {
                return availableSurfaceFormats[index].format;
            }
            const VkColorSpaceKHR& AvailableSurfaceColorSpace(uint32_t index) const {
                return availableSurfaceFormats[index].colorSpace;
            }
            uint32_t AvailableSurfaceFormatCount() const {
                return uint32_t(availableSurfaceFormats.size());
            }

            VkSwapchainKHR Swapchain() const {
                return swapchain;
            }
            VkImage SwapchainImage(uint32_t index) const {
                return swapchainImages[index];
            }
            VkImageView SwapchainImageView(uint32_t index) const {
                return swapchainImageViews[index];
            }
            uint32_t SwapchainImageCount() const {
                return uint32_t(swapchainImages.size());
            }
            const VkSwapchainCreateInfoKHR& SwapchainCreateInfo() const {
                return swapchainCreateInfo;
            }

            VkResult GetSurfaceFormats() {
                uint32_t surfaceFormatCount;
                if (VkResult result = vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &surfaceFormatCount, nullptr)) 
                {
                    std::cout << std::format("[ graphicsBase ] ERROR\nFailed to get the count of surface formats!\nError code: {}\n", int32_t(result));
                    return result;
                }
                if (!surfaceFormatCount)
                {
                    std::cout << std::format("[ graphicsBase ] ERROR\nFailed to find any supported surface format!\n"),
                        abort();
                }
                availableSurfaceFormats.resize(surfaceFormatCount);
                VkResult result = vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &surfaceFormatCount, availableSurfaceFormats.data());
                if (result)
                {
                    std::cout << std::format("[ graphicsBase ] ERROR\nFailed to get surface formats!\nError code: {}\n", int32_t(result));
                }
                return result;
            }
            VkResult SetSurfaceFormat(VkSurfaceFormatKHR surfaceFormat) {
                bool formatIsAvailable = false;
                if (!surfaceFormat.format) 
                {
                    //如果格式未指定，只匹配色彩空间，图像格式有啥就用啥
                    for (auto& i : availableSurfaceFormats)
                    {
                        if (i.colorSpace == surfaceFormat.colorSpace) 
                        {
                            swapchainCreateInfo.imageFormat = i.format;
                            swapchainCreateInfo.imageColorSpace = i.colorSpace;
                            formatIsAvailable = true;
                            break;
                        }
                    }
                }
                else
                {
                    //否则匹配格式和色彩空间
                    for (auto& i : availableSurfaceFormats)
                    {
                        if (i.format == surfaceFormat.format && i.colorSpace == surfaceFormat.colorSpace)
                        {
                            swapchainCreateInfo.imageFormat = i.format;
                            swapchainCreateInfo.imageColorSpace = i.colorSpace;
                            formatIsAvailable = true;
                            break;
                        }
                    }
                }
                //如果没有符合的格式，恰好有个语义相符的错误代码
                if (!formatIsAvailable)
                {
                    return VK_ERROR_FORMAT_NOT_SUPPORTED;
                }
                //如果交换链已存在，调用RecreateSwapchain()重建交换链
                if (swapchain)
                {
                    return RecreateSwapchain();
                }
                return VK_SUCCESS;
            }

            VkResult CreateSwapchain(bool limitFrameRate = true, VkSwapchainCreateFlagsKHR flags = 0) {
                VkSurfaceCapabilitiesKHR surfaceCapabilities = {};
                if (VkResult result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &surfaceCapabilities)) 
                {
                    std::cout << std::format("[ graphicsBase ] ERROR\nFailed to get physical device surface capabilities!\nError code: {}\n", int32_t(result));
                    return result;
                }

                // 交换链图像的数量，使用最小数量+1
                swapchainCreateInfo.minImageCount = surfaceCapabilities.minImageCount + (surfaceCapabilities.maxImageCount > surfaceCapabilities.minImageCount);
                // 图像的尺寸
                swapchainCreateInfo.imageExtent =
                    surfaceCapabilities.currentExtent.width == -1 ?
                    VkExtent2D{
                        glm::clamp(defaultWindowSize.width, surfaceCapabilities.minImageExtent.width, surfaceCapabilities.maxImageExtent.width),
                        glm::clamp(defaultWindowSize.height, surfaceCapabilities.minImageExtent.height, surfaceCapabilities.maxImageExtent.height) } :
                        surfaceCapabilities.currentExtent;

                // 使用当前变换
                swapchainCreateInfo.preTransform = surfaceCapabilities.currentTransform;
                // 透明度处理方式
                if (surfaceCapabilities.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR)
                {
                    swapchainCreateInfo.compositeAlpha = VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
                }
                else
                {
                    for (size_t i = 0; i < 4; i++)
                    {
                        if (surfaceCapabilities.supportedCompositeAlpha & 1 << i)
                        {
                            swapchainCreateInfo.compositeAlpha = VkCompositeAlphaFlagBitsKHR(surfaceCapabilities.supportedCompositeAlpha & 1 << i);
                            break;
                        }
                    }
                }
                // 图像用途
                swapchainCreateInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
                if (surfaceCapabilities.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                {
                    swapchainCreateInfo.imageUsage |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
                }
                if (surfaceCapabilities.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT)
                {
                    swapchainCreateInfo.imageUsage |= VK_IMAGE_USAGE_TRANSFER_DST_BIT;
                }
                else
                {
                    std::cout << std::format("[ graphicsBase ] WARNING\nVK_IMAGE_USAGE_TRANSFER_DST_BIT isn't supported!\n");
                }

                // 是否已获取到surface格式？
                if (availableSurfaceFormats.empty())
                {
                    if (VkResult result = GetSurfaceFormats()) return result;
                }
                // 若没有SetSurfaceFormat，那么指定一个默认格式
                if (!swapchainCreateInfo.imageFormat)
                {
                    // 用&&操作符来短路执行
                    if (SetSurfaceFormat({ VK_FORMAT_R8G8B8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR }) &&
                        SetSurfaceFormat({ VK_FORMAT_B8G8R8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR }))
                    {
                        // 如果找不到上述图像格式和色彩空间的组合，那只能有什么用什么，采用availableSurfaceFormats中的第一组
                        swapchainCreateInfo.imageFormat = availableSurfaceFormats[0].format;
                        swapchainCreateInfo.imageColorSpace = availableSurfaceFormats[0].colorSpace;
                        std::cout << std::format("[ graphicsBase ] WARNING\nFailed to select a four-component UNORM surface format!\n");
                    }
                }
                // 指定呈现模式
                uint32_t surfacePresentModeCount;
                if (VkResult result = vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &surfacePresentModeCount, nullptr)) 
                {
                    std::cout << std::format("[ graphicsBase ] ERROR\nFailed to get the count of surface present modes!\nError code: {}\n", int32_t(result));
                    return result;
                }
                if (!surfacePresentModeCount)
                {
                    std::cout << std::format("[ graphicsBase ] ERROR\nFailed to find any surface present mode!\n"),
                        abort();
                }
                std::vector<VkPresentModeKHR> surfacePresentModes(surfacePresentModeCount);
                if (VkResult result = vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &surfacePresentModeCount, surfacePresentModes.data())) 
                {
                    std::cout << std::format("[ graphicsBase ] ERROR\nFailed to get surface present modes!\nError code: {}\n", int32_t(result));
                    return result;
                }
                // VK_PRESENT_MODE_IMMEDIATE_KHR，VK_PRESENT_MODE_FIFO_KHR，VK_PRESENT_MODE_MAILBOX_KHR
                swapchainCreateInfo.presentMode = VK_PRESENT_MODE_FIFO_KHR;
                if (!limitFrameRate)
                {
                    for (size_t i = 0; i < surfacePresentModeCount; i++)
                    {
                        if (surfacePresentModes[i] == VK_PRESENT_MODE_MAILBOX_KHR)
                        {
                            swapchainCreateInfo.presentMode = VK_PRESENT_MODE_MAILBOX_KHR;
                            break;
                        }
                    }
                }

                // 填写创建信息结构体的剩余参数
                swapchainCreateInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
                swapchainCreateInfo.flags = flags;
                swapchainCreateInfo.surface = surface;
                swapchainCreateInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
                swapchainCreateInfo.clipped = VK_TRUE;
                // 视点数为1
                swapchainCreateInfo.imageArrayLayers = 1;

                if (VkResult result = CreateSwapchain_Internal())
                    return result;
                ExecuteCallbacks(callbacks_createSwapchain);
                return VK_SUCCESS;
            }

            //该函数用于重建交换链
            VkResult RecreateSwapchain() {
                VkSurfaceCapabilitiesKHR surfaceCapabilities = {};
                if (VkResult result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &surfaceCapabilities)) 
                {
                    std::cout << std::format("[ graphicsBase ] ERROR\nFailed to get physical device surface capabilities!\nError code: {}\n", int32_t(result));
                    return result;
                }
                if (surfaceCapabilities.currentExtent.width == 0 || surfaceCapabilities.currentExtent.height == 0) return VK_SUBOPTIMAL_KHR;
                swapchainCreateInfo.imageExtent = surfaceCapabilities.currentExtent;

                // 向swapchainCreateInfo.oldSwapchain填入旧交换链的handle，这样可能会有利于重用一些资源
                swapchainCreateInfo.oldSwapchain = swapchain;

                VkResult result = vkQueueWaitIdle(queue_graphics);
                // 仅在等待图形队列成功，且图形与呈现所用队列不同时等待呈现队列
                if (!result && queue_graphics != queue_presentation) result = vkQueueWaitIdle(queue_presentation);
                if (result) 
                {
                    std::cout << std::format("[ graphicsBase ] ERROR\nFailed to wait for the queue to be idle!\nError code: {}\n", int32_t(result));
                    return result;
                }

                //销毁旧交换链相关对象
                ExecuteCallbacks(callbacks_destroySwapchain);
                for (auto& i : swapchainImageViews)
                    if (i)
                        vkDestroyImageView(device, i, nullptr);
                swapchainImageViews.resize(0);

                if (result = CreateSwapchain_Internal())
                    return result;

                ExecuteCallbacks(callbacks_createSwapchain);
                return VK_SUCCESS;
            }

            //Getter
            uint32_t CurrentImageIndex() const { return currentImageIndex; }
            //该函数用于获取交换链图像索引到currentImageIndex，以及在需要重建交换链时调用RecreateSwapchain()、重建交换链后销毁旧交换链
            result_t SwapImage(VkSemaphore semaphore_imageIsAvailable) 
            {
                //销毁旧交换链（若存在）
                if (swapchainCreateInfo.oldSwapchain && swapchainCreateInfo.oldSwapchain != swapchain) 
                {
                    vkDestroySwapchainKHR(device, swapchainCreateInfo.oldSwapchain, nullptr);
                    swapchainCreateInfo.oldSwapchain = VK_NULL_HANDLE;
                }
                //获取交换链图像索引
                while (VkResult result = vkAcquireNextImageKHR(device, swapchain, UINT64_MAX, semaphore_imageIsAvailable, VK_NULL_HANDLE, &currentImageIndex))
                    switch (result) {
                    case VK_SUBOPTIMAL_KHR:
                    case VK_ERROR_OUT_OF_DATE_KHR:
                        if (VkResult result = RecreateSwapchain())
                            return result;
                        break; //注意重建交换链后仍需要获取图像，通过break递归，再次执行while的条件判定语句
                    default:
                        outStream << std::format("[ graphicsBase ] ERROR\nFailed to acquire the next image!\nError code: {}\n", int32_t(result));
                        return result;
                    }
                return VK_SUCCESS;
            }

            // vk version
            //Getter
            uint32_t ApiVersion() const {
                return apiVersion;
            }
            VkResult UseLatestApiVersion() {
                // Vulkan1.0版本中是不支持这个函数的（尽管你下的SDK是新版本，程序在用户电脑上运行时链接的dll可能是Vulkan1.0的）
                // 所以要先用vkGetInstanceProcAddr(...)尝试取得该函数的指针
                // 若返回非空指针，则说明可以执行该函数且Vulkan版本至少为1.1，否则说明当前运行环境中Vulkan的最高版本为1.0。
                if (vkGetInstanceProcAddr(VK_NULL_HANDLE, "vkEnumerateInstanceVersion")) return vkEnumerateInstanceVersion(&apiVersion);
                return VK_SUCCESS;
            }

            // swap chain回调函数
            void AddCallback_CreateSwapchain(void(*function)()) 
            {
                callbacks_createSwapchain.push_back(function);
            }
            void AddCallback_DestroySwapchain(void(*function)()) 
            {
                callbacks_destroySwapchain.push_back(function);
            }


    };
    inline graphicsBase graphicsBase::singleton;



    //情况1：根据函数返回值确定是否抛异常
#ifdef VK_RESULT_THROW
    class result_t {
        VkResult result;
    public:
        static void(*callback_throw)(VkResult);
        result_t(VkResult result) :result(result) {}
        result_t(result_t&& other) noexcept :result(other.result) { other.result = VK_SUCCESS; }
        ~result_t() noexcept(false) {
            if (uint32_t(result) < VK_RESULT_MAX_ENUM)
                return;
            if (callback_throw)
                callback_throw(result);
            throw result;
        }
        operator VkResult() {
            VkResult result = this->result;
            this->result = VK_SUCCESS;
            return result;
        }
    };
    inline void(*result_t::callback_throw)(VkResult);

    //情况2：若抛弃函数返回值，让编译器发出警告
#elifdef VK_RESULT_NODISCARD
    struct [[nodiscard]] result_t {
        VkResult result;
        result_t(VkResult result) :result(result) {}
        operator VkResult() const { return result; }
    };
    //在本文件中关闭弃值提醒（因为我懒得做处理）
#pragma warning(disable:4834)
#pragma warning(disable:6031)

//情况3：啥都不干
#else
    using result_t = VkResult;
#endif

    template<typename T>
    class arrayRef {
        T* const pArray = nullptr;
        size_t count = 0;
    public:
        //从空参数构造，count为0
        arrayRef() = default;
        //从单个对象构造，count为1
        arrayRef(T& data) :pArray(&data), count(1) {}
        // 从符合要求的标准库容器构造
        template<typename R>
        arrayRef(R&& range) requires requires(R r) {
            requires std::ranges::contiguous_range<R>;
            requires std::ranges::sized_range<R>;
            requires std::ranges::borrowed_range<R>;
            requires std::convertible_to<decltype(std::ranges::data(r)), T*>;
            requires sizeof(std::iter_value_t<R>) == sizeof(T);
        } :pArray(std::ranges::data(range)), count(std::ranges::size(range)) {}
        //从指针和元素个数构造
        arrayRef(T* pData, size_t elementCount) :pArray(pData), count(elementCount) {}
        //若T带const修饰，兼容从对应的无const修饰版本的arrayRef构造
        arrayRef(const arrayRef<std::remove_const_t<T>>& other) :pArray(other.Pointer()), count(other.Count()) {}
        //Getter
        T* Pointer() const { return pArray; }
        size_t Count() const { return count; }
        //Const Function
        T& operator[](size_t index) const { return pArray[index]; }
        T* begin() const { return pArray; }
        T* end() const { return pArray + count; }
        //Non-const Function
        //禁止复制/移动赋值（arrayRef旨在模拟“对数组的引用”，用处归根结底只是传参，故使其同C++引用的底层地址一样，防止初始化后被修改）
        arrayRef& operator=(const arrayRef&) = delete;

        // 错误弹出窗口回调函数定义，这里暂时不知道放在哪
        //需要windows.h和Win32窗口，hWindow是窗口的handle
        result_t::callback_throw = [](VkResult) {
            MessageBoxA(hWindow, outStream.ss.str().c_str(), nullptr, MB_OK);
            };

    };


    class fence {
        VkFence handle = VK_NULL_HANDLE;
    public:
        //fence() = default;
        fence(VkFenceCreateInfo& createInfo) {
            Create(createInfo);
        }
        //默认构造器创建未置位的栅栏
        fence(VkFenceCreateFlags flags = 0) {
            Create(flags);
        }
        fence(fence&& other) noexcept { MoveHandle; }
        ~fence() { DestroyHandleBy(vkDestroyFence); }
        //Getter
        DefineHandleTypeOperator;
        DefineAddressFunction;
        //Const Function
        result_t Wait() const {
            VkResult result = vkWaitForFences(graphicsBase::Base().Device(), 1, &handle, false, UINT64_MAX);
            if (result)
                outStream << std::format("[ fence ] ERROR\nFailed to wait for the fence!\nError code: {}\n", int32_t(result));
            return result;
        }
        result_t Reset() const {
            VkResult result = vkResetFences(graphicsBase::Base().Device(), 1, &handle);
            if (result)
                outStream << std::format("[ fence ] ERROR\nFailed to reset the fence!\nError code: {}\n", int32_t(result));
            return result;
        }
        //因为“等待后立刻重置”的情形经常出现，定义此函数
        result_t WaitAndReset() const {
            VkResult result = Wait();
            result || (result = Reset());
            return result;
        }
        result_t Status() const {
            VkResult result = vkGetFenceStatus(graphicsBase::Base().Device(), handle);
            if (result < 0) //vkGetFenceStatus(...)成功时有两种结果，所以不能仅仅判断result是否非0
                outStream << std::format("[ fence ] ERROR\nFailed to get the status of the fence!\nError code: {}\n", int32_t(result));
            return result;
        }
        //Non-const Function
        result_t Create(VkFenceCreateInfo& createInfo) {
            createInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
            VkResult result = vkCreateFence(graphicsBase::Base().Device(), &createInfo, nullptr, &handle);
            if (result)
                outStream << std::format("[ fence ] ERROR\nFailed to create a fence!\nError code: {}\n", int32_t(result));
            return result;
        }
        result_t Create(VkFenceCreateFlags flags = 0) {
            VkFenceCreateInfo createInfo = {
                .flags = flags
            };
            return Create(createInfo);
        }
    };


    class semaphore {
        VkSemaphore handle = VK_NULL_HANDLE;
    public:
        //semaphore() = default;
        semaphore(VkSemaphoreCreateInfo& createInfo) {
            Create(createInfo);
        }
        //默认构造器创建未置位的信号量
        semaphore(/*VkSemaphoreCreateFlags flags*/) {
            Create();
        }
        semaphore(semaphore&& other) noexcept { MoveHandle; }
        ~semaphore() { DestroyHandleBy(vkDestroySemaphore); }
        //Getter
        DefineHandleTypeOperator;
        DefineAddressFunction;
        //Non-const Function
        result_t Create(VkSemaphoreCreateInfo& createInfo) {
            createInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
            VkResult result = vkCreateSemaphore(graphicsBase::Base().Device(), &createInfo, nullptr, &handle);
            if (result)
                outStream << std::format("[ semaphore ] ERROR\nFailed to create a semaphore!\nError code: {}\n", int32_t(result));
            return result;
        }
        result_t Create(/*VkSemaphoreCreateFlags flags*/) {
            VkSemaphoreCreateInfo createInfo = {};
            return Create(createInfo);
        }
    };
}