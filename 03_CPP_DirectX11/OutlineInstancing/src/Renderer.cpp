#include "Renderer.h"
#include "ShaderSource.h"

#include <d3dcompiler.h>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <stdexcept>
#include <limits>

namespace
{
struct Vec3 { float x, y, z; };
struct Vertex { Vec3 position, normal; };
struct Instance
{
    Vec3 center, size;
    float sinYaw, cosYaw;
    float color[4];
};

constexpr UINT actor = 1;
constexpr UINT firstBackground = 2;
constexpr UINT objectCount = 11;
constexpr UINT indexCount = 36;
constexpr DXGI_FORMAT colorFormat = DXGI_FORMAT_R8G8B8A8_UNORM;

Instance Object(float x, float z, Vec3 size, float yaw, Vec3 color, float tintMode = 1.0f)
{
    return {{x, size.y * 0.5f, z}, size, std::sin(yaw), std::cos(yaw),
            {color.x, color.y, color.z, tintMode}};
}

ComPtr<ID3DBlob> Compile(const char* entry, const char* target)
{
    ComPtr<ID3DBlob> code;
    ComPtr<ID3DBlob> errors;
    const HRESULT result = D3DCompile(shaderSource, sizeof(shaderSource) - 1, "OutlineAB.hlsl",
                                      nullptr, nullptr, entry, target,
                                      D3DCOMPILE_ENABLE_STRICTNESS | D3DCOMPILE_OPTIMIZATION_LEVEL3,
                                      0, code.GetAddressOf(), errors.GetAddressOf());
    if (FAILED(result) && errors)
        throw std::runtime_error(std::string(static_cast<const char*>(errors->GetBufferPointer()),
                                             errors->GetBufferSize()));
    Check(result, entry);
    return code;
}

template<class T, class Container>
ComPtr<ID3D11Buffer> ImmutableBuffer(ID3D11Device* device, const Container& data, UINT bind)
{
    if (data.empty() || data.size() > (std::numeric_limits<UINT>::max)() / sizeof(T))
        throw std::runtime_error("Invalid immutable buffer size.");

    D3D11_BUFFER_DESC desc{};
    desc.ByteWidth = static_cast<UINT>(sizeof(T) * data.size());
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = bind;
    D3D11_SUBRESOURCE_DATA initial{};
    initial.pSysMem = data.data();
    ComPtr<ID3D11Buffer> buffer;
    Check(device->CreateBuffer(&desc, &initial, buffer.GetAddressOf()), "CreateBuffer");
    return buffer;
}
}

void Check(HRESULT result, const char* operation)
{
    if (FAILED(result))
    {
        char message[192];
        std::snprintf(message, sizeof(message), "%s failed (HRESULT 0x%08lX).",
                      operation, static_cast<unsigned long>(result));
        throw std::runtime_error(message);
    }
}

Renderer::Renderer(bool useWarp)
{
    constexpr D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0};
    Check(D3D11CreateDevice(nullptr, useWarp ? D3D_DRIVER_TYPE_WARP : D3D_DRIVER_TYPE_HARDWARE,
                            nullptr, 0, levels, 1, D3D11_SDK_VERSION,
                            device_.GetAddressOf(), nullptr, context_.GetAddressOf()),
          "D3D11CreateDevice");
    ComPtr<IDXGIDevice> dxgiDevice;
    Check(device_.As(&dxgiDevice), "Query IDXGIDevice");
    ComPtr<IDXGIAdapter> adapter;
    Check(dxgiDevice->GetAdapter(adapter.GetAddressOf()), "GetAdapter");
    DXGI_ADAPTER_DESC description{};
    Check(adapter->GetDesc(&description), "GetDesc");
    adapterName_ = description.Description;

    CreateTargets();
    CreatePipeline();
    CreateGeometry();
}

void Renderer::AttachWindow(HWND window)
{
    ComPtr<IDXGIDevice> dxgiDevice;
    Check(device_.As(&dxgiDevice), "Query IDXGIDevice");
    ComPtr<IDXGIAdapter> adapter;
    Check(dxgiDevice->GetAdapter(adapter.GetAddressOf()), "GetAdapter");
    ComPtr<IDXGIFactory2> factory;
    Check(adapter->GetParent(IID_PPV_ARGS(factory.GetAddressOf())), "Get IDXGIFactory2");

    DXGI_SWAP_CHAIN_DESC1 desc{};
    desc.Width = renderWidth;
    desc.Height = renderHeight;
    desc.Format = colorFormat;
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 2;
    desc.Scaling = DXGI_SCALING_STRETCH;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    Check(factory->CreateSwapChainForHwnd(device_.Get(), window, &desc, nullptr, nullptr,
                                          swapChain_.GetAddressOf()), "CreateSwapChainForHwnd");
    Check(factory->MakeWindowAssociation(window, DXGI_MWA_NO_ALT_ENTER), "MakeWindowAssociation");
}

void Renderer::CreateTargets()
{
    D3D11_TEXTURE2D_DESC colorDesc{};
    colorDesc.Width = renderWidth;
    colorDesc.Height = renderHeight;
    colorDesc.MipLevels = 1;
    colorDesc.ArraySize = 1;
    colorDesc.Format = colorFormat;
    colorDesc.SampleDesc.Count = 1;
    colorDesc.Usage = D3D11_USAGE_DEFAULT;
    colorDesc.BindFlags = D3D11_BIND_RENDER_TARGET;
    Check(device_->CreateTexture2D(&colorDesc, nullptr, color_.GetAddressOf()), "Create color target");
    Check(device_->CreateRenderTargetView(color_.Get(), nullptr, target_.GetAddressOf()), "Create RTV");

    auto depthDesc = colorDesc;
    depthDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    ComPtr<ID3D11Texture2D> depth;
    Check(device_->CreateTexture2D(&depthDesc, nullptr, depth.GetAddressOf()), "Create depth target");
    Check(device_->CreateDepthStencilView(depth.Get(), nullptr, depthView_.GetAddressOf()), "Create DSV");

    colorDesc.Usage = D3D11_USAGE_STAGING;
    colorDesc.BindFlags = 0;
    colorDesc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    Check(device_->CreateTexture2D(&colorDesc, nullptr, staging_.GetAddressOf()), "Create staging texture");
}

void Renderer::CreatePipeline()
{
    const auto baseVS = Compile("VSMain", "vs_5_0");
    const auto basePS = Compile("PSMain", "ps_5_0");
    const auto shellVS = Compile("VSOutline", "vs_5_0");
    const auto shellPS = Compile("PSOutline", "ps_5_0");
    Check(device_->CreateVertexShader(baseVS->GetBufferPointer(), baseVS->GetBufferSize(), nullptr,
                                      opaqueVS_.GetAddressOf()), "Create opaque VS");
    Check(device_->CreatePixelShader(basePS->GetBufferPointer(), basePS->GetBufferSize(), nullptr,
                                     opaquePS_.GetAddressOf()), "Create opaque PS");
    Check(device_->CreateVertexShader(shellVS->GetBufferPointer(), shellVS->GetBufferSize(), nullptr,
                                      outlineVS_.GetAddressOf()), "Create outline VS");
    Check(device_->CreatePixelShader(shellPS->GetBufferPointer(), shellPS->GetBufferSize(), nullptr,
                                     outlinePS_.GetAddressOf()), "Create outline PS");

    constexpr auto perVertex = D3D11_INPUT_PER_VERTEX_DATA;
    constexpr auto perInstance = D3D11_INPUT_PER_INSTANCE_DATA;
    const D3D11_INPUT_ELEMENT_DESC elements[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Vertex, position), perVertex, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Vertex, normal), perVertex, 0},
        {"INSTANCE_CENTER", 0, DXGI_FORMAT_R32G32B32_FLOAT, 1, offsetof(Instance, center), perInstance, 1},
        {"INSTANCE_SIZE", 0, DXGI_FORMAT_R32G32B32_FLOAT, 1, offsetof(Instance, size), perInstance, 1},
        {"INSTANCE_ROTATION", 0, DXGI_FORMAT_R32G32_FLOAT, 1, offsetof(Instance, sinYaw), perInstance, 1},
        {"INSTANCE_COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, offsetof(Instance, color), perInstance, 1}
    };
    Check(device_->CreateInputLayout(elements, static_cast<UINT>(std::size(elements)),
                                     baseVS->GetBufferPointer(), baseVS->GetBufferSize(),
                                     layout_.GetAddressOf()), "CreateInputLayout");

    D3D11_RASTERIZER_DESC raster{};
    raster.FillMode = D3D11_FILL_SOLID;
    raster.CullMode = D3D11_CULL_BACK;
    raster.DepthClipEnable = TRUE;
    Check(device_->CreateRasterizerState(&raster, opaqueRaster_.GetAddressOf()), "Create opaque raster state");
    raster.CullMode = D3D11_CULL_FRONT;
    Check(device_->CreateRasterizerState(&raster, outlineRaster_.GetAddressOf()), "Create outline raster state");

    D3D11_DEPTH_STENCIL_DESC depth{};
    depth.DepthEnable = TRUE;
    depth.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    depth.DepthFunc = D3D11_COMPARISON_LESS;
    Check(device_->CreateDepthStencilState(&depth, opaqueDepth_.GetAddressOf()), "Create opaque depth state");
    depth.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    depth.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
    Check(device_->CreateDepthStencilState(&depth, outlineDepth_.GetAddressOf()), "Create outline depth state");
}

void Renderer::CreateGeometry()
{
    struct Face { Vec3 normal, tangent, bitangent; };
    constexpr std::array<Face, 6> faces{{
        {{ 1, 0, 0}, {0, 1, 0}, { 0, 0, 1}},
        {{-1, 0, 0}, {0, 1, 0}, { 0, 0,-1}},
        {{ 0, 1, 0}, {0, 0, 1}, { 1, 0, 0}},
        {{ 0,-1, 0}, {0, 0, 1}, {-1, 0, 0}},
        {{ 0, 0, 1}, {1, 0, 0}, { 0, 1, 0}},
        {{ 0, 0,-1}, {1, 0, 0}, { 0,-1, 0}}
    }};
    constexpr float corners[4][2] = {{-1,-1}, {1,-1}, {1,1}, {-1,1}};
    constexpr std::uint16_t faceIndices[6] = {0, 1, 2, 0, 2, 3};
    std::array<Vertex, 24> vertices{};
    std::array<std::uint16_t, indexCount> indices{};
    for (size_t f = 0; f < faces.size(); ++f)
    {
        const auto [n, u, v] = faces[f];
        for (size_t k = 0; k < 4; ++k)
        {
            const float a = corners[k][0], b = corners[k][1];
            vertices[f * 4 + k] = {{(n.x + a * u.x + b * v.x) * 0.5f,
                                    (n.y + a * u.y + b * v.y) * 0.5f,
                                    (n.z + a * u.z + b * v.z) * 0.5f}, n};
        }
        for (size_t k = 0; k < 6; ++k)
            indices[f * 6 + k] = static_cast<std::uint16_t>(f * 4 + faceIndices[k]);
    }

    std::array<Instance, objectCount> objects{{
        Object(0, 0, {15.5f, 0.18f, 12.5f}, 0, {0.22f, 0.32f, 0.34f}, 0),
        Object(0, -2.8f, {0.85f, 1.62f, 0.8f}, 0.36f, {0.34f, 0.93f, 0.79f}),
        Object(-5.9f, 2.2f, {1.7f, 2.5f, 1.4f}, 0.28f, {0.65f, 0.49f, 0.34f}),
        Object(-3.5f, 3.2f, {1.4f, 3.1f, 1.8f}, -0.33f, {0.72f, 0.57f, 0.40f}),
        Object(-1.1f, 4.4f, {1.3f, 2.1f, 1.5f}, 0.13f, {0.60f, 0.46f, 0.36f}),
        Object(1.3f, 4.8f, {2.1f, 3.7f, 1.6f}, 0.48f, {0.66f, 0.52f, 0.42f}),
        Object(4.0f, 3.7f, {1.9f, 2.6f, 1.4f}, -0.32f, {0.76f, 0.58f, 0.38f}),
        Object(6.1f, 2.1f, {1.2f, 1.7f, 1.8f}, 0.19f, {0.61f, 0.46f, 0.32f}),
        Object(-4.9f, -1.1f, {1.2f, 1.3f, 1.1f}, -0.38f, {0.54f, 0.42f, 0.35f}),
        Object(3.2f, -0.3f, {1.8f, 1.55f, 1.3f}, 0.61f, {0.60f, 0.47f, 0.36f}),
        Object(5.8f, -2.0f, {1.1f, 0.95f, 1.6f}, -0.21f, {0.67f, 0.48f, 0.33f})
    }};
    objects[0].center.y = -objects[0].size.y * 0.5f;
    vertices_ = ImmutableBuffer<Vertex>(device_.Get(), vertices, D3D11_BIND_VERTEX_BUFFER);
    indices_ = ImmutableBuffer<std::uint16_t>(device_.Get(), indices, D3D11_BIND_INDEX_BUFFER);
    instances_ = ImmutableBuffer<Instance>(device_.Get(), objects, D3D11_BIND_VERTEX_BUFFER);
}

void Renderer::SetGrid(UINT side)
{
    if (side != 6 && side != 12 && side != 24)
        throw std::invalid_argument("Grid side must be 6, 12, or 24.");

    const float spacingX = 14.0f / static_cast<float>(side);
    const float spacingZ = 9.0f / static_cast<float>(side);
    const UINT count = side * side;
    std::vector<Instance> objects;
    objects.reserve(firstBackground + count);
    objects.push_back(Object(0, 0, {17.3f, 0.18f, 14.0f}, 0, {0.22f, 0.32f, 0.34f}, 0));
    objects.front().center.y = -0.09f;
    objects.push_back(Object(0, -5.4f, {0.85f, 1.45f, 0.8f}, 0.36f, {0.34f, 0.93f, 0.79f}));
    for (UINT row = 0; row < side; ++row)
    {
        for (UINT column = 0; column < side; ++column)
        {
            const float x = -7.0f + (static_cast<float>(column) + 0.5f) * spacingX;
            const float z = -3.8f + (static_cast<float>(row) + 0.5f) * spacingZ;
            const float variant = static_cast<float>((row * 7 + column * 3) % 5);
            objects.push_back(Object(x, z, {spacingX * 0.58f, spacingZ * (0.75f + variant * 0.09f),
                                           spacingZ * 0.50f}, 0.10f + variant * 0.08f,
                                     {0.61f + variant * 0.035f, 0.47f, 0.33f}));
        }
    }
    instances_ = ImmutableBuffer<Instance>(device_.Get(), objects, D3D11_BIND_VERTEX_BUFFER);
    backgroundCount_ = count;
    gridScene_ = true;
}

void Renderer::DrawObjects(UINT first, UINT count)
{
    context_->DrawIndexedInstanced(indexCount, count, 0, 0, first);
}

DrawCounts Renderer::ExpectedDraws(OutlineMode mode) const
{
    const UINT opaque = gridScene_ ? 3 : firstBackground + backgroundCount_;
    const UINT shell = mode == OutlineMode::Off ? 0 :
                       mode == OutlineMode::Individual ? backgroundCount_ : 1;
    return {opaque, 1, shell};
}

DrawCounts Renderer::RenderScene(OutlineMode mode)
{
    constexpr float clearColor[] = {0.075f, 0.120f, 0.154f, 1.0f};
    context_->ClearRenderTargetView(target_.Get(), clearColor);
    context_->ClearDepthStencilView(depthView_.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
    auto* target = target_.Get();
    context_->OMSetRenderTargets(1, &target, depthView_.Get());
    const D3D11_VIEWPORT viewport{0, 0, static_cast<float>(renderWidth),
                                static_cast<float>(renderHeight), 0, 1};
    context_->RSSetViewports(1, &viewport);
    ID3D11Buffer* buffers[] = {vertices_.Get(), instances_.Get()};
    const UINT strides[] = {sizeof(Vertex), sizeof(Instance)};
    const UINT offsets[] = {0, 0};
    context_->IASetVertexBuffers(0, 2, buffers, strides, offsets);
    context_->IASetIndexBuffer(indices_.Get(), DXGI_FORMAT_R16_UINT, 0);
    context_->IASetInputLayout(layout_.Get());
    context_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    context_->RSSetState(opaqueRaster_.Get());
    context_->OMSetDepthStencilState(opaqueDepth_.Get(), 0);
    context_->VSSetShader(opaqueVS_.Get(), nullptr, 0);
    context_->PSSetShader(opaquePS_.Get(), nullptr, 0);
    DrawCounts counts{};
    for (UINT object = 0; object < firstBackground; ++object)
    {
        DrawObjects(object);
        ++counts.opaque;
    }

    if (gridScene_)
    {
        DrawObjects(firstBackground, backgroundCount_);
        ++counts.opaque;
    }
    else
    {
        for (UINT object = firstBackground; object < firstBackground + backgroundCount_; ++object)
        {
            DrawObjects(object);
            ++counts.opaque;
        }
    }

    context_->RSSetState(outlineRaster_.Get());
    context_->OMSetDepthStencilState(outlineDepth_.Get(), 0);
    context_->VSSetShader(outlineVS_.Get(), nullptr, 0);
    context_->PSSetShader(outlinePS_.Get(), nullptr, 0);
    DrawObjects(actor);
    ++counts.foregroundOutline;
    if (mode == OutlineMode::Individual)
    {
        for (UINT object = firstBackground; object < firstBackground + backgroundCount_; ++object)
        {
            DrawObjects(object);
            ++counts.backgroundOutline;
        }
    }
    else if (mode == OutlineMode::Instanced)
    {
        DrawObjects(firstBackground, backgroundCount_);
        ++counts.backgroundOutline;
    }

    return counts;
}

void Renderer::Present()
{
    ComPtr<ID3D11Texture2D> backBuffer;
    Check(swapChain_->GetBuffer(0, IID_PPV_ARGS(backBuffer.GetAddressOf())), "Get swap chain buffer");
    context_->OMSetRenderTargets(0, nullptr, nullptr);
    context_->CopyResource(backBuffer.Get(), color_.Get());
    Check(swapChain_->Present(1, 0), "Present");
}

std::vector<std::uint8_t> Renderer::ReadPixels()
{
    const size_t rowSize = static_cast<size_t>(renderWidth) * 4;
    std::vector<std::uint8_t> pixels(rowSize * renderHeight);
    context_->OMSetRenderTargets(0, nullptr, nullptr);
    context_->CopyResource(staging_.Get(), color_.Get());
    D3D11_MAPPED_SUBRESOURCE mapped{};
    Check(context_->Map(staging_.Get(), 0, D3D11_MAP_READ, 0, &mapped), "Map staging texture");
    const auto* source = static_cast<const std::uint8_t*>(mapped.pData);
    for (UINT row = 0; row < renderHeight; ++row)
        std::memcpy(pixels.data() + row * rowSize, source + row * mapped.RowPitch, rowSize);
    context_->Unmap(staging_.Get(), 0);
    return pixels;
}
