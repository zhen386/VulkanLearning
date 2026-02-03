# Vulkan Learning

## Vulkan应用程序的初始化

需要：

1、创建一个Vulkan实例
2、创建debug messenger
3、创建window surface
4、选择物理设备，创建逻辑设备，取得队列
5、创建交换链

**什么是window surface？**
Vulkan是平台无关的API，你必须向其提供一个window surface（VkSurfaceKHR），以和平台特定的窗口对接。

**什么是物理设备和逻辑设备？**
物理设备即图形处理器，通常为GPU。Vulkan中所谓的物理设备虽称物理（physical），但并非必须是实体设备。
VkPhysicalDevice类型指代物理设备，从这类handle只能获取物理设备信息。VkDevice类型是逻辑设备的handle，逻辑设备是编程层面上用来与物理设备交互的对象，关于分配设备内存、创建Vulkan相关对象的命令大都会被提交给逻辑设备。

**什么是队列？**
队列（VkQueue）类似于线程，命令被提交到队列执行，[Vulkan官方标准](https://renderdoc.org/vkspec_chunked/chap3.html#fundamentals-queueoperation)中将队列描述为命令执行引擎的接口：
*Vulkan queues provide an interface to the execution engines of a device.*
Vulkan核心功能中规定队列支持的操作类型包括图形、计算、数据传送、稀疏绑定四种，图形和计算队列必定也支持数据传送。一族功能相同的队列称为队列族。
任何支持Vulkan的显卡驱动确保你能找到**至少一个**同时支持图形和计算操作的队列族。

**什么是交换链？**
在将一张图像用于渲染或其他类型的写入时，已渲染好的图像可以被呈现引擎读取，如此交替呈现在窗口中的数张图像的集合即为交换链。



### **vkInstance**

#### 概述

**Instance包含Layers和Extensions**

层和扩展在Vulkan的核心功能之外，提供了对特定需求、特定平台的支持，还包括特定厂商提供的功能。“扩展”一词顾名思义，而层与扩展的主要区别在于，层有显著的作用范围，比如验证层会检查几乎所有Vulkan相关的函数。此外，有些扩展需要特定的层才能使用。

层只有实例级别的，而扩展则分实例级别和设备级别，**前者与特定设备无关，可能作用于所有Vulkan相关的内容，而后者则作用于与特定设备相关的内容**。

**创建一个vkInstance的流程如下：**
1.在创建Vulkan实例前，用AddInstanceLayer(...)和AddInstanceExtension(...)向对应的vector中添加指向层和扩展名称的指针。
2.然后尝试用CreateInstance(...)创建Vulkan实例。

**然后，若创建Vulkan实例失败：**
3.若vkCreateInstance(...)返回VK_ERROR_LAYER_NOT_PRESENT，从InstanceLayers()复制一份instanceLayers，用CheckInstanceLayers(...)检查可用性，若不可用的仅为非必要的层，创建一份去除该层后的vector，用InstanceLayers(...)复制给instanceLayers。返回VK_ERROR_EXTENSION_NOT_PRESENT的情况亦类似。然后重新尝试创建Vulkan实例。

#### 指定所需的层和扩展

首先是平台相关扩展：

> extensionNames = glfwGetRequiredInstanceExtensions(&extensionCount);

使用glfw的以上函数来获取平台相关的扩展，win下有这两个：

> VK_KHR_surface
> VK_KHR_win32_surface

然后是设备级别扩展：

> VK_KHR_swapchain
> 也可以使用定义的宏：VK_KHR_SWAPCHAIN_EXTENSION_NAME

#### 创建实例

##### 填写结构体

几乎创建任何Vulkan对象都得填写一个创建信息结构体，对于VkInstance，这个结构体叫[VkInstanceCreateInfo](https://renderdoc.org/vkspec_chunked/chap4.html#VkInstanceCreateInfo):

![image-20260131175257435](./Vulkan%20Learning.assets/image-20260131175257435.png)

- Vulkan的各种创建信息结构体中皆有个pNext，这是为了可扩展性设置的，它指向一些Vulkan1.0后的版本或与特定厂商的扩展相关的结构体。今后如无必要不做特意说明，其值填写为nullptr。
- flags也是个很常见的东西，它被用于指定一些特殊要求，有些创建信息中的flags可以填写内容，有些目前没有任何可用的flag bit。这里flags只有一个与扩展相关的可用的bit。今后如无必要亦不做特意说明，其值填写为0。

![image-20260131175938748](./Vulkan%20Learning.assets/image-20260131175938748.png)

结构体套结构体，好多信息好爽

重要的是apiVersion，这个参数决定了所用的VulkanAPI版本号。版本号总是能有三个部分，你可以用VK_MAKE_VERSION(major, minor, patch)计算版本号。apiVersion不关心patch版本号，所以请直接使用宏VK_API_VERSION_1_0或VK_API_VERSION_1_1或VK_API_VERSION_1_2或VK_API_VERSION_1_3。

##### 调用创建函数

填写了以上两个结构体后，使用[vkCreateInstance](https://renderdoc.org/vkspec_chunked/chap4.html#vkCreateInstance)(...)来创建Vulkan实例：

![image-20260131180222318](./Vulkan%20Learning.assets/image-20260131180222318.png)

##### 检查Layers是否可用

用[vkEnumerateInstanceLayerProperties](https://renderdoc.org/vkspec_chunked/chap45.html#vkEnumerateInstanceLayerProperties)(...)取得可用层的列表。

![image-20260131180932783](./Vulkan%20Learning.assets/image-20260131180932783.png)

- 若传入的*pPropertyCount等于所有可用层的总数，函数成功时返回VK_SUCCESS，若传入的*pPropertyCount小于可用层总数，返回VK_INCOMPLETE。

##### 检查实例级别Extensions是否可用

[vkEnumerateInstanceExtensionProperties](https://renderdoc.org/vkspec_chunked/chap45.html#vkEnumerateInstanceExtensionProperties)(...)取得可用扩展的列表：

![image-20260131181906382](./Vulkan%20Learning.assets/image-20260131181906382.png)

他一定要把表格写那么长么

这个和layers基本一样

### debug messenger

Vulkan中，扩展相关的函数，若非设备特定，大都通过[vkGetInstanceProcAddr](https://renderdoc.org/vkspec_chunked/chap4.html#vkGetInstanceProcAddr)(...)来获取（虽然在*vulkan_core.h*里有定义，但*vulkan-1.lib*里没有其binary code），创建debug messenger也不例外。

```cpp
PFN_vkCreateDebugUtilsMessengerEXT vkCreateDebugUtilsMessenger =
        reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
```

![image-20260201144524183](./Vulkan%20Learning.assets/image-20260201144524183.png)

![image-20260201144641170](./Vulkan%20Learning.assets/image-20260201144641170.png)

![image-20260201144900128](./Vulkan%20Learning.assets/image-20260201144900128.png)

这部分没看懂，好像是vulkan_core定义了一个Lambda，但是没实现？然后需要扩展函数的时候用户自定义，再赋值？先不看了，后面再说

### window surafce

如果你是自行用WindowsAPI创建的窗口，用[vkCreateWin32SurfaceKHR](https://renderdoc.org/vkspec_chunked/chap34.html#vkCreateWin32SurfaceKHR)(...)来创建窗口window surface，具体参考示例代码中的[WinGeneral.hpp](https://github.com/EasyVulkan/EasyVulkan.github.io/blob/main/solution/EasyVulkan_Ch8/WinGeneral.hpp)。

如果你有多个窗口（应用程序可以有子窗口），当然也会有多个window surface，以及多个交换链

用[glfwCreateWindowSurface](https://www.glfw.org/docs/3.3/group__vulkan.html#ga1a24536bec3f80b08ead18e28e6ae965)(...)为GLFW窗口创建window surface：

![image-20260201150655331](./Vulkan%20Learning.assets/image-20260201150655331.png)

### device

创建逻辑设备的步骤依序为：
1.获取物理设备列表
2.检查物理设备是否满足所需的队列族类型，从中选择能满足要求的设备并顺便取得队列族索引
3.确定所需的设备级别扩展，不检查是否可用
4.用[vkCreateDevice](https://renderdoc.org/vkspec_chunked/chap5.html#vkCreateDevice)(...)创建逻辑设备，取得队列
5.取得物理设备属性、物理设备内存属性，以备之后使用

- 不检查扩展是否可用的原因同前文不检查实例级别层和扩展是否可用的原因相似，[vkCreateDevice](https://renderdoc.org/vkspec_chunked/chap5.html#vkCreateDevice)(...)本就会对扩展是否可用进行检查。
- 第5步的内容是以创建逻辑设备成功，确定将要使用的物理设备不再变动为前提的，若你对物理设备的性能有要求，也可以在第2步前自行取得各个物理设备的属性，进行甄选。

队列类型有两种：图形队列和计算队列，Graphics和Compute。

**于是剧本流程依序是这样的：**
1.用GetPhysicalDevices()获取可用物理设备的列表。
2.然后，用DeterminePhysicalDevice(...)判断将要使用的物理设备是否满足要求，如满足则将其记录为所用设备。这一步需要判断物理设备是否支持window surface，正是因此创建window surface一步须在此之前。
3.然后，用AddDeviceExtension(...)向deviceExtensions中添加指向各扩展名称的指针。
4.然后尝试用CreateDevice(...)创建逻辑设备，若创建成功，该函数会取得队列。

**然后，若创建逻辑设备失败：**
5.尝试用DeterminePhysicalDevice(...)更换物理设备。到这一步为止仍没有检查扩展，如果你首先选用的是性能较好的物理设备，且优先看重性能（而非支持的扩展），那么这一步与下一步可互换。
6.若遍历所有物理设备后仍无法创建逻辑设备且[vkCreateDevice](https://renderdoc.org/vkspec_chunked/chap5.html#vkCreateDevice)(...)返回VK_ERROR_EXTENSION_NOT_PRESENT，从DeviceExtensions()复制一份deviceExtensions，嵌套循环中用DeterminePhysicalDevice(...)遍历物理设备（会有代码防止反复取得队列族索引），用CheckDeviceExtensions(...)检查扩展可用性，对于某物理设备，若不可用的仅为非必要的扩展（不过为应对没有某个扩展而书写两套代码可能会很麻烦），创建一份去除该扩展后的vector，用DeviceExtensions(...)复制给deviceExtensions。然后重新尝试创建逻辑设备。

上述流程优先考虑在最佳情况下获得最快的初始化速度，因而显得有些繁琐（最佳情况下不需要检查扩展，最糟糕的情况为遍历所有物理设备一次后，因全数无法满足所需扩展，再次遍历并对每个设备检查扩展可用性），如果你的应用程序用到了显卡未必支持但对于程序运行非必要的扩展，且程序对显卡性能没有要求，可以先检查扩展（最佳情况下需要检查扩展一次，最糟糕的情况下需要遍历所有物理设备一次并对每个设备检查扩展可用性一次）。

#### 获取物理设备列表

用[vkEnumeratePhysicalDevices](https://renderdoc.org/vkspec_chunked/chap5.html#vkEnumeratePhysicalDevices)(...)获取物理设备列表：

![image-20260201145314989](./Vulkan%20Learning.assets/image-20260201145314989.png)

又是一个超长表格，但其实这个和创建实例时候获取扩展的方法一毛一样。所以写法也一样，先传1空2得到可用数量，然后再传1传2将可用数量个device返回到*2即可。

#### 检查并取得队列族索引

这里非常爆炸，代码又臭又长，暂时没看

**上述代码会这么啰嗦，是因为严格按照Vulkan标准而言，无法断言是否一定能找到一个同时支持图形、计算、呈现的队列族。**

用[vkGetPhysicalDeviceQueueFamilyProperties](https://renderdoc.org/vkspec_chunked/chap5.html#vkGetPhysicalDeviceQueueFamilyProperties)(...)取得物理设备所具有的队列族的列表：

![image-20260201150516941](./Vulkan%20Learning.assets/image-20260201150516941.png)

还是一毛一样，这个表格随着指针名字变长，弄的是越来越长了。直接复制又不能调节单元格，好烦

用[VkQueueFamilyProperties](https://renderdoc.org/vkspec_chunked/chap5.html#VkQueueFamilyProperties)::queueFlags与[VkQueueFlagBits](https://renderdoc.org/vkspec_chunked/chap5.html#VkQueueFlagBits)的枚举项做位与，即可确定队列族支持的操作类型。

用[vkGetPhysicalDeviceSurfaceSupportKHR](https://renderdoc.org/vkspec_chunked/chap34.html#vkGetPhysicalDeviceSurfaceSupportKHR)(...)查询队列族是否支持将图像呈现到该surface

#### 创建逻辑设备

![image-20260201160019339](./Vulkan%20Learning.assets/image-20260201160019339.png)

![image-20260201160028148](./Vulkan%20Learning.assets/image-20260201160028148.png)

从Vulkan1.1开始可以将flags指定为VK_DEVICE_QUEUE_CREATE_PROTECTED_BIT，说明该队列受保护。Vulkan的设备内存对主机（指CPU一侧）可以是可见的，这就导致有能力的程序员可以通过一些手段，使得一个程序读写其他程序的设备内存，而受保护设备内存则被严格限制只能被设备写入，受保护队列则是能执行受保护操作的队列，受保护设备内存的主要应用场景是防止从内存中读取DRM内容。

卧槽，DMA！

从vkDeviceCreateInfo可以看出，我们需要为所需的每个队列族填写相应的vkDeviceQueueCreateInfo。然后使用[vkGetPhysicalDeviceFeatures](https://renderdoc.org/vkspec_chunked/chap46.html#vkGetPhysicalDeviceFeatures)(...)获取物理设备特性（vk1.0特性），填写[VkDeviceCreateInfo](https://renderdoc.org/vkspec_chunked/chap5.html#VkDeviceCreateInfo)，最后调用[vkCreateDevice](https://renderdoc.org/vkspec_chunked/chap5.html#vkCreateDevice)(...)来创建逻辑设备。

接着用[vkGetDeviceQueue](https://renderdoc.org/vkspec_chunked/chap5.html#vkGetDeviceQueue)(...)取得队列：

![image-20260201161606814](./Vulkan%20Learning.assets/image-20260201161606814.png)

成功创建逻辑设备后，已没有必要变更物理设备，于是用[vkGetPhysicalDeviceProperties](https://renderdoc.org/vkspec_chunked/chap5.html#vkGetPhysicalDeviceProperties)(...)获取物理设备属性，用[vkGetPhysicalDeviceMemoryProperties](https://renderdoc.org/vkspec_chunked/chap11.html#vkGetPhysicalDeviceMemoryProperties)(...)获取物理设备内存属性。

### swap chain

创建交换链的步骤依序为：
1.填写一大堆信息
2.创建交换链并取得交换链图像，为交换链图像创建image view

**什么是image view？**
Vulkan中，VkImage引用一片[设备内存（device memory）](https://easyvulkan.github.io/Ch3-2 图像与缓冲区.html#device-memory)，将该片内存上的数据用作图像，而VkImageView指定图像的使用方式，比如，一个6层的二维图像，可以用作6层的二维图像数组，也可用作立方体贴图。

**于是剧本流程依序是这样的：**
1.若需要指定交换链的图像格式和色彩空间，用GetSurfaceFormats()来取得surface的可用格式到availableSurfaceFormats，用SetSurfaceFormat(...)验证并指定图像格式和色彩空间。
2.用CreateSwapchain(...)创建交换链。
3.在之后的运行中，窗口大小改变时（可通过GLFW的回调函数，或WindowsAPI中的message得知），调用RecreateSwapchain()。

#### 创建信息

用[vkCreateSwapchainKHR](https://renderdoc.org/vkspec_chunked/chap34.html#vkCreateSwapchainKHR)(...)创建交换链：

![image-20260201163706738](./Vulkan%20Learning.assets/image-20260201163706738.png)

![image-20260201163725110](./Vulkan%20Learning.assets/image-20260201163725110.png)

与[VkSurfaceCapabilitiesKHR](https://renderdoc.org/vkspec_chunked/chap34.html#VkSurfaceCapabilitiesKHR)相关的参数有：交换链图像的数量、尺寸、视点数、变换、处理透明通道的方式、图像的用途。首先用[vkGetPhysicalDeviceSurfaceCapabilitiesKHR](https://renderdoc.org/vkspec_chunked/chap34.html#vkGetPhysicalDeviceSurfaceCapabilitiesKHR)(...)获取window surface的[VkSurfaceCapabilitiesKHR](https://renderdoc.org/vkspec_chunked/chap34.html#VkSurfaceCapabilitiesKHR)：

```cpp
VkSurfaceCapabilitiesKHR surfaceCapabilities = {};
if (VkResult result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &surfaceCapabilities)) {
    std::cout << std::format("[ graphicsBase ] ERROR\nFailed to get physical device surface capabilities!\nError code: {}\n", int32_t(result));
    return result;
}
```

![image-20260201164137955](./Vulkan%20Learning.assets/image-20260201164137955.png)

- 如果currentExtent的width或height为特殊值-1，说明当前window surface的大小尚未被指定。

对于交换链图像的数量，尽量不要太少，避免阻塞（所谓阻塞，即当需要渲染一张新图像时，所有交换链图像不是正在被呈现引擎读取就是正在被渲染），但也不要太多，避免多余的显存开销。
于是，如果容许的最大数量与最小数量不等，那么使用最小数量+1。一般[VkSurfaceCapabilitiesKHR](https://renderdoc.org/vkspec_chunked/chap34.html#VkSurfaceCapabilitiesKHR)::minImageCount会是2，多一张图像可以实现三重缓冲。

关于交换链图像中透明通道的处理方式：

> - VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR表示不透明，每个像素的A通道值皆被视作1.f。
> - VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR表示将颜色值视作预乘透明度（premultiplied alpha）形式。
> - VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR表示将颜色值视作后乘透明度形式，或称直接透明度（straight alpha）形式。
> - VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR表示透明度的处理方式由应用程序的其他部分（Vulkan以外的部分）指定。
>
> 将直接透明度形式颜色值的RGB通道乘以其A通道即为预乘透明度形式，举例而言，一个恰好半透明的红色写作直接透明度形式为{ 1.0f ,0.0f ,0.0f ,0.5f }，写作预乘透明度形式为{ 0.5f ,0.0f ,0.0f ,0.5f }。

在呈现时处理透明通道的方式未必能由Vulkan决定，而窗口系统可能会指定这一方式，这种情况下应当将swapchainCreateInfo.compositeAlpha设置为VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR，该bit说明程序会用窗口系统相关的指令设定处理透明通道的方式，若程序没有执行这样的指令，该bit会确保使用程序的运行平台默认的透明度处理方式（通常为使用不透明背景）。
因此，若surfaceCapabilities.supportedCompositeAlpha具有VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR，则优先将swapchainCreateInfo.compositeAlpha设置为VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR，否则选择surfaceCapabilities.supportedCompositeAlpha中首个非0的bit（姑且只确保处理方式有效）。

接着是图像的用途，图像必须被用作颜色附件（VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT），最好还能被用作数据传送的目标（VK_IMAGE_USAGE_TRANSFER_DST_BIT），这样就能用[vkCmdClearColorImage](https://renderdoc.org/vkspec_chunked/chap19.html#vkCmdClearColorImage)(...)清屏，还可以用[vkCmdBlitImage](https://renderdoc.org/vkspec_chunked/chap20.html#vkCmdBlitImage)(...)将图像直接搬运（而不必渲染）到屏幕上，此外还可能得被用作数据传送的来源（VK_IMAGE_USAGE_TRANSFER_SRC_BIT），比如实现窗口截屏。

#### 指定图像格式

用[vkGetPhysicalDeviceSurfaceFormatsKHR](https://renderdoc.org/vkspec_chunked/chap34.html#vkGetPhysicalDeviceSurfaceFormatsKHR)(...)来取得surface的可用图像格式及色彩空间。[VkSurfaceFormatKHR](https://renderdoc.org/vkspec_chunked/chap34.html#VkSurfaceFormatKHR)代表了一组可用的图像格式和色彩空间的组合：

![image-20260201171610883](./Vulkan%20Learning.assets/image-20260201171610883.png)

在创建交换链时，首先判断是否已经获取了surface格式，若尚未获取则getSurfaceFormat。

若没有指定图像的格式和色彩空间，则设置一个默认格式，应当满足：RGBA四通道，每个通道8位的UNORM格式。8位表示每个通道有256个色阶，UNORM的U表示其底层数据是无符号整形，NORM表示在着色器中使用时，其数值会被转为[0, 1]区间内的小数（即被归一化）。这类格式最为普通，受到广泛支持且不会导致自动的色调映射/颜色校正。

> VK_FORMAT_R8G8B8A8_UNORM和VK_FORMAT_B8G8R8A8_UNORM是仅有的两种满足前述条件的格式，其底层数据的RGBA通道排列顺序不同，但对后续的代码没有影响（除了需要操作底层数据的情况，比如截图并保存到文件），通常来说，物理设备至少会支持其中一种格式。

#### 指定呈现模式

首先用[vkGetPhysicalDeviceSurfacePresentModesKHR](https://renderdoc.org/vkspec_chunked/chap34.html#vkGetPhysicalDeviceSurfacePresentModesKHR)(...)获取surface支持的呈现模式

```cpp
uint32_t surfacePresentModeCount;
if (VkResult result = vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &surfacePresentModeCount, nullptr)) {
    std::cout << std::format("[ graphicsBase ] ERROR\nFailed to get the count of surface present modes!\nError code: {}\n", int32_t(result));
    return result;
}
if (!surfacePresentModeCount)
    std::cout << std::format("[ graphicsBase ] ERROR\nFailed to find any surface present mode!\n"),
    abort();
std::vector<VkPresentModeKHR> surfacePresentModes(surfacePresentModeCount);
if (VkResult result = vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &surfacePresentModeCount, surfacePresentModes.data())) {
    std::cout << std::format("[ graphicsBase ] ERROR\nFailed to get surface present modes!\nError code: {}\n", int32_t(result));
    return result;
}
```



![img](./Vulkan%20Learning.assets/IMMEDIATE-1769938131171-3.png)

> VK_PRESENT_MODE_IMMEDIATE_KHR表示立即模式，该模式下不限制帧率且帧率在所有模式中是最高的。该模式不等待垂直同步信号，一旦图片渲染完，用于呈现的图像就会被立刻替换掉，这可能导致画面撕裂。
>
> VK_PRESENT_MODE_FIFO_KHR表示先入先出模式，该模式限制帧率与屏幕刷新率一致，这种模式是必定支持的。在该模式下，图像被推送进一个用于待呈现图像的队列，然后等待垂直同步信号，按顺序被推出队列并输出到屏幕，因此叫先入先出。
>
> VK_PRESENT_MODE_FIFO_RELAXED_KHR同VK_PRESENT_MODE_FIFO_KHR的差别在于，若屏幕上图像的停留时间长于一个刷新间隔，呈现引擎可能在下一个垂直同步信号到来前便试图将呈现队列中的图像输出到屏幕，该模式相比VK_PRESENT_MODE_FIFO_KHR更不容易引起阻塞或迟滞，但在帧率较低时可能会导致画面撕裂。
>
> VK_PRESENT_MODE_MAILBOX_KHR是一种类似于三重缓冲的模式。它的待呈现图像队列中只容纳一个元素，在等待垂直同步信号期间若有新的图像入队，那么旧的图像会直接出队而不被输出到屏幕（即出队不需要等待垂直同步信号，因此不限制帧率），出现在屏幕上的总会是最新的图像。

由于VK_PRESENT_MODE_IMMEDIATE_KHR和VK_PRESENT_MODE_FIFO_RELAXED_KHR可能导致画面撕裂，在不需要限制帧率时应当选择VK_PRESENT_MODE_MAILBOX_KHR，需要限制帧率使其最大不超过屏幕刷新率时应选择VK_PRESENT_MODE_FIFO_KHR。

#### 为交换链图像创建Image View

图像视图（VkImageView）定义了图像的使用方式 。

> **注意这里所谓的“视图”不过是个编程术语，并不是实际用来观察图像的所谓视图，正如C++中的std::string_view定义字符串的访问方式一样。**为消歧义，后文以英语image view称呼。
> 关于image view的具体说明见[Image View](https://easyvulkan.github.io/Ch3-2 图像与缓冲区.html#image-view)（暂时不用对其做封装）。

#### 重建交换链

有些情况下会需要重建交换链，比如开关HDR，或者窗口大小改变。具体见RecreateSwapchain，改变色彩空间的情况已经在vulkan::graphicsBase::SetSurfaceFormat(...)中处理了，只需要在RecreateSwapchain中处理窗口大小改变的情况。

> 如果窗口显示区域的长或宽为0（通常发生在最小化到任务栏窗口时），不重建交换链（若所创建图像的大小为0，特定显卡驱动可能报错），留待窗口大小非0时重建，函数执行视为不完全成功返回VK_SUBOPTIMAL_KHR（该返回值意味着交换链图像与window surface的属性不匹配，与之后获取交换链图像索引时可能遭遇的情况相符）。

在重建交换链前，须确保程序没有正在使用旧的交换链，在渲染循环（rendering loop）中，交换链的使用并没有明确的停滞时机，因此需要等待逻辑设备空闲，或者更精细点，等待图形和呈现队列空闲（交换链图像被图形队列写入，被呈现队列读取），这么一来计算队列就可以在重建交换链时继续其任务。用[vkQueueWaitIdle](https://renderdoc.org/vkspec_chunked/chap7.html#vkQueueWaitIdle)(...)等待队列空闲，接着用[vkDestroyImageView](https://renderdoc.org/vkspec_chunked/chap12.html#vkDestroyImageView)(...)销毁旧有的image view：

![image-20260201174647752](./Vulkan%20Learning.assets/image-20260201174647752.png)

> 类似各种vkCreate函数，各种vkDestroy函数也有个pAllocator，本套教程中一概为nullptr。
>
> 销毁前验证handle的值，销毁后将swapchainImageViews清空，防止本函数执行失败（虽然不太可能）后再次调用时发生重复销毁，此外，之后将0大小的swapchainImageViews重新扩容到可容纳swapchainImageCount个元素时，会填充swapchainImageCount个VK_NULL_HANDLE（零值）作为默认值。

值得注意的是，这里只销毁了image view，而没销毁其对应的交换链图像，这是因为在销毁旧交换链时会被一并销毁交换链图像。而尽管图形和呈现队列都没有在使用旧图像，无法确保呈现引擎在CPU上做的操作或不会使用旧图像，因此销毁旧交换链的时机需要延后，之后会在[Ch2-1 Rendering Loop](https://easyvulkan.github.io/Ch2-1 Rendering Loop.html#id2)中进行相应处理。

#### 使用回调函数

为何要使用回调函数？

如果我们有一个可选的管线，其创建流程和默认管线不同，那么我们就需要定义bool，写一大堆分支。如果有一大堆这种并行的可选管线，那分支就会爆炸多，代码极其不友好。

使用回调函数，将相关逻辑放在lambda中，这样就可以在判断使用什么管线的时候对lambda赋值，后续的调用流程就可以保持一致。

创建、销毁相关对象的函数用lambda表达式定义在一个函数内，并将这俩lambda作为回调函数存放在两个vector中，至于那些不必暴露给外部的Vulkan对象则可以作为静态变量定义在同一个函数内。之后，RecreateSwapchain()每次执行时都会调用你设置的回调，也就是说每次你新增一套渲染管线，只需要在外部定义管线对象，并增加这样一个函数，而不需要修改程序的其他地方，也不必定义一些用于标明是否使用该管线的变量。

具体内容不在这里写了，可以看代码，分别有交换链相关和逻辑设备相关：

> callbacks_createSwapchain
> callbacks_destroySwapchain
> callbacks_createDevice
> callbacks_destroyDevice

## Render Loop

终于啊终于，在写了那么多的初始化函数和代码之后，我们要开始实现一个Render Loop了！虽然说还有一大堆东西没弄明白...但总之开始吧！

> 一个最基本的渲染循环应该是：
> 1.通过等待一个栅栏fence，确保前一次的命令已执行完毕（以便接下来覆写同一命令缓冲区）
> 2.获取交换链图像索引，然后置位信号量A
> 3.录制命令缓冲区
> 4.提交命令缓冲区，等待信号量A，命令执行完后置位信号量B和栅栏
> 5.等待信号量B，确保本次的命令执行完毕后，呈现图像

很明显看出，vulkan中实现同步的两个重要概念：Fence和Semaphore。

### 同步原语 Fence & Semaphore

对于Vulkan中的同步，我们需要关心：
1、执行顺序
2、数据同步

> 除去隐式同步外，Vulkan中一共有六种同步方式：
> 1.等待物理设备/队列闲置（例如用[vkQueueWaitIdle](https://renderdoc.org/vkspec_chunked/chap7.html#vkQueueWaitIdle)(...)等待队列空闲，等），开销很大
> 2.栅栏，用于在程序（CPU一侧）和队列间同步
> 3.信号量，Vulkan1.0以来的二值信号量用于队列之间（可为队列与其自身）同步
> 4.管线屏障（及可附带的内存屏障），用于执行命令时的同步，同步范围通常为同一队列中的命令之间
> 5.子通道依赖，相当于在渲染通道的子通道开始和结束时自动执行的内存屏障，见[子通道依赖](https://easyvulkan.github.io/Ch3-4 渲染通道和帧缓冲.html#id4)
> 6.事件，其主要用法类似于拆分成两条命令的管线屏障，同步范围通常为同一队列中的命令之间，也可以是主机（即CPU一侧）与队列之间（但是不安全）

#### 隐式同步保证

> vulkan中的命令（命令缓冲区）并不会立刻被执行，而是显式的记录下来后，提交到队列中执行。Vulkan官方标准中提到，Vulkan的命令按顺序开始执行，但未必按顺序结束。事实是，在同一渲染通道中，无论你的绘制命令何时结束，深度模板测试和混色仍旧按照你提交命令的顺序（submission order）和绘制图元的顺序（primitive order）而来。

#### Fence

> 栅栏（VkFence）用于在程序（CPU一侧）和队列间同步，只有置位（singaled）和未置位（unsingaled）两种状态。
> 栅栏是一种使用得非常频繁的同步机制，每次提交命令缓冲区都应当至少附带一个栅栏或信号量，而栅栏用的更多一些，因为你能在CPU一侧等待它，或查询其状态。

用[vkCreateFence](https://renderdoc.org/vkspec_chunked/chap7.html#vkCreateFence)(...)创建栅栏：

![image-20260202174737080](./Vulkan%20Learning.assets/image-20260202174737080.png)

用[vkWaitForFences](https://renderdoc.org/vkspec_chunked/chap7.html#vkWaitForFences)(...)等待栅栏被置位：

![image-20260202174811951](./Vulkan%20Learning.assets/image-20260202174811951.png)

> - 若等待成功，返回VK_SUCCESS，超时则返回VK_TIMEOUT。
> - 容许的最大超时时间取决于具体实现，即便将timeout指定为UINT64_MAX，实际的超时时间可能为一有限值。
> - 若命令的计算量过大（或其他各种实现特定的原因），有可能发生逻辑设备丢失，此时函数返回VK_ERROR_DEVICE_LOST。

用[vkResetFences](https://renderdoc.org/vkspec_chunked/chap7.html#vkResetFences)(...)将栅栏重置为未置位状态：

![image-20260202174836290](./Vulkan%20Learning.assets/image-20260202174836290.png)

用[vkGetFenceStatus](https://renderdoc.org/vkspec_chunked/chap7.html#vkGetFenceStatus)(...)查询栅栏状态：

![image-20260202174852210](./Vulkan%20Learning.assets/image-20260202174852210.png)

> - 该函数的返回值即查询结果，栅栏被置位时返回VK_SUCCESS，未被置位则返回VK_NOT_READY。
>   逻辑设备丢失时应当返回VK_ERROR_DEVICE_LOST，但根据具体实现，也可能返回上述三个数值中的任意一个。

#### Semaphore

> 信号量有两种：
> 1.二值信号量，只有置位（singaled）和未置位（unsingaled）两种状态，用于在队列间同步
> 2.时间线信号量（需Vulkan1.2或相应扩展），即可以计数的信号量
>
> 可以在CPU一侧等待、重置时间线信号量，换言之时间线信号量兼具栅栏的功能。
> 时间线信号量并不完全涵盖二值信号量的作用，在提交命令缓冲区时，时间线信号量可以替代二值信号量，但在渲染循环中获取下一张交换连图像时，或呈现图像时，必须使用二值信号量，见后文。

用[vkCreateSemaphore](https://renderdoc.org/vkspec_chunked/chap7.html#vkCreateSemaphore)(...)创建信号量：

![image-20260202175819165](./Vulkan%20Learning.assets/image-20260202175819165.png)

要创建时间线信号量，那么需让[VkSemaphoreCreateInfo](https://renderdoc.org/vkspec_chunked/chap7.html#VkSemaphoreCreateInfo)中的pNext指向[VkSemaphoreTypeCreateInfo](https://renderdoc.org/vkspec_chunked/chap7.html#VkSemaphoreTypeCreateInfo)，将其中的semaphoreType成员填写为VK_SEMAPHORE_TYPE_TIMELINE。

> 信号量通常用于三种情形：
> 1.在渲染循环中获取下一张交换连图像时，可以置位信号量
> 2.提交命令缓冲区时，可以等待信号量、置位信号量
> 3.呈现图像时，可以等待信号量
> 所有等待二值信号量的操作都是由上述情形相关的函数附带的，没有专用于等待二值信号量的函数。
> 二值信号量在被等待后会自动重置，因此也没有专用于重置二值信号量的函数，而时间线信号量在被等待后数值不变，必须通过[vkSignalSemaphore](https://renderdoc.org/vkspec_chunked/chap7.html#vkSignalSemaphore)(...)将其手动重置。

#### Pipeline Barrier

> 管线屏障（pipeline barrier）是以命令的形式录制在命令缓冲区中的一种同步方式，使用管线屏障不需要创建Vulkan对象。
> 虽然管线屏障是作为命令录制的，但是其同步范围不只是包含该管线屏障的命令缓冲区，执行该命令缓冲区的队列上的所有命令都能被纳入同步范围。
>
> 自Vulkan1.0以来，可以通过vkCmdPipelineBarrier(...)设置管线屏障。从Vulkan1.3开始（在之前版本中也可以通过扩展使用），也可以使用vkCmdPipelineBarrier2(...)。

![image-20260202180636649](./Vulkan%20Learning.assets/image-20260202180636649.png)

| 版本要求 | [VkPipelineStageFlagBits](https://renderdoc.org/vkspec_chunked/chap7.html#VkPipelineStageFlagBits) 的枚举项 |
| -------- | ------------------------------------------------------------ |
| 1.3      | VK_PIPELINE_STAGE_NONE                               不表示任何阶段（值为0，作用见后文），要使该值有效，须开启硬件特性中的synchronization2 |
| 1.0      | VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT                    表示各类命令的起始 |
| 1.0      | VK_PIPELINE_STAGE_DRAW_INDIRECT_BIT                  表示读取间接绘制命令的参数缓冲区的阶段 |
| 1.0      | VK_PIPELINE_STAGE_VERTEX_INPUT_BIT                   表示图形管线中读取顶点缓冲区和索引缓冲区的阶段 |
| 1.0      | VK_PIPELINE_STAGE_VERTEX_SHADER_BIT                  表示图形管线中的顶点着色器阶段 |
| 1.0      | VK_PIPELINE_STAGE_TESSELLATION_CONTROL_SHADER_BIT    表示图形管线中的细分控制着色器阶段 |
| 1.0      | VK_PIPELINE_STAGE_TESSELLATION_EVALUATION_SHADER_BIT 表示图形管线中的细分求值着色器阶段 |
| 1.0      | VK_PIPELINE_STAGE_GEOMETRY_SHADER_BIT                表示图形管线中的几何着色器阶段 |
| 1.0      | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT                表示图形管线中的片段着色器阶段 |
| 1.0      | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT           表示图形管线中的早期片段测试阶段（发生在片段着色器阶段前），此阶段可读取深度模板值 |
| 1.0      | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT            表示图形管线中的晚期片段测试阶段（发生在片段着色器阶段后），此阶段可写入深度模板值 |
| 1.0      | VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT        表示图形管线中进行混色，并输出色值的阶段，用[vkCmdClearAttachments](https://renderdoc.org/vkspec_chunked/chap19.html#vkCmdClearAttachments)(...)手动清空颜色/深度模板附件也算在这一阶段。 |
| 1.0      | VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT                 表示计算管线中的计算着色器阶段 |
| 1.0      | VK_PIPELINE_STAGE_TRANSFER_BIT                       表示表示通过数据转移命令进行的写入操作 |
| 1.0      | VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT                 表示各类命令的结束 |
| 1.0      | VK_PIPELINE_STAGE_HOST_BIT                           伪管线阶段，对应主机（指CPU侧）对设备内存和同步对象的读写 |
| 1.0      | VK_PIPELINE_STAGE_ALL_GRAPHICS_BIT                   表示所有图形管线阶段 |
| 1.0      | VK_PIPELINE_STAGE_ALL_COMMANDS_BIT                   表示队列上执行的所有命令涉及的所有阶段 |

> - 在srcStageMask使用VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT为在先前的命令完成前，阻止后续的所有命令达到dstStageMask所示阶段。
>   在dstStageMask使用VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT或VK_PIPELINE_STAGE_NONE为不阻塞后续的命令。
> - 在srcStageMask使用VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT或VK_PIPELINE_STAGE_NONE为不等待先前的命令。
>   在dstStageMask使用VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT为在先前的命令完成srcStageMask所示阶段前，阻塞后续的所有命令。
> - 前文所谓的“不阻塞后续的命令”和“不等待先前的命令”并不意味管线屏障无意义，srcStageMask和dstStageMask限定了队列族所有权转移和图像内存布局转换的时机（相关概念见后文）。

![image-20260202180836828](./Vulkan%20Learning.assets/image-20260202180836828.png)

> 不考虑各个内存屏障结构体（或者说若memoryBarrierCount、bufferMemoryBarrierCount、imageMemoryBarrierCount皆为0），那么[vkCmdPipelineBarrier](https://renderdoc.org/vkspec_chunked/chap7.html#vkCmdPipelineBarrier)(...)的效果是：
> 在执行该命令的队列中，于该命令前（即按提交和录制顺序先于该管线屏障命令）的命令中由srcStageMask注明的阶段，在该命令后的命令中由dstStageMask注明的阶段前完成，这意味着管线屏障的作用之一是满足**执行依赖**。简而言之，管线屏障**注明其前后的命令在执行时，有哪些阶段不能重叠**。
> 你能在[Ch7-6 拷贝图像到屏幕](https://easyvulkan.github.io/Ch7-6 拷贝图像到屏幕.html)找到解说较为详细的使用例。
>
> 在渲染通道中使用管线屏障时，必须在一个自依赖的子通道中使用，且由srcStageMask、dstStageMask和srcAccessMask、dstAccessMask（见后文内存屏障）指定的同步范围必须是子通道自依赖中同步范围的子集，framebuffer-local和view-local与否（由dependencyFlags注明）也必须与子通道依赖一致。

这部分简直就是教科书，完全没有用例，完全没有解说，只有概念和定义。无敌了，啥也看不懂，后面再说吧

#### 内存屏障Memory Barrier

我顶不住了，后面再翻3-1补完吧

### Loop中的同步

- **`VkSemaphore`**：用于 **GPU 队列/提交之间** 的同步（让某个提交“等到另一个提交完成某个阶段”）。
- **`VkFence`**：用于 **CPU 等 GPU**（让 CPU 知道某个提交是否已经执行完毕）。

通常，Fence比Semaphore更粗粒度。

在Render Loop中创建一个fence和两个信号量：

```
    fence fence(VK_FENCE_CREATE_SIGNALED_BIT); //以置位状态创建栅栏
    semaphore semaphore_imageIsAvailable;
    semaphore semaphore_renderingIsOver;
```

> - fence在渲染完成后被置位。
> - 我打算在渲染循环的开头等待栅栏被置位，因此以置位状态创建fence（为了在首次执行渲染循环时能完成等待）。
> - semaphore_imageIsAvailable在取得交换链图像后被置位，在执行命令前等待它。
> - semaphore_renderingIsOver在渲染完成后被置位，在呈现图像前等待它。

> 在渲染完成后置位fence和semaphore_renderingIsOver两个同步对象（而非一个）的原因在于它们用法不同。
> 开始录制命令缓冲区前需要在CPU一侧手动等待fence被置位以确保先前的命令已完成执行，虽然执行完命令后同样也会置位semaphore_renderingIsOver，但你不能在CPU一侧手动等待二值信号量。
> 而用[vkQueuePresentKHR](https://renderdoc.org/vkspec_chunked/chap34.html#vkQueuePresentKHR)(...)呈现图像时，其参数中只能指定需要等待被置位的二值信号量而不能指定栅栏，因此才出现了一个操作后需要置位两个同步对象的情况。
>
> 注意，“在GPU侧等待/置位信号量 ”和“在GPU侧置位栅栏”，这类行为是相对于CPU侧异步发生的，进一步推理，命令的执行也是异步的，这是Vulkan与OpenGL的主要不同点之一。而“等待栅栏”则是相对于CPU侧同步的（意味着要求CPU侧等待到栅栏被置位或超时，然后才能执行后续程序）。

讲的是真的烂，GPT两句话讲明白的事情，绕了这么半天我也没看懂他在说啥。其实就是fence在CPU侧可见，用于CPU和GPU协调同步，比如等待GPU渲染完成后再提交下一步命令，而二值Semaphore仅在GPU侧可见，用于GPU内的同步，比如等待GBuffer的绘制完成后再进行Lighting。

形象一点来理解这个事情，GPU抽象为一大堆worker，CPU则是一个独立的管理他们的主管，主管用fence栅栏把worker围成几块，第一块的总任务完成后再进入第二块的任务，但是主管不管块内怎么调度，他只关心这个任务完成没有。而semaphore则是worker之间通信的手段，他们为了完成一个大任务，需要合理调度协作，就需要更轻量的同步手段，也就是信号量。

### 获取交换链图像

用[vkAcquireNextImageKHR](https://renderdoc.org/vkspec_chunked/chap34.html#vkAcquireNextImageKHR)(...)获取下一张用于渲染的交换链图像的索引：

![image-20260203114629738](./Vulkan%20Learning.assets/image-20260203114629738.png)

> semaphore和fence中至少有一个不得为VK_NULL_HANDLE。
>
> 函数执行成功时会立刻更新*pImageIndex，但呈现引擎可能还在读取所获取的图像，semaphore和fence会在呈现引擎不再使用该图像后（很可能在函数返回后）被置位。
>
> 若在timeout指定的时限内无法取得任何一张可用于渲染的图像，则返回VK_TIMEOUT。
>
> 若在timeout指定为0且无法当即取得任何一张可用于渲染的图像，则返回VK_NOT_READY。
>
> 对于需要重建交换链的情况，可能返回VK_SUBOPTIMAL_KHR（窗口相关参数改变但仍能获取到图像）或VK_ERROR_OUT_OF_DATE_KHR（无法获取到图像）。

可同时提供栅栏和信号量，但只需一个即可。
若选择只提供栅栏，那么必须在提交命令前在CPU一侧手动等待栅栏被置位；若选择只提供信号量，则能在命令执行到特定阶段前等待信号量被置位，换言之信号量的同步粒度更精细，因此我选择只提供信号量。

需要注意的是，获取到的图像索引未必依序而来，因此，在渲染循环中总是应当使用graphicsBase::Base.CurrentImageIndex()来获取当前图像索引，不要使用一个总是从0到2（假定图像数量为3张）递增的变量。

















# Vulkan 应用程序的“宏观运作模型”

把 Vulkan 当成一个**显式调度器**：你先搭建“能把图像送到屏幕”的整套流水线（对象 + 资源 + 同步），然后每一帧只是重复做三件事：**拿一张可写的交换链图像 → 让 GPU 在上面干活 → 把它交给显示系统呈现**。Vulkan 的难点在于：这些步骤之间的依赖关系全部需要你显式描述（command + queue + sync）。

---

## 1) Vulkan 一次跑起来，最少需要哪些“骨架对象”
可以按“从外到内”的层级理解：

### 1.1 平台层（让 Vulkan 能跟窗口系统对接）
- **窗口系统对象**：Window（Win32/Wayland/Android Native Window 等）
- **`VkSurfaceKHR`**：把窗口抽象成 Vulkan 可呈现的 surface（WSI）

### 1.2 Vulkan 核心上下文（选择 GPU，并拿到提交通道）
- **`VkInstance`**：Vulkan 的“进程级上下文”（启用扩展/验证层、枚举物理设备等）
- **`VkPhysicalDevice`**：选中的物理 GPU（能力/队列族/内存类型）
- **`VkDevice`**：逻辑设备（你真正用来创建资源、提交工作的句柄）
- **`VkQueue`**：GPU 的“任务入口”（graphics/compute/transfer/present 等队列族）

> 直觉：`Instance` 负责“发现”，`Device` 负责“使用”，`Queue` 负责“执行”。

### 1.3 “把画面送到屏幕”的交换链系统（WSI）
- **`VkSwapchainKHR`**：一组可用于呈现的图像（back buffers）
- **Swapchain Images + `VkImageView`**：每张 back buffer 的视图（用于当 render target）

> 交换链不是“你自己创建的纹理”，但你要把它当作渲染目标来用。

这里我没理解，问了一下Render Target和交换链的关系：

> **1）送显不是“隐式自动发生”，但也不是“我一调用就立刻显示”**
> Vulkan 里确实有一个“请求送显”的显式调用：`vkQueuePresentKHR`。但它的语义是**把某张 swapchain image 交回给显示系统/窗口系统（WSI）去安排显示**，并不保证“马上上屏”。是否立刻显示、何时扫描出、是否等 VSync、是否经过系统合成器（compositor），都由平台/驱动/窗口系统决定。
>
> **2）“传送带”比喻可用：swapchain 就是一组可循环使用的“帧缓冲槽位”**
> 更精确的流程像这样（典型双/三缓冲）：
>
> - **Acquire（取空槽位）**：`vkAcquireNextImageKHR`
>   - 从 swapchain 的图像队列里拿到一张“当前允许你写”的 image（槽位），并用 semaphore/fence 表示“它什么时候可用”。
> - **Render（往槽位里画）**：把渲染结果写进这张 swapchain image（它就是一个 color render target），或先画到离屏 RT 再拷贝/合成到 swapchain image。
> - **Present（把槽位交回传送带）**：`vkQueuePresentKHR`
>   - 你告诉 WSI：“这张 image 我画完了，可以拿去显示”。WSI 会在合适的时机把它显示出来，并最终把它再变成可 acquire 的状态。
>
> 所以你说“render target 是传送带入口、Vulkan 维护传送带依次送显”——**如果这里的 render target 指的是 swapchain image**，这个比喻就很贴切；如果你画的是离屏 RT，那么离屏 RT 不是传送带入口，**真正进入传送带的是 swapchain image**，离屏 RT 只是你内部流水线的中间站。
>
> ------
>
> ### 一句话总结
>
> 你不能像“立即模式”那样调用一个命令就强制立刻上屏；你能做的是**Acquire 一张可写的 swapchain image → 把它当 render target 画完 → Present 把它交给 WSI 排队显示**，显示时机由系统/同步策略决定。

这就清晰多了，这个交换链的大小是固定的，在创建的时候就指定了， 然后我们不断地获取空槽位，渲染放入，然后通知WSI画完了。不需要关心何时送显。

> 在你之前总结的宏观渲染循环里（Acquire → Record → Submit → Present），**`RenderPass` 就发生在 “Record 命令缓冲（Command Buffer recording）” 这一步内部**。更具体地说：
>
> ```
> 每帧：
> 1) vkWaitForFences / vkResetFences
> 2) vkAcquireNextImageKHR  （拿到 swapchain imageIndex）
> 3) 录制 CommandBuffer
>    - vkBeginCommandBuffer
>    - （资源 barrier / layout transition）
>    - vkCmdBeginRenderPass2KHR   <-- 这里开始一个 RenderPass
>    - 绑定 pipeline/descriptor/vertex/index
>    - vkCmdDraw* / vkCmdDispatch*
>    - （可选）vkCmdNextSubpass
>    - vkCmdEndRenderPass         <-- 这里结束 RenderPass
>    - vkEndCommandBuffer
> 4) vkQueueSubmit（提交 command buffer 给 graphics queue）
> 5) vkQueuePresentKHR（present swapchain image）
> ```
>
> 所以你可以把 **RenderPass 理解为“CommandBuffer 里的一段区间（一个渲染阶段的录制片段）”**：它不是宏观流程的顶层节点，而是“录制内容”的核心骨架之一。
>
> ### 一个容易混淆但很关键的澄清（UE 的“Pass”vs Vulkan 的 `RenderPass`）
>
> - UE 说的 **BasePass / ShadowPass / TranslucencyPass** 这类“Pass”，更像“渲染阶段/逻辑 pass”（常由 RDG/Renderer 组织）。
> - Vulkan 的 **`RenderPass`** 是“attachment 生命周期 + subpass 关系 + 同步语义”的容器（或者在 dynamic rendering 下用另一套方式表达）。
> - 因此：**一个 UE 的逻辑 Pass 不一定严格等于一个 Vulkan RenderPass**；但在“传统 RenderPass 路径”下，常见情况是“一个逻辑阶段会对应一次 `vkCmdBeginRenderPass...vkCmdEndRenderPass` 区间”。

### 1.4 “让 GPU 干活”的资源与描述

- **Pipeline/Shader**：`VkPipeline` + `VkPipelineLayout`（固定大部分状态）
- **资源**：`VkBuffer` / `VkImage` + `VkDeviceMemory`（或 VMA 等分配器）
- **描述符**：`VkDescriptorSetLayout` / `VkDescriptorSet` / `VkDescriptorPool`（把资源绑定给 shader）

### 1.5 “录制与回放命令”的系统
- **`VkCommandPool`**：命令缓冲分配器（通常 **每线程/每帧** 一个，减少锁与 reset 成本）
- **`VkCommandBuffer`**：你真正提交给队列的工作包（draw/dispatch/copy/barrier…）

### 1.6 同步对象（把“谁先谁后”说清楚）
- **`VkSemaphore`**：GPU 提交之间的依赖（尤其 acquire/submit/present）
- **`VkFence`**：CPU 等 GPU（控制“这一帧的资源是否可复用”）

---

## 2) 资源依赖关系：哪些东西会跟着 Swapchain 重建
Swapchain 会在 **窗口 resize / `VK_ERROR_OUT_OF_DATE_KHR` / 某些 HDR/刷新率变更** 时需要重建。重建时要记住依赖链：

```text
Surface/窗口大小变化
 -> Swapchain 重建
    -> Swapchain Images 变化
       -> ImageViews 重建
          ->（若用 RenderPass + Framebuffer）Framebuffers 重建
          -> 深度图/MSAA 图等与分辨率绑定的附件重建
          -> 依赖这些附件尺寸的渲染目标/后处理资源可能也要重建
```

---

## 3) Render Loop 的“调度闭环”（一帧到底发生了什么）
下面是最常见的 **N 帧飞行（Frames In Flight）**模型：你为每个 flight frame 预先准备一套“帧资源包”（command buffer、fence、semaphore、per-frame UBO 等），循环复用。

### 3.1 每帧宏观流程（Acquire → Submit → Present）
```text
Frame i（使用第 i 套帧资源）

CPU:
  1) 等待上一轮 Frame i 的 GPU 完成：
     vkWaitForFences(inFlightFence[i])
     vkResetFences(inFlightFence[i])

  2) 从 Swapchain 取一张可渲染的图像：
     vkAcquireNextImageKHR(..., signal imageAvailableSemaphore[i], ..., &imageIndex)

  3) 录制命令：
     reset/record commandBuffer[i]
       - begin rendering / begin render pass
       - barrier/clear
       - bind pipeline + descriptor sets
       - draw...
       - end rendering / end render pass

  4) 提交给 graphics queue：
     vkQueueSubmit(
        wait: imageAvailableSemaphore[i],
        signal: renderFinishedSemaphore[i],
        fence: inFlightFence[i]
     )

  5) 提交 present：
     vkQueuePresentKHR(
        wait: renderFinishedSemaphore[i],
        swapchain imageIndex
     )

  6) i = (i + 1) % MaxFramesInFlight
```

**这个闭环的意义**：

- `Acquire` 确保你拿到一张“系统允许你写”的 back buffer
- `Submit` 让 GPU 在这张图上完成渲染
- `Present` 把它交给显示系统
- fence 让 CPU 知道“这一套帧资源可以复用”，semaphore 让 GPU 知道“先后依赖”

---

## 4) 为什么说 Vulkan 是“显式调度”
因为 Vulkan 没有类似传统 API 的隐式上下文继承与隐式同步：
- 你要显式决定：**哪些命令在哪个队列执行**
- 你要显式决定：**队列/提交之间怎么等待与信号**
- 你要显式决定：**资源何时可写、何时可读、布局如何转换**（barrier / layout）

---

## 5) 新手最容易建立直觉的“对象分工总结”
- **`Instance/PhysicalDevice/Device`**：建立“我能用哪块 GPU、能创建什么资源”
- **`Swapchain`**：建立“我最终画到哪、怎么交给屏幕”
- **`Pipeline + Descriptor`**：建立“GPU 画的时候用什么程序与资源绑定规则”
- **`CommandBuffer`**：建立“这一帧 GPU 要做的事（可缓存/可多线程录制）”
- **`Queue + Semaphore/Fence`**：建立“这些事什么时候做、谁先谁后、CPU 何时能复用资源”

---



一个vulkan应用程序，需要：
**Instance → **
**Surface → **
**PhysicalDevice/QueueFamily → **
**Device+Queues → **
**Swapchain+ImageViews →**
**（Pipeline+Descriptors）+（CommandBuffers）+（Sync）+（Render targets/Depth 等图像资源）→ **
**Render loop（Acquire/Submit/Present）**

### 一句“修正版总结”（仍保持你原来的结构）

`VkInstance
VkSurfaceKHR`（平台相关）
`VkPhysicalDevice`（查询能力 + queue families + surface 支持）
选择 **graphics/present（可能同一或不同）queue family**，创建 `VkDevice`，再 `vkGetDeviceQueue` 获取 `VkQueue`
用 `VkDevice + VkSurfaceKHR` 创建 `VkSwapchainKHR`，并为 swapchain images 创建 `VkImageView`

**到这里，你拥有了“可送显的基础设施”，可以进入 render loop 以及 per-frame 资源（command buffers、semaphores/fences、depth/RT、pipelines/descriptors）搭建。**

