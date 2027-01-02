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
        float look[4];   // vibrancy, opacity, unused, unused
    };

    // Input 0: blurred backdrop. Input 1: sharp backdrop.
    HRESULT CreateLiquidGlassEffect(ID2D1DeviceContext* context, ID2D1Effect** effect);
    HRESULT SetLiquidGlassParams(ID2D1Effect* effect, const LiquidGlassParams& params);
}
