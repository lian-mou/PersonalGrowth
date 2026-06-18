# 每日行动卡教学说明

## 当前页面接入状态

`每日行动卡` 已经作为一级导航页面接入主窗口，但当前还没有独立页面类。

现有接入位置在 `mainwindow.cpp`：

- `startupPages` 中包含 `每日行动卡`，因此设置页可以把它作为启动页候选项。
- `menuNames` 中包含 `每日行动卡`，因此左侧导航会显示这一项。
- 页面栈中通过 `createPlaceholderPage("每日行动卡", ...)` 创建占位页。
- `switchPage()` 可以根据页面名切换到对应索引；对于尚未定制问候语的页面，会显示“这个模块正在逐步完善”。

也就是说，当前用户可以从导航进入 `每日行动卡`，但看到的是统一占位页，不是完整的任务管理页面。

## 首页已有的今日行动摘要

虽然一级页面仍是占位页，但 `HomePage` 已经实现了一个可交互的今日行动摘要卡。相关声明在 `homepage.h`，实现集中在 `homepage.cpp`。

核心函数如下：

- `createActionCard()`：创建首页右侧的“今日行动”卡片，包含日期、完成徽标、行动使命、进度条、三条任务和鼓励文案。
- `createTaskRow(const QString &title, const QString &meta, bool checked)`：创建单条任务行，包含自绘复选框、任务标题、任务元信息，并把复选框加入 `m_actionChecks`。
- `updateActionProgress()`：统计 `m_actionChecks` 中已勾选任务数量，刷新进度条、`0/3` 徽标和完成提示文案。

相关成员如下：

- `QVector<QCheckBox *> m_actionChecks`：保存今日任务复选框，用于统一统计完成进度。
- `QProgressBar *m_todayProgressBar`：显示今日行动完成度。
- `QLabel *m_todayProgressText`：显示“尚未开始”“已完成 N 项”等状态文案。
- `QLabel *m_completionBadge`：显示完成数量，例如 `2/3`。

首页当前的行动数据是写死在 `createActionCard()` 里的三条任务：

- 睡前做一次情绪卸载
- 写下一句边界表达
- 整理本周一笔支出

这些任务只在首页运行时存在，没有独立数据模型，也没有持久化为每日任务记录。

## 当前没有可逐行注释的独立页面源码

目前项目中没有 `DailyActionPage`、`dailyactionpage.cpp` 或类似的独立每日行动卡页面源码。因此，本模块暂时无法对“每日行动卡页面”做逐行教学注释。

如果需要教学注释，只能注释首页里的今日行动摘要实现。但这部分属于 `HomePage` 页面负责人维护范围。为避免职责冲突，本任务不修改 `homepage.cpp` 或 `homepage.h`，只在本文档中说明现有结构和未来实现建议。

## 未来独立页面建议

后续可以新增独立页面类，例如：

- `pages/dailyactionpage.h`
- `pages/dailyactionpage.cpp`

页面类可以命名为 `DailyActionPage`，职责是管理完整的每日行动流程，而首页只展示摘要。

推荐拆分以下函数：

- `initUi()`：创建滚动区、页面标题、今日概览、任务列表和复盘区域。
- `setPageStyle()`：集中设置每日行动卡页面的 QSS，避免样式散落。
- `createHeader()`：创建页面标题、日期和今日状态摘要。
- `createTodaySummary()`：创建今日完成度、剩余任务数量和鼓励文案。
- `createTaskList()`：创建任务列表容器。
- `createTaskRow(const DailyAction &action)`：创建单条任务行。
- `createComposer()`：创建新增任务输入区。
- `createReviewPanel()`：创建今日复盘或行动反馈区域。
- `loadActions()`：从本地存储或数据服务加载今日任务。
- `saveActions()`：保存任务勾选状态、排序和新增内容。
- `addAction()`：新增一条行动任务。
- `toggleAction(int index, bool completed)`：切换任务完成状态。
- `updateProgress()`：刷新完成度、徽标和状态文案。

如果后续引入数据结构，可以先用轻量结构体承载任务状态：

```cpp
struct DailyAction
{
    QString title;
    QString category;
    int minutes = 0;
    bool completed = false;
};
```

再进一步可以把数据读写抽到独立服务，例如 `DailyActionStore`，这样首页和每日行动卡可以共享同一份行动数据：

- 首页负责展示今日三条关键行动摘要。
- 每日行动卡负责完整增删改查、完成状态和复盘。
- 数据服务负责持久化和读取，避免两个页面各自维护一套状态。

## 与首页摘要的协作方式

未来实现时，不建议直接复制 `HomePage::createActionCard()` 的代码到新页面。更稳妥的做法是先抽出共享数据，再让两个页面各自负责不同展示层级。

推荐关系：

- `DailyActionPage`：完整任务管理页。
- `HomePage`：只显示摘要卡片和入口。
- `DailyActionStore` 或等价服务：保存每日任务、完成状态和复盘内容。

这样可以避免首页勾选了任务，但每日行动卡页面没有同步，或者每日行动卡新增任务后首页仍显示旧数据的问题。

## 实现顺序建议

1. 新建 `DailyActionPage` 类，先用静态数据还原首页已有三条任务。
2. 在 `mainwindow.cpp` 中用 `DailyActionPage` 替换当前 `每日行动卡` 占位页。
3. 添加基础烟雾测试，确认左侧导航能进入每日行动卡页面。
4. 抽出共享数据结构，让首页摘要和每日行动卡读取同一份任务数据。
5. 再加入新增任务、删除任务、编辑任务、复盘记录和本地持久化。

当前任务只完成教学文档，不修改页面源码。
