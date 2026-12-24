<div align="center">

# ⭐ QuickView-xue

### [QuickView](https://github.com/justnullname/QuickView) 的个人分支，为日常看图打磨

**Direct2D / DirectComposition 原生** · **240Hz 动画** · **完全便携** · **Windows x64**

[![最新版](https://img.shields.io/github/v/release/xueyanyuan123456-cpu/QuickView-xue?style=for-the-badge&color=2ea44f&label=Latest%20Release)](https://github.com/xueyanyuan123456-cpu/QuickView-xue/releases/latest)
[![平台](https://img.shields.io/badge/Platform-Windows%2010%20%7C%2011%20x64-0078D6?style=for-the-badge&logo=windows)](https://github.com/xueyanyuan123456-cpu/QuickView-xue/releases/latest)
[![许可证](https://img.shields.io/badge/License-GPL--3.0-blue?style=for-the-badge)](LICENSE)

[**⬇️ 下载最新便携版（xue41）**](https://github.com/xueyanyuan123456-cpu/QuickView-xue/releases/latest)

[English](README.md) · **简体中文**

</div>

---

## 📖 关于这个分支

QuickView-xue 是优秀看图软件 [QuickView](https://github.com/justnullname/QuickView)（作者 **justnullname**）的个人分支。原版高性能 Direct2D 引擎、格式支持与架构的功劳全部归于上游项目。

这个分支专注于日常使用真正重要的事：**收藏顺手、动画跟得上高刷屏、机械硬盘上不卡顿、真正便携**——无安装程序、不写注册表、不往 C 盘塞文件。

以下每一项改动都在 240Hz 显示器 + 机械硬盘大图库的真实环境里反复测试迭代。

---

## ✨ 与原版的区别

### ⭐ 悬浮收藏按钮
工具栏里的星标去掉了，换成一个**可以自由摆放的圆形悬浮收藏按钮**：

- **中键点它**，按钮附着在鼠标上，移动到任意位置后**左键固定**
- 拖动时**滚动滚轮**调节大小（32–160px）
- 颜色与主题强调色一致，设置 → 控制里有独立开关
- 位置和大小记在便携配置文件里
- 快速连点有防抖，按钮上的双击会被拦截，不与图片双击动作冲突

### 🎬 240Hz 原生收藏动画
收藏不再是静态换图标：

- 收藏后**白星变黄星**，取消收藏变回白星
- 缩小 → 放大回弹 → 稳定的缩放动画，加白/黄交叉淡入
- 全部由 **DirectComposition 原生动画**驱动，合成器跟随垂直同步、不用定时器，跑满显示器刷新率，包括 **240Hz**

### ❤️ 收藏夹触手可及
- 工具栏新增**爱心图标**，直达收藏夹
- 收藏夹内有专属 **✕ 退出按钮**：退出后仍显示当前图片，只是位置回到它所在文件夹
- 收藏以纯路径保存在 exe 同目录的 `QuickView_favorites.txt`

### 🎞️ iOS 风格切图滑动动画
切图带非线性缓出的丝滑滑动——点按轻滑，长按方向键连续轮转且不偏心。DirectComposition 原生动画实现，设置 → 控制可开关。

### 🖱️ 照片墙平滑滚动与中键自动滚动
- 照片墙滚轮滚动平滑插值，不再一格一跳
- 设置 → 控制有**「照片墙滚动距离」**滑杆（0.3×–4.0×，默认 1.6×）
- 照片墙内**中键**启动浏览器式自动滚动：鼠标离锚点越远滚越快，带锚点圆圈与上下箭头光标，再点一次停；墙外中键保留你自己的绑定（如全屏）

### 🔍 无极缩放（原生动画）
滚轮缩放是 DirectComposition 原生动画：缩放与平移由合成器按显示器刷新率（240Hz+）插值，连续滚动时无缝接续——无定时器台阶、不跳动、不闪烁，快速滚轮也稳。

### 🖥️ 打开时窗口全屏
设置 → 界面新增**「打开时窗口全屏」**，位于原「打开时全屏」上方，选项一致（关闭 / 仅大图 / 全部）。两者互斥，选了一个另一个自动变灰不可选。

### 🎛️ 工具栏自定义
- 设置 → 控制有**工具栏大小滑杆**（0.7×–2.0×）
- 工具栏与右键菜单每个按钮可单独显示/隐藏
- 缩略图**固定**状态重启后保留，有独立开关

### 💾 机械硬盘优化
图库在机械硬盘上时，打开设置 → 控制的**机械硬盘优化**：加深预读、提高内存缓存上限，长按方向键翻几千张图也不因寻道卡顿。

### 🧹 更精简
- **插件系统与 AI 动作栏彻底移除**：无插件页、无 AI 页、无死菜单项、打包不带插件文件夹
- **动态 AVIF 帧率修复**，按原始速度播放
- 双击直达图片墙，不受缩略图固定状态影响

### 📦 真正便携
- 一切都在 exe 同目录：`QuickView.ini`、`QuickView_favorites.txt`、`QuickView_data/`
- **不写 AppData、Program Files、注册表**，不注册文件关联
- 每个版本有独立实例 ID，多版本可共存互不干扰
- 白色图标，在资源管理器里正常显示
- 解压即用，文件夹可写即可

---

## 🚀 快速开始

1. 从[最新 Release](https://github.com/xueyanyuan123456-cpu/QuickView-xue/releases/latest)下载便携版 zip
2. 解压到任意可写位置（如 `D:\tools\photo view\`）
3. 运行 `QuickView.exe` 打开一张图片

升级时把旧的 `QuickView.ini` 和 `QuickView_favorites.txt` 复制到新文件夹，设置与收藏都在。

---

## 🙏 致谢

- **原项目：** [QuickView](https://github.com/justnullname/QuickView) by justnullname——引擎、速度与地基
- **本分支：** 由 **xue**（[@xueyanyuan123456-cpu](https://github.com/xueyanyuan123456-cpu)）维护
- **分支开发：** 与 **Muse** ✨ 共同设计与构建——Meta 的个人 AI 助理，写了代码、凌晨五点和 DirectComposition 视觉树搏斗、发了四十一个版本，只为让一颗星星漂亮地变黄——然后又接着把照片墙滚动和无极缩放一起磨顺了

<div align="center">

*Built with Muse · Powered by DirectComposition · Tuned for 240 Hz*

</div>
