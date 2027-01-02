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
cbuffer C : register(b0) { float4 rect; float4 shape; float4 look; float4 src; float4 morph; float4 tint; };

float box(float2 p, float4 b, float radius) {
    float2 h = 0.5 * (b.zw - b.xy);
    float r = min(radius, min(h.x, h.y));
    float2 q = abs(p - (b.xy + h)) - h + r;
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}
// Smooth minimum of two boxes: the neck forms and breaks by itself.
float sdf(float2 p) {
    float a = box(p, rect, shape.x);
    if (morph.z < 0.5 || src.z - src.x < 0.5) return a;
    float b = box(p, src, morph.x);
    float k = morph.y * 1.6;
    if (k < 0.01) return min(a, b);
    float h = max(k - abs(a - b), 0.0) / k;
    return min(a, b) - h * h * k * 0.25;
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
        float4 a = sharp.SampleLevel(s1, uv1.xy + off[i] * uv1.zw, 0) * (morph.z < 0.5 ? look.y : 1.0);
        float4 b = blurred.SampleLevel(s0, uv0.xy + off[i] * uv0.zw, 0);
        c[i] = lerp(a, b, soft);
    }
    float alpha = c[1].a;
    float3 g = float3(c[0].r, c[1].g, c[2].b) / max(alpha, 0.001);
    float l = dot(g, float3(0.2126, 0.7152, 0.0722));
    g = saturate(lerp(l.xxx, g, look.x));
    g *= 1.0 - 0.1 * e * e;
    if (morph.z < 0.5) return float4(g * alpha, alpha);
    g = lerp(tint.rgb, g, saturate(alpha));
    g = lerp(g, tint.rgb, morph.w);
    float f = dot(n, float2(-0.6, -0.8));
    float lit = 0.25 + 0.75 * pow(max(f, 0.0), 2) + 0.45 * pow(max(-f, 0.0), 2);
    float rim = exp(-2.0 * (d + 0.8) * (d + 0.8));
    g = saturate(g + lit * (0.75 * rim + 0.08 * e * e * e * e) * look.z);
    float mask = saturate(0.5 - d) * look.y;
    return float4(g * mask, mask);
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
        panel.left -= 64; panel.top -= 64; panel.right += 64; panel.bottom += 64;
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
        float l = m_params.rect[0], t = m_params.rect[1], r = m_params.rect[2], b = m_params.rect[3];
        if (m_params.morph[2] > 0.5f) {
            if (m_params.src[2] - m_params.src[0] >= 0.5f) {
                l = fminf(l, m_params.src[0]); t = fminf(t, m_params.src[1]);
                r = fmaxf(r, m_params.src[2]); b = fmaxf(b, m_params.src[3]);
            }
            const float pad = m_params.morph[1] + 2.0f;
            l -= pad; t -= pad; r += pad; b += pad;
        }
        return D2D1_RECT_L{ static_cast<LONG>(floorf(l)), static_cast<LONG>(floorf(t)),
                            static_cast<LONG>(ceilf(r)), static_cast<LONG>(ceilf(b)) };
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

bool LiquidPainter::Draw(ID2D1DeviceContext* dc, ID2D1Image* backdrop, const D2D1_MATRIX_3X2_F& place, const LiquidShape& s) {
    if (!dc || !backdrop) return false;
    Microsoft::WRL::ComPtr<ID2D1Device> device;
    dc->GetDevice(&device);
    if (device.Get() != m_device.Get() || !m_lens) {
        m_device = device;
        m_place.Reset(); m_blur.Reset(); m_lens.Reset();
        if (FAILED(dc->CreateEffect(CLSID_D2D12DAffineTransform, &m_place)) ||
            FAILED(dc->CreateEffect(CLSID_D2D1GaussianBlur, &m_blur)) ||
            FAILED(CreateLiquidGlassEffect(dc, &m_lens))) { m_lens.Reset(); return false; }
    }
    float dpiX = 96, dpiY = 96;
    dc->GetDpi(&dpiX, &dpiY);
    const float k = dpiX / 96.0f;
    m_place->SetInput(0, backdrop);
    m_place->SetValue(D2D1_2DAFFINETRANSFORM_PROP_TRANSFORM_MATRIX, place);
    m_blur->SetInputEffect(0, m_place.Get());
    m_blur->SetValue(D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION, s.blur);
    m_blur->SetValue(D2D1_GAUSSIANBLUR_PROP_BORDER_MODE, D2D1_BORDER_MODE_SOFT);
    m_lens->SetInputEffect(0, m_blur.Get());
    m_lens->SetInputEffect(1, m_place.Get());
    const LiquidGlassParams p = {
        { s.rect.left * k, s.rect.top * k, s.rect.right * k, s.rect.bottom * k },
        { s.radius * k, s.lens * k, s.refraction, s.dispersion },
        { s.vibrancy, s.opacity, s.rim, 0 },
        { s.src.left * k, s.src.top * k, s.src.right * k, s.src.bottom * k },
        { s.srcRadius * k, s.neck * k, 1.0f, s.tint.a },
        { s.tint.r, s.tint.g, s.tint.b, 0 } };
    if (FAILED(SetLiquidGlassParams(m_lens.Get(), p))) return false;
    dc->DrawImage(m_lens.Get());
    return true;
}

} // namespace QuickView::UI::GeekGlass
