#pragma once
// Menu morph motion, ported from the liquid-glass skill (spring.rs), open only.
#include <cmath>
#include <algorithm>
#include <d2d1_1.h>

namespace QuickView::UI::GeekGlass {

inline float SpringStep(float t, float response, float damping) {
    if (t <= 0) return 0;
    const float w = 6.2831853f / response;
    if (damping >= 0.999f) return 1 - std::exp(-w * t) * (1 + w * t);
    const float wd = w * std::sqrt(1 - damping * damping);
    return 1 - std::exp(-damping * w * t) * (std::cos(wd * t) + damping * w / wd * std::sin(wd * t));
}

struct MorphFrame { D2D1_RECT_F popup, source; float popupRadius, sourceRadius, scale, opacity, neck; };

// target/pivot in pixels; s is the DPI scale; t is seconds since opening.
inline MorphFrame MenuMorph(float t, D2D1_RECT_F target, D2D1_RECT_F pivot, float radius, float s) {
    auto pulse = [t](float amount, float on, float off, float response, float damping) {
        return amount * (SpringStep(t - on, response, damping) - SpringStep(t - off, response, damping));
    };
    const float p = SpringStep(t, 0.35f, 0.75f), c = std::clamp(p, 0.0f, 1.0f);
    const float w = target.right - target.left, h = target.bottom - target.top;
    const float pw = pivot.right - pivot.left, ph = pivot.bottom - pivot.top;
    const float s0 = (std::min)(pw, ph) / 2 / (std::max)((std::max)(w, h), 1.0f);
    const float scale = (std::max)(s0 + (1 - s0) * p, 0.001f);
    const float bw = w * scale, bh = (std::max)(w + (h - w) * p, 1.0f) * scale;
    const float px = (pivot.left + pivot.right) / 2, py = (pivot.top + pivot.bottom) / 2;
    const float tx = (target.left + target.right) / 2, ty = (target.top + target.bottom) / 2;
    const float kick = pulse(-38.05f, 0.0067f, 0.0878f, 0.34f, 0.699f);
    const float travel = std::clamp((ty - py) / s / -55.33f, -2.0f, 2.0f);
    const float cx = px + (tx - px) * p, cy = py + (ty - py) * p + kick * travel * s;
    const float round = (std::min)(bw, bh) / 2;
    const float gone = std::clamp((c - 0.5f) / 0.45f, 0.0f, 1.0f);
    const float shrink = (std::max)(1 - 0.75f * p, 0.0f) * (1 - gone * gone * (3 - 2 * gone));
    const float sw = pw * shrink, sh = ph * shrink;
    const float sx = px + (tx - px) * 0.25f * p, sy = py + (ty - py) * 0.25f * p;
    MorphFrame f;
    f.popup = D2D1::RectF(cx - bw / 2, cy - bh / 2, cx + bw / 2, cy + bh / 2);
    f.source = D2D1::RectF(sx - sw / 2, sy - sh / 2, sx + sw / 2, sy + sh / 2);
    f.popupRadius = round + ((std::min)(radius, round) - round) * c;
    f.sourceRadius = (std::min)(sw, sh) / 2;
    f.scale = scale; f.opacity = c;
    f.neck = std::clamp(pulse(10000.0f, 0.0041f, 0.0049f, 0.663f, 0.852f), 0.0f, 20.0f) * s;
    return f;
}

} // namespace
