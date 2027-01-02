#pragma once
// Liquid glass lens for Direct2D (rounded-rect SDF refraction + dispersion).
// The technique follows the glass shader of ModernGlass / ModernZ
// (LGPL-2.1, github.com/Demetter/ModernGlass), rewritten in HLSL.
#include <d2d1_1.h>
#include <wrl/client.h>

namespace QuickView::UI::GeekGlass {

    // Layout must match the HLSL cbuffer.
    struct LiquidGlassParams {
        float rect[4];   // panel left, top, right, bottom in pixels
        float shape[4];  // corner radius px, lens band px, refraction 0..1, dispersion 0..1
        float look[4];   // vibrancy, opacity, rim light (shape mode), unused
        float src[4];    // second blob (shape mode), pixels
        float morph[4];  // second blob radius, neck px, shape mode 0/1, tint alpha
        float tint[4];   // tint rgb (shape mode)
    };

    // One free-form glass shape: a rounded rect, optionally joined to a second
    // one by a liquid neck. Coordinates are DIPs of the target context.
    struct LiquidShape {
        D2D1_RECT_F rect{}; float radius = 0;
        D2D1_RECT_F src{};  float srcRadius = 0; float neck = 0;
        D2D1_COLOR_F tint{ 1, 1, 1, 0.3f };
        float opacity = 1, refraction = 1, dispersion = 0.2f, lens = 40, vibrancy = 1.35f, rim = 0.75f, blur = 3;
    };

    class LiquidPainter {
    public:
        // backdrop is placed into target coordinates by 'place'.
        bool Draw(ID2D1DeviceContext* dc, ID2D1Image* backdrop, const D2D1_MATRIX_3X2_F& place, const LiquidShape& shape);
    private:
        Microsoft::WRL::ComPtr<ID2D1Device> m_device;
        Microsoft::WRL::ComPtr<ID2D1Effect> m_place, m_blur, m_lens;
    };

    // Input 0: blurred backdrop. Input 1: sharp backdrop.
    HRESULT CreateLiquidGlassEffect(ID2D1DeviceContext* context, ID2D1Effect** effect);
    HRESULT SetLiquidGlassParams(ID2D1Effect* effect, const LiquidGlassParams& params);
}
