# 个人说明书 PersonIntro 教学说明

本文面向刚开始阅读 Qt/C++ 项目的同学，说明“个人说明书”模块每个主要实现函数如何工作、数据怎样流动、界面为什么这样组织，以及哪些内容会写入本地 `QSettings`。

## 模块整体结构

`PersonIntroPage` 是聚合容器，负责页头、页签和五个子页面的装配。它不直接管理每个表单控件，而是通过子页面暴露的查询函数和 Qt 信号完成协作。

五个子页面分别是：

- `PersonIntroOverviewPage`：自我总览，记录今日状态、应对手册、成长证据和下一步行动。
- `PersonIntroStoryPage`：人生事迹，用时间线维护成长事件。
- `PersonIntroValuesPage`：价值观提取，完成价值选择、排序、证据、冲突和宣言。
- `PersonIntroHealthPage`：健康状态，记录评分、恢复行动、健康底线和恢复手册。
- `PersonIntroAiInsightPage`：AI 深度解读，读取授权后的本地摘要，生成本地或远程 AI 报告，并保存到成长记录。

公共工具在 `personintropage_p.h` 中，包括创建标签、创建按钮、访问统一 `QSettings`、清空动态布局、编辑器高度自适应和状态标签刷新。

## PersonIntroPage

### `PersonIntroPage::PersonIntroPage`

构造函数按固定顺序完成三件事：先调用 `initUi()` 创建页面结构，再调用 `setPageStyle()` 应用集中样式，最后切到默认页签并计算完成度。这样做可以保证控件先存在，再被样式和状态更新使用。

### `initUi`

这个函数建立整个“个人说明书”的页面骨架。外层是 `QScrollArea`，里面的 `IntroCanvas` 使用垂直布局。布局先放公共页头，再放页签栏，最后放 `QStackedWidget`。

`QStackedWidget` 中按顺序加入五个子页：自我总览、人生事迹、价值观提取、健康状态、AI 深度解读。页签按钮的索引和页面栈索引保持一致，所以点击页签时只需要传递整数索引。

这里还连接了子页面信号：

- 总览页请求跳转页签时，调用 `switchTab`。
- 总览、故事、价值观、健康页内容变化时，调用 `updateCompletion`。
- 总览页进入或退出编辑模式时，调用 `updateProfileStatus`。
- 总览页保存资料后，调用 `handleProfileSaved`。

### `createPageHeader`

页头显示模块标题、完成度、更新时间、保存状态和“编辑说明书”按钮。更新时间从 `personIntro/profile/lastSaved` 读取。编辑按钮不自己保存数据，而是调用总览页的 `toggleEditMode()`，把具体表单保存逻辑留在总览页。

### `createTabBar`

页签栏创建五个互斥按钮，并将按钮加入 `QButtonGroup`。每个按钮的 id 就是页面索引。`idClicked` 信号连接到 `switchTab`，所以点击按钮后页面栈会切换到对应子页。

### `switchTab`

先检查索引是否合法，再调用 `m_contentStack->setCurrentIndex(index)` 切换页面。之后同步按钮选中状态，保证页面显示和页签视觉状态一致。

### `updateCompletion`

完成度来自“总览手册已填写字段数 + 故事是否有内容 + 价值观是否达标 + 健康是否达标”。总览页负责返回手册字段总数和已填数量，其他专题页只提供 `hasContent()`。计算后同时更新总览页内的进度条和公共页头百分比。

### `updateProfileStatus`

这个函数把总览页的编辑状态映射到页头。进入编辑时按钮显示“保存修改”，状态显示“编辑中，修改尚未保存”；退出编辑后恢复“编辑说明书”和“内容保存在本机”。

### `handleProfileSaved`

资料保存成功后，更新页头状态、更新时间，并重新计算完成度。它不直接写 `QSettings`，保存动作已经由总览页完成。

## 公共私有工具

### `makeLabel`

创建 `QLabel`，设置可选 objectName，并启用自动换行。objectName 是 QSS 和测试定位控件的重要协议。

### `makeButton`

创建 `QPushButton`，设置 objectName 和手型光标。按钮样式由 objectName 决定，例如 `PrimaryButton`、`SecondaryButton`、`TextButton`。

### `profileSettings`

返回统一的 `QSettings("Sequence", "PersonalGrowthSystem")`。个人说明书、AI 引擎、设置页都使用同一组织名和应用名，因此数据能在模块间共享。

### `clearLayout`

递归清理动态布局里的控件和子布局。故事时间线、价值观证据列表、健康节律列表都需要根据持久化数据重新生成，清理函数可以避免旧控件残留。

### `updateEditorHeight`

根据 `QPlainTextEdit` 的文档高度调整控件高度，并用 `qBound` 限制最大值，避免文本太多把页面撑得过长。

### `setStatus`

统一更新状态标签文本和 `error` 动态属性，再重新 polish 样式。这样成功和错误提示能使用同一个标签，通过 QSS 动态属性改变颜色。

## PersonIntroOverviewPage

### `completedManualCount` 与 `manualFieldCount`

总览页把所有手册编辑器保存到 `m_editors`。完成度计算时遍历这些编辑器，统计非空字段。字段总数就是 `m_editors.size()`。

### `toggleEditMode`、`setEditMode`、`saveProfile`

`toggleEditMode` 是入口：如果当前正在编辑，就保存；否则进入编辑模式。`setEditMode` 会批量切换编辑器只读状态，并更新所有编辑按钮文案。`saveProfile` 遍历每个编辑器的 `storageKey` 属性，把内容写入 `personIntro/profile/<storageKey>`，并写入 `personIntro/profile/lastSaved`。

### `createContent`

总览页采用左主列、右侧栏布局。主列放今日状态、应对手册、成长证据；侧栏放完成度和下一步行动。这样常用输入在左边，摘要和行动在右边。

### `createCheckInCard`

记录今日心情和今日重点。心情保存到 `personIntro/checkIn/mood`，重点保存到 `personIntro/checkIn/focus`，日期保存到 `personIntro/checkIn/date`。

### `createCompletionCard`

显示说明书完成度，并提供跳转到四个专题页的按钮。点击按钮会发出 `tabRequested(index)`，由父容器切换页签。

### `createManualCard` 与 `createTopicSection`

应对手册由多个主题区块组成，每个区块都有标题、提示和编辑器。编辑器通过 `storageKey` 标记自己的持久化键。当前核心键包括 `manual/strength`、`manual/overload`、`manual/recovery`。

### `createEvidenceCard`、`saveEvidence`、`loadEvidence`

成长证据保存为字符串列表 `personIntro/evidence`，每条格式是 `日期|内容`。新增证据会插到列表开头，并最多保留五条。加载时会拆分日期和正文，动态生成展示行。

### `createActionCard`、`saveAction`、`completeAction`

下一步行动保存到 `personIntro/action/text`，完成状态保存到 `personIntro/action/completed`。点击完成后，会自动把“完成行动：xxx”加入成长证据，形成计划到证据的闭环。

## PersonIntroStoryPage

### `hasContent`

读取 `personIntro/story/events` 的 JSON 数组，只要数组不为空，就认为故事页已经有内容。

### `createContent`

故事页由三块组成：顶部说明、统计区、工作区。工作区左侧是时间线，右侧是固定宽度事件编辑表单。

### `saveStoryEvent`

保存前检查事件名称和经过不能为空。事件结构包含 `date`、`title`、`type`、`detail`、`learning`。新增事件会插到 JSON 数组最前面；编辑事件会替换当前选中索引。最终写回 `personIntro/story/events`。

### `deleteStoryEvent`

根据当前选中索引删除 JSON 数组中的事件，写回本地设置，清空表单并重建时间线。

### `clearStoryForm`

进入“新增模式”：索引设为 `-1`，日期重置为今天，标题、经过和收获清空，删除按钮隐藏。

### `selectStoryEvent`

按索引读取 JSON 事件，把字段反填到表单中，并显示删除按钮。用户之后点击保存就会覆盖这条事件。

### `rebuildStoryTimeline`

从 `personIntro/story/events` 重建时间线和统计数字。统计包括事件总数、类型为“转折”的数量，以及写了 learning 的能力沉淀数量。

## PersonIntroValuesPage

### `hasContent`

价值观页的完成标准比较严格：至少选择三个价值、至少有一条与已选价值相关的证据、价值宣言不为空。

### `createContent`

页面分为候选价值库、优先级排序、证据、冲突记录和价值宣言。候选和排序在左侧，证据和冲突在右侧，宣言放在页面下方。

### `toggleValue`

处理价值标签勾选。选中时最多允许五项；取消时从已选列表移除。结果写入 `personIntro/values/selected`。

### `addCustomValue`

校验自定义价值是否为空、是否重复，然后写入 `personIntro/values/custom`，再重建价值库。

### `rebuildValueWorkspace`

重新创建动态区域，包括候选标签、证据列表和冲突列表。用于自定义价值变化、证据新增、冲突新增后的界面同步。

### `refreshValueSelectionUi`

同步价值标签选中态、排序列表、统计数字、证据下拉框和冲突下拉框。这个函数保证“数据里的已选价值”和“界面上的选中状态”一致。

### `moveValue` 与 `moveValueTo`

排序操作最终都会调用 `moveValueTo`。它修改 `personIntro/values/selected` 中的顺序，然后刷新列表。鼠标拖动和快捷键移动共享同一套保存逻辑。

### `saveValueEvidence`

保存一条真实行为证据。每条证据是 JSON 对象，包含 `value`、`text`、`date`，写入 `personIntro/values/evidence`。

### `saveValueConflict`

保存两个不同价值之间的冲突和取舍。每条记录包含 `first`、`second`、`scenario`、`decision`，写入 `personIntro/values/conflicts`。

### `saveValueDeclaration`

保存个人价值宣言到 `personIntro/values/declaration`，并通知父容器重算完成度。

## ValuePriorityList

这是价值观页的自定义排序控件。它继承 `QListWidget`，但不使用默认拖拽，而是自己记录鼠标按下位置、拖动项的稳定 value、插入槽位，并在释放鼠标时回调业务层保存顺序。

### 鼠标事件

`mousePressEvent` 记录被按下项和起点。`mouseMoveEvent` 判断是否超过系统拖动阈值，超过后进入排序状态并计算插入槽位。`mouseReleaseEvent` 把插入槽位换算成最终目标行，调用 `moveRequested(sourceRow, targetRow)`。

### 键盘和绘制

`keyPressEvent` 支持 Esc 取消拖动。`paintEvent` 在拖动时画插入线和“放到第 N 位”的提示徽标，让用户知道松手后会落在哪里。

## PersonIntroHealthPage

### `hasContent`

健康页完成标准是：至少有一次健康快照，并且恢复手册至少填写两项。

### `createContent`

页面包含健康摘要、四项评分、恢复行动、健康底线、历史节律和恢复手册。评分变化只更新界面摘要，点击保存后才写入历史。

### `saveHealthSnapshot`

把四个滑块的分数保存到 `personIntro/health/<metricKey>`。当天快照写入 `personIntro/health/history`，每条包含 `date`、`average`、`scores`。同一天再次保存会替换当天记录，历史最多保留三十条。

### `saveHealthManual`

把三个恢复手册字段写入 `personIntro/health/manual/<manualKey>`。当前键为 `signals`、`restores`、`drains`。

### `updateHealthSummary`

根据四项评分计算平均值，再映射为状态文案和行动建议。如果某一项低于等于 5，会优先提示关注该指标。

### `rebuildHealthRhythm`

读取 `personIntro/health/history`，展示最近七天记录。已记录的日期显示进度条和分数，未记录的日期显示“未记录”。

## 健康页自定义控件

### `StableHealthSlider`

自绘滑块轨道、进度和手柄，避免不同平台默认样式导致尺寸变化。鼠标按下、拖动和松开都会把横坐标映射到 1 到 10 的评分。拖动时会记住祖先滚动区域的位置，防止拖滑块时页面跟着滚。

### `HealthCheckBox`

在原生复选框基础上叠加白色勾号，保证选中状态在主题色背景上清楚可见。

## PersonIntroAiInsightPage

### `initUi`

创建 AI 深度解读页的三段结构：页头、数据来源面板、报告面板。最后调用 `refreshInsight()`，使页面打开时就根据当前本地数据生成一次解读。

### `createHero`

创建标题、副标题和状态标签。状态标签会显示当前是本地解读、远程生成中、远程失败回退，还是保存成功。

### `createSourcePanel`

创建四个数据来源复选框：自我总览、人生事迹、价值观、健康状态。复选框顺序和 `refreshInsight()` 中清空 `AiContextSnapshot` 字段的顺序一致。面板还创建三个按钮：生成深度解读、保存到成长记录、重新生成。

### `createInsightReport`

创建报告主体。报告先显示“当前阶段主题”，再用四张卡片展示反复出现的模式、价值观冲突、可能的内在需求、下一步小行动，最后显示继续观察的问题。

### `createInsightCard`

创建一张洞察卡片，并根据标题把正文标签保存到对应成员列表。例如“反复出现的模式”的标签会加入 `m_patternLabels`。这样生成结果回来后，`displayInsight()` 能直接刷新对应卡片。

### `refreshInsight`

这是生成流程入口。它先读取 `SettingsStore`，再调用 `AiEngine::collectContext()` 从本地 `QSettings` 汇总个人说明书数据。然后根据页面复选框清空未授权来源的数据。

之后先生成本地 fallback。没有 API Key 或上下文不可用时直接显示 fallback；有 API Key 且数据可用时调用 `startRemoteInsight()` 请求真实 AI。

### `startRemoteInsight`

远程生成函数会先防止并发请求，然后禁用生成按钮和刷新按钮。它构造聊天接口需要的 JSON：system 消息规定输出字段，user 消息使用 `contextPrompt()` 生成的授权上下文摘要。请求发到 `https://api.deepseek.com/chat/completions`，并启动 20 秒超时定时器。

### `handleRemoteInsightFinished`

远程请求结束后先恢复按钮状态，再判断网络是否成功。失败时显示本地 fallback。成功时解析响应中的 `choices[0].message.content`，期望它是 JSON 字符串。能解析到的字段覆盖 fallback，缺失字段继续使用 fallback，最后调用 `displayInsight()`。

### `contextPrompt`

把 `AiContextSnapshot` 转成多行中文提示词。每一行对应一个来源：今日状态、近期重点、行动、成长证据、自我说明、人生事迹、价值观、价值冲突、健康均分和恢复行动。

### `saveCurrentInsight`

如果当前解读为空，先生成一次。然后调用 `AiEngine::saveDeepInsight()` 保存到成长记录。持久化键是 `growthRecords/aiInsights`。

### `displayInsight` 与 `setLabelList`

`displayInsight` 把结构化结果分发到主题标签和五组列表标签。`setLabelList` 负责逐个标签更新文本，并隐藏没有对应内容的标签，避免旧结果残留。

## 样式文件 personintrostyle.cpp

所有个人说明书子页共享 `PersonIntroPage::setPageStyle()`。样式通过 objectName 选择控件，例如 `#PageHeader`、`#TabButton`、`#StoryHeader`、`#ValuesCard`、`#HealthHero`、`#AiInsightHero`。这种做法的好处是：页面拆分类之后，视觉规则仍集中在一个地方，测试也能用同样 objectName 查找控件。

## 最小测试建议

修改个人说明书时优先运行：

- `personintro_values_smoke`：覆盖价值选择、排序、证据、冲突和宣言。
- `personintro_health_smoke`：覆盖健康评分、恢复行动、手册、主题色和滑块稳定性。
- `ai_pages_smoke`：覆盖 AI 心理辅导和 AI 深度解读保存。
- `mainwindow_ai_navigation_smoke`：覆盖主窗口进入 AI 心理辅导和个人说明书 AI 深度解读。

