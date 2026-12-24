<div align="center">

# ⭐ QuickView-xue

### A personal fork of [QuickView](https://github.com/justnullname/QuickView), refined for everyday photo browsing

**Direct2D / DirectComposition native** · **240 Hz-friendly animations** · **Fully portable** · **Windows x64**

[![Latest Release](https://img.shields.io/github/v/release/xueyanyuan123456-cpu/QuickView-xue?style=for-the-badge&color=2ea44f&label=Latest%20Release)](https://github.com/xueyanyuan123456-cpu/QuickView-xue/releases/latest)
[![Platform](https://img.shields.io/badge/Platform-Windows%2010%20%7C%2011%20x64-0078D6?style=for-the-badge&logo=windows)](https://github.com/xueyanyuan123456-cpu/QuickView-xue/releases/latest)
[![License](https://img.shields.io/badge/License-GPL--3.0-blue?style=for-the-badge)](LICENSE)

[**⬇️ Download the latest portable build (xue41)**](https://github.com/xueyanyuan123456-cpu/QuickView-xue/releases/latest)

**English** · [简体中文](README_zh-CN.md)

</div>

---

## 📖 About this fork

QuickView-xue is a personal fork of the excellent [QuickView](https://github.com/justnullname/QuickView) image viewer by **justnullname**. All credit for the original high-performance Direct2D engine, format support, and architecture goes to the upstream project.

This fork focuses on the things that matter in daily use: **favorites that are effortless to manage, animations that actually match a high-refresh-rate display, sane behavior on mechanical hard drives, and a truly portable footprint** — no installer, no registry writes, no files scattered across your C: drive.

Every change below was designed, implemented, and iterated through real-world testing on a 240 Hz display with a large photo library stored on a mechanical HDD.

---

## ✨ What's different from upstream

### ⭐ Floating Favorite Button
The star in the toolbar is gone. In its place: a **free-floating circular favorite button** that lives wherever you want it.

- **Middle-click** the button and it attaches to your cursor — move it anywhere, **left-click** to pin it down
- **Scroll the mouse wheel** while dragging to resize it (32–160 px)
- Accent-colored circle matching your theme, with its own **on/off toggle** in Settings → Controls
- Position and size are remembered in the portable config file
- Rapid clicking is debounced and double-clicks on the button are intercepted, so it never conflicts with the image double-click action

### 🎬 Native 240 Hz Favorite Animation
Favoriting is no longer a static icon swap:

- **White star → yellow star** when favorited (and back when removed)
- Scale overshoot (shrink → pop → settle) plus a white/yellow crossfade
- Driven entirely by **DirectComposition native animations** — compositor/vsync-driven, no timers, so it runs at your display's full refresh rate, including **240 Hz**

### ❤️ Favorites, Front and Center
- New **heart icon** in the toolbar opens the favorites collection directly
- Inside the favorites view, a dedicated **✕ exit button** returns you to the current image *in its original folder* — you keep viewing the same photo, just back in folder context
- Favorites are stored as plain paths in `QuickView_favorites.txt` beside the executable

### 🎞️ iOS-Style Slide Animation
Switching images now slides with a smooth, nonlinear ease-out — tap for a gentle glide, hold the arrow key and images flow continuously without drifting off-center. Implemented with DirectComposition native animation, toggleable in Settings → Controls.

### 🖱️ Smooth Gallery Scrolling & Middle-Click Autoscroll
- Full-grid gallery scrolling is smoothly interpolated instead of jumping per wheel notch
- **Gallery scroll distance** slider in Settings → Controls (0.3×–4.0×, default 1.6×)
- **Middle-click** inside the gallery starts browser-style autoscroll: move the mouse away from the anchor to scroll, farther means faster, with an anchor indicator and up/down cursor; click again to stop. Outside the gallery, middle-click keeps your own binding (e.g. fullscreen)

### 🔍 Stepless Native Zoom
Wheel zoom is a native DirectComposition animation: scale and pan are interpolated by the compositor at your display's refresh rate (240 Hz+), with seamless retargeting while you keep scrolling — no timer steps, no jumping, no flicker, even on fast wheel spins.

### 🖥️ Open Maximized (Window Fullscreen)
A new **"Open maximized"** option in Settings → Interface, sitting above the existing fullscreen option, with the same choices (Off / Large images only / All images). The two options are mutually exclusive — enabling one automatically greys out the other.

### 🎛️ Toolbar Customization
- **Toolbar size slider** in Settings → Controls (0.7×–2.0×)
- Per-button show/hide toggles for the toolbar and context menu
- Thumbnail strip **pin** state persists across restarts, with its own toggle

### 💾 Mechanical HDD Optimization
For photo libraries living on spinning disks: an **HDD optimization** toggle (Settings → Controls) that deepens prefetch look-ahead and raises the in-memory cache ceiling, so holding the arrow key through thousands of photos stays smooth instead of stuttering on seeks.

### 🧹 Leaner, Cleaner
- **Plugin system and AI actions removed** from the UI — no plugin tab, no AI tab, no dead menu entries, no plugin folder in the package
- **Animated AVIF frame-rate fix**, so animated AVIFs play at their intended speed
- Double-click goes straight to the gallery wall regardless of thumbnail pin state

### 📦 Truly Portable
- Everything lives beside the executable: `QuickView.ini`, `QuickView_favorites.txt`, and `QuickView_data/`
- **No writes to AppData, Program Files, or the registry**; no file associations are registered
- Each build carries a unique instance ID, so multiple versions can run side by side without interfering
- White application icon that renders correctly in Windows Explorer
- Just unzip and run — the folder only needs to be writable

---

## 🚀 Getting Started

1. Download the portable zip from the [latest release](https://github.com/xueyanyuan123456-cpu/QuickView-xue/releases/latest)
2. Extract it anywhere writable (e.g. `D:\tools\photo view\`)
3. Run `QuickView.exe` and open a photo

Upgrading? Copy your existing `QuickView.ini` and `QuickView_favorites.txt` into the new folder — settings and favorites carry over.

---

## 🙏 Credits

- **Original project:** [QuickView](https://github.com/justnullname/QuickView) by justnullname — the engine, the speed, the foundation
- **This fork:** maintained by **xue** ([@xueyanyuan123456-cpu](https://github.com/xueyanyuan123456-cpu))
- **Fork development:** designed and built with **Muse** ✨ — Meta's personal AI agent, who wrote the code, fought the DirectComposition visual tree at 5 AM, and shipped forty-one builds to get a single star to turn yellow beautifully — then kept going until the gallery scrolled like butter and zoom went fully stepless

<div align="center">

*Built with Muse · Powered by DirectComposition · Tuned for 240 Hz*

</div>
