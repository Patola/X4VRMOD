// SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
//
// X4 presenting into a VR session, end to end: the layer in a program named X4 with X4VR_VR=1,
// a session on whichever runtime XR_RUNTIME_JSON names (Monado's null compositor in
// tests/run-xr-present.sh), and pictures presented through a headless swapchain at about
// 120 a second, as X4 presents uncapped. The layer gives the swapchain its eye images, copies
// each present for the headset, and puts up its loading panel until X4 draws steadily.
//
// Take 516 (2026-12-10): with self-reprojection on, the panel waited for runtime releases that
// self-reprojection makes only once the panel is down, and stood all session. Nothing short of
// this program has the loading panel, a session and presents together.
//
// Presents until the layer's log says the panel is down, then two more seconds, then quits as X4
// does (swapchain, device, instance destroyed), so the layer's final summaries are in the log.
// Prints `test: panel down after <s> s` or `test: the panel never came down in <s> s`; the
// runner judges the log. Without a session it prints SKIP and exits 0, having tested nothing.
#include <vulkan/vulkan.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <unistd.h>
#include <vector>

namespace {

std::string slurp(const char *path) {
    std::ifstream f(path);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}

double now_s() {
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

} // namespace

#define CHECK(x) do { VkResult r_ = (x); if (r_ != VK_SUCCESS) { \
    printf("FAIL %s -> %d\n", #x, r_); return 1; } } while (0)

int main(int argc, char **argv) {
    // The swapchain: one eye's size, X4VR_RES, as X4 asks for it; the layer doubles its width for
    // the side-by-side composite and gives X4 its eye images (the runner's 256x256 by default).
    const uint32_t eye = argc > 1 ? (uint32_t)atoi(argv[1]) : 256u;
    const double limit = argc > 2 ? atof(argv[2]) : 20.0; // seconds for the panel to go
    const char *log = getenv("X4VR_LOG");
    if (!log || !*log) {
        printf("FAIL X4VR_LOG must name the layer's log: the test reads it\n");
        return 1;
    }

    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "X4";
    app.apiVersion = VK_API_VERSION_1_2;
    const char *iexts[2] = {VK_KHR_SURFACE_EXTENSION_NAME, "VK_EXT_headless_surface"};
    VkInstanceCreateInfo ici{};
    ici.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    ici.pApplicationInfo = &app;
    ici.enabledExtensionCount = 2;
    ici.ppEnabledExtensionNames = iexts;
    VkInstance inst;
    if (vkCreateInstance(&ici, nullptr, &inst) != VK_SUCCESS) {
        printf("SKIP no instance with VK_EXT_headless_surface\n");
        return 0;
    }

    uint32_t n = 0;
    CHECK(vkEnumeratePhysicalDevices(inst, &n, nullptr));
    std::vector<VkPhysicalDevice> pds(n);
    CHECK(vkEnumeratePhysicalDevices(inst, &n, pds.data()));
    if (!n) {
        printf("FAIL no physical devices\n");
        return 1;
    }
    // The discrete card if there is one: the runtime's compositor takes it too.
    VkPhysicalDevice phys = pds[0];
    for (VkPhysicalDevice p : pds) {
        VkPhysicalDeviceProperties pr;
        vkGetPhysicalDeviceProperties(p, &pr);
        if (pr.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
            phys = p;
            break;
        }
    }
    uint32_t qn = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(phys, &qn, nullptr);
    std::vector<VkQueueFamilyProperties> qf(qn);
    vkGetPhysicalDeviceQueueFamilyProperties(phys, &qn, qf.data());
    uint32_t fam = 0;
    while (fam < qn && !(qf[fam].queueFlags & VK_QUEUE_GRAPHICS_BIT))
        fam++;
    const float prio = 1.f;
    VkDeviceQueueCreateInfo q{};
    q.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    q.queueFamilyIndex = fam;
    q.queueCount = 1;
    q.pQueuePriorities = &prio;
    const char *dexts[1] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    VkPhysicalDeviceMultiviewFeatures mvf{};
    mvf.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTIVIEW_FEATURES;
    mvf.multiview = VK_TRUE;
    VkDeviceCreateInfo dci{};
    dci.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    dci.pNext = &mvf;
    dci.queueCreateInfoCount = 1;
    dci.pQueueCreateInfos = &q;
    dci.enabledExtensionCount = 1;
    dci.ppEnabledExtensionNames = dexts;
    VkDevice dev;
    CHECK(vkCreateDevice(phys, &dci, nullptr, &dev));
    VkQueue queue;
    vkGetDeviceQueue(dev, fam, 0, &queue); // the layer starts the session here

    auto csurf =
        (PFN_vkCreateHeadlessSurfaceEXT)vkGetInstanceProcAddr(inst, "vkCreateHeadlessSurfaceEXT");
    if (!csurf) {
        printf("SKIP no vkCreateHeadlessSurfaceEXT\n");
        return 0;
    }
    VkHeadlessSurfaceCreateInfoEXT hsi{};
    hsi.sType = VK_STRUCTURE_TYPE_HEADLESS_SURFACE_CREATE_INFO_EXT;
    VkSurfaceKHR surf;
    CHECK(csurf(inst, &hsi, nullptr, &surf));
    uint32_t nf = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(phys, surf, &nf, nullptr);
    std::vector<VkSurfaceFormatKHR> sf(nf);
    vkGetPhysicalDeviceSurfaceFormatsKHR(phys, surf, &nf, sf.data());
    VkSurfaceFormatKHR fmt = sf[0];
    for (const VkSurfaceFormatKHR &f : sf)
        if (f.format == VK_FORMAT_B8G8R8A8_UNORM || f.format == VK_FORMAT_R8G8B8A8_UNORM) {
            fmt = f;
            break;
        }
    VkSurfaceCapabilitiesKHR caps;
    CHECK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(phys, surf, &caps));
    VkSwapchainCreateInfoKHR sci{};
    sci.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    sci.surface = surf;
    sci.minImageCount = std::max(3u, caps.minImageCount);
    sci.imageFormat = fmt.format;
    sci.imageColorSpace = fmt.colorSpace;
    sci.imageExtent = {eye, eye};
    sci.imageArrayLayers = 1;
    sci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    sci.preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
    sci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    sci.presentMode = VK_PRESENT_MODE_IMMEDIATE_KHR;
    sci.clipped = VK_TRUE;
    VkSwapchainKHR swc;
    CHECK(vkCreateSwapchainKHR(dev, &sci, nullptr, &swc));
    uint32_t ni = 0;
    vkGetSwapchainImagesKHR(dev, swc, &ni, nullptr);
    std::vector<VkImage> imgs(ni);
    vkGetSwapchainImagesKHR(dev, swc, &ni, imgs.data());

    VkCommandPoolCreateInfo cpi{};
    cpi.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    cpi.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    cpi.queueFamilyIndex = fam;
    VkCommandPool pool;
    CHECK(vkCreateCommandPool(dev, &cpi, nullptr, &pool));
    VkCommandBufferAllocateInfo cai{};
    cai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cai.commandPool = pool;
    cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cai.commandBufferCount = 1;
    VkCommandBuffer cb;
    CHECK(vkAllocateCommandBuffers(dev, &cai, &cb));
    VkFenceCreateInfo fci{};
    fci.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    VkFence acquired;
    CHECK(vkCreateFence(dev, &fci, nullptr, &acquired));

    // One frame: acquire, clear to a colour that changes each frame, present.
    uint64_t frame = 0;
    auto present = [&]() -> int {
        uint32_t idx = 0;
        CHECK(vkAcquireNextImageKHR(dev, swc, UINT64_MAX, VK_NULL_HANDLE, acquired, &idx));
        CHECK(vkWaitForFences(dev, 1, &acquired, VK_TRUE, UINT64_MAX));
        CHECK(vkResetFences(dev, 1, &acquired));
        CHECK(vkResetCommandBuffer(cb, 0));
        VkCommandBufferBeginInfo bi{};
        bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        CHECK(vkBeginCommandBuffer(cb, &bi));
        VkImageMemoryBarrier b{};
        b.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        b.image = imgs[idx];
        b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, VK_REMAINING_ARRAY_LAYERS};
        b.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        b.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                             VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &b);
        VkClearColorValue c{};
        c.float32[0] = (float)(frame % 60) / 60.f;
        c.float32[1] = 0.5f;
        c.float32[2] = 0.25f;
        c.float32[3] = 1.f;
        vkCmdClearColorImage(cb, imgs[idx], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &c, 1,
                             &b.subresourceRange);
        b.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        b.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        b.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        b.dstAccessMask = 0;
        vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT,
                             VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, nullptr, 0, nullptr, 1,
                             &b);
        CHECK(vkEndCommandBuffer(cb));
        VkSubmitInfo si{};
        si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        si.commandBufferCount = 1;
        si.pCommandBuffers = &cb;
        CHECK(vkQueueSubmit(queue, 1, &si, VK_NULL_HANDLE));
        CHECK(vkQueueWaitIdle(queue));
        VkPresentInfoKHR pi{};
        pi.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        pi.swapchainCount = 1;
        pi.pSwapchains = &swc;
        pi.pImageIndices = &idx;
        const VkResult r = vkQueuePresentKHR(queue, &pi);
        if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) {
            printf("FAIL vkQueuePresentKHR -> %d\n", r);
            return 1;
        }
        frame++;
        return 0;
    };

    // X4 loads for seconds before its first present, so in a take the headset shows the loading
    // panel first. The first present waits for it here too: presenting at once, the layer finds
    // X4 drawing before the headset showed anything and never puts the panel up.
    const double tw = now_s();
    for (;;) {
        const std::string text = slurp(log);
        if (text.find("NO SESSION") != std::string::npos) {
            const size_t at = text.find("NO SESSION");
            printf("SKIP %s\n", text.substr(at, text.find('\n', at) - at).c_str());
            fflush(stdout);
            _exit(0);
        }
        if (text.find("loading panel: up") != std::string::npos)
            break;
        if (now_s() - tw >= limit) {
            const bool session = text.find("xrEndFrame returned") != std::string::npos;
            printf("%s in %.0f s\n",
                   session ? "FAIL the loading panel never went up"
                           : "SKIP no session ended a frame",
                   limit);
            fflush(stdout);
            _exit(session ? 1 : 0);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    printf("test: the loading panel is up after %.1f s; X4's presents begin\n", now_s() - tw);
    fflush(stdout);

    // Until the panel is down, read from the layer's own log; then two seconds more.
    const double t0 = now_s();
    double down_at = -1.0, last_read = 0.0;
    bool session = true; // a frame ended: the panel went up
    for (;;) {
        if (present())
            return 1;
        std::this_thread::sleep_for(std::chrono::milliseconds(8));
        const double t = now_s() - t0;
        if (down_at < 0.0 && t - last_read >= 0.1) {
            last_read = t;
            const std::string text = slurp(log);
            session = session || text.find("xrEndFrame returned") != std::string::npos;
            if (text.find("NO SESSION") != std::string::npos) {
                const size_t at = text.find("NO SESSION");
                printf("SKIP %s\n", text.substr(at, text.find('\n', at) - at).c_str());
                fflush(stdout);
                _exit(0);
            }
            if (text.find("loading panel: down") != std::string::npos)
                down_at = t;
        }
        if (down_at >= 0.0 ? t - down_at >= 2.0 : t >= limit)
            break;
    }
    if (!session) {
        printf("SKIP no session ended a frame in %.0f s\n", limit);
        fflush(stdout);
        _exit(0);
    }
    if (down_at >= 0.0)
        printf("test: panel down after %.1f s; %llu presents\n", down_at,
               (unsigned long long)frame);
    else
        printf("test: the panel never came down in %.0f s; %llu presents\n", limit,
               (unsigned long long)frame);
    fflush(stdout);

    // Quit as X4 does: the layer's vr_shutdown ends the session and writes its summaries.
    vkDeviceWaitIdle(dev);
    vkDestroyFence(dev, acquired, nullptr);
    vkDestroyCommandPool(dev, pool, nullptr);
    vkDestroySwapchainKHR(dev, swc, nullptr);
    vkDestroySurfaceKHR(inst, surf, nullptr);
    vkDestroyDevice(dev, nullptr);
    vkDestroyInstance(inst, nullptr);
    return 0;
}
