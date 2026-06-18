# 设置页教学说明

本文说明设置模块中各个功能是如何实现的，覆盖设置页、控件、弹窗、持久化、备份、路径和提醒服务。

## 核心数据流

设置页采用统一的数据模型 `SettingsState`。页面控件不直接读写配置文件，而是通过 `collectUiToState()` 把界面值收集到 `m_state`，再由 `SettingsStore::save()` 写入 `QSettings`。页面打开、导入备份或恢复默认后，则通过 `applyStateToUi()` 把 `m_state` 写回控件。

常规控件变化会调用 `persist()`：收集 UI、保存 QSettings、发出 `settingsChanged()`、显示反馈。API Key 是例外，它只在用户点击“确认”按钮时保存，避免输入过程中频繁写入密钥。

## SettingPage

`SettingPage::buildUi()` 创建滚动区域、内容容器和基础样式。基础样式保存在 `uiThemeBaseStyle` 属性里，主题切换时可以重新套用 `UiTheme::themedStyle()`。

`SettingPage::buildHeader()` 创建“设置中心”标题和顶部反馈条。反馈条由 `showFeedback()` 控制，用于提示 API Key 已保存、主题已切换、备份成功或错误信息。

`SettingPage::buildColumns()` 把页面拆成主列和侧列。主列放个人资料、使用偏好、数据隐私；侧列放同步、账户、安全建议和系统健康。

`SettingPage::createPreferenceSection()` 创建提醒、声音、AI 建议、自动备份、主题和启动页设置。一键主题按钮连接到 `cycleAppearanceTheme()`，它在三个预设主题中循环，并复用 `applyAppearanceMode()` 立即生效。

`SettingPage::createDataSection()` 创建 API Key、DeepSeek 模型、心理辅导隐私开关、AI 数据范围、数据保留、文件目录、备份恢复和隐私锁。API Key 使用 `QLineEdit::Password` 隐藏输入，只有 `ConfirmAiApiKeyButton` 被点击时才保存到 `SettingsState::aiApiKey`。

`SettingPage::connectSignals()` 是用户操作的集中入口。普通开关和下拉框通过 `persist()` 保存；API Key 通过确认按钮单独保存；AI 数据范围选择“关闭 AI 读取”时，会同步关闭 AI 建议，避免隐私语义冲突。

`SettingPage::applyStateToUi()` 把持久化状态写回界面控件。函数中会临时 `blockSignals(true)`，防止初始化控件时误触发保存。

`SettingPage::collectUiToState()` 把控件当前值写回 `m_state`。DeepSeek 模型直接保存下拉框文本，例如 `deepseek-chat` 或 `deepseek-reasoner`。

`SettingPage::refreshDerivedStatus()` 刷新派生文案，例如隐私锁是否可用、最后同步时间、最后备份时间、API Key 是否已配置、心理辅导读取个人说明书开关是否可用。

`SettingPage::editAppearance()` 打开完整外观弹窗，可选择主题预设、自定义主色、文字色和字号。确认后保存状态并调用 `applyAppearanceMode()`。

`SettingPage::cycleAppearanceTheme()` 是一键主题切换。它只在预设主题间循环，不进入自定义主题，避免覆盖用户的自定义颜色。

`SettingPage::exportBackup()` 先 `collectUiToState()`，再调用 `SettingsBackupService::exportToFile()` 写 JSON。这样刚修改的 DeepSeek 模型、隐私开关、主题等都会进入备份。

`SettingPage::importBackup()` 使用当前状态作为底稿读取 JSON，导入成功后保存并调用 `applyStateToUi()`。隐私锁状态不会被普通备份覆盖。

`SettingPage::togglePrivacyLock()` 用 `SettingPinDialog` 创建或验证 PIN。PIN 明文不写入配置，最终由 `SettingsStore` 保存 SHA-256 哈希。

## SettingsStore

`SettingsStore::load()` 从 `QSettings("Sequence", "PersonalGrowthSystem")` 读取设置。每个字段都有默认值，因此旧配置缺少新字段时仍可正常加载。

`SettingsStore::save()` 是统一持久化出口。API Key、DeepSeek 模型、心理辅导上下文开关、主题、备份、提醒等字段都在这里写入 QSettings。

`SettingsStore::reset()` 只清理 `settings` 分组，因此主题、提醒、API Key、DeepSeek 模型和隐私开关会恢复默认，个人资料分组会保留。

`SettingsStore::setPrivacyPin()`、`verifyPrivacyPin()` 和 `clearPrivacyPin()` 管理隐私锁 PIN。PIN 会经过 SHA-256 后保存为 `settings/privacyPinHash`。

## SettingsBackupService

`exportToFile()` 把 `SettingsState` 写成 JSON。当前备份 DeepSeek 模型和心理辅导隐私开关，但不导出 API Key，避免备份文件泄露密钥。

`importFromFile()` 先校验文件是否可读、JSON 是否有效、`formatVersion` 是否支持，再把字段恢复到 `SettingsState`。缺失字段保留导入前的值。

## SettingsPaths

`defaultDataDirectory()` 返回默认托管目录，即用户文档目录下的“序往数据”。

`dataDirectory()` 根据用户设置解析最终目录。为空时使用默认目录。

`profileDirectory()`、`soundDirectory()`、`backupDirectory()` 和 `automaticBackupDirectory()` 分别管理头像、提醒声音、手动备份和自动备份目录。

`availableFilePath()` 导入同名声音文件时追加编号，避免覆盖旧文件。

`ensureDataDirectories()` 一次性创建设置页需要的所有托管目录。

`copyDirectoryContents()` 用于更改文件存放位置时迁移旧目录内容，并禁止把目录复制到自身子目录。

## SettingControls

`SettingToggle` 是自绘开关。它让整个轨道都可点击，并根据当前主题调色板绘制选中、未选中、禁用和焦点状态。

`SettingTimeButton` 是提醒时间入口。点击按钮会打开 `SettingTimeDialog`，确认后发出 `timeChanged()`。

`SettingComboBox` 自绘下拉箭头并忽略滚轮，避免页面滚动时误改 DeepSeek 模型、主题或数据范围。

`createSettingButton()` 统一创建按钮，写入 `objectName` 和 `settingRole`。测试会依赖这些属性检查按钮是否完整。

## SettingDialogs

`SettingDialog` 是所有设置弹窗的基类，负责标题栏、内容区、底部按钮区、拖动和统一样式。

`SettingProfileDialog` 编辑昵称、签名、职业、城市和头像。头像会裁切成圆形预览。

`SettingAppearanceDialog` 编辑主题预设、自定义主色、文字色和字号。自定义主题保存前会检查颜色对比度。

`SettingColorDialog` 提供色板、RGB 滑杆、数字框和 HEX 输入，最终返回选中的颜色。

`SettingPinDialog` 用于创建或验证四位数字 PIN。验证通过后由 `SettingsStore` 写入或清除 PIN 哈希。

`SettingTimeDialog` 用小时和分钟数字框选择每日提醒时间，避免原生时间编辑器的复杂交互。

## ReminderService

`ReminderService::reload()` 从 QSettings 重新读取提醒设置，并根据开关安排下一次检查。

`scheduleNext()` 启动 1 秒巡检定时器。使用短周期检查可以处理系统睡眠、唤醒和时间跳变。

`checkReminder()` 判断当前时间是否进入提醒分钟，并用 `m_lastTriggerKey` 避免同一分钟重复提醒。

`playConfiguredSound()` 是正式提醒声音入口。它重新读取设置，检查通知声音开关，然后调用 `playFile()`。

`playPreview()` 是设置页试听入口。它播放当前声音，但不会触发正式提醒浮层。

`playFile()` 根据文件类型选择播放方式。WAV 优先用轻量路径，其他格式用 `QMediaPlayer`。

`playBuiltInFallback()` 在自定义音频无法播放时回退到内置 WAV，保证到点提醒不会静默失败。

`ensureBuiltInSound()` 生成内置 WAV 文件，并返回可播放路径。

`stopCurrentSound()` 停止试听和正式提醒，并发出对应状态变化信号。主窗口“停止声音”和设置页“停止试听”都会间接依赖它。
