#pragma once
#include <d3d12.h>
#include <dxgi1_4.h>
#include "p3o_gpu_hlsl.hpp"
namespace mayhem {
class D3D12P3OPreview {
 ComPtr<ID3D12Device> device;ComPtr<ID3D12CommandQueue> queue;ComPtr<IDXGISwapChain3> swap;
 ComPtr<ID3D12CommandAllocator> allocator;ComPtr<ID3D12GraphicsCommandList> commands;ComPtr<ID3D12Fence> fence;
 ComPtr<ID3D12DescriptorHeap> rtvHeap,dsvHeap,srvHeap;ComPtr<ID3D12RootSignature> root;
 ComPtr<ID3D12PipelineState> filled,lines,present;
 ComPtr<ID3D12Resource> back[2],colour,depth,verts,materials,texels;
 HANDLE event{};UINT64 signal=0;UINT rtvStep=0,srvStep=0,width=0,height=0;std::string name;
 static D3D12_HEAP_PROPERTIES heap(D3D12_HEAP_TYPE t){D3D12_HEAP_PROPERTIES p{};p.Type=t;p.CreationNodeMask=p.VisibleNodeMask=1;return p;}
 D3D12_CPU_DESCRIPTOR_HANDLE rtv(UINT i){auto h=rtvHeap->GetCPUDescriptorHandleForHeapStart();h.ptr+=SIZE_T(i)*rtvStep;return h;}
 D3D12_CPU_DESCRIPTOR_HANDLE srv(UINT i){auto h=srvHeap->GetCPUDescriptorHandleForHeapStart();h.ptr+=SIZE_T(i)*srvStep;return h;}
 void wait(){
  const auto v=++signal;dxCheck(queue->Signal(fence.Get(),v),"Signal D3D12 fence");
  if(fence->GetCompletedValue()<v){dxCheck(fence->SetEventOnCompletion(v,event),"Set D3D12 fence event");if(WaitForSingleObject(event,10000)!=WAIT_OBJECT_0)throw std::runtime_error("D3D12 GPU wait timed out");}
  dxCheck(device->GetDeviceRemovedReason(),"D3D12 device status");
 }
 ComPtr<ID3D12DescriptorHeap> descriptors(D3D12_DESCRIPTOR_HEAP_TYPE type,UINT n,bool visible=false){
  D3D12_DESCRIPTOR_HEAP_DESC d{};d.Type=type;d.NumDescriptors=n;d.Flags=visible?D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE:D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
  ComPtr<ID3D12DescriptorHeap> out;dxCheck(device->CreateDescriptorHeap(&d,IID_PPV_ARGS(&out)),"Create D3D12 descriptor heap");return out;
 }
 ComPtr<ID3D12Resource> image(DXGI_FORMAT format,D3D12_RESOURCE_FLAGS flags,D3D12_RESOURCE_STATES state,const D3D12_CLEAR_VALUE& clear){
  auto hp=heap(D3D12_HEAP_TYPE_DEFAULT);D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;d.Width=d.Height=512;d.DepthOrArraySize=d.MipLevels=1;d.Format=format;d.SampleDesc.Count=1;d.Layout=D3D12_TEXTURE_LAYOUT_UNKNOWN;d.Flags=flags;
  ComPtr<ID3D12Resource> out;dxCheck(device->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&d,state,&clear,IID_PPV_ARGS(&out)),"Create D3D12 image");return out;
 }
 ComPtr<ID3D12Resource> upload(const void* data,size_t bytes){
  auto hp=heap(D3D12_HEAP_TYPE_UPLOAD);D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;d.Width=std::max<size_t>(bytes,4);d.Height=1;d.DepthOrArraySize=d.MipLevels=1;d.SampleDesc.Count=1;d.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
  ComPtr<ID3D12Resource> out;dxCheck(device->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&d,D3D12_RESOURCE_STATE_GENERIC_READ,nullptr,IID_PPV_ARGS(&out)),"Create D3D12 upload buffer");
  if(bytes){void* ptr{};D3D12_RANGE read{0,0};dxCheck(out->Map(0,&read,&ptr),"Map D3D12 upload buffer");std::memcpy(ptr,data,bytes);D3D12_RANGE written{0,bytes};out->Unmap(0,&written);}return out;
 }
 void bufferSRV(ID3D12Resource* b,UINT i,UINT count,UINT stride){
  D3D12_SHADER_RESOURCE_VIEW_DESC s{};s.Format=DXGI_FORMAT_UNKNOWN;s.ViewDimension=D3D12_SRV_DIMENSION_BUFFER;s.Shader4ComponentMapping=D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;s.Buffer.NumElements=count;s.Buffer.StructureByteStride=stride;device->CreateShaderResourceView(b,&s,srv(i));
 }
 void transition(ID3D12Resource* r,D3D12_RESOURCE_STATES from,D3D12_RESOURCE_STATES to){
  D3D12_RESOURCE_BARRIER b{};b.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;b.Transition={r,D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,from,to};commands->ResourceBarrier(1,&b);
 }
 void getBack(){for(UINT i=0;i<2;i++){dxCheck(swap->GetBuffer(i,IID_PPV_ARGS(&back[i])),"Get D3D12 backbuffer");device->CreateRenderTargetView(back[i].Get(),nullptr,rtv(i));}}
 void resize(UINT w,UINT h){if(w==width&&h==height)return;wait();for(auto& b:back)b.Reset();dxCheck(swap->ResizeBuffers(2,w,h,DXGI_FORMAT_R8G8B8A8_UNORM,0),"Resize D3D12 swapchain");getBack();width=w;height=h;}
 void viewport(UINT w,UINT h){D3D12_VIEWPORT v{0,0,float(w),float(h),0,1};D3D12_RECT r{0,0,LONG(w),LONG(h)};commands->RSSetViewports(1,&v);commands->RSSetScissorRects(1,&r);}
 ComPtr<ID3D12PipelineState> pipeline(ID3DBlob* vs,ID3DBlob* ps,bool isDisplay,bool isLine){
  const D3D12_INPUT_ELEMENT_DESC attrs[]={{"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0},{"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,12,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0},{"TEXCOORD",1,DXGI_FORMAT_R32_FLOAT,0,20,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0},{"TEXCOORD",2,DXGI_FORMAT_R32_UINT,0,24,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0},{"TEXCOORD",3,DXGI_FORMAT_R32_FLOAT,0,28,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0}};
  D3D12_GRAPHICS_PIPELINE_STATE_DESC d{};d.pRootSignature=root.Get();d.VS={vs->GetBufferPointer(),vs->GetBufferSize()};d.PS={ps->GetBufferPointer(),ps->GetBufferSize()};
  if(!isDisplay)d.InputLayout={attrs,5};d.SampleMask=UINT_MAX;d.RasterizerState.FillMode=D3D12_FILL_MODE_SOLID;d.RasterizerState.CullMode=D3D12_CULL_MODE_NONE;d.RasterizerState.DepthClipEnable=TRUE;
  auto& b=d.BlendState.RenderTarget[0];b.SrcBlend=D3D12_BLEND_ONE;b.DestBlend=D3D12_BLEND_ZERO;b.BlendOp=D3D12_BLEND_OP_ADD;b.SrcBlendAlpha=D3D12_BLEND_ONE;b.DestBlendAlpha=D3D12_BLEND_ZERO;b.BlendOpAlpha=D3D12_BLEND_OP_ADD;b.LogicOp=D3D12_LOGIC_OP_NOOP;b.RenderTargetWriteMask=D3D12_COLOR_WRITE_ENABLE_ALL;
  auto& ds=d.DepthStencilState;ds.DepthEnable=!isDisplay&&!isLine;ds.DepthWriteMask=ds.DepthEnable?D3D12_DEPTH_WRITE_MASK_ALL:D3D12_DEPTH_WRITE_MASK_ZERO;ds.DepthFunc=D3D12_COMPARISON_FUNC_LESS;ds.StencilReadMask=ds.StencilWriteMask=0xff;ds.FrontFace={D3D12_STENCIL_OP_KEEP,D3D12_STENCIL_OP_KEEP,D3D12_STENCIL_OP_KEEP,D3D12_COMPARISON_FUNC_ALWAYS};ds.BackFace=ds.FrontFace;
  d.PrimitiveTopologyType=isLine?D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE:D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;d.NumRenderTargets=1;d.RTVFormats[0]=DXGI_FORMAT_R8G8B8A8_UNORM;d.DSVFormat=isDisplay?DXGI_FORMAT_UNKNOWN:DXGI_FORMAT_D32_FLOAT;d.SampleDesc.Count=1;
  ComPtr<ID3D12PipelineState> out;dxCheck(device->CreateGraphicsPipelineState(&d,IID_PPV_ARGS(&out)),"Create D3D12 graphics pipeline");return out;
 }
 void init(HWND hwnd){
  ComPtr<IDXGIFactory4> factory;dxCheck(CreateDXGIFactory1(IID_PPV_ARGS(&factory)),"Create D3D12 DXGI factory");
  ComPtr<IDXGIAdapter1> adapter;
  for(UINT i=0;;++i){auto hr=factory->EnumAdapters1(i,&adapter);if(hr==DXGI_ERROR_NOT_FOUND)break;dxCheck(hr,"Enumerate D3D12 adapters");DXGI_ADAPTER_DESC1 a{};if(SUCCEEDED(adapter->GetDesc1(&a))&&!(a.Flags&DXGI_ADAPTER_FLAG_SOFTWARE)&&SUCCEEDED(D3D12CreateDevice(adapter.Get(),D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(&device))))break;adapter.Reset();}
  if(!device)throw std::runtime_error("No Direct3D 12 hardware device");name=dxAdapterName(adapter.Get());
  D3D12_COMMAND_QUEUE_DESC q{};q.Type=D3D12_COMMAND_LIST_TYPE_DIRECT;dxCheck(device->CreateCommandQueue(&q,IID_PPV_ARGS(&queue)),"Create D3D12 graphics queue");
  DXGI_SWAP_CHAIN_DESC1 sc{};sc.Width=sc.Height=1;sc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;sc.SampleDesc.Count=1;sc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sc.BufferCount=2;sc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;
  ComPtr<IDXGISwapChain1> temp;dxCheck(factory->CreateSwapChainForHwnd(queue.Get(),hwnd,&sc,nullptr,nullptr,&temp),"Create D3D12 swapchain");dxCheck(temp.As(&swap),"Get D3D12 swapchain");factory->MakeWindowAssociation(hwnd,DXGI_MWA_NO_ALT_ENTER);
  dxCheck(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,IID_PPV_ARGS(&allocator)),"Create D3D12 allocator");dxCheck(device->CreateCommandList(0,D3D12_COMMAND_LIST_TYPE_DIRECT,allocator.Get(),nullptr,IID_PPV_ARGS(&commands)),"Create D3D12 command list");dxCheck(commands->Close(),"Close initial D3D12 command list");dxCheck(device->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&fence)),"Create D3D12 fence");event=CreateEventW(nullptr,FALSE,FALSE,nullptr);if(!event)throw std::runtime_error("Create D3D12 fence event");
  rtvHeap=descriptors(D3D12_DESCRIPTOR_HEAP_TYPE_RTV,3);dsvHeap=descriptors(D3D12_DESCRIPTOR_HEAP_TYPE_DSV,1);srvHeap=descriptors(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV,3,true);rtvStep=device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);srvStep=device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);getBack();width=height=1;
  D3D12_CLEAR_VALUE cv{};cv.Format=DXGI_FORMAT_R8G8B8A8_UNORM;cv.Color[0]=cv.Color[1]=cv.Color[2]=24.f/255;cv.Color[3]=1;colour=image(cv.Format,D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,cv);device->CreateRenderTargetView(colour.Get(),nullptr,rtv(2));
  cv={};cv.Format=DXGI_FORMAT_D32_FLOAT;cv.DepthStencil.Depth=1;depth=image(cv.Format,D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL,D3D12_RESOURCE_STATE_DEPTH_WRITE,cv);device->CreateDepthStencilView(depth.Get(),nullptr,dsvHeap->GetCPUDescriptorHandleForHeapStart());
  D3D12_SHADER_RESOURCE_VIEW_DESC sr{};sr.Format=DXGI_FORMAT_R8G8B8A8_UNORM;sr.ViewDimension=D3D12_SRV_DIMENSION_TEXTURE2D;sr.Shader4ComponentMapping=D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;sr.Texture2D.MipLevels=1;device->CreateShaderResourceView(colour.Get(),&sr,srv(2));
  D3D12_DESCRIPTOR_RANGE range{D3D12_DESCRIPTOR_RANGE_TYPE_SRV,3,0,0,0};D3D12_ROOT_PARAMETER params[2]{};params[0].ParameterType=D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;params[0].DescriptorTable={1,&range};params[0].ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;params[1].ParameterType=D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;params[1].Constants={0,0,4};params[1].ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
  D3D12_ROOT_SIGNATURE_DESC rd{};rd.NumParameters=2;rd.pParameters=params;rd.Flags=D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
  ComPtr<ID3DBlob> code,err;dxCheck(D3D12SerializeRootSignature(&rd,D3D_ROOT_SIGNATURE_VERSION_1,&code,&err),"Serialize D3D12 root signature");dxCheck(device->CreateRootSignature(0,code->GetBufferPointer(),code->GetBufferSize(),IID_PPV_ARGS(&root)),"Create D3D12 root signature");
  auto vs=compileP3OHlsl("modelVS","vs_5_0"),ps=compileP3OHlsl("modelPS","ps_5_0"),dv=compileP3OHlsl("displayVS","vs_5_0"),dp=compileP3OHlsl("displayPS","ps_5_0");
  filled=pipeline(vs.Get(),ps.Get(),false,false);lines=pipeline(vs.Get(),ps.Get(),false,true);present=pipeline(dv.Get(),dp.Get(),true,false);
 }
public:
 explicit D3D12P3OPreview(HWND h){try{init(h);}catch(...){if(event)CloseHandle(event);throw;}}
 ~D3D12P3OPreview(){if(event){try{wait();}catch(...){}CloseHandle(event);}}
 std::string deviceName()const{return name;}
 void draw(const GpuP3OScene& g,unsigned display,UINT w,UINT h){
  resize(w,h);verts=upload(g.vertices.data(),g.vertices.size()*sizeof(GpuP3OVertex));materials=upload(g.materials.data(),g.materials.size()*sizeof(GpuP3OMaterial));texels=upload(g.texels.data(),g.texels.size()*4);
  bufferSRV(materials.Get(),0,UINT(g.materials.size()),sizeof(GpuP3OMaterial));bufferSRV(texels.Get(),1,UINT(g.texels.size()),4);
  dxCheck(allocator->Reset(),"Reset D3D12 allocator");dxCheck(commands->Reset(allocator.Get(),g.lines?lines.Get():filled.Get()),"Reset D3D12 command list");
  ID3D12DescriptorHeap* heaps[]={srvHeap.Get()};commands->SetDescriptorHeaps(1,heaps);commands->SetGraphicsRootSignature(root.Get());commands->SetGraphicsRootDescriptorTable(0,srvHeap->GetGPUDescriptorHandleForHeapStart());commands->SetGraphicsRoot32BitConstants(1,4,&g.options,0);
  transition(colour.Get(),D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,D3D12_RESOURCE_STATE_RENDER_TARGET);auto rt=rtv(2),ds=dsvHeap->GetCPUDescriptorHandleForHeapStart();commands->OMSetRenderTargets(1,&rt,FALSE,&ds);float clear[]={24.f/255,24.f/255,24.f/255,1};commands->ClearRenderTargetView(rt,clear,0,nullptr);commands->ClearDepthStencilView(ds,D3D12_CLEAR_FLAG_DEPTH,1,0,0,nullptr);viewport(512,512);
  commands->IASetPrimitiveTopology(g.lines?D3D_PRIMITIVE_TOPOLOGY_LINELIST:D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
  if(!g.vertices.empty()){D3D12_VERTEX_BUFFER_VIEW view{verts->GetGPUVirtualAddress(),UINT(g.vertices.size()*sizeof(GpuP3OVertex)),sizeof(GpuP3OVertex)};commands->IASetVertexBuffers(0,1,&view);commands->DrawInstanced(UINT(g.vertices.size()),1,0,0);}
  transition(colour.Get(),D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);UINT idx=swap->GetCurrentBackBufferIndex();transition(back[idx].Get(),D3D12_RESOURCE_STATE_PRESENT,D3D12_RESOURCE_STATE_RENDER_TARGET);rt=rtv(idx);commands->OMSetRenderTargets(1,&rt,FALSE,nullptr);viewport(w,h);commands->ClearRenderTargetView(rt,clear,0,nullptr);commands->SetPipelineState(present.Get());commands->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
  GpuP3OOptions opts{display,0,0,0};commands->SetGraphicsRoot32BitConstants(1,4,&opts,0);commands->DrawInstanced(3,1,0,0);transition(back[idx].Get(),D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_PRESENT);dxCheck(commands->Close(),"Close D3D12 draw");ID3D12CommandList* lists[]={commands.Get()};queue->ExecuteCommandLists(1,lists);dxCheck(swap->Present(1,0),"Present D3D12 preview");wait();
 }
};
}
