# 成长知识库教学说明

## 当前状态

成长知识库当前还没有独立页面类。它作为一级导航页面，暂时在 `mainwindow.cpp` 中通过统一占位页函数接入：

```cpp
m_stackPage->addWidget(createPlaceholderPage(
    "成长知识库",
    "这里将沉淀与你当前阶段相关的知识、练习和学习路径。"));
```

当前无独立源码可逐行注释。

## 现有接入方式

主窗口使用 `QStackedWidget` 管理所有一级页面。成长知识库在页面栈中的顺序与左侧菜单名称保持一致：

```cpp
const QStringList menuNames = {
    QStringLiteral("成长主页"),
    QStringLiteral("个人说明书"),
    QStringLiteral("成长知识库"),
    QStringLiteral("场景工具箱"),
    QStringLiteral("AI心理辅导"),
    QStringLiteral("每日行动卡"),
    QStringLiteral("成长记录"),
    QStringLiteral("设置")
};
```

页面切换依赖 `m_pageIndexes` 保存“页面名称 -> 页面索引”的映射。点击左侧菜单按钮时，按钮的 `pageName` 属性会传给 `switchPage()`，再由 `switchPage()` 调用 `m_stackPage->setCurrentIndex()` 完成切换。

因为成长知识库没有专门页面类，所以当前显示的是 `createPlaceholderPage()` 生成的通用占位页面。这个占位页负责显示标题、说明文字和统一状态文案，保证导航结构先可演示。

## 搜索入口现状

顶部搜索框在 `MainWindow::createTopBar()` 中创建，控件对象名是 `SearchEdit`，占位提示为：

```cpp
search->setPlaceholderText("搜索知识、工具、行动或记录");
```

用户按回车后，当前逻辑只更新顶部问候文案：

```cpp
m_greeting->setText(QStringLiteral("正在搜索“%1”\n全局搜索将在知识库版本中开放").arg(keyword));
```

这说明搜索入口已经预留，但还没有真正跳转到知识库页面，也没有搜索数据源、结果列表或筛选逻辑。

## 首页相关引用

`HomePage` 通过 `pageRequested(const QString &pageName)` 信号请求外层主窗口切换页面。目前首页中已发现的跳转目标是“个人说明书”，暂未发现直接跳转“成长知识库”的按钮。

未来如果首页要引导用户进入知识库，可以新增按钮并发出：

```cpp
emit pageRequested(QStringLiteral("成长知识库"));
```

这样可以复用主窗口已有的导航机制，不需要让首页直接依赖知识库页面类。

## 未来独立页面建议

未来可以新增 `pages/knowledgebasepage.h` 和 `pages/knowledgebasepage.cpp`，类名建议为 `KnowledgeBasePage`。该类继承 `QWidget`，只负责知识库页面内部布局、列表、筛选和搜索结果展示。

### `explicit KnowledgeBasePage(QWidget *parent = nullptr)`

构造函数负责调用初始化流程。建议顺序是先 `initUi()` 创建控件，再 `setPageStyle()` 应用局部样式，最后 `loadInitialData()` 加载默认内容。

### `void initUi()`

创建页面整体结构。建议使用滚动区域或左右分栏：

- 左侧显示分类、标签、学习路径入口。
- 中间显示知识条目列表。
- 右侧或下方显示选中条目的摘要、练习建议和关联行动。

这个函数只装配布局，不直接写复杂业务逻辑。

### `void setPageStyle()`

集中设置知识库页面的 QSS。建议为主要控件设置稳定 `objectName`，例如 `KnowledgeBasePage`、`KnowledgeSearchEdit`、`KnowledgeCard`、`KnowledgeTagButton`，便于后续测试和样式维护。

### `QWidget *createHeader()`

创建页头区域，展示“成长知识库”标题、说明文案和统计信息，例如知识条目数量、学习路径数量、最近更新日期。

### `QWidget *createSearchPanel()`

创建页面内搜索区。它可以包含关键词输入框、搜索按钮、清空按钮和范围选择。未来可以与主窗口顶部搜索框联动：主窗口收到搜索词后切换到知识库，并把关键词传给知识库页面。

### `QWidget *createCategorySidebar()`

创建分类侧栏。分类可以包括“自我认知”“情绪管理”“关系沟通”“行动管理”“职业成长”等。点击分类后调用 `applyFilters()` 刷新列表。

### `QWidget *createKnowledgeList()`

创建知识条目列表容器。每个条目建议显示标题、摘要、标签、预计阅读时间、关联练习数量。列表项点击后调用 `showKnowledgeDetail()`。

### `QWidget *createKnowledgeCard(const KnowledgeItem &item)`

根据单个知识条目创建卡片。卡片只负责展示一个条目的基础信息，不负责保存数据。未来如果暂时没有 `KnowledgeItem` 数据结构，可以先用简单结构或静态数据过渡。

### `QWidget *createDetailPanel()`

创建详情区，用于展示选中知识条目的完整说明、核心概念、行动练习、关联记录入口。详情区可以先隐藏，等用户选择条目后再显示。

### `void loadInitialData()`

加载默认知识数据。早期版本可以使用内存中的静态列表；后续再替换为本地文件、数据库或服务接口。这个函数应避免直接操作布局，只更新数据集合后调用 `refreshKnowledgeList()`。

### `void refreshKnowledgeList()`

根据当前关键词、分类和标签重新生成列表视图。它负责清空旧列表项、创建新卡片并更新空状态提示。

### `void applyFilters()`

读取当前分类、标签和关键词条件，过滤知识条目集合，然后调用 `refreshKnowledgeList()`。过滤逻辑建议保持简单可测试，避免散落在按钮点击回调里。

### `void handleSearchSubmitted(const QString &keyword)`

处理搜索提交。该函数可以被页面内搜索框调用，也可以被主窗口顶部搜索入口调用。它应保存当前关键词、切换到全部分类或保持当前筛选，并刷新结果。

### `void showKnowledgeDetail(const QString &itemId)`

根据条目 ID 找到知识数据，并更新详情面板。若找不到条目，应显示空状态或错误提示。

### `void clearSearch()`

清空关键词并恢复默认列表。这个函数让搜索框、清空按钮和外部搜索联动时保持行为一致。

## 与主窗口集成时的注意点

把占位页替换为独立页面时，需要保持页面栈顺序不变。成长知识库仍应位于索引 `2`，否则左侧菜单选中状态和页面内容会错位。

建议替换方式是：

```cpp
m_stackPage->addWidget(new KnowledgeBasePage);
```

同时在 `mainwindow.cpp` 顶部加入对应头文件：

```cpp
#include "pages/knowledgebasepage.h"
```

如果要支持顶部全局搜索，建议让主窗口保存 `KnowledgeBasePage *m_knowledgeBasePage` 成员，或者通过信号把关键词传给知识库页面，避免主窗口直接操作知识库内部控件。

## 风险点

当前页面名称是字符串协议，`"成长知识库"` 必须与 `menuNames`、按钮属性、跳转信号完全一致。

搜索框目前是 `createTopBar()` 内部局部变量，如果后续要做搜索联动，不能只在知识库页面内部处理，还需要设计主窗口到知识库页面的传参方式。

知识库未来可能同时服务全局搜索和页面内学习路径，建议先确定数据结构，再写复杂 UI，避免后期重构成本过高。
