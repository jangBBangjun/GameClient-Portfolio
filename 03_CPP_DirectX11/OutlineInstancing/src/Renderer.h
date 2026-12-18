#pragma once

#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

#include <cstdint>
#include <string>
#include <vector>

using Microsoft::WRL::ComPtr;

inline constexpr UINT renderWidth = 1920;
inline constexpr UINT renderHeight = 1080;

enum class OutlineMode { Off, Individual, Instanced };

struct DrawCounts
{
    unsigned opaque = 0;
    unsigned foregroundOutline = 0;
    unsigned backgroundOutline = 0;

    unsigned total() const { return opaque + foregroundOutline + backgroundOutline; }
};

void Check(HRESULT result, const char* operation);

class Renderer
{
public:
    explicit Renderer(bool useWarp);
    void AttachWindow(HWND window);
    void SetGrid(UINT side);
    DrawCounts ExpectedDraws(OutlineMode mode) const;
    DrawCounts RenderScene(OutlineMode mode);
    UINT backgroundCount() const { return backgroundCount_; }
    void Present();
    std::vector<std::uint8_t> ReadPixels();

    ID3D11Device* device() const { return device_.Get(); }
    ID3D11DeviceContext* context() const { return context_.Get(); }
    const std::wstring& adapterName() const { return adapterName_; }

private:
    void CreateTargets();
    void CreatePipeline();
    void CreateGeometry();
    void DrawObjects(UINT first, UINT count = 1);

    ComPtr<ID3D11Device> device_;
    ComPtr<ID3D11DeviceContext> context_;
    ComPtr<IDXGISwapChain1> swapChain_;
    std::wstring adapterName_;
    ComPtr<ID3D11Texture2D> color_;
    ComPtr<ID3D11Texture2D> staging_;
    ComPtr<ID3D11RenderTargetView> target_;
    ComPtr<ID3D11DepthStencilView> depthView_;
    ComPtr<ID3D11DepthStencilState> opaqueDepth_;
    ComPtr<ID3D11DepthStencilState> outlineDepth_;
    ComPtr<ID3D11RasterizerState> opaqueRaster_;
    ComPtr<ID3D11RasterizerState> outlineRaster_;
    ComPtr<ID3D11InputLayout> layout_;
    ComPtr<ID3D11VertexShader> opaqueVS_;
    ComPtr<ID3D11PixelShader> opaquePS_;
    ComPtr<ID3D11VertexShader> outlineVS_;
    ComPtr<ID3D11PixelShader> outlinePS_;
    ComPtr<ID3D11Buffer> vertices_;
    ComPtr<ID3D11Buffer> indices_;
    ComPtr<ID3D11Buffer> instances_;
    UINT backgroundCount_ = 9;
    bool gridScene_ = false;
};
