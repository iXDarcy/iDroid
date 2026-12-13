// SPDX-License-Identifier: GPL-3.0-or-later
// Ask Android's own Vulkan loader, in a short-lived process. No device, queue,
// surface or rendering is created. This is diagnostic, NOT the M2V floor test.
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <vulkan/vulkan.h>

static void report_robustness(VkInstance instance, VkPhysicalDevice device) {
  uint32_t count = 0;
  if (vkEnumerateDeviceExtensionProperties(device, NULL, &count, NULL) != VK_SUCCESS || count > 4096) return;
  VkExtensionProperties* ext = calloc(count, sizeof(*ext));
  if (!ext) return;
  if (vkEnumerateDeviceExtensionProperties(device, NULL, &count, ext) == VK_SUCCESS) {
    int available = 0;
    for (uint32_t i = 0; i < count; ++i)
      if (!strcmp(ext[i].extensionName, VK_EXT_ROBUSTNESS_2_EXTENSION_NAME)) available = 1;
    if (available) {
      PFN_vkGetPhysicalDeviceFeatures2 get = (PFN_vkGetPhysicalDeviceFeatures2)
          vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceFeatures2");
      if (get) {
        VkPhysicalDeviceRobustness2FeaturesEXT robust = {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_EXT};
        VkPhysicalDeviceFeatures2 features = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
                                               .pNext = &robust};
        get(device, &features);
        printf("robustImageAccess2 (EXT): %u (optional)\n", robust.robustImageAccess2);
      }
    } else {
      puts("VK_EXT_robustness2: not advertised (optional)");
    }
  }
  free(ext);
}

int main(void) {
  const VkApplicationInfo app = {.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
                                 .pApplicationName = "iDroid Vulkan report",
                                 .apiVersion = VK_API_VERSION_1_1};
  const VkInstanceCreateInfo cfg = {.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
                                    .pApplicationInfo = &app};
  VkInstance instance;
  VkResult result = vkCreateInstance(&cfg, NULL, &instance);
  if (result != VK_SUCCESS) {
    printf("vkCreateInstance: %d\n", result);
    return 1;
  }
  uint32_t count = 4;
  VkPhysicalDevice devices[4];
  result = vkEnumeratePhysicalDevices(instance, &count, devices);
  if ((result != VK_SUCCESS && result != VK_INCOMPLETE) || !count) {
    printf("vkEnumeratePhysicalDevices: %d (no GPU)\n", result);
    vkDestroyInstance(instance, NULL);
    return 1;
  }
  for (uint32_t i = 0; i < count; ++i) {
    VkPhysicalDeviceProperties p;
    VkPhysicalDeviceFeatures f;
    VkFormatProperties r;
    vkGetPhysicalDeviceProperties(devices[i], &p);
    vkGetPhysicalDeviceFeatures(devices[i], &f);
    vkGetPhysicalDeviceFormatProperties(devices[i], VK_FORMAT_R32_SFLOAT, &r);
    printf("%.*s (vendor 0x%x)\nVulkan %u.%u.%u · driver 0x%08x\n"
           "maxComputeWorkGroupInvocations: %u\nshaderInt64: %u · dualSrcBlend: %u\nR32Float blend: %d\n",
           VK_MAX_PHYSICAL_DEVICE_NAME_SIZE, p.deviceName, p.vendorID,
           VK_API_VERSION_MAJOR(p.apiVersion), VK_API_VERSION_MINOR(p.apiVersion),
           VK_API_VERSION_PATCH(p.apiVersion), p.driverVersion, p.limits.maxComputeWorkGroupInvocations,
           f.shaderInt64, f.dualSrcBlend,
           !!(r.optimalTilingFeatures & VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BLEND_BIT));
    if (p.apiVersion >= VK_API_VERSION_1_1) report_robustness(instance, devices[i]);
  }
  vkDestroyInstance(instance, NULL);
  return 0;
}
