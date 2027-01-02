#include "pch.h"
#include "LiquidGlassEffect.h"
#include <d2d1effectauthor.h>
#include <d3dcompiler.h>
#include <cstring>
#include <new>
#pragma comment(lib, "d3dcompiler.lib")

namespace QuickView::UI::GeekGlass {
namespace {

constexpr GUID kEffectId = { 0x6b1f3c52, 0x9a4e, 0x4d0b, { 0x8e, 0x21, 0x5c, 0x77, 0x12, 0xa9, 0x3d, 0x41 } };
constexpr GUID kShaderId = { 0x2d8a7e19, 0x44c3, 0x4f6a, { 0xb5, 0x0e, 0x91, 0x3a, 0xc6, 0x28, 0x7f, 0x05 } };

const char kShader[] = R"HLSL(
Texture2D blurred : register(t0);
Texture2D sharp : register(t1);
SamplerState s0 : register(s0);
SamplerState s1 : register(s1);
cbuffer C : register(b0) { float4 rect; float4 shape; float4 look; };

float sdf(float2 p) {
    float2 h = 0.5 * (rect.zw - rect.xy);
    float r = min(shape.x, min(h.x, h.y));
    float2 q = abs(p - (rect.xy + h)) - h + r;
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

float4 main(float4 pos : SV_POSITION, float4 scene : SCENE_POSITION,
            float4 uv0 : TEXCOORD0, float4 uv1 : TEXCOORD1) : SV_Target {
    float2 p = scene.xy;
    float d = sdf(p);
    float2 n = float2(sdf(p + float2(1, 0)) - sdf(p - float2(1, 0)),
                      sdf(p + float2(0, 1)) - sdf(p - float2(0, 1)));
    n = dot(n, n) > 1e-8 ? normalize(n) : float2(0, -1);
    // Lens: near the rim, take the picture from further inside.
    float band = max(shape.y, 1.0);
    float e = saturate(1.0 + min(d, 0.0) / band);
    float2 bend = -n * (0.6 * band * e * e * shape.z);
    // Dispersion: red bends a little less than green, blue more.
    float2 spread = -bend * (0.45 * shape.w);
    float soft = 1.0 - 0.75 * e; // the rim stays sharper so refraction is visible

    float2 off[3] = { bend + spread, bend, bend - spread };
    float4 c[3];
    [unroll] for (int i = 0; i < 3; i++) {
        float4 a = sharp.SampleLevel(s1, uv1.xy + off[i] * uv1.zw, 0) * look.y;
        float4 b = blurred.SampleLevel(s0, uv0.xy + off[i] * uv0.zw, 0);
        c[i] = lerp(a, b, soft);
    }
    float alpha = c[1].a;
    float3 g = float3(c[0].r, c[1].g, c[2].b) / max(alpha, 0.001);
    float l = dot(g, float3(0.2126, 0.7152, 0.0722));
    g = saturate(lerp(l.xxx, g, look.x));
    g *= 1.0 - 0.1 * e * e;
    return float4(g * alpha, alpha);
}
)HLSL";

ID3DBlob* ShaderBytes() {
    static ID3DBlob* blob = [] {
        ID3DBlob* code = nullptr;
        ID3DBlob* error = nullptr;
        if (FAILED(D3DCompile(kShader, sizeof(kShader) - 1, nullptr, nullptr, nullptr, "main", "ps_4_0",
                              D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &error)) && error) {
            OutputDebugStringA(static_cast<const char*>(error->GetBufferPointer()));
        }
        if (error) error->Release();
        return code;
    }();
    return blob;
}

class LiquidGlassImpl final : public ID2D1EffectImpl, public ID2D1DrawTransform {
public:
    static HRESULT CALLBACK Create(IUnknown** out) {
        *out = static_cast<ID2D1EffectImpl*>(new (std::nothrow) LiquidGlassImpl());
        return *out ? S_OK : E_OUTOFMEMORY;
    }
    static HRESULT CALLBACK SetParams(IUnknown* self, const BYTE* data, UINT32 size) {
        if (size != sizeof(LiquidGlassParams)) return E_INVALIDARG;
        auto* impl = static_cast<LiquidGlassImpl*>(static_cast<ID2D1EffectImpl*>(self));
        std::memcpy(&impl->m_params, data, size);
        return S_OK;
    }
    static HRESULT CALLBACK GetParams(const IUnknown* self, BYTE* data, UINT32 size, UINT32* actual) {
        auto* impl = static_cast<const LiquidGlassImpl*>(static_cast<const ID2D1EffectImpl*>(self));
        if (actual) *actual = sizeof(LiquidGlassParams);
        if (data) {
            if (size < sizeof(LiquidGlassParams)) return E_NOT_SUFFICIENT_BUFFER;
            std::memcpy(data, &impl->m_params, sizeof(LiquidGlassParams));
        }
        return S_OK;
    }

    IFACEMETHODIMP QueryInterface(REFIID riid, void** out) override {
        if (!out) return E_POINTER;
        if (riid == __uuidof(IUnknown) || riid == __uuidof(ID2D1EffectImpl)) {
            *out = static_cast<ID2D1EffectImpl*>(this);
        } else if (riid == __uuidof(ID2D1DrawTransform) || riid == __uuidof(ID2D1Transform) ||
                   riid == __uuidof(ID2D1TransformNode)) {
            *out = static_cast<ID2D1DrawTransform*>(this);
        } else {
            *out = nullptr;
            return E_NOINTERFACE;
        }
        AddRef();
        return S_OK;
    }
    IFACEMETHODIMP_(ULONG) AddRef() override { return InterlockedIncrement(&m_refs); }
    IFACEMETHODIMP_(ULONG) Release() override {
        ULONG left = InterlockedDecrement(&m_refs);
        if (!left) delete this;
        return left;
    }

    IFACEMETHODIMP Initialize(ID2D1EffectContext* context, ID2D1TransformGraph* graph) override {
        ID3DBlob* code = ShaderBytes();
        if (!code) return E_FAIL;
        HRESULT hr = context->LoadPixelShader(kShaderId, static_cast<const BYTE*>(code->GetBufferPointer()),
                                              static_cast<UINT32>(code->GetBufferSize()));
        if (FAILED(hr)) return hr;
        return graph->SetSingleTransformNode(this);
    }
    IFACEMETHODIMP PrepareForRender(D2D1_CHANGE_TYPE) override {
        if (!m_drawInfo) return E_FAIL;
        return m_drawInfo->SetPixelShaderConstantBuffer(reinterpret_cast<const BYTE*>(&m_params), sizeof(m_params));
    }
    IFACEMETHODIMP SetGraph(ID2D1TransformGraph*) override { return E_NOTIMPL; }

    IFACEMETHODIMP_(UINT32) GetInputCount() const override { return 2; }
    IFACEMETHODIMP SetDrawInfo(ID2D1DrawInfo* info) override {
        m_drawInfo = info;
        D2D1_INPUT_DESCRIPTION linear = { D2D1_FILTER_MIN_MAG_MIP_LINEAR, 1 };
        HRESULT hr = info->SetInputDescription(0, linear);
        if (SUCCEEDED(hr)) hr = info->SetInputDescription(1, linear);
        if (SUCCEEDED(hr)) hr = info->SetPixelShader(kShaderId);
        return hr;
    }
    IFACEMETHODIMP MapOutputRectToInputRects(const D2D1_RECT_L*, D2D1_RECT_L* inputs, UINT32 count) const override {
        // Refraction reads inward from anywhere on the panel, so ask for all of it.
        D2D1_RECT_L panel = Panel();
        for (UINT32 i = 0; i < count; ++i) inputs[i] = panel;
        return S_OK;
    }
    IFACEMETHODIMP MapInputRectsToOutputRect(const D2D1_RECT_L*, const D2D1_RECT_L*, UINT32,
                                             D2D1_RECT_L* output, D2D1_RECT_L* opaque) override {
        *output = Panel();
        *opaque = D2D1_RECT_L{};
        return S_OK;
    }
    IFACEMETHODIMP MapInvalidRect(UINT32, D2D1_RECT_L, D2D1_RECT_L* output) const override {
        *output = Panel();
        return S_OK;
    }

private:
    D2D1_RECT_L Panel() const {
        return D2D1_RECT_L{ static_cast<LONG>(floorf(m_params.rect[0])), static_cast<LONG>(floorf(m_params.rect[1])),
                            static_cast<LONG>(ceilf(m_params.rect[2])), static_cast<LONG>(ceilf(m_params.rect[3])) };
    }
    LONG m_refs = 1;
    LiquidGlassParams m_params{};
    Microsoft::WRL::ComPtr<ID2D1DrawInfo> m_drawInfo;
};

} // namespace

HRESULT CreateLiquidGlassEffect(ID2D1DeviceContext* context, ID2D1Effect** effect) {
    Microsoft::WRL::ComPtr<ID2D1Factory> base;
    context->GetFactory(&base);
    Microsoft::WRL::ComPtr<ID2D1Factory1> factory;
    HRESULT hr = base.As(&factory);
    if (FAILED(hr)) return hr;

    static const PCWSTR xml = LR"(<?xml version='1.0'?>
<Effect>
  <Property name='DisplayName' type='string' value='LiquidGlass'/>
  <Property name='Author' type='string' value='QuickView'/>
  <Property name='Category' type='string' value='Stylize'/>
  <Property name='Description' type='string' value='Liquid glass lens'/>
  <Inputs><Input name='Blurred'/><Input name='Sharp'/></Inputs>
  <Property name='Params' type='blob'>
    <Property name='DisplayName' type='string' value='Params'/>
  </Property>
</Effect>)";
    const D2D1_PROPERTY_BINDING bindings[] = {
        { L"Params", &LiquidGlassImpl::SetParams, &LiquidGlassImpl::GetParams },
    };
    hr = factory->RegisterEffectFromString(kEffectId, xml, bindings, 1, &LiquidGlassImpl::Create);
    if (FAILED(hr)) return hr;
    return context->CreateEffect(kEffectId, effect);
}

HRESULT SetLiquidGlassParams(ID2D1Effect* effect, const LiquidGlassParams& params) {
    return effect->SetValueByName(L"Params", D2D1_PROPERTY_TYPE_BLOB,
                                  reinterpret_cast<const BYTE*>(&params), sizeof(params));
}

} // namespace QuickView::UI::GeekGlass
