#include "VKBase.h"
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#pragma comment(lib, "glfw3.lib") // 链接编译所需的静态库



// 窗口的指针，全局变量自动初始化为NULL
GLFWwindow* pWindow;
// 显示器信息的指针
GLFWmonitor* pMonitor;
// 窗口标题
const char* windowTitle = "EasyVK";

// 初始化窗口
bool InitializeWindow(VkExtent2D size, bool fullScreen = false, bool isResizable = true, bool limitFrameRate = true) 
{
	using namespace vulkan;

	if (!glfwInit()) 
	{
		std::cout << std::format("[ InitializeWindow ] ERROR\nFailed to initialize GLFW!\n");
		return false;
	}
	// 向GLFW说明不需要OpenGL的API
	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	// 窗口可延伸性
	glfwWindowHint(GLFW_RESIZABLE, isResizable);

	uint32_t extensionCount = 0;
	const char** extensionNames;
	// 获取平台相关的扩展
	// win下有两个："VK_KHR_surface"和"VK_KHR_win32_surface"
	extensionNames = glfwGetRequiredInstanceExtensions(&extensionCount);
	if (!extensionNames)
	{
		std::cout << std::format("[ InitializeWindow ]\nVulkan is not available on this machine!\n");
		glfwTerminate();
		return false;
	}
	for (size_t i = 0; i < extensionCount; i++)
	{
		graphicsBase::Base().AddInstanceExtension(extensionNames[i]);
	}
	// 如果已知目标平台，也可以直接添加而不用获取：
	// graphicsBase::Base().AddInstanceExtension("VK_KHR_surface");
	// graphicsBase::Base().AddInstanceExtension("VK_KHR_win32_surface");
		
	// 设备级别扩展，只需要KHRswapchain
	graphicsBase::Base().AddDeviceExtension(VK_KHR_SWAPCHAIN_EXTENSION_NAME);


	// 创建窗口
	// 其第四个参数用于指定全屏模式的显示器，若为nullptr则使用窗口模式，第五个参数可传入一个其他窗口的指针，用于与其他窗口分享内容。
	// pWindow = glfwCreateWindow(size.width, size.height, windowTitle, nullptr, nullptr);
	// 如果你想实现全屏，则还需要用glfwGetPrimaryMonitor()取得当前显示器信息的指针
	pMonitor = glfwGetPrimaryMonitor();

	// 通常全屏时的图像区域应当跟屏幕分辨率一致，因此还需要使用glfwGetVideoMode(...)取得显示器当前的视频模式
	// 视频模式可能因为用户的操作而在程序运行过程中发生变更，因此总是在需要时获取，而不将其存储到全局变量
	const GLFWvidmode* pMode = glfwGetVideoMode(pMonitor);

	// 根据fullScreen的值决定是否以全屏模式初始化窗口
	pWindow = fullScreen ?
		glfwCreateWindow(pMode->width, pMode->height, windowTitle, pMonitor, nullptr) :
		glfwCreateWindow(size.width, size.height, windowTitle, nullptr, nullptr);
	if (!pWindow) 
	{
		std::cout << std::format("[ InitializeWindow ]\nFailed to create a glfw window!\n");
		glfwTerminate();
		return false;
	}

	// 创建vkInstance
	graphicsBase::Base().UseLatestApiVersion();
	if (graphicsBase::Base().CreateInstance()) return false;

	// window surface
	VkSurfaceKHR surface = VK_NULL_HANDLE;
	if (VkResult result = glfwCreateWindowSurface(graphicsBase::Base().Instance(), pWindow, nullptr, &surface)) {
		std::cout << std::format("[ InitializeWindow ] ERROR\nFailed to create a window surface!\nError code: {}\n", int32_t(result));
		glfwTerminate();
		return false;
	}
	graphicsBase::Base().Surface(surface);


	if (//获取物理设备，并使用列表中的第一个物理设备，这里不考虑以下任意函数失败后更换物理设备的情况
		graphicsBase::Base().GetPhysicalDevices() ||
		//一个true一个false，暂时不需要计算用的队列
		graphicsBase::Base().DeterminePhysicalDevice(0, true, false) ||
		//创建逻辑设备
		graphicsBase::Base().CreateDevice())
		return false;

	// swapchain
	if (graphicsBase::Base().CreateSwapchain(limitFrameRate)) return false;
	return true;
}

// 终止窗口时调用，清理GLFW
void TerminateWindow() {
	using namespace vulkan;
	// 终止窗口前,确保Vulkan没有与窗口系统的呈现引擎进行交互
	graphicsBase::Base().WaitIdle();
	glfwTerminate();
	// 不需要手动 delete pMode
}

// 用于在标题上显示帧率的函数
void TitleFps() {
	static double time0 = glfwGetTime();
	static double time1;
	static double dt;
	static int dframe = -1;
	static std::stringstream info;
	time1 = glfwGetTime();
	dframe++;
	if ((dt = time1 - time0) >= 1) {
		info.precision(1);
		info << windowTitle << "    " << std::fixed << dframe / dt << " FPS";
		glfwSetWindowTitle(pWindow, info.str().c_str());
		info.str(""); //别忘了在设置完窗口标题后清空所用的stringstream
		time0 = time1;
		dframe = 0;
	}
}