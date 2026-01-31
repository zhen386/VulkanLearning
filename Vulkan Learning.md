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

**包含Layers和Extensions**

层和扩展在Vulkan的核心功能之外，提供了对特定需求、特定平台的支持，还包括特定厂商提供的功能。“扩展”一词顾名思义，而层与扩展的主要区别在于，层有显著的作用范围，比如验证层会检查几乎所有Vulkan相关的函数。此外，有些扩展需要特定的层才能使用。

层只有实例级别的，而扩展则分实例级别和设备级别，**前者与特定设备无关，可能作用于所有Vulkan相关的内容，而后者则作用于与特定设备相关的内容**。

**创建一个vkInstance的流程如下：**
1.在创建Vulkan实例前，用AddInstanceLayer(...)和AddInstanceExtension(...)向对应的vector中添加指向层和扩展名称的指针。
2.然后尝试用CreateInstance(...)创建Vulkan实例。

**然后，若创建Vulkan实例失败：**
3.若vkCreateInstance(...)返回VK_ERROR_LAYER_NOT_PRESENT，从InstanceLayers()复制一份instanceLayers，用CheckInstanceLayers(...)检查可用性，若不可用的仅为非必要的层，创建一份去除该层后的vector，用InstanceLayers(...)复制给instanceLayers。返回VK_ERROR_EXTENSION_NOT_PRESENT的情况亦类似。然后重新尝试创建Vulkan实例。

#### 指定所需的层和扩展

使用[glfwGetRequiredInstanceExtensions](https://www.glfw.org/docs/latest/group__vulkan.html#ga99ad342d82f4a3421e2864978cb6d1d6)(...)在Windows上取得的扩展名称有两个："VK_KHR_surface"和"VK_KHR_win32_surface"。 如果明知运行环境是Windows，那么也可以直接push而不需要调用[glfwGetRequiredInstanceExtensions](https://www.glfw.org/docs/latest/group__vulkan.html#ga99ad342d82f4a3421e2864978cb6d1d6)(...)：

```c++
graphicsBase::Base().AddInstanceExtension("VK_KHR_surface");
graphicsBase::Base().AddInstanceExtension("VK_KHR_win32_surface");
```

接着是设备级别的扩展，所需的只有"VK_KHR_swapchain"：

### debug messenger

### window surafce

如果你是自行用WindowsAPI创建的窗口，用[vkCreateWin32SurfaceKHR](https://renderdoc.org/vkspec_chunked/chap34.html#vkCreateWin32SurfaceKHR)(...)来创建窗口window surface，具体参考示例代码中的[WinGeneral.hpp](https://github.com/EasyVulkan/EasyVulkan.github.io/blob/main/solution/EasyVulkan_Ch8/WinGeneral.hpp)。

如果你有多个窗口（应用程序可以有子窗口），当然也会有多个window surface，以及多个交换链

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