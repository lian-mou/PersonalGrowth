#include "personintrostorypage.h"
#include "../personintropage_p.h"

// 故事页由“统计摘要 + 时间线 + 编辑表单”三部分组成。
PersonIntroStoryPage::PersonIntroStoryPage(QWidget *parent)
    : QWidget(parent)
{
    // 构造阶段只创建稳定控件，事件列表由 rebuildStoryTimeline 动态生成。
    auto *layout = new QVBoxLayout(this);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(0, 0, 0, 0);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(createContent());
}

// 计算或读取本步骤需要的 hasContent，供后续判断和界面更新使用。
bool PersonIntroStoryPage::hasContent() const
{
    // 至少保存一条事件即视为该专题已开始建立。
    return !QJsonDocument::fromJson(profileSettings().value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/story/events")).toByteArray()).array().isEmpty();
}

QWidget *PersonIntroStoryPage::createContent()
{
    // 时间线占据主要空间，右侧固定宽度表单用于新增和编辑事件。
    auto *page = new QWidget;
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *pageLayout = new QVBoxLayout(page);
    // 设置布局内边距，控制内容与容器边缘的留白。
    pageLayout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    pageLayout->setSpacing(14);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *intro = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    intro->setObjectName("StoryHeader");
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *introLayout = new QHBoxLayout(intro);
    // 设置布局内边距，控制内容与容器边缘的留白。
    introLayout->setContentsMargins(20, 16, 18, 16);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    introLayout->setSpacing(16);

    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *copy = new QVBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    copy->setSpacing(4);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    copy->addWidget(makeLabel(QStringLiteral("人生事迹"), "StoryTitle"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    copy->addWidget(makeLabel(
        QStringLiteral("记录塑造过你的经历，把事件、转折和获得的能力连接起来。"),
        "BodyText"));
    // 把子布局加入当前布局，形成分层的界面结构。
    introLayout->addLayout(copy, 1);

    // 计算、读取或保存当前步骤所需的数据到 newButton。
    auto *newButton = makeButton(QStringLiteral("新建人生事件"), "PrimaryButton");

    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(newButton, &QPushButton::clicked, this, &PersonIntroStoryPage::clearStoryForm);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    introLayout->addWidget(newButton, 0, Qt::AlignVCenter);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    pageLayout->addWidget(intro);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *stats = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    stats->setObjectName("StoryStats");
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *statsLayout = new QHBoxLayout(stats);
    // 设置布局内边距，控制内容与容器边缘的留白。
    statsLayout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    statsLayout->setSpacing(1);

    // 计算、读取或保存当前步骤所需的数据到 statItems。
    const QList<QPair<QString, QLabel **>> statItems = {
        {QStringLiteral("已记录事件"), &m_storyCount},
        {QStringLiteral("关键转折"), &m_storyTurningCount},
        {QStringLiteral("沉淀能力"), &m_storyAbilityCount}
    };
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (const auto &stat : statItems) {
        // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
        auto *item = new QWidget;
        // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
        item->setObjectName("StoryStatItem");
        // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
        auto *itemLayout = new QVBoxLayout(item);
        // 设置布局内边距，控制内容与容器边缘的留白。
        itemLayout->setContentsMargins(14, 10, 14, 10);
        // 设置布局中相邻元素的间距，保持视觉节奏一致。
        itemLayout->setSpacing(2);
        *stat.second = makeLabel(QStringLiteral("0"), "StoryStatValue");
        // 设置内容对齐方式，保证文字或图形位置统一。
        (*stat.second)->setAlignment(Qt::AlignCenter);
        // 计算、读取或保存当前步骤所需的数据到 name。
        auto *name = makeLabel(stat.first, "StoryStatName");
        // 设置内容对齐方式，保证文字或图形位置统一。
        name->setAlignment(Qt::AlignCenter);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        itemLayout->addWidget(*stat.second);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        itemLayout->addWidget(name);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        statsLayout->addWidget(item, 1);
    }
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    pageLayout->addWidget(stats);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *workspace = new QWidget;
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *workspaceLayout = new QHBoxLayout(workspace);
    // 设置布局内边距，控制内容与容器边缘的留白。
    workspaceLayout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    workspaceLayout->setSpacing(14);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *timelineCard = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    timelineCard->setObjectName("StoryTimelineCard");
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *timelineCardLayout = new QVBoxLayout(timelineCard);
    // 设置布局内边距，控制内容与容器边缘的留白。
    timelineCardLayout->setContentsMargins(18, 16, 18, 18);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    timelineCardLayout->setSpacing(10);

    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *timelineHeader = new QHBoxLayout;
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    timelineHeader->addWidget(makeLabel(QStringLiteral("成长时间线"), "SectionTitle"));
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    timelineHeader->addStretch();
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    timelineHeader->addWidget(makeLabel(
        QStringLiteral("按时间记录，点击事件继续整理"),
        "SectionMeta"));
    // 把子布局加入当前布局，形成分层的界面结构。
    timelineCardLayout->addLayout(timelineHeader);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *timelineContainer = new QWidget;
    // 创建 QVBoxLayout 对象，交由 Qt 父子对象机制管理生命周期。
    m_storyTimelineLayout = new QVBoxLayout(timelineContainer);
    // 设置布局内边距，控制内容与容器边缘的留白。
    m_storyTimelineLayout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    m_storyTimelineLayout->setSpacing(8);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    timelineCardLayout->addWidget(timelineContainer);
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    timelineCardLayout->addStretch();

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *editorCard = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    editorCard->setObjectName("StoryEditorCard");
    // 固定控件尺寸，避免内容变化引起布局抖动。
    editorCard->setFixedWidth(330);
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *editorLayout = new QVBoxLayout(editorCard);
    // 设置布局内边距，控制内容与容器边缘的留白。
    editorLayout->setContentsMargins(18, 16, 18, 18);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    editorLayout->setSpacing(9);

    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *editorHeader = new QHBoxLayout;
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    editorHeader->addWidget(makeLabel(QStringLiteral("事件整理"), "SectionTitle"));
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    editorHeader->addStretch();
    // 更新成员 m_storyStatus，供后续事件回调持续使用。
    m_storyStatus = makeLabel(QStringLiteral("新事件"), "InlineStatus");
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    editorHeader->addWidget(m_storyStatus);
    // 把子布局加入当前布局，形成分层的界面结构。
    editorLayout->addLayout(editorHeader);

    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    editorLayout->addWidget(makeLabel(QStringLiteral("发生时间"), "FieldLabel"));
    // 创建 QDateEdit 对象，交由 Qt 父子对象机制管理生命周期。
    m_storyDateEdit = new QDateEdit(QDate::currentDate());
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    m_storyDateEdit->setObjectName("StoryDateEdit");
    // 启用日期控件的弹出式日历选择器。
    m_storyDateEdit->setCalendarPopup(true);
    // 指定当前界面文案、对象键或持久化配置键。
    m_storyDateEdit->setDisplayFormat(QStringLiteral("yyyy年M月d日"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    editorLayout->addWidget(m_storyDateEdit);

    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    editorLayout->addWidget(makeLabel(QStringLiteral("事件名称"), "FieldLabel"));
    // 创建 QLineEdit 对象，交由 Qt 父子对象机制管理生命周期。
    m_storyTitleEdit = new QLineEdit;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    m_storyTitleEdit->setObjectName("StoryLineEdit");
    // 设置输入提示，向用户说明该字段应填写的内容。
    m_storyTitleEdit->setPlaceholderText(QStringLiteral("例如：第一次独立做出重要选择"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    editorLayout->addWidget(m_storyTitleEdit);

    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    editorLayout->addWidget(makeLabel(QStringLiteral("事件类型"), "FieldLabel"));
    // 创建 QComboBox 对象，交由 Qt 父子对象机制管理生命周期。
    m_storyTypeCombo = new QComboBox;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    m_storyTypeCombo->setObjectName("StoryTypeCombo");
    // 向当前列表或下拉框加入可选择的数据项。
    m_storyTypeCombo->addItems({
        QStringLiteral("成长"),
        QStringLiteral("转折"),
        QStringLiteral("关系"),
        QStringLiteral("学习"),
        QStringLiteral("工作"),
        QStringLiteral("失去与告别")
    });
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    editorLayout->addWidget(m_storyTypeCombo);

    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    editorLayout->addWidget(makeLabel(QStringLiteral("发生了什么"), "FieldLabel"));
    // 创建 QPlainTextEdit 对象，交由 Qt 父子对象机制管理生命周期。
    m_storyDetailEdit = new QPlainTextEdit;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    m_storyDetailEdit->setObjectName("StoryTextEdit");
    // 设置输入提示，向用户说明该字段应填写的内容。
    m_storyDetailEdit->setPlaceholderText(QStringLiteral("只写事实：发生了什么，你当时做了什么。"));
    // 固定控件尺寸，避免内容变化引起布局抖动。
    m_storyDetailEdit->setFixedHeight(88);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    editorLayout->addWidget(m_storyDetailEdit);

    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    editorLayout->addWidget(makeLabel(QStringLiteral("它留下了什么"), "FieldLabel"));
    // 创建 QPlainTextEdit 对象，交由 Qt 父子对象机制管理生命周期。
    m_storyLearningEdit = new QPlainTextEdit;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    m_storyLearningEdit->setObjectName("StoryTextEdit");
    // 设置输入提示，向用户说明该字段应填写的内容。
    m_storyLearningEdit->setPlaceholderText(QStringLiteral("写下转折、影响，或你从中形成的能力。"));
    // 固定控件尺寸，避免内容变化引起布局抖动。
    m_storyLearningEdit->setFixedHeight(88);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    editorLayout->addWidget(m_storyLearningEdit);

    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *editorButtons = new QHBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    editorButtons->setSpacing(8);
    // 更新成员 m_storyDeleteButton，供后续事件回调持续使用。
    m_storyDeleteButton = makeButton(QStringLiteral("删除事件"), "DangerTextButton");
    // 根据当前业务状态显示或隐藏控件。
    m_storyDeleteButton->setVisible(false);
    // 计算、读取或保存当前步骤所需的数据到 saveButton。
    auto *saveButton = makeButton(QStringLiteral("保存事件"), "PrimaryButton");

    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(m_storyDeleteButton, &QPushButton::clicked, this, &PersonIntroStoryPage::deleteStoryEvent);

    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(saveButton, &QPushButton::clicked, this, &PersonIntroStoryPage::saveStoryEvent);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    editorButtons->addWidget(m_storyDeleteButton);
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    editorButtons->addStretch();
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    editorButtons->addWidget(saveButton);
    // 把子布局加入当前布局，形成分层的界面结构。
    editorLayout->addLayout(editorButtons);

    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    workspaceLayout->addWidget(timelineCard, 1);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    workspaceLayout->addWidget(editorCard);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    pageLayout->addWidget(workspace);
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    pageLayout->addStretch();

    // 根据最新事件数据重新生成故事时间线和统计。
    rebuildStoryTimeline();
    // 将当前计算或创建结果返回给调用方。
    return page;
}

void PersonIntroStoryPage::saveStoryEvent()
{
    // 新增和编辑共用一套校验与序列化流程，通过选中索引区分操作类型。
    const QString title = m_storyTitleEdit->text().trimmed();
    // 计算、读取或保存当前步骤所需的数据到 detail。
    const QString detail = m_storyDetailEdit->toPlainText().trimmed();
    // 计算、读取或保存当前步骤所需的数据到 learning。
    const QString learning = m_storyLearningEdit->toPlainText().trimmed();
    // 判断“title.isEmpty() || detail.isEmpty()”是否成立，成立时执行该分支。
    if (title.isEmpty() || detail.isEmpty()) {
        // 指定当前界面文案、对象键或持久化配置键。
        setStatus(m_storyStatus, QStringLiteral("请填写事件名称和经过"), true);
        // 将当前计算或创建结果返回给调用方。
        return;
    }

    // 获取个人说明书统一设置对象，并保存到 settings。
    auto settings = profileSettings();
    // 解析本地保存的 JSON 数据，并把结果存入 events。
    QJsonArray events = QJsonDocument::fromJson(
        // 指定当前界面文案、对象键或持久化配置键。
        settings.value(QStringLiteral("personIntro/story/events")).toByteArray()).array();
    // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
    QJsonObject event {
        {QStringLiteral("date"), m_storyDateEdit->date().toString(Qt::ISODate)},
        {QStringLiteral("title"), title},
        {QStringLiteral("type"), m_storyTypeCombo->currentText()},
        {QStringLiteral("detail"), detail},
        {QStringLiteral("learning"), learning}
    };

    // 判断“m_selectedStoryIndex >= 0 && m_selectedStoryIndex < events....”是否成立，成立时执行该分支。
    if (m_selectedStoryIndex >= 0 && m_selectedStoryIndex < events.size()) {
        // 调用 replace 完成本步骤对应的数据处理或界面更新。
        events.replace(m_selectedStoryIndex, event);
    } else {
        // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
        QJsonArray updated;
        // 把当前数据加入集合，并保持业务要求的顺序。
        updated.append(event);
        // 遍历当前数据集合，对每个元素执行相同处理。
        for (const auto &existing : events) {
            // 把当前数据加入集合，并保持业务要求的顺序。
            updated.append(existing);
        }
        events = updated;
    }

    // 把当前业务数据写入 QSettings 对应的持久化键。
    settings.setValue(
        QStringLiteral("personIntro/story/events"),
        // 计算或读取本步骤需要的 QJsonDocument，供后续判断和界面更新使用。
        QJsonDocument(events).toJson(QJsonDocument::Compact));
    // 立即同步本地设置，确保最新修改已经写入存储介质。
    settings.sync();
    // 更新成员 m_selectedStoryIndex，供后续事件回调持续使用。
    m_selectedStoryIndex = 0;
    // 根据最新事件数据重新生成故事时间线和统计。
    rebuildStoryTimeline();
    // 调用 selectStoryEvent 完成本步骤对应的数据处理或界面更新。
    selectStoryEvent(0);
    // 指定当前界面文案、对象键或持久化配置键。
    setStatus(m_storyStatus, QStringLiteral("事件已保存"));
    // 发出 Qt 信号，通知外层组件同步相关状态。
    emit completionChanged();
}

void PersonIntroStoryPage::deleteStoryEvent()
{
    // 删除后清空选择，避免表单继续引用已经不存在的数组下标。
    auto settings = profileSettings();
    // 解析本地保存的 JSON 数据，并把结果存入 events。
    QJsonArray events = QJsonDocument::fromJson(
        // 指定当前界面文案、对象键或持久化配置键。
        settings.value(QStringLiteral("personIntro/story/events")).toByteArray()).array();
    // 判断“m_selectedStoryIndex < 0 || m_selectedStoryIndex >= events....”是否成立，成立时执行该分支。
    if (m_selectedStoryIndex < 0 || m_selectedStoryIndex >= events.size()) {
        // 将当前计算或创建结果返回给调用方。
        return;
    }

    // 从集合中移除目标数据，并更新剩余元素顺序。
    events.removeAt(m_selectedStoryIndex);
    // 把当前业务数据写入 QSettings 对应的持久化键。
    settings.setValue(
        QStringLiteral("personIntro/story/events"),
        // 计算或读取本步骤需要的 QJsonDocument，供后续判断和界面更新使用。
        QJsonDocument(events).toJson(QJsonDocument::Compact));
    // 立即同步本地设置，确保最新修改已经写入存储介质。
    settings.sync();
    // 清空故事表单并恢复新增事件模式。
    clearStoryForm();
    // 根据最新事件数据重新生成故事时间线和统计。
    rebuildStoryTimeline();
    // 指定当前界面文案、对象键或持久化配置键。
    setStatus(m_storyStatus, QStringLiteral("事件已删除"));
    // 发出 Qt 信号，通知外层组件同步相关状态。
    emit completionChanged();
}

void PersonIntroStoryPage::clearStoryForm()
{
    // 恢复新增模式，并重置日期、类型和文本输入。
    m_selectedStoryIndex = -1;
    // 计算或读取本步骤需要的 setDate，供后续判断和界面更新使用。
    m_storyDateEdit->setDate(QDate::currentDate());
    // 清空旧内容或旧选择，避免与新数据混合。
    m_storyTitleEdit->clear();
    // 切换当前选中项，使控件定位到目标数据。
    m_storyTypeCombo->setCurrentIndex(0);
    // 清空旧内容或旧选择，避免与新数据混合。
    m_storyDetailEdit->clear();
    // 清空旧内容或旧选择，避免与新数据混合。
    m_storyLearningEdit->clear();
    // 根据当前业务状态显示或隐藏控件。
    m_storyDeleteButton->setVisible(false);
    // 指定当前界面文案、对象键或持久化配置键。
    setStatus(m_storyStatus, QStringLiteral("新事件"));
    // 根据最新事件数据重新生成故事时间线和统计。
    rebuildStoryTimeline();
    // 把键盘焦点移动到目标输入控件。
    m_storyTitleEdit->setFocus();
}

void PersonIntroStoryPage::selectStoryEvent(int index)
{
    // 将 JSON 事件反填到表单，用户可在原记录基础上继续整理。
    const QJsonArray events = QJsonDocument::fromJson(
        // 读取已保存的故事事件数组，准备按索引反填表单。
        profileSettings().value(
            // 指定当前界面文案、对象键或持久化配置键。
            QStringLiteral("personIntro/story/events")).toByteArray()).array();
    // 判断“index < 0 || index >= events.size()”是否成立，成立时执行该分支。
    if (index < 0 || index >= events.size()) {
        // 将当前计算或创建结果返回给调用方。
        return;
    }

    // 创建或读取 JSON 数据结构，并保存到 event。
    const QJsonObject event = events.at(index).toObject();
    // 更新成员 m_selectedStoryIndex，供后续事件回调持续使用。
    m_selectedStoryIndex = index;
    // 计算或读取本步骤需要的 setDate，供后续判断和界面更新使用。
    m_storyDateEdit->setDate(QDate::fromString(
        // 指定当前界面文案、对象键或持久化配置键。
        event.value(QStringLiteral("date")).toString(),
        Qt::ISODate));
    // 更新控件显示文本，使界面反映最新业务状态。
    m_storyTitleEdit->setText(event.value(QStringLiteral("title")).toString());
    // 计算、读取或保存当前步骤所需的数据到 typeIndex。
    const int typeIndex = m_storyTypeCombo->findText(
        // 指定当前界面文案、对象键或持久化配置键。
        event.value(QStringLiteral("type")).toString());
    // 切换当前选中项，使控件定位到目标数据。
    m_storyTypeCombo->setCurrentIndex(qMax(0, typeIndex));
    // 更新控件显示文本，使界面反映最新业务状态。
    m_storyDetailEdit->setPlainText(event.value(QStringLiteral("detail")).toString());
    // 更新控件显示文本，使界面反映最新业务状态。
    m_storyLearningEdit->setPlainText(event.value(QStringLiteral("learning")).toString());
    // 根据当前业务状态显示或隐藏控件。
    m_storyDeleteButton->setVisible(true);
    // 指定当前界面文案、对象键或持久化配置键。
    setStatus(m_storyStatus, QStringLiteral("正在编辑"));
    // 根据最新事件数据重新生成故事时间线和统计。
    rebuildStoryTimeline();
}

void PersonIntroStoryPage::rebuildStoryTimeline()
{
    // 时间线和统计值都由同一份 JSON 数据生成，避免两套状态产生偏差。
    if (m_storyTimelineLayout == nullptr) {
        // 将当前计算或创建结果返回给调用方。
        return;
    }
    // 循环处理当前数据，直到循环条件不再成立。
    while (auto *item = m_storyTimelineLayout->takeAt(0)) {
        // 释放已经从布局中移除的动态对象，避免内存泄漏。
        delete item->widget();
        // 释放已经从布局中移除的动态对象，避免内存泄漏。
        delete item;
    }

    // 解析本地保存的 JSON 数据，并把结果存入 events。
    const QJsonArray events = QJsonDocument::fromJson(
        // 读取已保存的故事事件数组，准备重建时间线。
        profileSettings().value(
            // 指定当前界面文案、对象键或持久化配置键。
            QStringLiteral("personIntro/story/events")).toByteArray()).array();
    // 计算、读取或保存当前步骤所需的数据到 turningCount。
    int turningCount = 0;
    // 计算、读取或保存当前步骤所需的数据到 abilityCount。
    int abilityCount = 0;

    // 判断“events.isEmpty()”是否成立，成立时执行该分支。
    if (events.isEmpty()) {
        // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
        auto *empty = new QWidget;
        // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
        empty->setObjectName("StoryEmpty");
        // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
        auto *emptyLayout = new QVBoxLayout(empty);
        // 设置布局内边距，控制内容与容器边缘的留白。
        emptyLayout->setContentsMargins(18, 24, 18, 24);
        // 设置布局中相邻元素的间距，保持视觉节奏一致。
        emptyLayout->setSpacing(5);
        // 计算、读取或保存当前步骤所需的数据到 title。
        auto *title = makeLabel(QStringLiteral("时间线还没有内容"), "CardTitle");
        // 设置内容对齐方式，保证文字或图形位置统一。
        title->setAlignment(Qt::AlignCenter);
        // 计算、读取或保存当前步骤所需的数据到 text。
        auto *text = makeLabel(
            QStringLiteral("从一个改变过你的选择开始，不需要一次写完整个人生。"),
            "SectionMeta");
        // 设置内容对齐方式，保证文字或图形位置统一。
        text->setAlignment(Qt::AlignCenter);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        emptyLayout->addWidget(title);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        emptyLayout->addWidget(text);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        m_storyTimelineLayout->addWidget(empty);
    }

    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int index = 0; index < events.size(); ++index) {
        // 创建或读取 JSON 数据结构，并保存到 event。
        const QJsonObject event = events.at(index).toObject();
        // 计算、读取或保存当前步骤所需的数据到 type。
        const QString type = event.value(QStringLiteral("type")).toString();
        // 计算、读取或保存当前步骤所需的数据到 learning。
        const QString learning = event.value(QStringLiteral("learning")).toString();
        // 判断“type == QStringLiteral("转折")”是否成立，成立时执行该分支。
        if (type == QStringLiteral("转折")) {
            ++turningCount;
        }
        // 判断“!learning.trimmed().isEmpty()”是否成立，成立时执行该分支。
        if (!learning.trimmed().isEmpty()) {
            ++abilityCount;
        }

        // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
        auto *row = new QWidget;
        // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
        row->setObjectName("StoryEventRow");
        // 设置动态属性，用于保存业务元数据或驱动 QSS 状态样式。
        row->setProperty("selected", index == m_selectedStoryIndex);
        // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
        auto *rowLayout = new QHBoxLayout(row);
        // 设置布局内边距，控制内容与容器边缘的留白。
        rowLayout->setContentsMargins(12, 11, 10, 11);
        // 设置布局中相邻元素的间距，保持视觉节奏一致。
        rowLayout->setSpacing(12);

        // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
        auto *dateColumn = new QVBoxLayout;
        // 设置布局中相邻元素的间距，保持视觉节奏一致。
        dateColumn->setSpacing(1);
        // 实现 fromString，完成该类对应的业务步骤。
        const QDate date = QDate::fromString(
            // 指定当前界面文案、对象键或持久化配置键。
            event.value(QStringLiteral("date")).toString(),
            Qt::ISODate);
        // 计算、读取或保存当前步骤所需的数据到 year。
        auto *year = makeLabel(date.toString(QStringLiteral("yyyy")), "StoryYear");
        // 计算、读取或保存当前步骤所需的数据到 month。
        auto *month = makeLabel(date.toString(QStringLiteral("M月d日")), "StoryDate");
        // 设置内容对齐方式，保证文字或图形位置统一。
        year->setAlignment(Qt::AlignCenter);
        // 设置内容对齐方式，保证文字或图形位置统一。
        month->setAlignment(Qt::AlignCenter);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        dateColumn->addWidget(year);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        dateColumn->addWidget(month);

        // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
        auto *content = new QVBoxLayout;
        // 设置布局中相邻元素的间距，保持视觉节奏一致。
        content->setSpacing(3);
        // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
        auto *titleRow = new QHBoxLayout;
        // 设置布局中相邻元素的间距，保持视觉节奏一致。
        titleRow->setSpacing(7);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        titleRow->addWidget(makeLabel(
            // 指定当前界面文案、对象键或持久化配置键。
            event.value(QStringLiteral("title")).toString(),
            "StoryEventTitle"));
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        titleRow->addWidget(makeLabel(type, "StoryTypeTag"));
        // 加入可伸缩空白，把现有控件推向期望的对齐方向。
        titleRow->addStretch();
        // 把子布局加入当前布局，形成分层的界面结构。
        content->addLayout(titleRow);

        // 计算、读取或保存当前步骤所需的数据到 excerpt。
        QString excerpt = event.value(QStringLiteral("detail")).toString();
        // 判断“excerpt.size() > 52”是否成立，成立时执行该分支。
        if (excerpt.size() > 52) {
            excerpt = excerpt.left(52) + QStringLiteral("…");
        }
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        content->addWidget(makeLabel(excerpt, "StoryExcerpt"));
        // 判断“!learning.isEmpty()”是否成立，成立时执行该分支。
        if (!learning.isEmpty()) {
            // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
            content->addWidget(makeLabel(
                QStringLiteral("留下：%1").arg(learning),
                "StoryLearning"));
        }

        // 计算、读取或保存当前步骤所需的数据到 openButton。
        auto *openButton = makeButton(
            index == m_selectedStoryIndex ? QStringLiteral("编辑中") : QStringLiteral("查看"),
            "StoryOpenButton");
        // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
        connect(openButton, &QPushButton::clicked, this, [this, index]() {
            // 调用 selectStoryEvent 完成本步骤对应的数据处理或界面更新。
            selectStoryEvent(index);
        });

        // 把子布局加入当前布局，形成分层的界面结构。
        rowLayout->addLayout(dateColumn);
        // 把子布局加入当前布局，形成分层的界面结构。
        rowLayout->addLayout(content, 1);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        rowLayout->addWidget(openButton, 0, Qt::AlignVCenter);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        m_storyTimelineLayout->addWidget(row);
    }

    // 更新控件显示文本，使界面反映最新业务状态。
    m_storyCount->setText(QString::number(events.size()));
    // 更新控件显示文本，使界面反映最新业务状态。
    m_storyTurningCount->setText(QString::number(turningCount));
    // 更新控件显示文本，使界面反映最新业务状态。
    m_storyAbilityCount->setText(QString::number(abilityCount));
}
