# 成长记录页面教学说明

## 当前页面状态

“成长记录”已经作为一级导航存在，但当前还没有独立页面源码。

它现在由主窗口在页面栈中注册为占位页，页面标题是“成长记录”，说明文案是“这里将保存随笔、情绪复盘、重要事件和每周回顾”。因此，当前版本只能完成导航演示，不能展示、编辑、筛选或删除真实记录。

因为还没有 `GrowthRecordPage`、`growthrecordpage.cpp` 或类似文件，所以目前没有可逐行注释的独立成长记录页面源码。本教学文档先说明现有接入点和未来应如何实现独立页面。

## 已有记录相关入口

### 1. 左侧最近记录

主窗口左侧栏有“最近记录”区域，目前展示三条静态示例：

- 情绪复盘：焦虑应对
- 长期规划的新想法
- 阅读笔记：被讨厌的勇气

这些内容只是界面占位数据，还没有从本地记录存储读取。未来成长记录页面完成后，这里应该改为读取最近 3 条真实记录。

### 2. 首页快速记录

首页右侧有“记录此刻”卡片，用户可以输入一句随笔并点击“保存随笔”。

当前 `HomePage::createQuickNoteCard()` 负责创建输入框、状态文案和保存按钮。按钮点击后调用 `HomePage::saveQuickNote()`。

需要注意：`saveQuickNote()` 当前只做了输入校验、状态提示和清空输入框，并没有真正把随笔写入 `QSettings`、文件或数据库。虽然界面提示“已保存到今日随笔”，但这还不是完整持久化逻辑。未来需要由成长记录存储模块接管这一步。

### 3. AI 心理辅导会话保存

AI 心理辅导页面在生成回复后，会调用 `AiEngine::saveCounselingSession()` 保存最近会话。

该函数使用 `QSettings` 写入键 `ai/counseling/sessions`，每条记录包含：

- `createdAt`：创建时间
- `input`：用户输入
- `reply`：AI 回复
- `emotion`：情绪线索
- `need`：可能需求
- `nextStep`：下一步行动

它最多保留 20 条最近会话。这个数据更像“AI 辅导历史”，未来成长记录页面可以选择作为“AI 辅导记录”分组展示，或者提供“转为成长记录”的入口。

### 4. AI 深度解读保存

`AiEngine::saveDeepInsight()` 会将深度解读保存到 `QSettings` 键 `growthRecords/aiInsights`。

每条深度解读包含：

- `createdAt`
- `stageTheme`
- `sourceSummary`
- `repeatedPatterns`
- `valueConflicts`
- `possibleNeeds`
- `nextActions`
- `reflectionQuestions`

它最多保留 12 条。这个键名已经放在 `growthRecords` 命名空间下，是目前最接近“成长记录”的真实保存入口。

## 当前存储习惯

项目已有 `SettingsStore` 和 `SettingsPaths` 两套基础设施：

- `SettingsStore` 负责把设置状态读写到 `QSettings`。
- `SettingsPaths` 负责解析应用数据目录，默认路径是“文档/序往数据”。
- 当前已有 `profile`、`sounds`、`backups`、`automatic` 等托管目录。

成长记录未来如果只保存少量摘要，可以继续使用 `QSettings`。如果要保存大量随笔、复盘正文、标签和搜索索引，更适合新增文件存储，例如在数据目录下创建 `records` 子目录，使用 JSON 文件保存。

## 未来建议新增文件

建议新增页面文件：

- `pages/growthrecordpage.h`
- `pages/growthrecordpage.cpp`

如果记录逻辑变复杂，再新增存储层：

- `records/growthrecord.h`
- `records/growthrecordstore.h`
- `records/growthrecordstore.cpp`

页面负责展示和交互，存储层负责读写、排序、过滤和迁移。这样首页、AI 页面、左侧最近记录都可以复用同一套记录数据。

## 未来页面类建议

未来可以定义一个 `GrowthRecordPage` 类，继承 `QWidget`。

它的职责是：

- 展示成长记录列表。
- 提供新增随笔、情绪复盘、重要事件、每周回顾的入口。
- 展示 AI 深度解读和 AI 辅导历史摘要。
- 支持按类型、关键词、日期筛选。
- 支持保存、删除、刷新和空状态展示。

## 未来函数设计与实现说明

### `explicit GrowthRecordPage(QWidget *parent = nullptr)`

构造函数。

实现步骤：

1. 设置页面对象名，例如 `GrowthRecordPage`。
2. 调用 `buildUi()` 创建界面。
3. 调用 `loadRecords()` 读取已有记录。
4. 调用 `applyPageStyle()` 应用局部样式。

构造函数只编排初始化流程，不应直接写大量布局代码。

### `void buildUi()`

创建页面整体布局。

实现步骤：

1. 创建根布局。
2. 创建滚动区域或左右分栏。
3. 添加页头、筛选栏、记录列表和编辑面板。
4. 连接按钮、搜索框、筛选控件的信号。

这个函数只负责把页面骨架搭起来，具体区块交给 `createHeader()`、`createFilterBar()`、`createRecordList()` 等函数。

### `QWidget *createHeader()`

创建页面顶部标题区域。

建议内容：

- 标题：“成长记录”
- 副标题：“保存随笔、情绪复盘、重要事件和每周回顾”
- 新建记录按钮
- 本周记录数量或最近更新时间

实现时应返回一个 `QWidget *`，由 `buildUi()` 加入主布局。

### `QWidget *createFilterBar()`

创建筛选栏。

建议控件：

- 搜索输入框
- 类型筛选：全部、随笔、情绪复盘、重要事件、每周回顾、AI 解读
- 日期范围筛选

实现时连接搜索框和筛选按钮，变化后调用 `applyFilters()`。

### `QWidget *createRecordList()`

创建记录列表容器。

实现方式可以有两种：

- 简单版本：使用 `QVBoxLayout` 动态添加记录卡片。
- 复杂版本：使用 `QListWidget` 或 `QListView` 配合模型。

当前项目页面多采用手写 QWidget 和布局，因此初版建议继续使用 `QVBoxLayout`，保持风格一致。

### `QWidget *createRecordCard(const GrowthRecord &record)`

创建单条记录卡片。

建议展示：

- 记录标题
- 类型标签
- 创建时间
- 摘要正文
- 相关情绪、行动或标签
- 编辑、删除按钮

实现时不要直接在卡片里读写文件。卡片按钮只发出信号或调用页面方法，例如 `editRecord(record.id)`、`deleteRecord(record.id)`。

### `QWidget *createEditorPanel()`

创建新增或编辑记录的面板。

建议控件：

- 标题输入框
- 类型选择
- 正文输入框
- 标签输入
- 保存按钮
- 取消按钮

如果初版页面空间有限，可以先用弹窗实现；如果需要长期写作体验，再做右侧编辑面板。

### `void loadRecords()`

加载记录数据。

实现步骤：

1. 从 `GrowthRecordStore` 读取全部记录。
2. 同时读取 `growthRecords/aiInsights` 中的 AI 深度解读。
3. 如需要，把 `ai/counseling/sessions` 转为只读辅导历史摘要。
4. 按创建时间倒序排序。
5. 保存到页面成员变量，例如 `m_records`。
6. 调用 `refreshRecordList()`。

如果暂时没有存储层，也可以先只读取 QSettings 中已有的 AI 深度解读。

### `void refreshRecordList()`

刷新记录列表界面。

实现步骤：

1. 清空旧的记录卡片。
2. 根据当前筛选条件得到可见记录。
3. 如果没有记录，显示空状态。
4. 如果有记录，逐条调用 `createRecordCard()`。

这个函数只刷新 UI，不负责读写磁盘。

### `void applyFilters()`

应用搜索和筛选条件。

实现步骤：

1. 读取搜索关键词。
2. 读取当前类型筛选。
3. 读取日期筛选。
4. 根据条件过滤 `m_records`。
5. 调用 `refreshRecordList()`。

搜索范围建议包括标题、正文摘要、标签和 AI 解读的主题。

### `void saveRecord()`

保存新增或编辑的记录。

实现步骤：

1. 从编辑面板读取标题、类型、正文和标签。
2. 校验正文不能为空。
3. 如果是新记录，生成 ID 和创建时间。
4. 如果是编辑记录，保留 ID 和创建时间，更新修改时间。
5. 调用 `GrowthRecordStore::saveRecord()`。
6. 重新调用 `loadRecords()`。
7. 显示保存成功或失败提示。

首页快速记录未来也应调用同一个存储函数，而不是只在首页里改状态文案。

### `void deleteRecord(const QString &recordId)`

删除记录。

实现步骤：

1. 根据 ID 找到目标记录。
2. 弹出确认提示。
3. 调用存储层删除。
4. 调用 `loadRecords()` 刷新页面。

删除功能应谨慎处理，后续可以先做“移入回收站”而不是直接删除。

### `void importAiInsights()`

导入或展示 AI 深度解读。

实现步骤：

1. 读取 QSettings 键 `growthRecords/aiInsights`。
2. 将 JSON 数组转换为页面可展示的记录模型。
3. 类型标记为 `AI 解读`。
4. 在列表中按时间排序展示。

注意：初版可以只读展示，不必把 AI 解读复制成普通记录，避免重复数据。

### `void importCounselingSessions()`

导入或展示 AI 心理辅导会话。

实现步骤：

1. 读取 QSettings 键 `ai/counseling/sessions`。
2. 生成“AI 辅导”类型的摘要卡片。
3. 展示用户输入、情绪线索、可能需求和下一步行动。
4. 提供“转为复盘记录”的按钮。

这类记录可能包含较私密内容，展示前要考虑隐私锁和设置页中的 AI 读取范围。

### `void showEmptyState()`

显示空状态。

建议文案：

“还没有成长记录。可以从首页快速记录一句话，也可以新建一次情绪复盘。”

空状态应该提供两个按钮：

- 新建记录
- 回到首页快速记录

### `void applyPageStyle()`

应用成长记录页局部 QSS。

实现时应使用稳定对象名，例如：

- `GrowthRecordPage`
- `GrowthRecordHeader`
- `GrowthRecordFilterBar`
- `GrowthRecordCard`
- `GrowthRecordEditor`
- `RecordTypeBadge`

样式应贴近现有首页和设置页：浅绿色背景、白色卡片、克制圆角、清晰层级。

## 未来存储模型建议

建议定义 `GrowthRecord` 数据结构：

```cpp
struct GrowthRecord
{
    QString id;
    QString type;
    QString title;
    QString body;
    QStringList tags;
    QDateTime createdAt;
    QDateTime updatedAt;
    QString source;
};
```

字段说明：

- `id`：稳定唯一标识。
- `type`：随笔、情绪复盘、重要事件、每周回顾、AI 解读等。
- `title`：列表展示标题。
- `body`：正文。
- `tags`：标签。
- `createdAt`：创建时间。
- `updatedAt`：更新时间。
- `source`：来源，例如 `manual`、`homeQuickNote`、`aiInsight`、`aiCounseling`。

## 与其他页面的协作边界

成长记录负责人后续只应负责：

- 成长记录独立页面。
- 成长记录存储模型。
- 读取 AI 已保存的记录摘要。
- 为首页和主窗口提供“最近记录”的读取接口。

不应直接重写首页布局，也不应直接修改 AI 页面交互。首页快速记录和 AI 保存逻辑需要对接时，应该由对应页面负责人配合调用成长记录存储接口。

## 当前结论

当前没有独立成长记录页面源码，因此无法逐行注释 `GrowthRecordPage`。已有入口主要分散在主窗口占位页、首页快速记录、AI 辅导会话保存和 AI 深度解读保存中。

下一步如果要正式实现成长记录页面，建议先新增记录存储模型，再新增 `GrowthRecordPage`，最后让首页、AI 页面和左侧最近记录逐步接入同一份数据。
