#include "GlfwGeneral.hpp"

using namespace vulkan; //main.cpp里会写一堆vulkan命名空间下的类型，using命名空间以省事
int main() {
    if (!InitializeWindow({ 1280, 720 })) return -1;

    fence fence(VK_FENCE_CREATE_SIGNALED_BIT); //以置位状态创建栅栏
    semaphore semaphore_imageIsAvailable;
    semaphore semaphore_renderingIsOver;

    while (!glfwWindowShouldClose(pWindow)) {

        /*渲染过程，待填充*/

        glfwPollEvents();
        TitleFps();
    }
    TerminateWindow();
    return 0;
}