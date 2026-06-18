# AI 心理辅导页教学说明

这个文档只讲 `pages/aicounselingpage.*` 和 `ai/aiengine.*` 这条链路，重点是：

1. 页面如何触发真实 AI 请求。
2. loading、失败、超时如何处理。
3. 为什么要保留本地 fallback。
4. 为什么个人说明书上下文默认不参与辅导。
5. 会话如何保存到本地。

## 页面职责

`AiCounselingPage` 负责界面和交互，`AiEngine` 负责辅导内容生成、上下文整理和本地保存。

页面不直接拼复杂业务逻辑，而是把输入、状态、模式和隐私授权整理好，再交给引擎或网络层。

## `pages/aicounselingpage.h`

- `AiCounselingPage(QWidget *parent = nullptr)`：构造页面时会准备网络管理器和超时计时器，然后再初始化界面。
- `initUi()`：搭建页面结构，包括页头、状态选择、对话区、摘要区和输入区。
- `setPageStyle()`：设置页面自己的基础样式，再把样式交给全局主题系统做颜色映射。
- `createHeader()`：创建“AI 心理辅导”说明区，强调这里是支持性陪伴，不是诊断。
- `createStateSelector()`：创建状态按钮组，用来告诉模型当前更接近哪种情绪状态。
- `createConversationPanel()`：创建对话面板，展示历史示例和后续生成的消息。
- `createSummaryPanel()`：创建摘要面板，展示情绪线索、可能需求和下一步小行动。
- `createComposer()`：创建输入区，负责收集用户文本并绑定发送按钮。
- `createMessage(...)`：统一生成一条消息气泡，避免用户消息和 AI 消息各写一套布局。
- `createSummaryBlock(...)`：统一生成摘要卡片中的单个块，并把标签指针传回调用方。
- `appendCounselingReply()`：发送按钮的入口，先做本地 fallback，再决定是否发真实 AI 请求。
- `startRemoteCounseling(...)`：组装 DeepSeek 请求体，进入 loading，并发起网络调用。
- `handleRemoteCounselingFinished()`：处理网络返回，解析 DeepSeek 响应，失败时回落到本地结果。
- `finishCounseling(...)`：把最终结果写回界面、更新摘要并保存会话。
- `counselingContextForRequest()`：在用户允许且设置开放时，整理个人说明书摘要作为请求上下文。
- `checkedButtonText(...)`：读取当前选中的状态或模式按钮文本，供请求体使用。

## `pages/aicounselingpage.cpp`

### 辅助函数

- `aiLabel(...)`：创建统一风格的标签，并开启自动换行，方便长文本展示。
- `aiButton(...)`：创建统一风格的按钮，顺手设置鼠标样式和对象名。
- `aiCard(...)`：创建统一的卡片容器，供各个区域复用。

### 构造与初始化

- 构造函数：创建 `QNetworkAccessManager` 用来发起真实 AI 请求，创建单次超时计时器，超时后主动 `abort()` 当前请求。
- `initUi()`：页面外层使用滚动容器，避免在小窗口里内容被裁掉；主体采用左右布局，左边对话，右边摘要。

### 页面各区域

- `createHeader()`：通过标题和说明文案，让用户一眼知道这是心理支持型辅导，不是医疗诊断。
- `createStateSelector()`：把“焦虑、低落、压力大、纠结、拖延、关系困扰”做成可选标签，作为模型上下文的一部分。
- `createConversationPanel()`：先放入几条示例消息，帮助用户理解对话形式；真实回复插入后也会继续沿用同样的消息样式。
- `createSummaryPanel()`：把模型输出压缩成四块内容，其中最后一块是风险提醒，始终保留安全边界。
- `createComposer()`：创建文本输入框、模式按钮和发送按钮；发送按钮点击后进入请求流程。

### 发送流程

- `appendCounselingReply()`：
  - 先读取输入，空输入只给提示，不发请求。
  - 先把用户消息插入对话区，让界面即时反馈。
  - 先生成本地 `fallback`，这是网络失败时的备用答案。
  - 读取设置里的 API Key，没有 Key 时直接走本地辅导。
  - 有 Key 时调用 `startRemoteCounseling(...)`。

- `startRemoteCounseling(...)`：
  - 如果已有请求在进行，先阻止重复提交。
  - 把状态改成 loading，并禁用发送按钮，防止连续点击。
  - 组装 DeepSeek `messages` 数组，包含 system 约束、可选上下文和用户输入。
  - 把模型名、消息和温度封装成 JSON 请求体。
  - 发送到 `https://api.deepseek.com/chat/completions`。
  - 启动超时计时器，避免请求长时间卡住。

- `handleRemoteCounselingFinished()`：
  - 停止超时计时器，恢复发送按钮。
  - 先判断网络层是否成功。
  - 如果失败，就直接用本地 fallback 收尾。
  - 如果成功，就解析 DeepSeek 的 `choices[0].message.content`。
  - 如果 content 本身是 JSON，就把 `reply`、`emotionClue`、`possibleNeed`、`nextStep`、`riskNotice` 分字段覆盖。
  - 如果 content 不是 JSON，就至少保留文本回复。

- `finishCounseling(...)`：
  - 把 AI 回复插入对话区。
  - 同步更新摘要区三项内容。
  - 调用 `AiEngine::saveCounselingSession(...)` 保存会话。
  - 更新状态文案，告诉用户是远端 AI 结果还是本地 fallback。

### 隐私授权

- `counselingContextForRequest()`：
  - 先读取设置。
  - 如果用户没有允许，或者 `aiScopeIndex >= 2`，直接返回空字符串。
  - 只有在“双重许可”成立时，才调用 `AiEngine::collectContext(...)`。
  - 最终只拼出简短摘要，不把原始数据整段塞给模型。

### 样式

- `setPageStyle()`：先设置页面自己的森林绿风格，再把原始样式保存到 `uiThemeBaseStyle`，让全局主题切换时能自动映射颜色。

## `ai/aiengine.h`

- `AiCounselingResult`：保存一次辅导输出，包含主回复、情绪线索、可能需求、下一步和风险提醒。
- `AiContextSnapshot`：保存个人说明书上下文的摘要，供 AI 深度解读或辅导请求使用。
- `AiDeepInsight`：保存 AI 深度解读结果，供成长记录回看。
- `generateCounseling(...)`：本地辅导 fallback 的入口。
- `collectContext(...)`：收集可提供给 AI 的个人说明书摘要。
- `generateDeepInsight(...)`：基于上下文生成成长洞察。
- `saveCounselingSession(...)`：把辅导会话写进本地设置。
- `saveDeepInsight(...)`：把深度解读写进成长记录。

## `ai/aiengine.cpp`

### 辅助工具

- `aiSettings()`：把所有 AI 相关数据统一放到同一套 `QSettings` 命名空间。
- `containsAny(...)`：关键词命中工具，用来识别危机、拖延、关系和焦虑等场景。
- `firstFilled(...)`：从候选项里取第一个非空值，用于生成自然文案。
- `joinedOrFallback(...)`：把多个摘要合并成一行，没有内容时用兜底文本。

### `generateCounseling(...)`

这个函数是本地 fallback 的核心，不依赖网络。

- 先清理输入。
- 先识别危机词。
- 如果命中危机，立即返回安全优先内容，并明确提醒联系现实中的帮助。
- 否则按拖延、关系、焦虑、低落、模糊压力等场景分别生成建议。
- 最后根据模式调整开场语气，但整体结构仍保持“接住状态 + 提炼线索 + 给下一步”。

### `collectContext(...)`

这个函数把个人说明书和健康状态整理成 AI 可读的摘要。

- 先检查 `aiScopeIndex`。
- 如果范围关闭，直接返回 `available = false`。
- 如果范围开启，则读取总览、行动、故事、价值观、健康等摘要字段。
- `detailed` 决定读取更多还是更少。
- 所有列表都会经过长度裁剪，避免上下文过长。

### `generateDeepInsight(...)`

这个函数把上下文转成更适合展示的洞察文本。

- 如果上下文不可用，直接返回关闭原因和替代操作。
- 否则组合主题、重复模式、价值冲突、潜在需求、下一步行动和反思问题。
- 结果既可展示，也可保存到成长记录。

### 保存函数

- `saveCounselingSession(...)`：
  - 从 `QSettings` 里读出历史会话 JSON 数组。
  - 把本次时间、输入和结果插到最前面。
  - 只保留最近 20 条。
  - 再写回本地。

- `saveDeepInsight(...)`：
  - 同样从 `QSettings` 里读出历史记录。
  - 追加本次洞察。
  - 只保留最近 12 条。
  - 再写回本地。

### 小工具

- `limitedStringList(...)`：过滤空白项并裁剪列表长度。
- `jsonFieldList(...)`：从 JSON 数组中提取字段，拼成可读摘要。

## 这条链路的关键设计

1. 页面先做本地 fallback，再决定是否请求真实 AI，这样网络失败时不会把用户晾住。
2. loading、超时和失败提示都由页面负责，保证交互状态清晰。
3. 个人说明书上下文必须经过隐私授权，默认不读取。
4. 会话和洞察都只写本地 `QSettings`，方便回放，也减少额外依赖。
5. `AiEngine` 同时支持真实请求之外的安全保底，所以页面可以把更多注意力放在交互与展示上。
