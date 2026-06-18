#include "personintrooverviewpage.h"
#include "../personintropage_p.h"

// 总览页在构造时完成卡片装配，后续只更新局部状态。
PersonIntroOverviewPage::PersonIntroOverviewPage(QWidget *parent)
    : QWidget(parent)
{
    // 使用零边距外层布局承载内容页，便于被页面栈直接装配。
    auto *layout = new QVBoxLayout(this);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(0, 0, 0, 0);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(createContent());
}

// 计算或读取本步骤需要的 completedManualCount，供后续判断和界面更新使用。
int PersonIntroOverviewPage::completedManualCount() const
{
    // 完成度只统计非空手册字段，默认示例文字同样视为有效内容。
    int completed = 0;
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (auto *editor : m_editors) {
        completed += editor->toPlainText().trimmed().isEmpty() ? 0 : 1;
    }
    // 将当前计算或创建结果返回给调用方。
    return completed;
}

// 计算或读取本步骤需要的 manualFieldCount，供后续判断和界面更新使用。
int PersonIntroOverviewPage::manualFieldCount() const
{
    // 编辑器集合由统一工厂维护，因此集合大小就是手册字段总数。
    return m_editors.size();
}

// 计算或读取本步骤需要的 isEditing，供后续判断和界面更新使用。
bool PersonIntroOverviewPage::isEditing() const
{
    // 向容器提供只读状态查询，不暴露具体按钮或编辑器。
    return m_editMode;
}

void PersonIntroOverviewPage::setCompletion(int percent)
{
    // 页面内完成卡片与聚合页页头展示同一个完成度结果。
    if (m_completionBar != nullptr) {
        // 更新控件数值，使进度或评分显示最新计算结果。
        m_completionBar->setValue(percent);
    }
    // 判断“m_completionValue != nullptr”是否成立，成立时执行该分支。
    if (m_completionValue != nullptr) {
        // 更新控件显示文本，使界面反映最新业务状态。
        m_completionValue->setText(QStringLiteral("%1%").arg(percent));
    }
}

void PersonIntroOverviewPage::toggleEditMode()
{
    // 同一按钮在“进入编辑”和“保存退出”之间切换。
    if (m_editMode) {
        // 调用 saveProfile，校验并持久化当前页面数据。
        saveProfile();
    } else {
        // 调用 setEditMode 设置控件属性，使其符合当前交互或视觉要求。
        setEditMode(true);
    }
}

void PersonIntroOverviewPage::setEditMode(bool enabled)
{
    // 批量切换编辑器只读状态，并刷新 QSS 属性对应的视觉状态。
    m_editMode = enabled;
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (auto *editor : m_editors) {
        // 切换编辑器只读状态，实现查看模式与编辑模式切换。
        editor->setReadOnly(!enabled);
        // 重新应用控件样式，使动态属性变化立即体现在界面上。
        editor->style()->unpolish(editor);
        // 重新应用控件样式，使动态属性变化立即体现在界面上。
        editor->style()->polish(editor);
    }
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (auto *button : m_editButtons) {
        // 更新控件显示文本，使界面反映最新业务状态。
        button->setText(enabled
            ? QStringLiteral("淇濆瓨淇敼")
            : QStringLiteral("缂栬緫璇存槑涔?"));
    }
    // 发出 Qt 信号，通知外层组件同步相关状态。
    emit editModeChanged(enabled);
}

void PersonIntroOverviewPage::saveProfile()
{
    // 使用 storageKey 属性统一持久化多个编辑器，避免为每个字段重复代码。
    auto settings = profileSettings();
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (auto *editor : m_editors) {
        // 把当前业务数据写入 QSettings 对应的持久化键。
        settings.setValue(
            QStringLiteral("personIntro/profile/%1").arg(
                // 调用 toString 完成本步骤对应的数据处理或界面更新。
                editor->property("storageKey").toString()),
            // 调用 trimmed 完成本步骤对应的数据处理或界面更新。
            editor->toPlainText().trimmed());
    }
    // 把当前业务数据写入 QSettings 对应的持久化键。
    settings.setValue(
        QStringLiteral("personIntro/profile/lastSaved"),
        // 计算或读取本步骤需要的 currentDateTime，供后续判断和界面更新使用。
        QDateTime::currentDateTime());
    // 立即同步本地设置，确保最新修改已经写入存储介质。
    settings.sync();
    // 调用 setEditMode 设置控件属性，使其符合当前交互或视觉要求。
    setEditMode(false);
    // 发出 Qt 信号，通知外层组件同步相关状态。
    emit profileSaved();
    // 发出 Qt 信号，通知外层组件同步相关状态。
    emit completionChanged();
}

QWidget *PersonIntroOverviewPage::createContent()
{
    // 总览采用主列与侧列布局：主列记录信息，侧列展示完成度和行动。
    auto *page = new QWidget;
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *layout = new QHBoxLayout(page);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    layout->setSpacing(14);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *mainColumn = new QWidget;
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *mainLayout = new QVBoxLayout(mainColumn);
    // 设置布局内边距，控制内容与容器边缘的留白。
    mainLayout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    mainLayout->setSpacing(14);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    mainLayout->addWidget(createCheckInCard());
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    mainLayout->addWidget(createManualCard());
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    mainLayout->addWidget(createEvidenceCard());
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    mainLayout->addStretch();

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *sideColumn = new QWidget;
    // 固定控件尺寸，避免内容变化引起布局抖动。
    sideColumn->setFixedWidth(278);
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *sideLayout = new QVBoxLayout(sideColumn);
    // 设置布局内边距，控制内容与容器边缘的留白。
    sideLayout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    sideLayout->setSpacing(14);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    sideLayout->addWidget(createCompletionCard());
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    sideLayout->addWidget(createActionCard());
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    sideLayout->addStretch();

    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(mainColumn, 1);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(sideColumn);
    // 将当前计算或创建结果返回给调用方。
    return page;
}

QWidget *PersonIntroOverviewPage::createCheckInCard()
{
    // 每日状态由单选心情和一句聚焦事项组成。
    auto *card = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    card->setObjectName("HeroCard");
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *layout = new QVBoxLayout(card);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(22, 20, 22, 20);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    layout->setSpacing(12);

    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *header = new QHBoxLayout;
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *title = new QVBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    title->setSpacing(2);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    title->addWidget(makeLabel(QStringLiteral("今天的我"), "SectionTitle"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    title->addWidget(makeLabel(
        // 指定当前界面文案、对象键或持久化配置键。
        QDate::currentDate().toString(QStringLiteral("M月d日")),
        "SectionMeta"));
    // 更新成员 m_checkInStatus，供后续事件回调持续使用。
    m_checkInStatus = makeLabel(QString(), "InlineStatus");
    // 把子布局加入当前布局，形成分层的界面结构。
    header->addLayout(title);
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    header->addStretch();
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    header->addWidget(m_checkInStatus, 0, Qt::AlignVCenter);
    // 把子布局加入当前布局，形成分层的界面结构。
    layout->addLayout(header);

    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(makeLabel(
        QStringLiteral("先记录此刻状态，再决定今天需要怎样照顾自己。"),
        "BodyText"));

    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *moodRow = new QHBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    moodRow->setSpacing(8);
    // 创建 QButtonGroup 对象，交由 Qt 父子对象机制管理生命周期。
    m_moodGroup = new QButtonGroup(this);
    // 启用互斥选择，保证按钮组中最多选中一项。
    m_moodGroup->setExclusive(true);
    // 计算、读取或保存当前步骤所需的数据到 moods。
    const QStringList moods = {
        QStringLiteral("精力充足"),
        QStringLiteral("基本稳定"),
        QStringLiteral("有些疲惫"),
        QStringLiteral("需要缓一缓")
    };
    // 从本地 QSettings 读取持久化数据，并保存到 savedMood。
    const QString savedMood = profileSettings().value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/checkIn/mood")).toString();
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int index = 0; index < moods.size(); ++index) {
        // 计算、读取或保存当前步骤所需的数据到 button。
        auto *button = makeButton(moods[index], "MoodButton");
        // 允许按钮保存选中状态，用于标签或模式选择。
        button->setCheckable(true);
        // 设置动态属性，用于保存业务元数据或驱动 QSS 状态样式。
        button->setProperty("moodValue", moods[index]);
        // 同步控件选中状态，使视觉状态与业务数据保持一致。
        button->setChecked(savedMood == moods[index]);
        // 调用 addButton 把当前元素加入目标容器。
        m_moodGroup->addButton(button, index);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        moodRow->addWidget(button, 1);
    }
    // 把子布局加入当前布局，形成分层的界面结构。
    layout->addLayout(moodRow);

    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *focusRow = new QHBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    focusRow->setSpacing(9);
    // 创建 QLineEdit 对象，交由 Qt 父子对象机制管理生命周期。
    m_focusEdit = new QLineEdit;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    m_focusEdit->setObjectName("FocusEdit");
    // 设置输入提示，向用户说明该字段应填写的内容。
    m_focusEdit->setPlaceholderText(QStringLiteral("今天最需要守住的一件事"));
    // 读取上次保存的今日聚焦内容，并回填到输入框。
    m_focusEdit->setText(profileSettings().value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/checkIn/focus")).toString());
    // 计算、读取或保存当前步骤所需的数据到 saveButton。
    auto *saveButton = makeButton(QStringLiteral("记录状态"), "PrimaryButton");

    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(saveButton, &QPushButton::clicked, this, &PersonIntroOverviewPage::saveCheckIn);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    focusRow->addWidget(m_focusEdit, 1);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    focusRow->addWidget(saveButton);
    // 把子布局加入当前布局，形成分层的界面结构。
    layout->addLayout(focusRow);
    // 将当前计算或创建结果返回给调用方。
    return card;
}

QWidget *PersonIntroOverviewPage::createCompletionCard()
{
    // 完成卡片同时提供专题页快捷入口，点击后向容器请求切换页签。
    auto *card = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    card->setObjectName("SideCard");
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *layout = new QVBoxLayout(card);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(20, 18, 20, 18);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    layout->setSpacing(10);

    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *header = new QHBoxLayout;
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    header->addWidget(makeLabel(QStringLiteral("说明书完成度"), "CardTitle"));
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    header->addStretch();
    // 更新成员 m_completionValue，供后续事件回调持续使用。
    m_completionValue = makeLabel(QStringLiteral("0%"), "CompletionValue");
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    header->addWidget(m_completionValue);
    // 把子布局加入当前布局，形成分层的界面结构。
    layout->addLayout(header);

    // 创建 QProgressBar 对象，交由 Qt 父子对象机制管理生命周期。
    m_completionBar = new QProgressBar;
    // 设置控件允许的最小值和最大值范围。
    m_completionBar->setRange(0, 100);
    // 控制进度条内部是否显示默认百分比文字。
    m_completionBar->setTextVisible(false);
    // 固定控件尺寸，避免内容变化引起布局抖动。
    m_completionBar->setFixedHeight(7);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(m_completionBar);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(makeLabel(
        QStringLiteral("完成度来自各专题中已经填写的内容。"),
        "SectionMeta"));

    // 计算、读取或保存当前步骤所需的数据到 entries。
    const QList<QPair<QString, int>> entries = {
        {QStringLiteral("自我总览"), 0},
        {QStringLiteral("人生事迹"), 1},
        {QStringLiteral("价值观提取"), 2},
        {QStringLiteral("健康状态"), 3}
    };
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (const auto &entry : entries) {
        // 计算、读取或保存当前步骤所需的数据到 button。
        auto *button = makeButton(entry.first + QStringLiteral("  →"), "JumpButton");
        // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
        connect(button, &QPushButton::clicked, this, [this, index = entry.second]() {
            // 发出 Qt 信号，通知外层组件同步相关状态。
            emit tabRequested(index);
        });
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        layout->addWidget(button);
    }
    // 将当前计算或创建结果返回给调用方。
    return card;
}

QWidget *PersonIntroOverviewPage::createManualCard()
{
    // 应对手册使用统一的主题区块工厂，保证字段结构和存储规则一致。
    auto *card = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    card->setObjectName("ContentCard");
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *layout = new QVBoxLayout(card);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(20, 18, 20, 20);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    layout->setSpacing(14);

    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *header = new QHBoxLayout;
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    header->addWidget(makeLabel(QStringLiteral("我的应对手册"), "SectionTitle"));
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    header->addStretch();
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    header->addWidget(createEditButton());
    // 把子布局加入当前布局，形成分层的界面结构。
    layout->addLayout(header);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(makeLabel(
        QStringLiteral("把真正有用的经验留下来，状态不好时可以直接照着做。"),
        "SectionMeta"));

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *grid = new QWidget;
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *gridLayout = new QHBoxLayout(grid);
    // 设置布局内边距，控制内容与容器边缘的留白。
    gridLayout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    gridLayout->setSpacing(12);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    gridLayout->addWidget(createTopicSection(
        QStringLiteral("manual/strength"),
        QStringLiteral("我擅长的"),
        QStringLiteral("遇到问题时，哪些能力最可靠？"),
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("梳理复杂信息，并把问题拆成可以行动的小步骤。")), 1);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    gridLayout->addWidget(createTopicSection(
        QStringLiteral("manual/overload"),
        QStringLiteral("过载信号"),
        QStringLiteral("出现什么变化说明该停下来？"),
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("反复拖延、肩颈紧张、对小事失去耐心。")), 1);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    gridLayout->addWidget(createTopicSection(
        QStringLiteral("manual/recovery"),
        QStringLiteral("有效恢复"),
        QStringLiteral("什么做法能真正恢复精力？"),
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("短时散步、减少信息输入、只保留一个关键任务。")), 1);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(grid);
    // 将当前计算或创建结果返回给调用方。
    return card;
}

QWidget *PersonIntroOverviewPage::createEvidenceCard()
{
    // 成长证据最多保留最近五条，突出近期真实发生的改变。
    auto *card = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    card->setObjectName("ContentCard");
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *layout = new QVBoxLayout(card);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(20, 18, 20, 20);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    layout->setSpacing(12);

    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *header = new QHBoxLayout;
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    header->addWidget(makeLabel(QStringLiteral("成长证据"), "SectionTitle"));
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    header->addStretch();
    // 更新成员 m_evidenceStatus，供后续事件回调持续使用。
    m_evidenceStatus = makeLabel(QString(), "InlineStatus");
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    header->addWidget(m_evidenceStatus);
    // 把子布局加入当前布局，形成分层的界面结构。
    layout->addLayout(header);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(makeLabel(
        QStringLiteral("记录真实发生过的改变，避免只凭感受评价自己。"),
        "SectionMeta"));

    // 创建 QVBoxLayout 对象，交由 Qt 父子对象机制管理生命周期。
    m_evidenceListLayout = new QVBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    m_evidenceListLayout->setSpacing(7);
    // 把子布局加入当前布局，形成分层的界面结构。
    layout->addLayout(m_evidenceListLayout);
    // 从本地设置重新读取并展示成长证据列表。
    loadEvidence();

    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *inputRow = new QHBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    inputRow->setSpacing(9);
    // 创建 QLineEdit 对象，交由 Qt 父子对象机制管理生命周期。
    m_evidenceEdit = new QLineEdit;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    m_evidenceEdit->setObjectName("EvidenceEdit");
    // 设置输入提示，向用户说明该字段应填写的内容。
    m_evidenceEdit->setPlaceholderText(QStringLiteral("例如：今天主动拒绝了一项不属于我的工作"));
    // 计算、读取或保存当前步骤所需的数据到 addButton。
    auto *addButton = makeButton(QStringLiteral("添加证据"), "SecondaryButton");

    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(addButton, &QPushButton::clicked, this, &PersonIntroOverviewPage::saveEvidence);

    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(m_evidenceEdit, &QLineEdit::returnPressed, this, &PersonIntroOverviewPage::saveEvidence);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    inputRow->addWidget(m_evidenceEdit, 1);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    inputRow->addWidget(addButton);
    // 把子布局加入当前布局，形成分层的界面结构。
    layout->addLayout(inputRow);
    // 将当前计算或创建结果返回给调用方。
    return card;
}

QWidget *PersonIntroOverviewPage::createActionCard()
{
    // 下一步行动强调可立即开始的小任务，并可一键转化为成长证据。
    auto *card = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    card->setObjectName("ActionCard");
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *layout = new QVBoxLayout(card);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(20, 18, 20, 20);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    layout->setSpacing(12);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(makeLabel(QStringLiteral("下一步行动"), "CardTitle"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(makeLabel(
        QStringLiteral("只留一个现在愿意完成的小行动。"),
        "SectionMeta"));

    // 获取个人说明书统一设置对象，并保存到 settings。
    const auto settings = profileSettings();
    // 更新成员 m_actionDisplay，供后续事件回调持续使用。
    m_actionDisplay = makeLabel(
        // 调用 value 完成本步骤对应的数据处理或界面更新。
        settings.value(
            QStringLiteral("personIntro/action/text"),
            QStringLiteral("还没有设置行动")).toString(),
        "ActionText");
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(m_actionDisplay);

    // 创建 QLineEdit 对象，交由 Qt 父子对象机制管理生命周期。
    m_actionEdit = new QLineEdit;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    m_actionEdit->setObjectName("ActionEdit");
    // 设置输入提示，向用户说明该字段应填写的内容。
    m_actionEdit->setPlaceholderText(QStringLiteral("写下一个可在 15 分钟内开始的行动"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(m_actionEdit);

    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *buttons = new QHBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    buttons->setSpacing(7);
    // 计算、读取或保存当前步骤所需的数据到 saveButton。
    auto *saveButton = makeButton(QStringLiteral("设为下一步"), "SecondaryButton");
    // 计算、读取或保存当前步骤所需的数据到 completeButton。
    auto *completeButton = makeButton(QStringLiteral("标记完成"), "PrimaryButton");

    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(saveButton, &QPushButton::clicked, this, &PersonIntroOverviewPage::saveAction);

    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(completeButton, &QPushButton::clicked, this, &PersonIntroOverviewPage::completeAction);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    buttons->addWidget(saveButton);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    buttons->addWidget(completeButton);
    // 把子布局加入当前布局，形成分层的界面结构。
    layout->addLayout(buttons);
    // 更新成员 m_actionStatus，供后续事件回调持续使用。
    m_actionStatus = makeLabel(QString(), "InlineStatus");
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(m_actionStatus);
    // 将当前计算或创建结果返回给调用方。
    return card;
}

void PersonIntroOverviewPage::saveCheckIn()
{
    // 心情和聚焦事项允许二选一填写，但不能同时为空。
    const auto *moodButton = m_moodGroup->checkedButton();
    // 计算、读取或保存当前步骤所需的数据到 focus。
    const QString focus = m_focusEdit->text().trimmed();
    // 判断“moodButton == nullptr && focus.isEmpty()”是否成立，成立时执行该分支。
    if (moodButton == nullptr && focus.isEmpty()) {
        // 指定当前界面文案、对象键或持久化配置键。
        setStatus(m_checkInStatus, QStringLiteral("选择状态或写下今日重点"), true);
        // 将当前计算或创建结果返回给调用方。
        return;
    }
    // 获取个人说明书统一设置对象，并保存到 settings。
    auto settings = profileSettings();
    // 把当前业务数据写入 QSettings 对应的持久化键。
    settings.setValue(
        QStringLiteral("personIntro/checkIn/mood"),
        moodButton == nullptr ? QString() : moodButton->property("moodValue").toString());
    // 把当前业务数据写入 QSettings 对应的持久化键。
    settings.setValue(QStringLiteral("personIntro/checkIn/focus"), focus);
    // 把当前业务数据写入 QSettings 对应的持久化键。
    settings.setValue(QStringLiteral("personIntro/checkIn/date"), QDate::currentDate());
    // 立即同步本地设置，确保最新修改已经写入存储介质。
    settings.sync();
    // 指定当前界面文案、对象键或持久化配置键。
    setStatus(m_checkInStatus, QStringLiteral("今日状态已记录"));
}

void PersonIntroOverviewPage::saveEvidence()
{
    // 新证据插入列表头部，并限制集合大小以保持首页信息密度。
    const QString text = m_evidenceEdit->text().trimmed();
    // 判断“text.isEmpty()”是否成立，成立时执行该分支。
    if (text.isEmpty()) {
        // 指定当前界面文案、对象键或持久化配置键。
        setStatus(m_evidenceStatus, QStringLiteral("先写下一件真实发生的事"), true);
        // 将当前计算或创建结果返回给调用方。
        return;
    }
    // 获取个人说明书统一设置对象，并保存到 settings。
    auto settings = profileSettings();
    // 计算、读取或保存当前步骤所需的数据到 evidence。
    QStringList evidence = settings.value(QStringLiteral("personIntro/evidence")).toStringList();
    // 把当前数据加入集合，并保持业务要求的顺序。
    evidence.prepend(QStringLiteral("%1|%2").arg(
        // 指定当前界面文案、对象键或持久化配置键。
        QDate::currentDate().toString(QStringLiteral("M月d日")),
        text));
    // 循环处理当前数据，直到循环条件不再成立。
    while (evidence.size() > 5) {
        // 从集合中移除目标数据，并更新剩余元素顺序。
        evidence.removeLast();
    }
    // 把当前业务数据写入 QSettings 对应的持久化键。
    settings.setValue(QStringLiteral("personIntro/evidence"), evidence);
    // 立即同步本地设置，确保最新修改已经写入存储介质。
    settings.sync();
    // 清空旧内容或旧选择，避免与新数据混合。
    m_evidenceEdit->clear();
    // 从本地设置重新读取并展示成长证据列表。
    loadEvidence();
    // 指定当前界面文案、对象键或持久化配置键。
    setStatus(m_evidenceStatus, QStringLiteral("已添加"));
}

void PersonIntroOverviewPage::loadEvidence()
{
    // 每次从持久化数据重建可视列表，确保界面与本地存储一致。
    if (m_evidenceListLayout == nullptr) {
        // 将当前计算或创建结果返回给调用方。
        return;
    }
    // 循环处理当前数据，直到循环条件不再成立。
    while (auto *item = m_evidenceListLayout->takeAt(0)) {
        // 释放已经从布局中移除的动态对象，避免内存泄漏。
        delete item->widget();
        // 释放已经从布局中移除的动态对象，避免内存泄漏。
        delete item;
    }
    // 从本地 QSettings 读取持久化数据，并保存到 evidence。
    QStringList evidence = profileSettings().value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/evidence")).toStringList();
    // 判断“evidence.isEmpty()”是否成立，成立时执行该分支。
    if (evidence.isEmpty()) {
        evidence = {
            QStringLiteral("本周|主动表达了一次边界"),
            QStringLiteral("本周|连续三天完成最小行动")
        };
    }
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (const auto &entry : evidence) {
        // 计算、读取或保存当前步骤所需的数据到 separator。
        const int separator = entry.indexOf('|');
        // 计算、读取或保存当前步骤所需的数据到 date。
        const QString date = separator >= 0 ? entry.left(separator) : QStringLiteral("最近");
        // 计算、读取或保存当前步骤所需的数据到 text。
        const QString text = separator >= 0 ? entry.mid(separator + 1) : entry;
        // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
        auto *row = new QWidget;
        // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
        row->setObjectName("EvidenceRow");
        // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
        auto *layout = new QHBoxLayout(row);
        // 设置布局内边距，控制内容与容器边缘的留白。
        layout->setContentsMargins(10, 8, 10, 8);
        // 设置布局中相邻元素的间距，保持视觉节奏一致。
        layout->setSpacing(10);
        // 计算、读取或保存当前步骤所需的数据到 dateLabel。
        auto *dateLabel = makeLabel(date, "EvidenceDate");
        // 固定控件尺寸，避免内容变化引起布局抖动。
        dateLabel->setFixedWidth(42);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        layout->addWidget(dateLabel);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        layout->addWidget(makeLabel(text, "EvidenceText"), 1);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        m_evidenceListLayout->addWidget(row);
    }
}

void PersonIntroOverviewPage::saveAction()
{
    // 保存前要求具体行动非空，并重置其完成状态。
    const QString action = m_actionEdit->text().trimmed();
    // 判断“action.isEmpty()”是否成立，成立时执行该分支。
    if (action.isEmpty()) {
        // 指定当前界面文案、对象键或持久化配置键。
        setStatus(m_actionStatus, QStringLiteral("先写下一个具体行动"), true);
        // 将当前计算或创建结果返回给调用方。
        return;
    }
    // 获取个人说明书统一设置对象，并保存到 settings。
    auto settings = profileSettings();
    // 把当前业务数据写入 QSettings 对应的持久化键。
    settings.setValue(QStringLiteral("personIntro/action/text"), action);
    // 把当前业务数据写入 QSettings 对应的持久化键。
    settings.setValue(QStringLiteral("personIntro/action/completed"), false);
    // 立即同步本地设置，确保最新修改已经写入存储介质。
    settings.sync();
    // 更新控件显示文本，使界面反映最新业务状态。
    m_actionDisplay->setText(action);
    // 清空旧内容或旧选择，避免与新数据混合。
    m_actionEdit->clear();
    // 指定当前界面文案、对象键或持久化配置键。
    setStatus(m_actionStatus, QStringLiteral("下一步已更新"));
}

void PersonIntroOverviewPage::completeAction()
{
    // 完成行动后同步写入成长证据，形成“计划到结果”的闭环。
    const QString action = profileSettings().value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/action/text")).toString();
    // 判断“action.isEmpty()”是否成立，成立时执行该分支。
    if (action.isEmpty()) {
        // 指定当前界面文案、对象键或持久化配置键。
        setStatus(m_actionStatus, QStringLiteral("还没有可以完成的行动"), true);
        // 将当前计算或创建结果返回给调用方。
        return;
    }
    // 获取个人说明书统一设置对象，并保存到 settings。
    auto settings = profileSettings();
    // 把当前业务数据写入 QSettings 对应的持久化键。
    settings.setValue(QStringLiteral("personIntro/action/completed"), true);
    // 计算、读取或保存当前步骤所需的数据到 evidence。
    QStringList evidence = settings.value(QStringLiteral("personIntro/evidence")).toStringList();
    // 把当前数据加入集合，并保持业务要求的顺序。
    evidence.prepend(QStringLiteral("%1|完成行动：%2").arg(
        // 指定当前界面文案、对象键或持久化配置键。
        QDate::currentDate().toString(QStringLiteral("M月d日")),
        action));
    // 循环处理当前数据，直到循环条件不再成立。
    while (evidence.size() > 5) {
        // 从集合中移除目标数据，并更新剩余元素顺序。
        evidence.removeLast();
    }
    // 把当前业务数据写入 QSettings 对应的持久化键。
    settings.setValue(QStringLiteral("personIntro/evidence"), evidence);
    // 立即同步本地设置，确保最新修改已经写入存储介质。
    settings.sync();
    // 更新控件显示文本，使界面反映最新业务状态。
    m_actionDisplay->setText(QStringLiteral("已完成：%1").arg(action));
    // 从本地设置重新读取并展示成长证据列表。
    loadEvidence();
    // 指定当前界面文案、对象键或持久化配置键。
    setStatus(m_actionStatus, QStringLiteral("已加入成长证据"));
}


QWidget *PersonIntroOverviewPage::createTopicPage(
    // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
    const QString &pageKey,
    // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
    const QString &title,
    // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
    const QString &description,
    // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
    const QList<QPair<QString, QString>> &sections)
{
    // 根据配置列表循环生成主题区块，使同类页面可由数据描述。
    auto *page = new QWidget;
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *layout = new QVBoxLayout(page);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    layout->setSpacing(14);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *intro = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    intro->setObjectName("TopicHeader");
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *introLayout = new QHBoxLayout(intro);
    // 设置布局内边距，控制内容与容器边缘的留白。
    introLayout->setContentsMargins(19, 16, 19, 16);
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *copy = new QVBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    copy->setSpacing(3);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    copy->addWidget(makeLabel(title, "SectionTitle"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    copy->addWidget(makeLabel(description, "BodyText"));
    // 把子布局加入当前布局，形成分层的界面结构。
    introLayout->addLayout(copy);
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    introLayout->addStretch();
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    introLayout->addWidget(createEditButton());
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(intro);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *grid = new QWidget;
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *gridLayout = new QHBoxLayout(grid);
    // 设置布局内边距，控制内容与容器边缘的留白。
    gridLayout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    gridLayout->setSpacing(12);
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int index = 0; index < sections.size(); ++index) {
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        gridLayout->addWidget(createTopicSection(
            QStringLiteral("%1/section%2").arg(pageKey).arg(index),
            sections[index].first,
            sections[index].second,
            // 计算或读取本步骤需要的 QString，供后续判断和界面更新使用。
            QString()), 1);
    }
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(grid);
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    layout->addStretch();
    // 将当前计算或创建结果返回给调用方。
    return page;
}

QWidget *PersonIntroOverviewPage::createTopicSection(
    // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
    const QString &storageKey,
    // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
    const QString &title,
    // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
    const QString &prompt,
    // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
    const QString &defaultText)
{
    // 区块只负责展示标题、提示和绑定存储键的编辑器。
    auto *card = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    card->setObjectName("TopicCard");
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *layout = new QVBoxLayout(card);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(15, 14, 15, 14);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    layout->setSpacing(6);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(makeLabel(title, "TopicTitle"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(makeLabel(prompt, "TopicPrompt"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(createEditor(storageKey, defaultText));
    // 将当前计算或创建结果返回给调用方。
    return card;
}

QPlainTextEdit *PersonIntroOverviewPage::createEditor(
    // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
    const QString &storageKey,
    // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
    const QString &defaultText,
    // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
    int minHeight)
{
    // storageKey 作为编辑器元数据，保存时可统一遍历处理。
    auto settings = profileSettings();
    // 创建 QPlainTextEdit 对象，并保存引用供后续配置和布局使用。
    auto *editor = new QPlainTextEdit;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    editor->setObjectName("ProfileEditor");
    // 设置动态属性，用于保存业务元数据或驱动 QSS 状态样式。
    editor->setProperty("storageKey", storageKey);
    // 设置动态属性，用于保存业务元数据或驱动 QSS 状态样式。
    editor->setProperty("defaultText", defaultText);
    // 切换编辑器只读状态，实现查看模式与编辑模式切换。
    editor->setReadOnly(true);
    // 让 Tab 键切换焦点，而不是在文本中插入制表符。
    editor->setTabChangesFocus(true);
    // 设置文本编辑器按控件宽度自动换行。
    editor->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    // 关闭文本或页面的水平滚动条。
    editor->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    // 设置输入提示，向用户说明该字段应填写的内容。
    editor->setPlaceholderText(QStringLiteral("点击编辑后填写"));
    // 更新控件显示文本，使界面反映最新业务状态。
    editor->setPlainText(settings.value(
        QStringLiteral("personIntro/profile/%1").arg(storageKey),
        defaultText).toString());
    // 设置文本内容与编辑器边缘之间的内部留白。
    editor->document()->setDocumentMargin(0);
    // 设置控件最小尺寸，保证内容在较小窗口中仍可阅读。
    editor->setMinimumHeight(minHeight);
    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(editor->document(), &QTextDocument::contentsChanged, this, [this, editor]() {
        // 调用 updateEditorHeight，根据最新数据刷新对应界面状态。
        updateEditorHeight(editor);
        // 发出 Qt 信号，通知外层组件同步相关状态。
        emit completionChanged();
    });
    // 把当前数据加入集合，并保持业务要求的顺序。
    m_editors.append(editor);
    QTimer::singleShot(0, this, [this, editor]() {
        // 调用 updateEditorHeight，根据最新数据刷新对应界面状态。
        updateEditorHeight(editor);
    });
    // 将当前计算或创建结果返回给调用方。
    return editor;
}

QPushButton *PersonIntroOverviewPage::createEditButton()
{
    // 页内编辑按钮与页头按钮共享同一编辑状态。
    auto *button = makeButton(
        m_editMode ? QStringLiteral("保存修改") : QStringLiteral("编辑说明书"),
        "TextButton");
    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(button, &QPushButton::clicked, this, [this]() {
        m_editMode ? saveProfile() : setEditMode(true);
    });
    // 把当前数据加入集合，并保持业务要求的顺序。
    m_editButtons.append(button);
    // 将当前计算或创建结果返回给调用方。
    return button;
}
