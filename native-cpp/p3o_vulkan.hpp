#pragma once
// Win32-only direct GPU presenter. No load-time dependency on vulkan-1.dll.
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <vulkan/vulkan.h>
#include "p3o_gpu_scene.hpp"
#include "mayhem_spirv.hpp"
#include <cstring>
#include <utility>

namespace mayhem {
#define MAYHEM_VK_INSTANCE(X) \
 X(DestroyInstance) X(EnumeratePhysicalDevices) X(GetPhysicalDeviceProperties) \
 X(GetPhysicalDeviceQueueFamilyProperties) X(GetPhysicalDeviceMemoryProperties) \
 X(GetPhysicalDeviceFormatProperties) X(GetPhysicalDeviceImageFormatProperties) X(GetPhysicalDeviceSurfacePresentModesKHR) X(EnumerateDeviceExtensionProperties) \
 X(CreateDevice) X(GetDeviceProcAddr) X(CreateWin32SurfaceKHR) X(DestroySurfaceKHR) \
 X(GetPhysicalDeviceSurfaceSupportKHR) X(GetPhysicalDeviceSurfaceCapabilitiesKHR) \
 X(GetPhysicalDeviceSurfaceFormatsKHR)
#define MAYHEM_VK_DEVICE(X) \
 X(DestroyDevice) X(GetDeviceQueue) X(DeviceWaitIdle) X(QueueWaitIdle) \
 X(CreateSwapchainKHR) X(DestroySwapchainKHR) X(GetSwapchainImagesKHR) X(AcquireNextImageKHR) X(QueuePresentKHR) \
 X(CreateImage) X(DestroyImage) X(GetImageMemoryRequirements) X(BindImageMemory) \
 X(CreateImageView) X(DestroyImageView) X(AllocateMemory) X(FreeMemory) \
 X(CreateBuffer) X(DestroyBuffer) X(GetBufferMemoryRequirements) X(BindBufferMemory) X(MapMemory) X(UnmapMemory) \
 X(CreateRenderPass) X(DestroyRenderPass) X(CreateFramebuffer) X(DestroyFramebuffer) \
 X(CreateDescriptorSetLayout) X(DestroyDescriptorSetLayout) X(CreatePipelineLayout) X(DestroyPipelineLayout) \
 X(CreateDescriptorPool) X(DestroyDescriptorPool) X(AllocateDescriptorSets) X(UpdateDescriptorSets) \
 X(CreateSampler) X(DestroySampler) X(CreateShaderModule) X(DestroyShaderModule) \
 X(CreateGraphicsPipelines) X(DestroyPipeline) X(CreateCommandPool) X(DestroyCommandPool) \
 X(AllocateCommandBuffers) X(ResetCommandBuffer) X(BeginCommandBuffer) X(EndCommandBuffer) \
 X(CmdBeginRenderPass) X(CmdEndRenderPass) X(CmdSetViewport) X(CmdSetScissor) \
 X(CmdBindPipeline) X(CmdBindDescriptorSets) X(CmdBindVertexBuffers) X(CmdPushConstants) X(CmdDraw) \
 X(CreateSemaphore) X(DestroySemaphore) X(QueueSubmit)
class VulkanP3OPreview {
 HMODULE loader{};
 PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr{};
 #define DECL(n) PFN_vk##n vk##n{};
 MAYHEM_VK_INSTANCE(DECL)
 MAYHEM_VK_DEVICE(DECL)
 #undef DECL
 VkInstance instance{};VkSurfaceKHR surface{};VkPhysicalDevice physical{};VkDevice device{};VkQueue queue{};
 uint32_t family{};VkPhysicalDeviceProperties props{};VkPhysicalDeviceMemoryProperties memProps{};
 VkFormat depthFormat=VK_FORMAT_UNDEFINED;
 struct ImageResource {VkImage image{};VkDeviceMemory memory{};VkImageView view{};};
 struct Buffer {VkBuffer buffer{};VkDeviceMemory memory{};VkDeviceSize capacity{};};
 ImageResource colour,msColour,depth;
 Buffer verts,materials,texels;
 VkRenderPass modelPass{},presentPass{};VkFramebuffer modelFB{};
 VkDescriptorSetLayout modelSetLayout{},presentSetLayout{};
 VkPipelineLayout modelLayout{},presentLayout{};
 VkDescriptorPool pool{};VkDescriptorSet modelSet{},presentSet{};
 VkSampler sampler{};VkPipeline filled{},wire{},presentPipeline{};
 VkSwapchainKHR swap{};VkExtent2D extent{},requestedExtent{};VkFormat swapFormat=VK_FORMAT_UNDEFINED;
 std::vector<VkImageView> swapViews;std::vector<VkFramebuffer> swapFBs;
 std::vector<VkSemaphore> rendered;
 VkSemaphore acquired{};VkCommandPool cmdPool{};VkCommandBuffer cmd{};
 VkExtent2D modelSize{};VkSampleCountFlagBits sampleCount=VK_SAMPLE_COUNT_1_BIT;bool syncRequested=true,syncActual=true;
 static void check(VkResult r,const char* operation){if(r!=VK_SUCCESS)throw std::runtime_error(std::string(operation)+" (Vulkan "+std::to_string(int(r))+")");}
 template<class T> static void require(T f,const char* name){if(!f)throw std::runtime_error(std::string("Vulkan function unavailable: ")+name);}
 uint32_t memoryType(uint32_t mask,VkMemoryPropertyFlags flags) {
  for(uint32_t i=0;i<memProps.memoryTypeCount;++i)if((mask&(1u<<i))&&(memProps.memoryTypes[i].propertyFlags&flags)==flags)return i;
  throw std::runtime_error("No compatible Vulkan memory type");
 }
 VkDeviceMemory alloc(VkMemoryRequirements req,VkMemoryPropertyFlags flags) {
  VkMemoryAllocateInfo a{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};a.allocationSize=req.size;a.memoryTypeIndex=memoryType(req.memoryTypeBits,flags);
  VkDeviceMemory out{};check(vkAllocateMemory(device,&a,nullptr,&out),"Allocate memory");return out;
 }
 VkImageView view(VkImage image,VkFormat format,VkImageAspectFlags aspect) {
  VkImageViewCreateInfo c{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};c.image=image;c.viewType=VK_IMAGE_VIEW_TYPE_2D;c.format=format;
  c.subresourceRange={aspect,0,1,0,1};VkImageView out{};check(vkCreateImageView(device,&c,nullptr,&out),"Create image view");return out;
 }
 void makeImage(ImageResource& r,VkFormat format,VkImageUsageFlags usage,VkImageAspectFlags aspect,VkSampleCountFlagBits samples=VK_SAMPLE_COUNT_1_BIT) {
  VkImageCreateInfo c{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};c.imageType=VK_IMAGE_TYPE_2D;c.format=format;c.extent={modelSize.width,modelSize.height,1};
  c.mipLevels=1;c.arrayLayers=1;c.samples=samples;c.tiling=VK_IMAGE_TILING_OPTIMAL;c.usage=usage;
  c.sharingMode=VK_SHARING_MODE_EXCLUSIVE;c.initialLayout=VK_IMAGE_LAYOUT_UNDEFINED;
  check(vkCreateImage(device,&c,nullptr,&r.image),"Create render image");VkMemoryRequirements req{};vkGetImageMemoryRequirements(device,r.image,&req);
  r.memory=alloc(req,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);check(vkBindImageMemory(device,r.image,r.memory,0),"Bind image memory");r.view=view(r.image,format,aspect);
 }
 void freeImage(ImageResource& r) noexcept {
  if(r.view)vkDestroyImageView(device,r.view,nullptr);if(r.image)vkDestroyImage(device,r.image,nullptr);if(r.memory)vkFreeMemory(device,r.memory,nullptr);r={};
 }
 void freeBuffer(Buffer& b) noexcept {
  if(b.buffer)vkDestroyBuffer(device,b.buffer,nullptr);if(b.memory)vkFreeMemory(device,b.memory,nullptr);b={};
 }
 void upload(Buffer& b,const void* data,VkDeviceSize bytes,VkBufferUsageFlags usage) {
  const VkDeviceSize needed=std::max<VkDeviceSize>(bytes,4);
  if(needed>b.capacity){
   freeBuffer(b);VkBufferCreateInfo c{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};c.size=needed;c.usage=usage;c.sharingMode=VK_SHARING_MODE_EXCLUSIVE;
   check(vkCreateBuffer(device,&c,nullptr,&b.buffer),"Create draw buffer");VkMemoryRequirements req{};vkGetBufferMemoryRequirements(device,b.buffer,&req);
   b.memory=alloc(req,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
   check(vkBindBufferMemory(device,b.buffer,b.memory,0),"Bind draw buffer");b.capacity=needed;
  }
  if(bytes){void* ptr{};check(vkMapMemory(device,b.memory,0,bytes,0,&ptr),"Map draw buffer");std::memcpy(ptr,data,size_t(bytes));vkUnmapMemory(device,b.memory);}
 }
 void init(HWND hwnd) {
  loader=LoadLibraryExW(L"vulkan-1.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
  if(!loader)throw std::runtime_error("Vulkan runtime is not installed");
  vkGetInstanceProcAddr=reinterpret_cast<PFN_vkGetInstanceProcAddr>(GetProcAddress(loader,"vkGetInstanceProcAddr"));
  require(vkGetInstanceProcAddr,"vkGetInstanceProcAddr");
  auto create=reinterpret_cast<PFN_vkCreateInstance>(vkGetInstanceProcAddr(nullptr,"vkCreateInstance"));require(create,"vkCreateInstance");
  const char* exts[]={VK_KHR_SURFACE_EXTENSION_NAME,VK_KHR_WIN32_SURFACE_EXTENSION_NAME};
  VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};app.pApplicationName="WCW Mayhem Asset Browser";app.apiVersion=VK_API_VERSION_1_0;
  VkInstanceCreateInfo ci{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};ci.pApplicationInfo=&app;ci.enabledExtensionCount=2;ci.ppEnabledExtensionNames=exts;
  check(create(&ci,nullptr,&instance),"Create Vulkan instance");
  #define LOAD(n) vk##n=reinterpret_cast<PFN_vk##n>(vkGetInstanceProcAddr(instance,"vk" #n));require(vk##n,"vk" #n);
  MAYHEM_VK_INSTANCE(LOAD)
  #undef LOAD
  VkWin32SurfaceCreateInfoKHR sc{VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR};sc.hinstance=GetModuleHandleW(nullptr);sc.hwnd=hwnd;
  check(vkCreateWin32SurfaceKHR(instance,&sc,nullptr,&surface),"Create Win32 surface");
  uint32_t count=0;check(vkEnumeratePhysicalDevices(instance,&count,nullptr),"Enumerate GPUs");std::vector<VkPhysicalDevice> devices(count);
  if(count)check(vkEnumeratePhysicalDevices(instance,&count,devices.data()),"Enumerate GPUs");
  int best=-1;
  for(auto p:devices){
   uint32_t ec=0;if(vkEnumerateDeviceExtensionProperties(p,nullptr,&ec,nullptr)!=VK_SUCCESS)continue;
   std::vector<VkExtensionProperties> es(ec);if(ec&&vkEnumerateDeviceExtensionProperties(p,nullptr,&ec,es.data())!=VK_SUCCESS)continue;
   if(std::none_of(es.begin(),es.end(),[](auto& e){return std::strcmp(e.extensionName,VK_KHR_SWAPCHAIN_EXTENSION_NAME)==0;}))continue;
   VkFormatProperties colourProps{};vkGetPhysicalDeviceFormatProperties(p,VK_FORMAT_R8G8B8A8_UNORM,&colourProps);
   auto required=VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT|VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT;
   if((colourProps.optimalTilingFeatures&required)!=required)continue;
   VkFormat df=VK_FORMAT_UNDEFINED;
   for(auto f:{VK_FORMAT_D32_SFLOAT,VK_FORMAT_D16_UNORM}){
    VkFormatProperties fp{};vkGetPhysicalDeviceFormatProperties(p,f,&fp);
    if(fp.optimalTilingFeatures&VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT){df=f;break;}
   }
   if(df==VK_FORMAT_UNDEFINED)continue;
   uint32_t fc=0;vkGetPhysicalDeviceQueueFamilyProperties(p,&fc,nullptr);std::vector<VkQueueFamilyProperties> fs(fc);vkGetPhysicalDeviceQueueFamilyProperties(p,&fc,fs.data());
   VkPhysicalDeviceProperties pp{};vkGetPhysicalDeviceProperties(p,&pp);
   for(uint32_t i=0;i<fc;++i){
    VkBool32 support=0;
    if(!fs[i].queueCount||!(fs[i].queueFlags&VK_QUEUE_GRAPHICS_BIT)||vkGetPhysicalDeviceSurfaceSupportKHR(p,i,surface,&support)!=VK_SUCCESS||!support)continue;
    int score=pp.deviceType==VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU?3:pp.deviceType==VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU?2:pp.deviceType==VK_PHYSICAL_DEVICE_TYPE_CPU?0:1;
    if(score>best){best=score;physical=p;family=i;props=pp;depthFormat=df;}
   }
  }
  if(!physical)throw std::runtime_error("No compatible Vulkan graphics/present device");
  vkGetPhysicalDeviceMemoryProperties(physical,&memProps);
  float priority=1;VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};q.queueFamilyIndex=family;q.queueCount=1;q.pQueuePriorities=&priority;
  const char* swapExt=VK_KHR_SWAPCHAIN_EXTENSION_NAME;VkDeviceCreateInfo dc{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
  dc.queueCreateInfoCount=1;dc.pQueueCreateInfos=&q;dc.enabledExtensionCount=1;dc.ppEnabledExtensionNames=&swapExt;
  check(vkCreateDevice(physical,&dc,nullptr,&device),"Create Vulkan device");
  #define LOAD(n) vk##n=reinterpret_cast<PFN_vk##n>(vkGetDeviceProcAddr(device,"vk" #n));require(vk##n,"vk" #n);
  MAYHEM_VK_DEVICE(LOAD)
  #undef LOAD
  vkGetDeviceQueue(device,family,0,&queue);
  VkCommandPoolCreateInfo cp{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};cp.queueFamilyIndex=family;cp.flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
  check(vkCreateCommandPool(device,&cp,nullptr,&cmdPool),"Create command pool");
  VkCommandBufferAllocateInfo ca{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};ca.commandPool=cmdPool;ca.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY;ca.commandBufferCount=1;
  check(vkAllocateCommandBuffers(device,&ca,&cmd),"Allocate command buffer");
  acquired=semaphore();
  makeLayouts();
 }
 VkSemaphore semaphore() {
  VkSemaphoreCreateInfo c{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};VkSemaphore s{};check(vkCreateSemaphore(device,&c,nullptr,&s),"Create semaphore");return s;
 }
 VkDescriptorSetLayout setLayout(const VkDescriptorSetLayoutBinding* bindings,uint32_t n) {
  VkDescriptorSetLayoutCreateInfo c{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};c.bindingCount=n;c.pBindings=bindings;
  VkDescriptorSetLayout s{};check(vkCreateDescriptorSetLayout(device,&c,nullptr,&s),"Create descriptor layout");return s;
 }
 VkPipelineLayout pipelineLayout(VkDescriptorSetLayout set,uint32_t bytes) {
  VkPushConstantRange range{VK_SHADER_STAGE_FRAGMENT_BIT,0,bytes};VkPipelineLayoutCreateInfo c{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
  c.setLayoutCount=1;c.pSetLayouts=&set;c.pushConstantRangeCount=1;c.pPushConstantRanges=&range;
  VkPipelineLayout p{};check(vkCreatePipelineLayout(device,&c,nullptr,&p),"Create pipeline layout");return p;
 }
 void makeLayouts(){
  VkDescriptorSetLayoutBinding b[]={{0,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr},{1,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr}};
  modelSetLayout=setLayout(b,2);
  VkDescriptorSetLayoutBinding p{0,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr};presentSetLayout=setLayout(&p,1);
  modelLayout=pipelineLayout(modelSetLayout,sizeof(GpuP3OOptions));presentLayout=pipelineLayout(presentSetLayout,sizeof(RenderDisplayOptions));
  VkDescriptorPoolSize sizes[]={{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,2},{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1}};
  VkDescriptorPoolCreateInfo pc{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};pc.maxSets=2;pc.poolSizeCount=2;pc.pPoolSizes=sizes;
  check(vkCreateDescriptorPool(device,&pc,nullptr,&pool),"Create descriptor pool");
  VkDescriptorSetLayout layouts[]={modelSetLayout,presentSetLayout};VkDescriptorSet sets[2]{};
  VkDescriptorSetAllocateInfo ac{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};ac.descriptorPool=pool;ac.descriptorSetCount=2;ac.pSetLayouts=layouts;
  check(vkAllocateDescriptorSets(device,&ac,sets),"Allocate descriptors");modelSet=sets[0];presentSet=sets[1];
  VkSamplerCreateInfo sm{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};sm.magFilter=sm.minFilter=VK_FILTER_NEAREST;sm.mipmapMode=VK_SAMPLER_MIPMAP_MODE_NEAREST;
  sm.addressModeU=sm.addressModeV=sm.addressModeW=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;sm.maxLod=0;
  check(vkCreateSampler(device,&sm,nullptr,&sampler),"Create display sampler");
 }
 void updateResolveDescriptor(){
  VkDescriptorImageInfo ii{sampler,colour.view,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
  VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};w.dstSet=presentSet;w.dstBinding=0;w.descriptorCount=1;w.descriptorType=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;w.pImageInfo=&ii;
  vkUpdateDescriptorSets(device,1,&w,0,nullptr);
 }
 VkFramebuffer framebuffer(VkRenderPass pass,const VkImageView* views,uint32_t n,VkExtent2D size) {
  VkFramebufferCreateInfo c{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};c.renderPass=pass;c.attachmentCount=n;c.pAttachments=views;c.width=size.width;c.height=size.height;c.layers=1;
  VkFramebuffer f{};check(vkCreateFramebuffer(device,&c,nullptr,&f),"Create framebuffer");return f;
 }
 void makeModelPass(){
  VkAttachmentDescription a[3]{};bool ms=sampleCount!=VK_SAMPLE_COUNT_1_BIT;
  a[0].format=VK_FORMAT_R8G8B8A8_UNORM;a[0].samples=sampleCount;a[0].loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR;a[0].storeOp=VK_ATTACHMENT_STORE_OP_STORE;
  a[0].stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;a[0].stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;a[0].initialLayout=VK_IMAGE_LAYOUT_UNDEFINED;a[0].finalLayout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  a[1]=a[0];a[1].format=depthFormat;a[1].storeOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;a[1].finalLayout=VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
  if(ms){a[2]=a[0];a[2].samples=VK_SAMPLE_COUNT_1_BIT;a[2].loadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;a[0].storeOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;a[0].finalLayout=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;}
  VkAttachmentReference cr{0,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL},dr{1,VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL},resolve{2,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
  VkSubpassDescription sub{};sub.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS;sub.colorAttachmentCount=1;sub.pColorAttachments=&cr;sub.pDepthStencilAttachment=&dr;if(ms)sub.pResolveAttachments=&resolve;
  VkSubpassDependency dep[2]{};
  dep[0]={VK_SUBPASS_EXTERNAL,0,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT|VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT|VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT|VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT|VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT, VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT|VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,0};
  dep[1]={0,VK_SUBPASS_EXTERNAL,VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,VK_ACCESS_SHADER_READ_BIT,0};
  VkRenderPassCreateInfo c{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};c.attachmentCount=ms?3:2;c.pAttachments=a;c.subpassCount=1;c.pSubpasses=&sub;c.dependencyCount=2;c.pDependencies=dep;
  check(vkCreateRenderPass(device,&c,nullptr,&modelPass),"Create model render pass");
  VkImageView views[]={ms?msColour.view:colour.view,depth.view,colour.view};modelFB=framebuffer(modelPass,views,ms?3:2,modelSize);
  filled=pipeline(false,false);wire=pipeline(false,true);
 }
 template<size_t N> VkShaderModule shader(const uint32_t (&words)[N]){
  VkShaderModuleCreateInfo c{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};c.codeSize=sizeof(words);c.pCode=words;
  VkShaderModule s{};check(vkCreateShaderModule(device,&c,nullptr,&s),"Create SPIR-V shader");return s;
 }
 VkPipeline pipeline(bool display,bool lines){
  VkShaderModule vs{},fs{};VkPipeline out{};
  try{
   vs=display?shader(spirv::preview_present_vert):shader(spirv::p3o_vert);
   fs=display?shader(spirv::preview_present_frag):shader(spirv::p3o_frag);
   VkPipelineShaderStageCreateInfo stages[2]{{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO},{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}};
   stages[0].stage=VK_SHADER_STAGE_VERTEX_BIT;stages[0].module=vs;stages[0].pName="main";
   stages[1].stage=VK_SHADER_STAGE_FRAGMENT_BIT;stages[1].module=fs;stages[1].pName="main";
   VkVertexInputBindingDescription binding{0,sizeof(GpuP3OVertex),VK_VERTEX_INPUT_RATE_VERTEX};
   VkVertexInputAttributeDescription attrs[]={{0,0,VK_FORMAT_R32G32B32_SFLOAT,0},{1,0,VK_FORMAT_R32G32_SFLOAT,12},{2,0,VK_FORMAT_R32_SFLOAT,20},{3,0,VK_FORMAT_R32_UINT,24},{4,0,VK_FORMAT_R32_SFLOAT,28}};
   VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
   if(!display){vi.vertexBindingDescriptionCount=1;vi.pVertexBindingDescriptions=&binding;vi.vertexAttributeDescriptionCount=5;vi.pVertexAttributeDescriptions=attrs;}
   VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};ia.topology=lines?VK_PRIMITIVE_TOPOLOGY_LINE_LIST:VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
   VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};vp.viewportCount=1;vp.scissorCount=1;
   VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};rs.polygonMode=VK_POLYGON_MODE_FILL;rs.cullMode=VK_CULL_MODE_NONE;rs.frontFace=VK_FRONT_FACE_COUNTER_CLOCKWISE;rs.lineWidth=1;
   VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};ms.rasterizationSamples=display?VK_SAMPLE_COUNT_1_BIT:sampleCount;
   VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};ds.depthTestEnable=ds.depthWriteEnable=!display&&!lines;ds.depthCompareOp=VK_COMPARE_OP_LESS;
   VkPipelineColorBlendAttachmentState ba{};ba.colorWriteMask=VK_COLOR_COMPONENT_R_BIT|VK_COLOR_COMPONENT_G_BIT|VK_COLOR_COMPONENT_B_BIT|VK_COLOR_COMPONENT_A_BIT;
   VkPipelineColorBlendStateCreateInfo bs{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};bs.attachmentCount=1;bs.pAttachments=&ba;
   VkDynamicState dynamic[]={VK_DYNAMIC_STATE_VIEWPORT,VK_DYNAMIC_STATE_SCISSOR};VkPipelineDynamicStateCreateInfo dy{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};dy.dynamicStateCount=2;dy.pDynamicStates=dynamic;
   VkGraphicsPipelineCreateInfo c{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};c.stageCount=2;c.pStages=stages;c.pVertexInputState=&vi;c.pInputAssemblyState=&ia;c.pViewportState=&vp;c.pRasterizationState=&rs;c.pMultisampleState=&ms;c.pDepthStencilState=&ds;c.pColorBlendState=&bs;c.pDynamicState=&dy;c.layout=display?presentLayout:modelLayout;c.renderPass=display?presentPass:modelPass;
   check(vkCreateGraphicsPipelines(device,VK_NULL_HANDLE,1,&c,nullptr,&out),"Create graphics pipeline");
  }catch(...){if(out)vkDestroyPipeline(device,out,nullptr);if(vs)vkDestroyShaderModule(device,vs,nullptr);if(fs)vkDestroyShaderModule(device,fs,nullptr);throw;}
  vkDestroyShaderModule(device,vs,nullptr);vkDestroyShaderModule(device,fs,nullptr);return out;
 }
 void dropModel()noexcept{
  if(filled)vkDestroyPipeline(device,filled,nullptr);filled={};if(wire)vkDestroyPipeline(device,wire,nullptr);wire={};
  if(modelFB)vkDestroyFramebuffer(device,modelFB,nullptr);modelFB={};if(modelPass)vkDestroyRenderPass(device,modelPass,nullptr);modelPass={};
  freeImage(colour);freeImage(msColour);freeImage(depth);modelSize={};
 }
 RenderPlan configure(RenderPlan p){
  VkImageFormatProperties c{},d{};
  check(vkGetPhysicalDeviceImageFormatProperties(physical,VK_FORMAT_R8G8B8A8_UNORM,VK_IMAGE_TYPE_2D,VK_IMAGE_TILING_OPTIMAL,VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,0,&c),"Query Vulkan colour target");
  check(vkGetPhysicalDeviceImageFormatProperties(physical,depthFormat,VK_IMAGE_TYPE_2D,VK_IMAGE_TILING_OPTIMAL,VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,0,&d),"Query Vulkan depth target");
  uint32_t mask=c.sampleCounts&d.sampleCounts&props.limits.framebufferColorSampleCounts&props.limits.framebufferDepthSampleCounts;
  uint64_t heap=0;for(uint32_t i=0;i<memProps.memoryHeapCount;++i)if(memProps.memoryHeaps[i].flags&VK_MEMORY_HEAP_DEVICE_LOCAL_BIT)heap=std::max<uint64_t>(heap,memProps.memoryHeaps[i].size);
  uint64_t budget=heap?std::min<uint64_t>(heap*3/4,6ull<<30):defaultGpuTargetBudget;
  p=constrainRender(p,{std::min({c.maxExtent.width,d.maxExtent.width,props.limits.maxImageDimension2D,props.limits.maxFramebufferWidth,props.limits.maxViewportDimensions[0]}),std::min({c.maxExtent.height,d.maxExtent.height,props.limits.maxImageDimension2D,props.limits.maxFramebufferHeight,props.limits.maxViewportDimensions[1]})},budget,mask|1u);
  if(modelSize.width==p.internal.w&&modelSize.height==p.internal.h&&sampleCount==p.samples)return p;
  check(vkDeviceWaitIdle(device),"Wait for Vulkan model resize");dropModel();
  modelSize={p.internal.w,p.internal.h};sampleCount=static_cast<VkSampleCountFlagBits>(p.samples);
  makeImage(colour,VK_FORMAT_R8G8B8A8_UNORM,VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_SAMPLED_BIT,VK_IMAGE_ASPECT_COLOR_BIT);
  if(p.samples>1)makeImage(msColour,VK_FORMAT_R8G8B8A8_UNORM,VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,VK_IMAGE_ASPECT_COLOR_BIT,sampleCount);
  makeImage(depth,depthFormat,VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,VK_IMAGE_ASPECT_DEPTH_BIT,sampleCount);
  updateResolveDescriptor();makeModelPass();return p;
 }
 void dropSwap() noexcept {
  if(presentPipeline)vkDestroyPipeline(device,presentPipeline,nullptr);presentPipeline={};
  for(auto f:swapFBs)if(f)vkDestroyFramebuffer(device,f,nullptr);swapFBs.clear();
  for(auto v:swapViews)if(v)vkDestroyImageView(device,v,nullptr);swapViews.clear();
  for(auto s:rendered)if(s)vkDestroySemaphore(device,s,nullptr);rendered.clear();
  if(presentPass)vkDestroyRenderPass(device,presentPass,nullptr);presentPass={};
  if(swap)vkDestroySwapchainKHR(device,swap,nullptr);swap={};extent={};requestedExtent={};
 }
 void makeSwap(uint32_t w,uint32_t h){
  check(vkDeviceWaitIdle(device),"Wait for swapchain resize");dropSwap();requestedExtent={w,h};
  VkSurfaceCapabilitiesKHR caps{};check(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical,surface,&caps),"Query surface capabilities");
  if(!(caps.supportedUsageFlags&VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT))throw std::runtime_error("Vulkan surface cannot render colour");
  extent=caps.currentExtent;
  if(extent.width==UINT32_MAX)extent={std::clamp(w,caps.minImageExtent.width,caps.maxImageExtent.width),std::clamp(h,caps.minImageExtent.height,caps.maxImageExtent.height)};
  if(!extent.width||!extent.height)throw std::runtime_error("Vulkan surface has zero extent");
  uint32_t n=0;check(vkGetPhysicalDeviceSurfaceFormatsKHR(physical,surface,&n,nullptr),"Query surface formats");
  std::vector<VkSurfaceFormatKHR> formats(n);if(n)check(vkGetPhysicalDeviceSurfaceFormatsKHR(physical,surface,&n,formats.data()),"Query surface formats");
  VkSurfaceFormatKHR sf{VK_FORMAT_UNDEFINED,VK_COLOR_SPACE_SRGB_NONLINEAR_KHR};
  for(auto f:formats)if(f.colorSpace==VK_COLOR_SPACE_SRGB_NONLINEAR_KHR&&(f.format==VK_FORMAT_B8G8R8A8_UNORM||f.format==VK_FORMAT_R8G8B8A8_UNORM||f.format==VK_FORMAT_UNDEFINED)){sf=f;if(sf.format==VK_FORMAT_UNDEFINED)sf.format=VK_FORMAT_B8G8R8A8_UNORM;break;}
  if(sf.format==VK_FORMAT_UNDEFINED)throw std::runtime_error("No Vulkan UNORM display format; using software to preserve colours");
  swapFormat=sf.format;
  VkCompositeAlphaFlagBitsKHR alpha=VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  for(auto a:{VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR,VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR})if(caps.supportedCompositeAlpha&a){alpha=a;break;}
  uint32_t num=caps.minImageCount+1;if(caps.maxImageCount)num=std::min(num,caps.maxImageCount);
  VkSwapchainCreateInfoKHR c{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};c.surface=surface;c.minImageCount=num;c.imageFormat=sf.format;c.imageColorSpace=sf.colorSpace;c.imageExtent=extent;c.imageArrayLayers=1;c.imageUsage=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;c.imageSharingMode=VK_SHARING_MODE_EXCLUSIVE;c.preTransform=caps.currentTransform;c.compositeAlpha=alpha;c.presentMode=VK_PRESENT_MODE_FIFO_KHR;c.clipped=VK_TRUE;
  if(!syncRequested){uint32_t count=0;check(vkGetPhysicalDeviceSurfacePresentModesKHR(physical,surface,&count,nullptr),"Query present modes");std::vector<VkPresentModeKHR> modes(count);if(count)check(vkGetPhysicalDeviceSurfacePresentModesKHR(physical,surface,&count,modes.data()),"Get present modes");if(std::find(modes.begin(),modes.end(),VK_PRESENT_MODE_IMMEDIATE_KHR)!=modes.end())c.presentMode=VK_PRESENT_MODE_IMMEDIATE_KHR;else if(std::find(modes.begin(),modes.end(),VK_PRESENT_MODE_MAILBOX_KHR)!=modes.end())c.presentMode=VK_PRESENT_MODE_MAILBOX_KHR;}
  syncActual=c.presentMode==VK_PRESENT_MODE_FIFO_KHR;
  check(vkCreateSwapchainKHR(device,&c,nullptr,&swap),"Create Vulkan swapchain");
  check(vkGetSwapchainImagesKHR(device,swap,&num,nullptr),"Get swapchain images");std::vector<VkImage> images(num);
  check(vkGetSwapchainImagesKHR(device,swap,&num,images.data()),"Get swapchain images");images.resize(num);
  VkAttachmentDescription a{};a.format=swapFormat;a.samples=VK_SAMPLE_COUNT_1_BIT;a.loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR;a.storeOp=VK_ATTACHMENT_STORE_OP_STORE;a.stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;a.stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;a.initialLayout=VK_IMAGE_LAYOUT_UNDEFINED;a.finalLayout=VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
  VkAttachmentReference ref{0,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};VkSubpassDescription sub{};sub.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS;sub.colorAttachmentCount=1;sub.pColorAttachments=&ref;
  VkSubpassDependency dep{VK_SUBPASS_EXTERNAL,0,VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,0,VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,0};
  VkRenderPassCreateInfo rp{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};rp.attachmentCount=1;rp.pAttachments=&a;rp.subpassCount=1;rp.pSubpasses=&sub;rp.dependencyCount=1;rp.pDependencies=&dep;
  check(vkCreateRenderPass(device,&rp,nullptr,&presentPass),"Create presentation render pass");presentPipeline=pipeline(true,false);
  swapViews.reserve(num);swapFBs.reserve(num);rendered.reserve(num);
  for(auto img:images){swapViews.push_back(view(img,swapFormat,VK_IMAGE_ASPECT_COLOR_BIT));swapFBs.push_back(framebuffer(presentPass,&swapViews.back(),1,extent));rendered.push_back(semaphore());}
 }
 void updateBuffers(const GpuP3OScene& g){
  auto mbytes=g.materials.size()*sizeof(GpuP3OMaterial),tbytes=g.texels.size()*sizeof(uint32_t);
  if(mbytes>props.limits.maxStorageBufferRange||tbytes>props.limits.maxStorageBufferRange)throw std::runtime_error("Model exceeds GPU storage buffer range");
  upload(verts,g.vertices.data(),g.vertices.size()*sizeof(GpuP3OVertex),VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
  upload(materials,g.materials.data(),mbytes,VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
  upload(texels,g.texels.data(),tbytes,VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
  VkDescriptorBufferInfo bi[]={{materials.buffer,0,mbytes},{texels.buffer,0,tbytes}};
  VkWriteDescriptorSet ws[2]{};
  for(uint32_t i=0;i<2;++i){ws[i].sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;ws[i].dstSet=modelSet;ws[i].dstBinding=i;ws[i].descriptorCount=1;ws[i].descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;ws[i].pBufferInfo=&bi[i];}
  vkUpdateDescriptorSets(device,2,ws,0,nullptr);
 }
 void beginPass(VkRenderPass pass,VkFramebuffer fb,VkExtent2D size,const VkClearValue* clear,uint32_t count){
  VkRenderPassBeginInfo bi{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};bi.renderPass=pass;bi.framebuffer=fb;bi.renderArea.extent=size;bi.clearValueCount=count;bi.pClearValues=clear;
  vkCmdBeginRenderPass(cmd,&bi,VK_SUBPASS_CONTENTS_INLINE);
  VkViewport vp{0,0,float(size.width),float(size.height),0,1};VkRect2D sc{{0,0},size};
  vkCmdSetViewport(cmd,0,1,&vp);vkCmdSetScissor(cmd,0,1,&sc);
 }
 void record(const GpuP3OScene& g,RenderDisplayOptions display,uint32_t index){
  check(vkResetCommandBuffer(cmd,0),"Reset draw command");VkCommandBufferBeginInfo cb{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};cb.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  check(vkBeginCommandBuffer(cmd,&cb),"Begin draw command");
  VkClearValue clear[2]{};for(int i=0;i<3;++i)clear[0].color.float32[i]=g.darkBackground?0.f:24.f/255;clear[0].color.float32[3]=1;clear[1].depthStencil={1,0};
  beginPass(modelPass,modelFB,modelSize,clear,2);
  if(!g.vertices.empty()){
   vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,g.lines?wire:filled);
   vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,modelLayout,0,1,&modelSet,0,nullptr);
   VkDeviceSize offset=0;vkCmdBindVertexBuffers(cmd,0,1,&verts.buffer,&offset);
   vkCmdPushConstants(cmd,modelLayout,VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(g.options),&g.options);vkCmdDraw(cmd,uint32_t(g.vertices.size()),1,0,0);
  }
  vkCmdEndRenderPass(cmd);
  beginPass(presentPass,swapFBs.at(index),extent,clear,1);
  vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,presentPipeline);
  vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,presentLayout,0,1,&presentSet,0,nullptr);
  vkCmdPushConstants(cmd,presentLayout,VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(display),&display);vkCmdDraw(cmd,3,1,0,0);
  vkCmdEndRenderPass(cmd);check(vkEndCommandBuffer(cmd),"End draw command");
 }
 void close() noexcept {
  if(device){
   if(vkDeviceWaitIdle)vkDeviceWaitIdle(device);
   // No resource creation occurs until dispatch loading has completed.
   if(vkDestroySwapchainKHR)dropSwap();
   dropModel();
   if(pool)vkDestroyDescriptorPool(device,pool,nullptr);if(sampler)vkDestroySampler(device,sampler,nullptr);
   if(modelLayout)vkDestroyPipelineLayout(device,modelLayout,nullptr);if(presentLayout)vkDestroyPipelineLayout(device,presentLayout,nullptr);
   if(modelSetLayout)vkDestroyDescriptorSetLayout(device,modelSetLayout,nullptr);if(presentSetLayout)vkDestroyDescriptorSetLayout(device,presentSetLayout,nullptr);
   freeBuffer(verts);freeBuffer(materials);freeBuffer(texels);
   if(acquired)vkDestroySemaphore(device,acquired,nullptr);if(cmdPool)vkDestroyCommandPool(device,cmdPool,nullptr);
   if(vkDestroyDevice)vkDestroyDevice(device,nullptr);
  }
  if(surface&&vkDestroySurfaceKHR)vkDestroySurfaceKHR(instance,surface,nullptr);
  if(instance&&vkDestroyInstance)vkDestroyInstance(instance,nullptr);if(loader)FreeLibrary(loader);
 }
public:
 explicit VulkanP3OPreview(HWND hwnd){try{init(hwnd);}catch(...){close();throw;}}
 ~VulkanP3OPreview(){close();}
 VulkanP3OPreview(const VulkanP3OPreview&)=delete;VulkanP3OPreview& operator=(const VulkanP3OPreview&)=delete;
 std::string deviceName()const{return props.deviceName;}
 bool vsyncEnabled()const{return syncActual;}
 RenderPlan draw(const GpuP3OScene& scene,uint32_t display,RenderPlan p,bool vsync){
  unsigned w=p.output.w,h=p.output.h;
  check(vkQueueWaitIdle(queue),"Wait for previous frame");p=configure(p);updateBuffers(scene);
  if(!swap||requestedExtent.width!=w||requestedExtent.height!=h||vsync!=syncRequested){syncRequested=vsync;makeSwap(w,h);}
  for(int attempt=0;attempt<2;++attempt){
   uint32_t idx=0;auto r=vkAcquireNextImageKHR(device,swap,1000000000ull,acquired,VK_NULL_HANDLE,&idx);
   if(r==VK_ERROR_OUT_OF_DATE_KHR){makeSwap(w,h);continue;}
   if(r!=VK_SUBOPTIMAL_KHR)check(r,"Acquire Vulkan image");
   record(scene,{display,uint32_t(p.fxaa),scene.bloom,0},idx);
   VkPipelineStageFlags wait=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
   VkSubmitInfo sub{VK_STRUCTURE_TYPE_SUBMIT_INFO};sub.waitSemaphoreCount=1;sub.pWaitSemaphores=&acquired;sub.pWaitDstStageMask=&wait;sub.commandBufferCount=1;sub.pCommandBuffers=&cmd;sub.signalSemaphoreCount=1;sub.pSignalSemaphores=&rendered[idx];
   check(vkQueueSubmit(queue,1,&sub,VK_NULL_HANDLE),"Submit Vulkan draw");
   VkPresentInfoKHR presentInfo{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};presentInfo.waitSemaphoreCount=1;presentInfo.pWaitSemaphores=&rendered[idx];presentInfo.swapchainCount=1;presentInfo.pSwapchains=&swap;presentInfo.pImageIndices=&idx;
   r=vkQueuePresentKHR(queue,&presentInfo);
   if(r==VK_ERROR_OUT_OF_DATE_KHR){makeSwap(w,h);continue;}
   if(r!=VK_SUBOPTIMAL_KHR)check(r,"Present Vulkan image");
   p.output={extent.width,extent.height};return p;
  }
  throw std::runtime_error("Vulkan swapchain could not settle after resize");
 }
};
#undef MAYHEM_VK_INSTANCE
#undef MAYHEM_VK_DEVICE
}
