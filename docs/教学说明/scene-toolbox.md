# 场景工具箱教学说明

## 当前页面接入状态

`场景工具箱` 已经作为一级导航页面接入主窗口，但当前还没有独立页面类。

现有接入位置在 `mainwindow.cpp`：

- `menuNames` 中包含 `场景工具箱`，因此左侧导航会显示这一项。
- 页面栈中通过 `createPlaceholderPage("场景工具箱", ...)` 创建占位页。
- `switchPage()` 可以根据页面名切换到对应索引；对于尚未定制问候语的页面，会显示“这个模块正在逐步完善”。

当前占位页代码形态如下：

```cpp
m_stackPage->addWidget(createPlaceholderPage(
    "场景工具箱",
    "遇到焦虑、拖延、沟通或决策问题时，可以在这里快速找到结构化工具。"));
```

也就是说，用户现在可以从左侧导航进入 `场景工具箱`，但看到的是统一占位页，还不是完整的结构化工具页面。

当前无独立源码可逐行注释。

## 已有相关代码引用

项目中与工具箱主题相关的关键词目前分散在其他页面中：

- `mainwindow.cpp`：左侧导航和占位页文案中直接出现 `场景工具箱`。
- `mainwindow.cpp`：最近记录示例中有 `情绪复盘：焦虑应对`。
- `pages/aicounselingpage.cpp`：AI 心理辅导页包含 `焦虑`、`拖延`、`关系困扰` 等状态选项，并提供结构化对话总结。
- `pages/personintroaiinsightpage.cpp`：AI 深度解读中包含与拖延、自我解释相关的示例文案。
- `pages/personintrovaluespage.*`：价值观页中已有“冲突决策”工作流，可作为未来决策工具的交互参考。

这些代码能提供产品语气和结构化流程参考，但它们不属于 `场景工具箱` 的独立源码。本任务不修改这些文件。

## 现有占位接入方式

主窗口使用 `QStackedWidget` 管理所有一级页面。`场景工具箱` 在页面栈中的顺序与左侧菜单名称保持一致：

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

页面切换依赖 `m_pageIndexes` 保存“页面名称 -> 页面索引”的映射。左侧菜单按钮保存 `pageName` 动态属性，点击按钮时调用 `switchPage(button->property("pageName").toString())`。

`场景工具箱` 当前位于一级导航第 4 项，对应页面栈索引 `3`。未来替换成独立页面时，必须保持这个顺序不变，否则左侧菜单选中状态和实际页面内容会错位。

因为当前没有专门页面类，所以显示内容由 `createPlaceholderPage()` 统一生成。这个函数会创建：

- `PlaceholderPage`：占位页根控件。
- `PlaceholderPanel`：居中的提示面板。
- `PlaceholderTitle`：页面标题。
- `PlaceholderDescription`：页面说明文案。
- `PlaceholderStatus`：统一状态文案。

## 未来独立页面建议

未来可以新增：

- `pages/scenetoolboxpage.h`
- `pages/scenetoolboxpage.cpp`

页面类建议命名为 `SceneToolboxPage`，继承 `QWidget`。它只负责场景工具箱内部布局、工具选择、步骤引导和结果整理，不直接管理主窗口导航。

### `explicit SceneToolboxPage(QWidget *parent = nullptr)`

构造函数负责启动页面初始化流程。推荐顺序是先调用 `initUi()` 创建控件，再调用 `setPageStyle()` 应用局部样式，最后调用 `loadToolDefinitions()` 加载内置工具数据。

构造函数不建议写大量控件创建代码，这样后续教学注释和维护会更清楚。

### `void initUi()`

创建页面整体布局。建议沿用项目已有完整页面的模式：

- 根布局无外边距。
- 使用 `QScrollArea` 承载内容画布。
- 内容画布使用 `UiMetrics::PageHorizontal`、`UiMetrics::PageTop`、`UiMetrics::PageBottom` 等尺寸令牌。
- 页面内部由页头、工具分类区、工具列表区、工具详情区或步骤引导区组成。

这个函数只负责搭建框架，不直接写每个工具的业务算法。

### `void setPageStyle()`

集中设置场景工具箱页面的 QSS。建议为核心控件设置稳定 `objectName`，例如：

- `SceneToolboxPage`
- `SceneToolboxScrollArea`
- `SceneToolboxCanvas`
- `SceneToolboxHeader`
- `SceneToolCard`
- `SceneToolStepCard`
- `SceneToolPrimaryButton`

稳定对象名可以服务样式维护和后续 smoke test。

### `QWidget *createHeader()`

创建页面头部，展示 `场景工具箱` 标题、说明文案和当前工具数量。

页头文案可以延续当前占位描述：当用户遇到焦虑、拖延、沟通或决策问题时，可以快速找到结构化工具。

### `QWidget *createCategoryBar()`

创建工具分类入口。初期建议包含这些分类：

- 情绪应对
- 拖延启动
- 沟通表达
- 决策澄清

每个分类按钮可以加入 `QButtonGroup`，保持单选状态。点击后调用 `applyCategoryFilter()` 刷新工具列表。

### `QWidget *createToolGrid()`

创建工具卡片列表容器。每张卡片展示一个结构化工具，例如：

- 焦虑拆解
- 十分钟启动
- 边界表达
- 二选一决策

工具列表可以先使用静态数据，后续再抽成独立数据结构或本地配置。

### `QWidget *createToolCard(const SceneToolDefinition &tool)`

根据单个工具定义创建卡片。卡片建议显示：

- 工具名称
- 适用场景
- 预计用时
- 输出结果，例如“得到一个下一步行动”或“生成一段沟通表达”

点击卡片后调用 `selectTool(tool.id)`，不要在卡片内部直接重建整个页面。

### `QWidget *createGuidePanel()`

创建右侧或下方的步骤引导面板。用户选择工具后，这里展示该工具的说明、步骤输入区和结果整理区。

如果没有选择任何工具，可以显示空状态，例如“选择一个工具开始”。

### `QWidget *createStepList(const SceneToolDefinition &tool)`

根据工具定义创建步骤列表。每个步骤可以包含标题、提示问题和输入框。

例如“焦虑拆解”可以拆成：

1. 写下正在担心的事情。
2. 区分事实、猜测和最坏预期。
3. 选择一个今天能完成的小行动。

### `QWidget *createStepEditor(const SceneToolStep &step)`

创建单个步骤输入区。它可以包含步骤标题、说明文案和 `QPlainTextEdit`。

该函数只负责单步 UI，不负责保存所有步骤结果。

### `QWidget *createResultPanel()`

创建结果整理区。用户完成步骤后，可以把输入内容整理成一段行动建议、沟通表达或决策结论。

未来可以在这里加入“保存到成长记录”按钮，但保存逻辑应交给成长记录模块或共享数据服务，不建议直接写死在工具箱页面里。

### `void loadToolDefinitions()`

加载工具定义。早期可以使用 C++ 静态数组或 `QVector` 写入内置工具；后续再考虑从 JSON、数据库或远端配置加载。

工具定义建议包含：

```cpp
struct SceneToolDefinition
{
    QString id;
    QString title;
    QString category;
    QString description;
    QString estimatedTime;
    QVector<SceneToolStep> steps;
};
```

### `void applyCategoryFilter()`

根据当前选中的分类筛选工具列表，然后调用 `refreshToolGrid()` 更新界面。

筛选逻辑应集中在这个函数里，避免散落在多个按钮点击回调中。

### `void refreshToolGrid()`

根据当前工具集合重新生成卡片列表。它负责清理旧卡片、创建新卡片，并在没有结果时显示空状态。

如果未来支持搜索工具，也可以让搜索条件与分类条件在这里共同生效。

### `void selectTool(const QString &toolId)`

根据工具 ID 找到工具定义，保存当前选中工具，并刷新步骤引导面板。

如果找不到对应工具，应显示空状态或错误提示，而不是让页面保持半更新状态。

### `void updateStepAnswer(const QString &stepId, const QString &answer)`

保存用户在某一步中的输入。早期可以保存在内存中的 `QHash<QString, QString>`，后续再考虑持久化。

这个函数的意义是让输入框变化和页面状态更新有统一入口。

### `void generateResultSummary()`

把用户填写的步骤答案整理成结果文案。

例如：

- 焦虑工具输出“事实 / 猜测 / 下一步行动”。
- 拖延工具输出“十分钟启动动作”。
- 沟通工具输出“一段边界表达草稿”。
- 决策工具输出“选择标准和当前倾向”。

初期可以使用模板拼接，不需要马上接入 AI。

### `void resetCurrentTool()`

清空当前工具的输入和结果，让用户重新开始。

这个函数可以被“重新填写”按钮调用，也可以在切换工具时按需调用。

## 与主窗口集成时的注意点

未来把占位页替换为独立页面时，需要在 `mainwindow.cpp` 中保持页面栈顺序：

```cpp
m_stackPage->addWidget(new SceneToolboxPage);
```

它仍然必须位于 `成长知识库` 后、`AI心理辅导` 前，也就是索引 `3`。

同时需要在 `CMakeLists.txt` 中加入新页面文件：

```cmake
pages/scenetoolboxpage.h pages/scenetoolboxpage.cpp
```

如果首页或其他页面要跳转到工具箱，应继续使用已有的页面请求协议：

```cpp
emit pageRequested(QStringLiteral("场景工具箱"));
```

这样可以避免业务页面直接依赖主窗口内部的 `QStackedWidget`。

## 风险点

当前页面名称是字符串协议，`"场景工具箱"` 必须与 `menuNames`、按钮属性和跳转信号完全一致。

场景工具箱和 AI 心理辅导存在主题重叠。工具箱更适合做确定步骤、模板化输出和本地结构化练习；AI 心理辅导更适合做对话式支持。后续实现时应避免两个页面功能完全重复。

沟通、决策、拖延等工具未来可能需要保存结果到成长记录。建议先定义清楚跨模块数据接口，再加入保存按钮，避免页面之间直接互相包含头文件。

当前任务只完成教学文档，不修改页面源码。
