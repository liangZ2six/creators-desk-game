#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wrl/client.h>
#include <stdexcept>
#include <cstdio>
#include <string>
#include "mesh.h"
#include "play.h"
#include "light.h"
#include <mmsystem.h>
using Microsoft::WRL::ComPtr;
inline void ok(HRESULT hr,const char* what){
    if(FAILED(hr)){char buf[144];snprintf(buf,sizeof buf,"%s (0x%08x)",what,unsigned(hr));throw std::runtime_error(buf);}
}
struct F4{V v;float w;};
struct FrameData{
    F4 eyeTime,x,y,z,light,lx,ly,lz,frame,mouse,events,details,steam;
};
struct GPU{
    ComPtr<ID3D11Device> dev;
    ComPtr<ID3D11DeviceContext> ctx;
    ComPtr<IDXGISwapChain> swap;
    ComPtr<ID3D11Buffer> solid,moving,cb;
    UINT nSolid=0,nMoving=0,capacity=0;
    ComPtr<ID3D11VertexShader> vs,depthVS,pass;
    ComPtr<ID3D11PixelShader> ps,post;
    ComPtr<ID3D11InputLayout> layout;
    ComPtr<ID3D11SamplerState> shadowFilter,linear;
    ComPtr<ID3D11RasterizerState> raster;
    ComPtr<ID3D11Texture2D> scene,screen,readable,depth,shadow;
    ComPtr<ID3D11RenderTargetView> hdr,finalImage;
    ComPtr<ID3D11DepthStencilView> depthView,shadowView;
    ComPtr<ID3D11ShaderResourceView> view,zview,atlas;
    ComPtr<ID2D1Factory> d2Factory;
    ComPtr<ID2D1RenderTarget> canvas;
    ComPtr<IDWriteFactory> fonts;
    UINT width=0,height=0,rw=0,rh=0;
    bool software=false;
    static constexpr UINT mapSize=2048;
    ComPtr<ID3DBlob> compile(const char* entry,const char* stage){
        ComPtr<ID3DBlob> b,errors;
        HRESULT hr=D3DCompile(lighting,strlen(lighting),"light",nullptr,nullptr,entry,stage,
            D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&b,&errors);
        if(FAILED(hr)&&errors)throw std::runtime_error((char*)errors->GetBufferPointer());
        ok(hr,"shader");return b;
    }
    void makeDepth(UINT w,UINT h,ID3D11Texture2D** tex,ID3D11DepthStencilView** dsv,ID3D11ShaderResourceView** srv){
        D3D11_TEXTURE2D_DESC td={};td.Width=w;td.Height=h;td.MipLevels=td.ArraySize=td.SampleDesc.Count=1;
        td.Format=DXGI_FORMAT_R32_TYPELESS;td.BindFlags=D3D11_BIND_DEPTH_STENCIL|D3D11_BIND_SHADER_RESOURCE;
        ok(dev->CreateTexture2D(&td,nullptr,tex),"depth");
        D3D11_DEPTH_STENCIL_VIEW_DESC d={};d.Format=DXGI_FORMAT_D32_FLOAT;d.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2D;
        ok(dev->CreateDepthStencilView(*tex,&d,dsv),"dsv");
        D3D11_SHADER_RESOURCE_VIEW_DESC r={};r.Format=DXGI_FORMAT_R32_FLOAT;r.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;
        r.Texture2D.MipLevels=1;ok(dev->CreateShaderResourceView(*tex,&r,srv),"z buffer");
    }
    void init(HWND window,UINT w,UINT h,const Mesh& fixed){
        DXGI_SWAP_CHAIN_DESC sc={};
        sc.BufferCount=2;sc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sc.OutputWindow=window;
        sc.BufferDesc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
        sc.Windowed=TRUE;sc.SampleDesc.Count=1;sc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;
        auto start=[&](D3D_DRIVER_TYPE kind){
            D3D_FEATURE_LEVEL level=D3D_FEATURE_LEVEL_11_0;
            return D3D11CreateDeviceAndSwapChain(nullptr,kind,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,&level,1,
                D3D11_SDK_VERSION,window?&sc:nullptr,window?swap.GetAddressOf():nullptr,&dev,nullptr,&ctx);
        };
        if(FAILED(start(D3D_DRIVER_TYPE_HARDWARE))){software=true;ok(start(D3D_DRIVER_TYPE_WARP),"D3D11");}
        if(window){
            ComPtr<IDXGIFactory> f;ok(swap->GetParent(IID_PPV_ARGS(&f)),"factory");
            f->MakeWindowAssociation(window,DXGI_MWA_NO_ALT_ENTER);
        }
        ok(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,d2Factory.GetAddressOf()),"Direct2D");
        ok(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),(IUnknown**)fonts.GetAddressOf()),"DirectWrite");
        auto vertex=[&](const char* name,ID3D11VertexShader** shader){
            auto b=compile(name,"vs_5_0");ok(dev->CreateVertexShader(b->GetBufferPointer(),b->GetBufferSize(),nullptr,shader),name);return b;
        };
        auto pixel=[&](const char* name,ID3D11PixelShader** shader){
            auto b=compile(name,"ps_5_0");ok(dev->CreatePixelShader(b->GetBufferPointer(),b->GetBufferSize(),nullptr,shader),name);
        };
        auto b=vertex("mainVS",&vs);vertex("depthVS",&depthVS);vertex("imageVS",&pass);
        pixel("mainPS",&ps);pixel("imagePS",&post);
        D3D11_INPUT_ELEMENT_DESC attribs[]={
            {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"COLOR",0,DXGI_FORMAT_R32_UINT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0}};
        ok(dev->CreateInputLayout(attribs,3,b->GetBufferPointer(),b->GetBufferSize(),&layout),"layout");
        D3D11_BUFFER_DESC bd={};bd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;bd.ByteWidth=sizeof(FrameData);
        ok(dev->CreateBuffer(&bd,nullptr,&cb),"cb");
        nSolid=UINT(fixed.v.size());bd.ByteWidth=nSolid*sizeof(Vertex);bd.BindFlags=D3D11_BIND_VERTEX_BUFFER;
        bd.Usage=D3D11_USAGE_IMMUTABLE;
        D3D11_SUBRESOURCE_DATA sd={fixed.v.data(),0,0};ok(dev->CreateBuffer(&bd,&sd,&solid),"scene vertices");
        D3D11_RASTERIZER_DESC rs={};rs.FillMode=D3D11_FILL_SOLID;rs.CullMode=D3D11_CULL_NONE;rs.DepthClipEnable=TRUE;
        ok(dev->CreateRasterizerState(&rs,&raster),"rasterizer");
        D3D11_SAMPLER_DESC sm={};sm.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sm.MaxLOD=D3D11_FLOAT32_MAX;sm.AddressU=sm.AddressV=sm.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
        ok(dev->CreateSamplerState(&sm,&linear),"sampler");
        sm.Filter=D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;sm.ComparisonFunc=D3D11_COMPARISON_LESS_EQUAL;
        ok(dev->CreateSamplerState(&sm,&shadowFilter),"PCF");
        makeDepth(mapSize,mapSize,&shadow,&shadowView,&atlas);
        resize(w,h);
    }
    void resize(UINT w,UINT h){
        if(width==w&&height==h)return;
        if(!w||!h)return;
        canvas.Reset();ctx->ClearState();width=w;height=h;
        if(swap)ok(swap->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,0),"window resize");
        D3D11_TEXTURE2D_DESC td={};td.Width=w;td.Height=h;td.ArraySize=td.SampleDesc.Count=1;
        td.Format=DXGI_FORMAT_R16G16B16A16_FLOAT;td.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
        td.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
        // 实时场景按像素预算超采样，界面仍以窗口分辨率绘制。
        float scale=software?1.f:std::clamp(sqrtf((swap?3500000.f:7000000.f)/(w*h)),1.f,2.f);
        rw=td.Width=UINT(w*scale);rh=td.Height=UINT(h*scale);
        ok(dev->CreateTexture2D(&td,nullptr,&scene),"scene");
        ok(dev->CreateRenderTargetView(scene.Get(),nullptr,&hdr),"hdr");
        ok(dev->CreateShaderResourceView(scene.Get(),nullptr,&view),"lookup");
        makeDepth(rw,rh,&depth,&depthView,&zview);
        td.Width=w;td.Height=h;
        td.Format=DXGI_FORMAT_B8G8R8A8_UNORM;td.MipLevels=1;td.MiscFlags=0;
        ok(dev->CreateTexture2D(&td,nullptr,&screen),"screen");
        ok(dev->CreateRenderTargetView(screen.Get(),nullptr,&finalImage),"image");
        ComPtr<IDXGISurface> target;ok(screen.As(&target),"DXGI");
        auto fmt=D2D1::PixelFormat(td.Format,D2D1_ALPHA_MODE_IGNORE);
        auto props=D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,fmt,96,96);
        ok(d2Factory->CreateDxgiSurfaceRenderTarget(target.Get(),&props,&canvas),"HUD");
        if(!swap){
            td.Usage=D3D11_USAGE_STAGING;td.BindFlags=0;td.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
            ok(dev->CreateTexture2D(&td,nullptr,&readable),"read");
        }
    }
    void upload(const Mesh& dynamic){
        nMoving=UINT(dynamic.v.size());
        if(!nMoving)return;
        if(nMoving>capacity){
            capacity=nMoving+60000;
            D3D11_BUFFER_DESC bd={};bd.ByteWidth=capacity*sizeof(Vertex);bd.BindFlags=D3D11_BIND_VERTEX_BUFFER;
            bd.Usage=D3D11_USAGE_DYNAMIC;bd.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
            ok(dev->CreateBuffer(&bd,nullptr,&moving),"actors");
        }
        D3D11_MAPPED_SUBRESOURCE m={};
        ok(ctx->Map(moving.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&m),"actors upload");
        memcpy(m.pData,dynamic.v.data(),nMoving*sizeof(Vertex));ctx->Unmap(moving.Get(),0);
    }
    void geometry(){
        UINT stride=sizeof(Vertex),offset=0;
        ctx->IASetVertexBuffers(0,1,solid.GetAddressOf(),&stride,&offset);
        ctx->Draw(nSolid,0);
        if(nMoving){
            ctx->IASetVertexBuffers(0,1,moving.GetAddressOf(),&stride,&offset);ctx->Draw(nMoving,0);
        }
    }
    void draw(const Play& g,const Mesh& dynamic){
        upload(dynamic);
        const auto& c=g.cam;const State&s=g.s;
        V lamp{-7.25f,4.38f,-3.25f},l=unit({-.79f,1.f,-.41f}),lx=perp(l),ly=cross(l,lx);
        V screenL=c.project(lamp);
        FrameData fd={{c.eye,s.t},{c.x,c.focal/c.aspect},{c.y,c.focal},{c.z,c.range},
            {lamp,s.sun},{lx,0},{ly,0},{l,0},{{1.f/width,1.f/height,1.f/c.aspect},float(rw)/width},
            {{s.pointer.x,s.pointer.z,s.cursor},g.ripple*1.86f},
            {{s.water,s.wind,s.ant},s.build},{screenL,0},{c.project({6.45f,2.39f,-3.92f}),0}};
        ctx->UpdateSubresource(cb.Get(),0,nullptr,&fd,0,0);
        ctx->VSSetConstantBuffers(0,1,cb.GetAddressOf());ctx->PSSetConstantBuffers(0,1,cb.GetAddressOf());
        ctx->RSSetState(raster.Get());ctx->IASetInputLayout(layout.Get());
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        D3D11_VIEWPORT vp={0,0,float(mapSize),float(mapSize),0,1};ctx->RSSetViewports(1,&vp);
        ctx->OMSetRenderTargets(0,nullptr,shadowView.Get());
        ctx->ClearDepthStencilView(shadowView.Get(),D3D11_CLEAR_DEPTH,1,0);
        ctx->VSSetShader(depthVS.Get(),nullptr,0);ctx->PSSetShader(nullptr,nullptr,0);geometry();
        vp.Width=float(rw);vp.Height=float(rh);ctx->RSSetViewports(1,&vp);
        float bg[]={.065f,.064f,.079f,1};
        ctx->ClearDepthStencilView(depthView.Get(),D3D11_CLEAR_DEPTH,1,0);ctx->ClearRenderTargetView(hdr.Get(),bg);
        ctx->OMSetRenderTargets(1,hdr.GetAddressOf(),depthView.Get());
        ctx->PSSetSamplers(0,1,shadowFilter.GetAddressOf());ctx->PSSetSamplers(1,1,linear.GetAddressOf());
        ctx->PSSetShaderResources(0,1,atlas.GetAddressOf());
        ctx->VSSetShader(vs.Get(),nullptr,0);ctx->PSSetShader(ps.Get(),nullptr,0);geometry();
        ctx->OMSetRenderTargets(1,finalImage.GetAddressOf(),nullptr);
        vp.Width=float(width);vp.Height=float(height);ctx->RSSetViewports(1,&vp);
        ctx->GenerateMips(view.Get());
        ctx->VSSetShader(pass.Get(),nullptr,0);ctx->PSSetShader(post.Get(),nullptr,0);
        ctx->PSSetShaderResources(1,1,view.GetAddressOf());ctx->PSSetShaderResources(2,1,zview.GetAddressOf());
        ctx->Draw(3,0);
        ID3D11ShaderResourceView* none[3]={};
        ctx->PSSetShaderResources(0,3,none);ctx->OMSetRenderTargets(0,nullptr,nullptr);
    }
    void present(){
        ComPtr<ID3D11Texture2D> back;ok(swap->GetBuffer(0,IID_PPV_ARGS(&back)),"back buffer");
        ctx->CopyResource(back.Get(),screen.Get());ok(swap->Present(1,0),"present");
    }
    void capture(FILE* file){
        ctx->CopyResource(readable.Get(),screen.Get());
        D3D11_MAPPED_SUBRESOURCE m={};ok(ctx->Map(readable.Get(),0,D3D11_MAP_READ,0,&m),"read frame");
        bool good=true;
        for(UINT y=0;y<height;++y)
            if(fwrite(static_cast<char*>(m.pData)+y*m.RowPitch,4,width,file)!=width){good=false;break;}
        ctx->Unmap(readable.Get(),0);if(!good)throw std::runtime_error("frame write");
    }
};
