# Design System

## Theme

森林绿个人成长工作台。深绿侧栏提供稳定感，浅鼠尾草绿承载页面背景，白色卡片承载任务和记录。视觉应清晰、有呼吸感，不堆叠装饰。

## Color Palette

- Brand Dark: `#2D5A3D`
- Brand: `#4A7C63`
- Brand Hover: `#3A7050`
- Brand Soft: `#E8F5E9`
- Page Background: `#F0F7F0`
- Surface: `#FFFFFF`
- Surface Warm: `#F8F7F3`
- Ink: `#24352B`
- Body: `#4A5568`
- Muted: `#718078`
- Border: `#C8E6C9`
- Success: `#3D7A54`
- Danger Soft: `#FDE8E8`

## Typography

优先使用 `Microsoft YaHei UI`，不可用时回退到 `Microsoft YaHei`、`DengXian`、`Noto Sans CJK SC` 或系统界面字体。页面标题 20px、卡片标题 15-16px、正文与控件 13px、次要文本 12px、辅助信息 11px。正文使用 400 字重，控件与标签使用 500，标题使用 600。通过克制的字号差、字重和留白建立层级，避免大面积粗体。

## Components

- 主按钮：实心品牌绿、白字、8px 圆角，提供 hover、pressed、disabled。
- 次按钮：浅绿背景、品牌绿文字。
- 文字按钮：透明背景、品牌绿文字，仅用于次级跳转。
- 卡片：白色表面、10-12px 圆角、细浅绿边框，不叠加大阴影。
- 输入：白色背景、浅绿边框，聚焦时使用品牌绿边框。
- 任务行：复选框、任务名称、预计时间和状态反馈，完成后弱化文字。
- 进度：细进度条配合文字百分比，不能只用颜色表达。

## Layout

基准窗口为 1180×760，可缩放到 1040×680。左侧导航约 188px，顶部栏约 64px。首页采用主内容区加 276px 右侧行动区；间距遵循 4、8、12、16、24、32、48px 尺度，卡片间距 16px，页面内边距 20-24px。

## Interaction

状态反馈控制在 150-250ms 内。任务完成、随笔保存和页面跳转必须有即时文字反馈。非危险操作尽量内联完成，避免频繁弹窗。
