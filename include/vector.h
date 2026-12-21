#ifndef VECTOR_H
#define VECTOR_H
#include "../include/vsys.h"
#include "volk.h"

void VEC_Initialize(struct VSYS_Window *window);



#ifndef VECTOR_IMPLEMENTATION
#include "../include/vfs.h"
#include "../include/vmath.h"
#include "../include/vmesh.h"
#include "../include/vstruct.h"

#include "shaderc/shaderc.h"
#include "vk_mem_alloc.h"

#include <vulkan/vk_enum_string_helper.h>
#include <vulkan/vulkan.h>
#include <vulkan/vulkan_core.h>

#define APP_COLOR_FORMAT VK_FORMAT_B8G8R8A8_SRGB
#define APP_DEPTH_FORMAT VK_FORMAT_D32_SFLOAT
#define APP_SHADER_PATH "assets/shaders/"
#define APP_MAX_FRAMES_IN_FLIGHT 3
#define APP_VSYNC_MODE 0
#define APP_MOUSE_HIDE 1
#define APP_PLAYER_SPEED 20.0

struct Window {
  struct VSYS_Window *vsysWindow;
  f32 size[2];
};

struct Swapchain {
  f32 size[2];
  VkFormat format;

  VkSwapchainKHR vkSwapchain;
  uint32_t imageIndex;

  VkImage *imageList;
  VkImage *imageCurrent;

  VkImageView *imageViewList;
  VkImageView *imageViewCurrent;

  VkSemaphore *semaphoreList;
  VkSemaphore *semaphoreCurrent;

  bool requireRecreate;
};

struct Shader {
  VkShaderModule vertex;
  VkShaderModule fragment;
};

struct FrameResources {
  VkCommandPool commandPool;
  VkCommandBuffer commandBuffer;
  VkSemaphore imageAcquiredSemaphore;
};

struct UniformBufferObject {
  float model[16];
  float view[16];
  float projection[16];
  float screenSize[2];
  float time;
  float light_color[3];
  float light_position[3];
};

struct Buffers {
  VkBuffer *vkBuffers;
  VmaAllocation *allocation;
  VmaAllocationInfo *allocationInfo;
};

struct Uniform {
  struct UniformBufferObject bufferObject;
  struct Buffers buffers;
  VkDescriptorSetLayout descriptorLayout;
  VkDescriptorPool descriptorPool;
  VkDescriptorSet descriptorSets[APP_MAX_FRAMES_IN_FLIGHT];
};

#define MODEL_NAME_LENGTH 50
struct Model {
  VST_String name;
  u32 vertexCount;
  u32 indexCount;
  u32 vertexOffset;
  u32 indexOffset;
};

struct InstanceData {
  float modelMatrix[16];
};

struct VertexBuffer {
  VkBuffer vkBuffer;
  struct VMESH_Vertex *vertexList;
  VmaAllocation allocation;
  VkDeviceAddress address;
  VmaAllocationInfo allocationInfo;
};

struct IndexBuffer {
  VkBuffer vkBuffer;
  u32 *indexList;
  VmaAllocation allocation;
  VkDeviceAddress address;
  VmaAllocationInfo allocationInfo;
};

struct InstanceBuffer {
  VkBuffer vkBuffer;
  struct InstanceData *instanceList;
  VmaAllocation allocation;
  VkDeviceAddress address;
  VmaAllocationInfo allocationInfo;
};

struct ModelData {
  struct VertexBuffer vertexBuffer;
  struct IndexBuffer indexBuffer;
  struct InstanceBuffer instanceBuffer;
  struct Model *modelList;
};

struct PushConstantData {
  VkDeviceAddress indexAddress;
  VkDeviceAddress vertexAddress;
  VkDeviceAddress instanceAddress;
};

struct Pipeline {
  VkPipelineLayout layout;
  VkPipeline vkPipeline;
  struct Uniform uniform;
  struct Shader shader;
  struct PushConstantData pushConstants;
};

struct Vulkan {
  uint32_t version;
  uint32_t instanceExtensionCount;
  const char **instanceExtensionNames;
  VkInstance instance;
  VkSurfaceKHR surface;
  VkPhysicalDevice physicalDevice;
  VkDevice device;
  struct Pipeline pipeline;
  VkSemaphore timelineSemaphore;
  struct FrameResources framesInFlight[APP_MAX_FRAMES_IN_FLIGHT];
  uint64_t nextSignalValue;
  struct FrameResources *frameCurrent;
  uint32_t frameIndex;
  struct ModelData modelData;
};

struct Depth {
  VkFormat format;
  VkImage image;
  VmaAllocation imageAllocation;
  VkImageView imageView;
};

struct Renderer {
  struct Window window;
  struct Vulkan vulkan;
  uint32_t graphicsQueueFamilyId;
  VkQueue graphicsQueue;
  VmaAllocator allocator;
  struct Swapchain swapchain;
  struct Depth depth;
  uint32_t frameIndex;
};

struct Renderer Renderer = {0};

#define VkResultLog(result)                                                    \
  {                                                                            \
    const char *str = string_VkResult(result);                                 \
    VLOG_Error("Vulkan error: %s\n", str);                                     \
  }

#define VkResultCheck(x)                                                       \
  do {                                                                         \
    VkResult result = x;                                                       \
    if (result != VK_SUCCESS) {                                                \
      VkResultLog(result);                                                     \
      VLOG_Error("Vulkan error ^^^^^^");                                       \
    }                                                                          \
  } while (0)

#define VSYS_ResultCheck(x)                                                    \
  if (!x) {                                                                    \
    VLOG_Error("%s", VSYS_ErrorGet());                                         \
    return true;                                                               \
  }

VKAPI_ATTR VkBool32 VKAPI_CALL
iVEC_DebugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
                   VkDebugUtilsMessageTypeFlagsEXT messageType,
                   const VkDebugUtilsMessengerCallbackDataEXT *pCallbackData,
                   void *pUserData) {
  VLOG_Info("%s", pCallbackData->pMessage);
  return VK_FALSE;
}

struct ModelDescription {
  struct VST_StringView path;
  struct VST_StringView name;
};

typedef struct VMESH_Vertex Vertex;
typedef struct VMESH_Mesh Mesh;

bool APP_VulkanShaderModuleCreate(const char *file_name,
                                  shaderc_shader_kind kind,
                                  const char *entry_point,
                                  VkShaderModule *shader_module);
void APP_VulkanUniformBuffersCreate(struct Uniform *uniform);
bool APP_VulkanModelLoad(struct ModelDescription *descriptions, uint32_t count);
bool APP_VulkanBDACreate(u32 size, VkBuffer *buffer, VmaAllocation *allocation,
                         VmaAllocationInfo *allocation_info,
                         VkDeviceAddress *address);
void APP_VulkanBDAsUpdate();

void VEC_Initialize(struct VSYS_Window *window) {
  // APP_VSYSInit
  Renderer.window.vsysWindow = window;

  // APP_RendererInit
  VSYS_WindowSizeGet(Renderer.window.vsysWindow, Renderer.window.size);
  Renderer.swapchain.format = APP_COLOR_FORMAT;
  Renderer.depth.format = APP_DEPTH_FORMAT;
  Renderer.vulkan.nextSignalValue = APP_MAX_FRAMES_IN_FLIGHT + 1;

  // APP_VulkanVolkBind
  if (volkInitialize()) {
    VLOG_Error("volk unable to initialize");
    abort();
  }
  uint32_t vk_version;
  vkEnumerateInstanceVersion(&vk_version);
  VLOG_Ok("Vulkan API version: %d.%d.%d", VK_API_VERSION_MAJOR(vk_version),
          VK_API_VERSION_MINOR(vk_version), VK_API_VERSION_PATCH(vk_version));

  // APP_VulkanInstanceCreate
  VLOG_Wait("Creating and loading a vulkan instance");
  VkApplicationInfo app_info = {.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO};
  app_info.pNext = NULL;
  app_info.pApplicationName = "Vector app";
  app_info.apiVersion = vk_version;
  app_info.pEngineName = "Vector";
  char *instance_extension_custom_names[] = {
      VK_EXT_DEBUG_UTILS_EXTENSION_NAME,
  };
  uint32_t instance_extension_default_count;
  const char *const *instance_extension_default_names =
      VSYS_VulkanInstanceDefaultExtensionsGet(
          &instance_extension_default_count);
  VLOG_Info("Instance default extension count %d",
            instance_extension_default_count);
  uint32_t instance_extension_custom_count =
      ARRLEN(instance_extension_custom_names);
  uint32_t instanceExtensionCount =
      instance_extension_default_count + instance_extension_custom_count;
  const char **instanceExtensionNames =
      VMEM_Allocate(instanceExtensionCount * sizeof(char *), NULL);
  VMEM_Copy(&instanceExtensionNames[0], instanceExtensionCount * sizeof(char *),
            instance_extension_default_names,
            instance_extension_default_count * sizeof(char *));
  VMEM_Copy(&instanceExtensionNames[instance_extension_default_count],
            instanceExtensionCount * sizeof(char *),
            instance_extension_custom_names,
            instance_extension_custom_count * sizeof(char *));
  const char *InstanceRequestedLayers[] = {
      "VK_LAYER_KHRONOS_validation",
  };
  VkDebugUtilsMessengerCreateInfoEXT debug_info = {
      .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
  debug_info.pNext = NULL;
  debug_info.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
                               VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT |
                               VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT;
  debug_info.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
  debug_info.pfnUserCallback = iVEC_DebugCallback;
  VkInstanceCreateInfo instance_info = {
      .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
  instance_info.pNext = &debug_info;
  instance_info.pApplicationInfo = &app_info;
  instance_info.enabledExtensionCount = instanceExtensionCount;
  instance_info.ppEnabledExtensionNames = instanceExtensionNames;
  instance_info.enabledLayerCount = ARRLEN(InstanceRequestedLayers);
  instance_info.ppEnabledLayerNames = InstanceRequestedLayers;
  vkCreateInstance(&instance_info, NULL, &Renderer.vulkan.instance);
  volkLoadInstance(Renderer.vulkan.instance);
  free(instanceExtensionNames);
  VLOG_Ok("Vulkan instance loaded");

  // APP_VulkanSurfaceCreate
  VLOG_Wait("Creating vulkan surface");
  Renderer.vulkan.surface = VSYS_VulkanInstanceSurfaceCreate(
      Renderer.window.vsysWindow, Renderer.vulkan.instance, NULL, NULL);
  VLOG_Ok("Vulkan surface created");

  // APP_VulkanPhysicalDeviceFind
  VLOG_Wait("Looking for physical devices");
  uint32_t physical_device_count;
  vkEnumeratePhysicalDevices(Renderer.vulkan.instance, &physical_device_count,
                             NULL);
  if (!physical_device_count)
    VLOG_Error("no physical devices found");
  VLOG_Ok("Found %d physical devices", physical_device_count);
  VLOG_Wait("Choosing the best one");
  VkPhysicalDevice *physical_devices =
      malloc(physical_device_count * sizeof(VkPhysicalDevice));
  vkEnumeratePhysicalDevices(Renderer.vulkan.instance, &physical_device_count,
                             physical_devices);
  Renderer.vulkan.physicalDevice = physical_devices[0];
  for (size_t i = 0; i < physical_device_count; i++) {
    VkPhysicalDeviceProperties props = {0};
    vkGetPhysicalDeviceProperties(physical_devices[i], &props);
    if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
      Renderer.vulkan.physicalDevice = physical_devices[i];
      VLOG_Ok("Found discrete GPU");
      break;
    }
  }
  uint32_t physical_device_format_count = 0;
  vkGetPhysicalDeviceSurfaceFormatsKHR(Renderer.vulkan.physicalDevice,
                                       Renderer.vulkan.surface,
                                       &physical_device_format_count, NULL);
  VkSurfaceFormatKHR *physical_device_formats =
      malloc(physical_device_format_count * sizeof(VkFormat));
  vkGetPhysicalDeviceSurfaceFormatsKHR(
      Renderer.vulkan.physicalDevice, Renderer.vulkan.surface,
      &physical_device_format_count, physical_device_formats);
  bool format_supported = false;
  for (uint32_t i = 0; i < physical_device_format_count; i++) {
    if (physical_device_formats[i].format == Renderer.swapchain.format) {
      format_supported = true;
      break;
    }
  }
  if (!format_supported)
    VLOG_Error("Requested swapchain format not supported");
  VkPhysicalDeviceProperties physical_device_properties = {0};
  vkGetPhysicalDeviceProperties(Renderer.vulkan.physicalDevice,
                                &physical_device_properties);
  VLOG_Ok("Physical device chosen: %s", physical_device_properties.deviceName);

  // APP_VulkanGraphicsQueueFind
  VLOG_Wait("Looking for graphics queue");
  uint32_t graphics_queue_family_count = 0;
  vkGetPhysicalDeviceQueueFamilyProperties2(Renderer.vulkan.physicalDevice,
                                            &graphics_queue_family_count, NULL);
  VLOG_Ok("Found %d graphics queue families", graphics_queue_family_count);
  VkQueueFamilyProperties2 *graphics_queue_family_properties_array;
  graphics_queue_family_properties_array =
      calloc(graphics_queue_family_count, sizeof(VkQueueFamilyProperties2));
  for (size_t i = 0; i < graphics_queue_family_count; i++) {
    graphics_queue_family_properties_array[i].sType =
        VK_STRUCTURE_TYPE_QUEUE_FAMILY_PROPERTIES_2;
  }
  vkGetPhysicalDeviceQueueFamilyProperties2(
      Renderer.vulkan.physicalDevice, &graphics_queue_family_count,
      graphics_queue_family_properties_array);
  bool found_queue_family_with_present_support = false;
  VLOG_Wait("Choosing one with Present support");
  for (size_t i = 0; i < graphics_queue_family_count; i++) {
    VkQueueFamilyProperties2 *props =
        &graphics_queue_family_properties_array[i];
    VkBool32 has_present_support = VK_FALSE;
    vkGetPhysicalDeviceSurfaceSupportKHR(Renderer.vulkan.physicalDevice, i,
                                         Renderer.vulkan.surface,
                                         &has_present_support);
    if (props->queueFamilyProperties.queueFlags & VK_QUEUE_GRAPHICS_BIT &&
        has_present_support) {
      Renderer.graphicsQueueFamilyId = i;
      found_queue_family_with_present_support = true;
      break;
    }
  }
  if (!found_queue_family_with_present_support)
    VLOG_Error("Queue family with Present support not found");
  VLOG_Ok("Found graphics queue with Present support");

  // APP_VulkanDeviceCreate
  VkPhysicalDeviceVulkan14Features supported_features_14 = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES,
      .pNext = NULL};
  VkPhysicalDeviceVulkan13Features supported_features_13 = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
      .pNext = &supported_features_14};
  VkPhysicalDeviceVulkan12Features supported_features_12 = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
      .pNext = &supported_features_13};
  VkPhysicalDeviceFeatures2 supported_features = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
      .pNext = &supported_features_12};
  vkGetPhysicalDeviceFeatures2(Renderer.vulkan.physicalDevice,
                               &supported_features);
  VLOG_Wait("Checking for available physical device features");
  if (!supported_features_13.dynamicRendering ||
      !supported_features_13.synchronization2 ||
      !supported_features_12.timelineSemaphore ||
      !supported_features_12.bufferDeviceAddress ||
      !supported_features_12.scalarBlockLayout) {
    VLOG_Error("Physical device doesn't meet the feature requirements");
  }
  VLOG_Ok("Physical device meets the feature requirements");
  VkPhysicalDeviceVulkan14Features requested_features_14 = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES,
      .pNext = NULL};
  VkPhysicalDeviceVulkan13Features requested_features_13 = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
      .pNext = &requested_features_14,
      .synchronization2 = VK_TRUE,  // modernized synchronization
      .dynamicRendering = VK_TRUE}; // no renderpass/subpasses
  VkPhysicalDeviceVulkan12Features requested_features_12 = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
      .bufferDeviceAddress = VK_TRUE,
      .scalarBlockLayout = VK_TRUE,
      .pNext =
          &requested_features_13, // streamlined multi-frame-in-flight handling
      .timelineSemaphore = VK_TRUE};
  VkPhysicalDeviceFeatures2 requested_features = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES,
      .pNext = &requested_features_12};
  float queue_priorities[] = {1.0f};
  VkDeviceQueueCreateInfo queue_create_info = {
      .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
      .queueFamilyIndex = Renderer.graphicsQueueFamilyId,
      .queueCount = ARRLEN(queue_priorities),
      .pQueuePriorities = queue_priorities};
  const char *device_extensions[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
  VkDeviceCreateInfo device_create_info = {0};
  device_create_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
  device_create_info.pNext = &requested_features;
  device_create_info.queueCreateInfoCount = 1;
  device_create_info.pQueueCreateInfos = &queue_create_info;
  device_create_info.enabledExtensionCount = ARRLEN(device_extensions);
  device_create_info.ppEnabledExtensionNames = device_extensions;
  device_create_info.pEnabledFeatures = NULL;
  VLOG_Wait("Creating device");
  VkResultCheck(vkCreateDevice(Renderer.vulkan.physicalDevice,
                               &device_create_info, NULL,
                               &Renderer.vulkan.device));
  VLOG_Ok("Device created");
  VLOG_Wait("Getting device graphics queue");
  vkGetDeviceQueue(Renderer.vulkan.device, Renderer.graphicsQueueFamilyId, 0,
                   &Renderer.graphicsQueue);
  VLOG_Ok("Device graphics queue ready");

  // APP_VulkanVMACreate
  VmaVulkanFunctions vma_func_info = {0};
  VmaAllocatorCreateInfo vma_allocator_info = {0};
  vma_allocator_info.flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT;
  vma_allocator_info.physicalDevice = Renderer.vulkan.physicalDevice;
  vma_allocator_info.device = Renderer.vulkan.device;
  vma_allocator_info.pVulkanFunctions = &vma_func_info;
  vma_allocator_info.instance = Renderer.vulkan.instance;
  vma_allocator_info.vulkanApiVersion = Renderer.vulkan.version;
  VLOG_Wait("Creating VMA allocator");
  vmaImportVulkanFunctionsFromVolk(&vma_allocator_info, &vma_func_info);
  if (vmaCreateAllocator(&vma_allocator_info, &Renderer.allocator) !=
      VK_SUCCESS)
    VLOG_Error("Failed to create VMA allocator");
  VLOG_Ok("VMA allocator created");

  // APP_VulkanSwapchainCreate
  VM2_Copy(Renderer.swapchain.size, Renderer.window.size);
  Renderer.swapchain.requireRecreate = false;
  VkSurfaceCapabilitiesKHR surface_capabilities = {0};
  VLOG_Wait("Getting surface capabilities");
  VkResultCheck(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
      Renderer.vulkan.physicalDevice, Renderer.vulkan.surface,
      &surface_capabilities));
  uint32_t present_mode_count = 0;
  VkResultCheck(vkGetPhysicalDeviceSurfacePresentModesKHR(
      Renderer.vulkan.physicalDevice, Renderer.vulkan.surface,
      &present_mode_count, NULL));
  VkPresentModeKHR *present_modes =
      malloc(sizeof(VkPresentModeKHR) * present_mode_count);
  VkResultCheck(vkGetPhysicalDeviceSurfacePresentModesKHR(
      Renderer.vulkan.physicalDevice, Renderer.vulkan.surface,
      &present_mode_count, present_modes));
  bool present_mode_needed_found = false;
  VkPresentModeKHR present_mode_needed =
      APP_VSYNC_MODE ? VK_PRESENT_MODE_FIFO_KHR : VK_PRESENT_MODE_IMMEDIATE_KHR;
  for (uint32_t i = 0; i < present_mode_count; i++) {
    if (present_modes[i] == present_mode_needed) {
      present_mode_needed_found = true;
      break;
    }
  }
  VLOG_Ok("Surface capabilities ready");
  if (!present_mode_needed_found)
    VLOG_Error("Needed present mode not supported");
  uint32_t requested_image_count =
      SDL_max(2, surface_capabilities.minImageCount);
  if (surface_capabilities.maxImageCount > 0) {
    requested_image_count =
        SDL_min(requested_image_count, surface_capabilities.maxImageCount);
  }
  VkSwapchainCreateInfoKHR swapchain_info = {0};
  swapchain_info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
  swapchain_info.surface = Renderer.vulkan.surface;
  swapchain_info.minImageCount = requested_image_count;
  swapchain_info.imageFormat = Renderer.swapchain.format;
  swapchain_info.imageColorSpace = VK_COLORSPACE_SRGB_NONLINEAR_KHR;
  swapchain_info.imageExtent =
      (VkExtent2D){.width = Renderer.swapchain.size[0],
                   .height = Renderer.swapchain.size[1]};
  swapchain_info.imageArrayLayers = 1;
  swapchain_info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
  swapchain_info.preTransform = surface_capabilities.currentTransform;
  swapchain_info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  swapchain_info.presentMode = present_mode_needed;
  VLOG_Wait("Creating swapchain");
  VkResultCheck(vkCreateSwapchainKHR(Renderer.vulkan.device, &swapchain_info,
                                     NULL, &Renderer.swapchain.vkSwapchain));
  VLOG_Ok("Swapchain created");
  VLOG_Wait("Loading swapchain images");
  u32 image_count = 0;
  vkGetSwapchainImagesKHR(Renderer.vulkan.device,
                          Renderer.swapchain.vkSwapchain, &image_count, NULL);
  VST_ListPreallocateAndEnlarge(Renderer.swapchain.imageList, image_count);
  vkGetSwapchainImagesKHR(Renderer.vulkan.device,
                          Renderer.swapchain.vkSwapchain, &image_count,
                          Renderer.swapchain.imageList);
  VLOG_Ok("Swapchain images loaded");
  VLOG_Wait("Creating swapchain imageviews");
  VST_ListPreallocateAndEnlarge(Renderer.swapchain.imageViewList, image_count);
  for (uint32_t i = 0; i < image_count; i++) {
    VkImageViewCreateInfo image_view_info = {0};
    image_view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    image_view_info.image = Renderer.swapchain.imageList[i];
    image_view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    image_view_info.format = Renderer.swapchain.format;
    image_view_info.subresourceRange =
        (VkImageSubresourceRange){.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                                  .baseMipLevel = 0,
                                  .levelCount = 1,
                                  .baseArrayLayer = 0,
                                  .layerCount = 1};
    VkResultCheck(vkCreateImageView(Renderer.vulkan.device, &image_view_info,
                                    NULL,
                                    &Renderer.swapchain.imageViewList[i]));
  }
  VLOG_Ok("Swapchain imageviews created");
  VLOG_Wait("Creating swapchain semaphores");
  VST_ListPreallocateAndEnlarge(Renderer.swapchain.semaphoreList, image_count);
  for (uint32_t i = 0; i < image_count; i++) {
    VkSemaphoreCreateInfo semaphore_info = {0};
    semaphore_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    VkResultCheck(vkCreateSemaphore(Renderer.vulkan.device, &semaphore_info,
                                    NULL,
                                    &Renderer.swapchain.semaphoreList[i]));
  }
  VLOG_Ok("Swapchain semaphores created");
  VLOG_Wait("Creating depth buffer");
  VkImageCreateInfo depth_create_info = {0};
  depth_create_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
  depth_create_info.imageType = VK_IMAGE_TYPE_2D;
  depth_create_info.format = Renderer.depth.format;
  depth_create_info.extent = (VkExtent3D){.width = Renderer.swapchain.size[0],
                                          .height = Renderer.swapchain.size[1],
                                          .depth = 1};
  depth_create_info.mipLevels = 1;
  depth_create_info.arrayLayers = 1;
  depth_create_info.samples = VK_SAMPLE_COUNT_1_BIT;
  depth_create_info.tiling = VK_IMAGE_TILING_OPTIMAL;
  depth_create_info.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
  depth_create_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  VmaAllocationCreateInfo alloc_info = {
      .flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT,
      .usage = VMA_MEMORY_USAGE_AUTO};
  VkResultCheck(vmaCreateImage(Renderer.allocator, &depth_create_info,
                               &alloc_info, &Renderer.depth.image,
                               &Renderer.depth.imageAllocation, NULL));
  VLOG_Ok("Depth buffer created");
  VLOG_Wait("Creating depth buffer image view");
  VkImageViewCreateInfo depth_image_view_info = {0};
  depth_image_view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
  depth_image_view_info.image = Renderer.depth.image;
  depth_image_view_info.format = Renderer.depth.format;
  depth_image_view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
  depth_image_view_info.subresourceRange =
      (VkImageSubresourceRange){.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT,
                                .levelCount = 1,
                                .layerCount = 1};
  VkResultCheck(vkCreateImageView(Renderer.vulkan.device,
                                  &depth_image_view_info, NULL,
                                  &Renderer.depth.imageView));
  VLOG_Ok("Depth buffer image view created");

  // APP_VulkanShadersCreate
  APP_VulkanShaderModuleCreate("shader.glsl", shaderc_vertex_shader, "main",
                               &Renderer.vulkan.pipeline.shader.vertex);
  APP_VulkanShaderModuleCreate("shader.glsl", shaderc_fragment_shader, "main",
                               &Renderer.vulkan.pipeline.shader.fragment);

  // APP_VulkanUniformBuffersCreate
  APP_VulkanUniformBuffersCreate(&Renderer.vulkan.pipeline.uniform);

  // APP_VulkanVerticesinitialize
  struct ModelDescription descriptions[] = {
      (struct ModelDescription){.path = VST_StringViewFromStr("models/Ship.obj"),
                                .name = VST_StringViewFromStr("Ship")},
      (struct ModelDescription){.path = VST_StringViewFromStr("models/box.obj"),
                                .name = VST_StringViewFromStr("box")},
  };
  APP_VulkanModelLoad(descriptions, ARRLEN(descriptions));
  uint32_t dimension = 1;
  VST_ListPreallocateAndEnlarge(Renderer.vulkan.modelData.instanceBuffer.instanceList,
                      dimension * dimension);
  float position[3];
  float rotation[3];
  uint32_t instance = 0;
  for (uint32_t i = 0; i < dimension; i++) {
    for (uint32_t j = 0; j < dimension; j++) {
      float *matrix =
          Renderer.vulkan.modelData.instanceBuffer.instanceList[instance]
              .modelMatrix;
      VM3_Set(position, i, 0, j);
      VM3_Set(rotation, 2 * i * V_PI / dimension, 0, 2 * j * V_PI / dimension);
      float scale = 0.2;
      VM44_Copy(matrix, (float[])VM44_IDENTITY);
      VM44_Scale(matrix, (float[]){scale, scale, scale});
      VM44_Rotate(matrix, rotation);
      VM44_Translate(matrix, position);
      VM44_Transpose(matrix);
      instance++;
    }
  }

  // APP_VulkanBDAsCreate
  struct ModelData *model_data = &Renderer.vulkan.modelData;
  APP_VulkanBDACreate(sizeof(struct VMESH_Vertex) *
                          VST_ListLength(model_data->vertexBuffer.vertexList),
                      &model_data->vertexBuffer.vkBuffer,
                      &model_data->vertexBuffer.allocation,
                      &model_data->vertexBuffer.allocationInfo,
                      &Renderer.vulkan.pipeline.pushConstants.vertexAddress);

  APP_VulkanBDACreate(
      sizeof(u32) * VST_ListLength(model_data->indexBuffer.indexList),
      &model_data->indexBuffer.vkBuffer, &model_data->indexBuffer.allocation,
      &model_data->indexBuffer.allocationInfo,
      &Renderer.vulkan.pipeline.pushConstants.indexAddress);
  
  APP_VulkanBDACreate(
      sizeof(struct InstanceData) *
          VST_ListLength(model_data->instanceBuffer.instanceList),
      &model_data->instanceBuffer.vkBuffer,
      &model_data->instanceBuffer.allocation,
      &model_data->instanceBuffer.allocationInfo,
      &Renderer.vulkan.pipeline.pushConstants.instanceAddress);

  // APP_VulkanBDAsUpdate
  APP_VulkanBDAsUpdate();

  // APP_VulkanDescriptorSetLayoutCreate
  VLOG_Wait("Creating descriptor set layout");
  VkDescriptorSetLayoutBinding ubo_layout_binding = {0};
  ubo_layout_binding.binding = 0;
  ubo_layout_binding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
  ubo_layout_binding.descriptorCount = 1;
  ubo_layout_binding.stageFlags = VK_SHADER_STAGE_ALL_GRAPHICS;
  // Connecting it to a descriptor set layout
  VkDescriptorSetLayoutCreateInfo descriptor_layout_info = {0};
  descriptor_layout_info.sType =
      VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
  descriptor_layout_info.bindingCount = 1;
  descriptor_layout_info.pBindings = &ubo_layout_binding;
  VkResultCheck(vkCreateDescriptorSetLayout(
      Renderer.vulkan.device, &descriptor_layout_info, NULL,
      &Renderer.vulkan.pipeline.uniform.descriptorLayout));
  VLOG_Ok("Descriptor set layout created");

  // APP_VulkanDescriptorPoolCreate
  VLOG_Wait("Creating descriptor set pools");
  VkDescriptorPoolSize pool_size = {0};
  pool_size.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
  pool_size.descriptorCount = APP_MAX_FRAMES_IN_FLIGHT;
  VkDescriptorPoolCreateInfo pool_info = {0};
  pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
  pool_info.pPoolSizes = &pool_size;
  pool_info.poolSizeCount = 1;
  pool_info.maxSets = APP_MAX_FRAMES_IN_FLIGHT;
  VkResultCheck(
      vkCreateDescriptorPool(Renderer.vulkan.device, &pool_info, NULL,
                             &Renderer.vulkan.pipeline.uniform.descriptorPool));
  VLOG_Ok("Descriptor set pool created");


  // APP_VulkanDescriptorSetsCreate
  VLOG_Wait("Creating descriptor sets");
  VkDescriptorSetLayout descriptor_set_layouts[APP_MAX_FRAMES_IN_FLIGHT];
  for (uint32_t i = 0; i < APP_MAX_FRAMES_IN_FLIGHT; i++) {
    descriptor_set_layouts[i] =
        Renderer.vulkan.pipeline.uniform.descriptorLayout;
  }
  VkDescriptorSetAllocateInfo descriptor_set_alloc_info = {0};
  descriptor_set_alloc_info.sType =
      VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
  descriptor_set_alloc_info.descriptorPool =
      Renderer.vulkan.pipeline.uniform.descriptorPool;
  descriptor_set_alloc_info.descriptorSetCount = ARRLEN(descriptor_set_layouts);
  descriptor_set_alloc_info.pSetLayouts = descriptor_set_layouts;
  // allocate enough size
  VkResultCheck(vkAllocateDescriptorSets(
      Renderer.vulkan.device, &descriptor_set_alloc_info,
      Renderer.vulkan.pipeline.uniform.descriptorSets));
  VLOG_Ok("Descriptor sets created");
  VLOG_Wait("Updating descriptor sets");
  for (uint32_t i = 0;
       i < ARRLEN(Renderer.vulkan.pipeline.uniform.descriptorSets); i++) {
    VkDescriptorBufferInfo buffer_info = {0};
    buffer_info.buffer = Renderer.vulkan.pipeline.uniform.buffers.vkBuffers[i];
    buffer_info.offset = 0;
    buffer_info.range = sizeof(Renderer.vulkan.pipeline.uniform.bufferObject);
    VkWriteDescriptorSet desc_write = {0};
    desc_write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    desc_write.dstSet = Renderer.vulkan.pipeline.uniform.descriptorSets[i];
    desc_write.dstBinding = 0;
    desc_write.dstArrayElement = 0;
    desc_write.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    desc_write.descriptorCount = 1;
    desc_write.pBufferInfo = &buffer_info;
    desc_write.pImageInfo = NULL;
    desc_write.pTexelBufferView = NULL;
    vkUpdateDescriptorSets(Renderer.vulkan.device, 1, &desc_write, 0, NULL);
  }
  VLOG_Ok("Descriptor sets updated");

  //APP_VulkanSyncResourcesCreate
  // Timeline semaphore needed for sync between cpu and gpu
  VkSemaphoreTypeCreateInfo semaphore_type_info = {0};
  semaphore_type_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO;
  semaphore_type_info.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
  semaphore_type_info.initialValue = APP_MAX_FRAMES_IN_FLIGHT;
  VkSemaphoreCreateInfo semaphore_info = {0};
  semaphore_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
  semaphore_info.pNext = &semaphore_type_info;
  VLOG_Wait("Creating timeline semaphore");
  VkResultCheck(vkCreateSemaphore(Renderer.vulkan.device, &semaphore_info, NULL,
                                  &Renderer.vulkan.timelineSemaphore));
  VLOG_Ok("Timeline semaphore created");
  VLOG_Wait("Creating frame semaphores");
  for (uint32_t i = 0; i < APP_MAX_FRAMES_IN_FLIGHT; i++) {
    VkSemaphoreCreateInfo semaphore_info = {0};
    semaphore_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    VkResultCheck(vkCreateSemaphore(
        Renderer.vulkan.device, &semaphore_info, NULL,
        &Renderer.vulkan.framesInFlight[i].imageAcquiredSemaphore));
  }
  VLOG_Ok("Frame semaphores created");

  //APP_VulkanCommandBuffersCreate
  VLOG_Wait("Creating frames in flight command buffers");
  for (uint32_t i = 0; i < APP_MAX_FRAMES_IN_FLIGHT; i++) {
    VkCommandPoolCreateInfo pool_info = {0};
    pool_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    pool_info.queueFamilyIndex = Renderer.graphicsQueueFamilyId;
    VkResultCheck(
        vkCreateCommandPool(Renderer.vulkan.device, &pool_info, NULL,
                            &Renderer.vulkan.framesInFlight[i].commandPool));

    VkCommandBufferAllocateInfo command_alloc_info = {0};
    command_alloc_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    command_alloc_info.commandPool =
        Renderer.vulkan.framesInFlight[i].commandPool;
    command_alloc_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    command_alloc_info.commandBufferCount = 1;

    VkResultCheck(vkAllocateCommandBuffers(
        Renderer.vulkan.device, &command_alloc_info,
        &Renderer.vulkan.framesInFlight[i].commandBuffer));
  }
  VLOG_Ok("Frames in flight command buffer created");


  APP_VulkanBDAsUpdate();
  
}

void APP_VulkanBufferCreate(VkDeviceSize size, VkBufferUsageFlags usage,
                            VkMemoryPropertyFlags properties,
                            VmaMemoryUsage memory_usage,
                            VmaAllocationCreateFlags memory_flags,
                            VkBuffer *out_buffer, VmaAllocation *out_allocation,
                            VmaAllocationInfo *out_alloc_info) {

  VkBufferCreateInfo buffer_info = {0};
  buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
  buffer_info.size = size;
  buffer_info.usage = usage;
  buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

  VmaAllocationCreateInfo alloc_info = {0};
  alloc_info.usage = memory_usage;
  alloc_info.flags = memory_flags;

  VkResultCheck(vmaCreateBuffer(Renderer.allocator, &buffer_info, &alloc_info,
                                out_buffer, out_allocation, out_alloc_info));
}

void APP_VulkanUniformBuffersCreate(struct Uniform *uniform) {
  VLOG_Wait("Creating uniform buffers");
  VkDeviceSize buffer_size = sizeof(uniform->bufferObject);
  uniform->buffers.vkBuffers =
      malloc(sizeof(*uniform->buffers.vkBuffers) * APP_MAX_FRAMES_IN_FLIGHT);
  uniform->buffers.allocation =
      malloc(sizeof(*uniform->buffers.allocation) * APP_MAX_FRAMES_IN_FLIGHT);
  uniform->buffers.allocationInfo = malloc(
      sizeof(*uniform->buffers.allocationInfo) * APP_MAX_FRAMES_IN_FLIGHT);

  for (size_t i = 0; i < APP_MAX_FRAMES_IN_FLIGHT; i++) {
    APP_VulkanBufferCreate(
        buffer_size, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
            VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        VMA_MEMORY_USAGE_CPU_TO_GPU, // needed for uniforms
        VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
            VMA_ALLOCATION_CREATE_MAPPED_BIT, // needed for persistent mapping
        &uniform->buffers.vkBuffers[i], &uniform->buffers.allocation[i],
        &uniform->buffers.allocationInfo[i]);
  }

  VLOG_Ok("Uniform buffers created");
}

bool APP_VulkanShaderModuleCreate(const char *file_name,
                                  shaderc_shader_kind kind,
                                  const char *entry_point,
                                  VkShaderModule *shader_module) {
  *shader_module = NULL;
  VST_String file_path_string = VST_StringFromStr(APP_SHADER_PATH);
  VST_StringAppendStr(file_path_string, file_name);
  VST_StringPrint(file_path_string);
  struct VST_StringView file_path = VST_StringViewFromString(file_path_string);

  VFS_Node shader_file = VFS_NodeFromPath(file_path);
  VST_String src_string = VFS_NodeStringGet(shader_file);

  struct VST_StringView src = VST_StringViewFromString(src_string);

  if (!src.size) {
    VLOG_Error("Couldn't load file " VST_SVF, VST_Svf(file_path));
    return true;
  }

  VLOG_Wait("Compiling shader %.*s", (int)file_path.size, file_path.ptr);
  shaderc_compiler_t compiler = shaderc_compiler_initialize();
  shaderc_compile_options_t options = shaderc_compile_options_initialize();
  shaderc_compile_options_set_target_env(options, shaderc_target_env_vulkan,
                                         shaderc_env_version_vulkan_1_4);
  shaderc_compile_options_set_target_spirv(options, shaderc_spirv_version_1_6);
  shaderc_compile_options_set_optimization_level(
      options, shaderc_optimization_level_performance);
  char *macro_name = NULL;
  char *macro_value;
  if (kind == shaderc_vertex_shader) {
    macro_name = "VS";
    macro_value = "void vertex(); void main(){vertex();}";
  } else if (kind == shaderc_fragment_shader) {
    macro_name = "FS";
    macro_value = "void fragment(); void main(){fragment();}";
  }

  if (macro_name) {
    shaderc_compile_options_add_macro_definition(
        options, macro_name, strlen(macro_name), macro_value,
        strlen(macro_value));
  }

  shaderc_compilation_result_t result = shaderc_compile_into_spv(
      compiler, src.ptr, src.size, kind, file_name, entry_point, options);

  if (shaderc_result_get_compilation_status(result) !=
      shaderc_compilation_status_success) {
    VLOG_Error("Shader compilation Error: %s",
               shaderc_result_get_error_message(result));
    return true;
  }
  VLOG_Ok("Shader compiled");
  VLOG_Wait("Creating shader module");

  const size_t shader_size = shaderc_result_get_length(result);

  VkShaderModuleCreateInfo module_create_info = {0};
  module_create_info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
  module_create_info.codeSize = shader_size;
  module_create_info.pCode = (uint32_t *)shaderc_result_get_bytes(result);

  VkResultCheck(vkCreateShaderModule(Renderer.vulkan.device,
                                     &module_create_info, NULL, shader_module));

  VLOG_Ok("Shader module created");
  return false;
}

void VEC_Finalize() { volkFinalize(); }

bool APP_VulkanModelLoad(struct ModelDescription *descriptions,
                         uint32_t count) {
  // load all meshes
  Mesh meshes[count];
  memset(meshes, 0, sizeof(meshes));
  u32 vertex_count_total = 0;
  u32 index_count_total = 0;
  for (u32 i = 0; i < count; i++) {
    VLOG_Wait("Preparing mesh data for \"%.*s\"",
              (int)descriptions[i].name.size, descriptions[i].name.ptr);
    VFS_Node file = VFS_NodeFromPath(descriptions[i].path);

    //    VMESH_FileLoad(descriptions[i].path, &source, &source_size);
    meshes[i] = VMESH_MeshFromObjNode(file, NULL);

    for (u32 j = 0; j < VST_ListLength(meshes[i].indexList); j++) {
      meshes[i].indexList[j] += vertex_count_total;
    }

    vertex_count_total += VST_ListLength(meshes[i].vertexList);
    index_count_total += VST_ListLength(meshes[i].indexList);
    VLOG_Wait("Mesh for \"%.*s\" ready, %zu vertices and %zu indices",
              (int)descriptions[i].name.size, descriptions[i].name.ptr,
              VST_ListLength(meshes[i].vertexList),
              VST_ListLength(meshes[i].indexList));
    VFS_NodesDestroy(file);
  }

  VST_ListPreallocateAndEnlarge(Renderer.vulkan.modelData.modelList, count);
  // Preallocate all vertices and indices
  VST_ListPreallocateAndEnlarge(
      Renderer.vulkan.modelData.vertexBuffer.vertexList, vertex_count_total);
  VST_ListPreallocateAndEnlarge(Renderer.vulkan.modelData.indexBuffer.indexList,
                                index_count_total);

  u32 vertex_offset = 0;
  u32 index_offset = 0;
  for (uint32_t i = 0; i < count; i++) {
    struct VMESH_Vertex *renderer_vertices =
        Renderer.vulkan.modelData.vertexBuffer.vertexList;
    u32 *renderer_indices = Renderer.vulkan.modelData.indexBuffer.indexList;

    struct Model *model = &Renderer.vulkan.modelData.modelList[i];

    Mesh *mesh = &meshes[i];
    model->name = VST_StringFromStringView(descriptions[i].name);

    usize vertex_count = VST_ListLength(mesh->vertexList);
    usize index_count = VST_ListLength(mesh->indexList);

    memcpy(&renderer_vertices[vertex_offset], mesh->vertexList,
           sizeof(*renderer_vertices) * vertex_count);
    memcpy(&renderer_indices[index_offset], mesh->indexList,
           sizeof(*renderer_indices) * index_count);

    model->vertexCount = vertex_count;
    model->indexCount = index_count;

    model->vertexOffset = vertex_offset;
    model->indexOffset = index_offset;

    VLOG_Info("Model:\n"
              "model->name         = %s\n"
              "model->vertexCount  = %u\n"
              "model->indexCount   = %u\n"
              "model->vertexOffset = %u\n"
              "model->vertexOffset = %u",
              VST_StringPtrGet(model->name), model->vertexCount,
              model->indexCount, model->vertexOffset, model->indexOffset);

    vertex_offset += vertex_count;
    index_offset += index_count;
  }

  for (uint32_t i = 0; i < count; i++) {
    VST_ListFree(meshes[i].vertexList);
    VST_ListFree(meshes[i].indexList);
  }

  return false;
}

bool APP_VulkanBDACreate(u32 size, VkBuffer *buffer, VmaAllocation *allocation,
                         VmaAllocationInfo *allocation_info,
                         VkDeviceAddress *address) {  
  VLOG_Wait("Creating BDA");
  // create Vertex Buffer via BDA
  VkBufferCreateInfo buffer_info = {0};
  buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
  buffer_info.size = size;
  buffer_info.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
                      VK_BUFFER_USAGE_TRANSFER_DST_BIT |
                      VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;

  VmaAllocationCreateInfo alloc_info = {0};
  alloc_info.usage = VMA_MEMORY_USAGE_AUTO;
  alloc_info.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
                     VMA_ALLOCATION_CREATE_MAPPED_BIT;

  VkResultCheck(vmaCreateBuffer(Renderer.allocator, &buffer_info, &alloc_info,
                                buffer, allocation, allocation_info));

  VkBufferDeviceAddressInfo bda_info = {0};
  bda_info.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
  bda_info.buffer = *buffer;
  *address = vkGetBufferDeviceAddress(Renderer.vulkan.device, &bda_info);
  if (!*address) {
    VLOG_Error("NULL BDA");
    return true;
  };

  VLOG_Ok("BDA created");
  return false;
}

void APP_VulkanBDAsUpdate() {
  memcpy(Renderer.vulkan.modelData.vertexBuffer.allocationInfo.pMappedData,
         Renderer.vulkan.modelData.vertexBuffer.vertexList,
         sizeof(Vertex) *
             VST_ListLength(Renderer.vulkan.modelData.vertexBuffer.vertexList));
  memcpy(Renderer.vulkan.modelData.indexBuffer.allocationInfo.pMappedData,
         Renderer.vulkan.modelData.indexBuffer.indexList,
         sizeof(u32) *
             VST_ListLength(Renderer.vulkan.modelData.indexBuffer.indexList));

  memcpy(Renderer.vulkan.modelData.instanceBuffer.allocationInfo.pMappedData,
         Renderer.vulkan.modelData.instanceBuffer.instanceList,
         sizeof(struct InstanceData) *
             VST_ListLength(
                 Renderer.vulkan.modelData.instanceBuffer.instanceList));
}

#endif
#endif
