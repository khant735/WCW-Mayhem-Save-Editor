#pragma once
#include <d3d11.h>
#include <dxgi.h>
#include "p3o_gpu_hlsl.hpp"
namespace mayhem {
class D3D11P3OPreview {
 HWND window;ComPtr<ID3D11Device> device;ComPtr<ID3D11DeviceContext> context;ComPtr<IDXGISwapChain> swap;
 ComPtr<ID3D11RenderTargetView> back,modelRT;ComPtr<ID3D11DepthStencilView> depth;ComPtr<ID3D11ShaderResourceView> modelSRV;
 ComPtr<ID3D11VertexShader> modelVS,displayVS;ComPtr<ID3D11PixelShader> modelPS,displayPS;ComPtr<ID3D11InputLayout> layout;
 ComPtr<ID3D11RasterizerState> raster;ComPtr<ID3D11DepthStencilState> depthOn,depthOff;ComPtr<ID3D11Buffer> constant;
 std::string name;unsigned width=0,height=0;
 ComPtr<ID3D11Buffer> buffer(const void* data,UINT bytes,UINT bind,UINT stride=0){
  D3D11_BUFFER_DESC d{};d.ByteWidth=bytes;d.Usage=D3D11_USAGE_DEFAULT;d.BindFlags=bind;
  if(stride){d.MiscFlags=D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;d.StructureByteStride=stride;}
  D3D11_SUBRESOURCE_DATA init{};init.pSysMem=data;ComPtr<ID3D11Buffer> b;dxCheck(device->CreateBuffer(&d,data?&init:nullptr,&b),"Create D3D11 buffer");return b;
 }
 ComPtr<ID3D11ShaderResourceView> srv(ID3D11Buffer* b,UINT count){
  D3D11_SHADER_RESOURCE_VIEW_DESC d{};d.Format=DXGI_FORMAT_UNKNOWN;d.ViewDimension=D3D11_SRV_DIMENSION_BUFFER;d.Buffer.NumElements=count;
  ComPtr<ID3D11ShaderResourceView> s;dxCheck(device->CreateShaderResourceView(b,&d,&s),"Create D3D11 buffer view");return s;
 }
 void resize(unsigned w,unsigned h){
  if(back&&w==width&&h==height)return;
  context->OMSetRenderTargets(0,nullptr,nullptr);back.Reset();context->Flush();
  dxCheck(swap->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,0),"Resize D3D11 swapchain");
  ComPtr<ID3D11Texture2D> tex;dxCheck(swap->GetBuffer(0,IID_PPV_ARGS(&tex)),"Get D3D11 back buffer");
  dxCheck(device->CreateRenderTargetView(tex.Get(),nullptr,&back),"Create D3D11 back view");width=w;height=h;
 }
 void viewport(unsigned w,unsigned h){D3D11_VIEWPORT v{0,0,float(w),float(h),0,1};context->RSSetViewports(1,&v);}
public:
 explicit D3D11P3OPreview(HWND hwnd):window(hwnd){
  DXGI_SWAP_CHAIN_DESC sc{};sc.BufferDesc.Width=1;sc.BufferDesc.Height=1;sc.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;sc.SampleDesc.Count=1;sc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sc.BufferCount=2;sc.OutputWindow=hwnd;sc.Windowed=TRUE;sc.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
  D3D_FEATURE_LEVEL level=D3D_FEATURE_LEVEL_11_0,actual{};
  dxCheck(D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,&level,1,D3D11_SDK_VERSION,&sc,&swap,&device,&actual,&context),"Create D3D11 hardware device");
  ComPtr<IDXGIDevice> dx;ComPtr<IDXGIAdapter> adapter;dxCheck(device.As(&dx),"Get DXGI device");dxCheck(dx->GetAdapter(&adapter),"Get DXGI adapter");name=dxAdapterName(adapter.Get());
  ComPtr<IDXGIFactory> factory;if(SUCCEEDED(adapter->GetParent(IID_PPV_ARGS(&factory))))factory->MakeWindowAssociation(hwnd,DXGI_MWA_NO_ALT_ENTER);
  auto vs=compileP3OHlsl("modelVS","vs_5_0"),ps=compileP3OHlsl("modelPS","ps_5_0");
  auto dv=compileP3OHlsl("displayVS","vs_5_0"),dp=compileP3OHlsl("displayPS","ps_5_0");
  dxCheck(device->CreateVertexShader(vs->GetBufferPointer(),vs->GetBufferSize(),nullptr,&modelVS),"D3D11 model VS");
  dxCheck(device->CreatePixelShader(ps->GetBufferPointer(),ps->GetBufferSize(),nullptr,&modelPS),"D3D11 model PS");
  dxCheck(device->CreateVertexShader(dv->GetBufferPointer(),dv->GetBufferSize(),nullptr,&displayVS),"D3D11 display VS");
  dxCheck(device->CreatePixelShader(dp->GetBufferPointer(),dp->GetBufferSize(),nullptr,&displayPS),"D3D11 display PS");
  const D3D11_INPUT_ELEMENT_DESC attrs[]={{"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},{"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},{"TEXCOORD",1,DXGI_FORMAT_R32_FLOAT,0,20,D3D11_INPUT_PER_VERTEX_DATA,0},{"TEXCOORD",2,DXGI_FORMAT_R32_UINT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0},{"TEXCOORD",3,DXGI_FORMAT_R32_FLOAT,0,28,D3D11_INPUT_PER_VERTEX_DATA,0}};
  dxCheck(device->CreateInputLayout(attrs,5,vs->GetBufferPointer(),vs->GetBufferSize(),&layout),"D3D11 vertex layout");
  D3D11_RASTERIZER_DESC rs{};rs.FillMode=D3D11_FILL_SOLID;rs.CullMode=D3D11_CULL_NONE;rs.DepthClipEnable=TRUE;dxCheck(device->CreateRasterizerState(&rs,&raster),"D3D11 rasterizer");
  D3D11_DEPTH_STENCIL_DESC ds{};ds.DepthEnable=TRUE;ds.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ALL;ds.DepthFunc=D3D11_COMPARISON_LESS;ds.StencilReadMask=ds.StencilWriteMask=0xff;ds.FrontFace={D3D11_STENCIL_OP_KEEP,D3D11_STENCIL_OP_KEEP,D3D11_STENCIL_OP_KEEP,D3D11_COMPARISON_ALWAYS};ds.BackFace=ds.FrontFace;dxCheck(device->CreateDepthStencilState(&ds,&depthOn),"D3D11 depth state");ds.DepthEnable=FALSE;ds.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;dxCheck(device->CreateDepthStencilState(&ds,&depthOff),"D3D11 no depth");
  D3D11_TEXTURE2D_DESC t{};t.Width=t.Height=512;t.MipLevels=t.ArraySize=1;t.Format=DXGI_FORMAT_R8G8B8A8_UNORM;t.SampleDesc.Count=1;t.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
  ComPtr<ID3D11Texture2D> tex;dxCheck(device->CreateTexture2D(&t,nullptr,&tex),"D3D11 model target");dxCheck(device->CreateRenderTargetView(tex.Get(),nullptr,&modelRT),"D3D11 model RTV");dxCheck(device->CreateShaderResourceView(tex.Get(),nullptr,&modelSRV),"D3D11 model SRV");
  t.Format=DXGI_FORMAT_D32_FLOAT;t.BindFlags=D3D11_BIND_DEPTH_STENCIL;tex.Reset();dxCheck(device->CreateTexture2D(&t,nullptr,&tex),"D3D11 depth image");dxCheck(device->CreateDepthStencilView(tex.Get(),nullptr,&depth),"D3D11 depth view");
  constant=buffer(nullptr,16,D3D11_BIND_CONSTANT_BUFFER);
 }
 ~D3D11P3OPreview(){if(context){context->ClearState();context->Flush();}}
 std::string deviceName()const{return name;}
 void draw(const GpuP3OScene& g,unsigned display,unsigned w,unsigned h){
  resize(w,h);context->RSSetState(raster.Get());ID3D11ShaderResourceView* nulls[3]{};context->PSSetShaderResources(0,3,nulls);
  auto vb=buffer(g.vertices.empty()?nullptr:g.vertices.data(),UINT(std::max<size_t>(g.vertices.size(),1)*sizeof(GpuP3OVertex)),D3D11_BIND_VERTEX_BUFFER);
  auto mb=buffer(g.materials.data(),UINT(g.materials.size()*sizeof(GpuP3OMaterial)),D3D11_BIND_SHADER_RESOURCE,sizeof(GpuP3OMaterial));
  auto tb=buffer(g.texels.data(),UINT(g.texels.size()*4),D3D11_BIND_SHADER_RESOURCE,4);
  auto ms=srv(mb.Get(),UINT(g.materials.size())),ts=srv(tb.Get(),UINT(g.texels.size()));
  ID3D11RenderTargetView* rt=modelRT.Get();context->OMSetRenderTargets(1,&rt,depth.Get());float clear[]={24.f/255,24.f/255,24.f/255,1};context->ClearRenderTargetView(rt,clear);context->ClearDepthStencilView(depth.Get(),D3D11_CLEAR_DEPTH,1,0);viewport(512,512);
  context->OMSetDepthStencilState(g.lines?depthOff.Get():depthOn.Get(),0);context->IASetInputLayout(layout.Get());UINT stride=sizeof(GpuP3OVertex),offset=0;ID3D11Buffer* v=vb.Get();context->IASetVertexBuffers(0,1,&v,&stride,&offset);
  context->IASetPrimitiveTopology(g.lines?D3D11_PRIMITIVE_TOPOLOGY_LINELIST:D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);context->VSSetShader(modelVS.Get(),nullptr,0);context->PSSetShader(modelPS.Get(),nullptr,0);
  ID3D11ShaderResourceView* views[]={ms.Get(),ts.Get()};context->PSSetShaderResources(0,2,views);
  ID3D11Buffer* c=constant.Get();context->PSSetConstantBuffers(0,1,&c);context->UpdateSubresource(c,0,nullptr,&g.options,0,0);context->Draw(UINT(g.vertices.size()),0);
  rt=back.Get();context->OMSetRenderTargets(1,&rt,nullptr);viewport(w,h);context->ClearRenderTargetView(rt,clear);context->OMSetDepthStencilState(depthOff.Get(),0);context->IASetInputLayout(nullptr);context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
  context->VSSetShader(displayVS.Get(),nullptr,0);context->PSSetShader(displayPS.Get(),nullptr,0);ID3D11ShaderResourceView* src=modelSRV.Get();context->PSSetShaderResources(2,1,&src);GpuP3OOptions opts{display,0,0,0};context->UpdateSubresource(c,0,nullptr,&opts,0,0);context->Draw(3,0);context->PSSetShaderResources(0,3,nulls);
  dxCheck(swap->Present(1,0),"Present D3D11 preview");
 }
};
}
