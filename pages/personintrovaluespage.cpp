#include "personintrovaluespage.h"
#include "../personintropage_p.h"
#include "personintrovaluescontrols_p.h"

// 价值观页将选择、排序、证据和冲突决策组织为一个完整工作流。
PersonIntroValuesPage::PersonIntroValuesPage(QWidget *parent)
    : QWidget(parent)
{
    // 页面内容创建时读取本地设置，并建立排序回调和表单联动。
    auto *layout = new QVBoxLayout(this);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(0, 0, 0, 0);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(createContent());
}

// 计算或读取本步骤需要的 hasContent，供后续判断和界面更新使用。
bool PersonIntroValuesPage::hasContent() const
{
    // 完成标准强调质量：至少三个价值、对应证据以及一段个人宣言。
    const auto settings = profileSettings();
    // 计算、读取或保存当前步骤所需的数据到 selectedValues。
    const QStringList selectedValues = settings.value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/values/selected")).toStringList();
    // 解析本地保存的 JSON 数据，并把结果存入 evidence。
    const QJsonArray evidence = QJsonDocument::fromJson(settings.value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/values/evidence")).toByteArray()).array();
    // 计算、读取或保存当前步骤所需的数据到 hasSelectedEvidence。
    bool hasSelectedEvidence = false;
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (const auto &entry : evidence) {
        // 判断“selectedValues.contains(”是否成立，成立时执行该分支。
        if (selectedValues.contains(
                // 指定当前界面文案、对象键或持久化配置键。
                entry.toObject().value(QStringLiteral("value")).toString())) {
            hasSelectedEvidence = true;
            break;
        }
    }
    // 将当前计算或创建结果返回给调用方。
    return selectedValues.size() >= 3
        && hasSelectedEvidence
        && !settings.value(QStringLiteral("personIntro/values/declaration"))
                .toString().trimmed().isEmpty();
}

QWidget *PersonIntroValuesPage::createContent()
{
    // 页面初始化时先创建稳定控件，再根据本地数据重建动态工作区。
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
    intro->setObjectName("ValuesHeader");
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
    copy->addWidget(makeLabel(QStringLiteral("价值观提取"), "ValuesTitle"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    copy->addWidget(makeLabel(
        QStringLiteral("从真实选择中提取标准，建立属于自己的价值优先级。"),
        "BodyText"));
    // 把子布局加入当前布局，形成分层的界面结构。
    introLayout->addLayout(copy, 1);
    // 更新成员 m_valueStatus，供后续事件回调持续使用。
    m_valueStatus = makeLabel(QStringLiteral("最多选择 5 项"), "InlineStatus");
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    introLayout->addWidget(m_valueStatus, 0, Qt::AlignVCenter);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    pageLayout->addWidget(intro);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *stats = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    stats->setObjectName("ValuesStats");
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *statsLayout = new QHBoxLayout(stats);
    // 设置布局内边距，控制内容与容器边缘的留白。
    statsLayout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    statsLayout->setSpacing(1);
    // 计算、读取或保存当前步骤所需的数据到 statItems。
    const QList<QPair<QString, QLabel **>> statItems = {
        {QStringLiteral("核心价值"), &m_valueSelectedCount},
        {QStringLiteral("真实证据"), &m_valueEvidenceCount},
        {QStringLiteral("冲突取舍"), &m_valueConflictCount}
    };
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (const auto &stat : statItems) {
        // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
        auto *item = new QWidget;
        // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
        item->setObjectName("ValuesStatItem");
        // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
        auto *itemLayout = new QVBoxLayout(item);
        // 设置布局内边距，控制内容与容器边缘的留白。
        itemLayout->setContentsMargins(14, 10, 14, 10);
        // 设置布局中相邻元素的间距，保持视觉节奏一致。
        itemLayout->setSpacing(2);
        *stat.second = makeLabel(QStringLiteral("0"), "ValuesStatValue");
        // 设置内容对齐方式，保证文字或图形位置统一。
        (*stat.second)->setAlignment(Qt::AlignCenter);
        // 计算、读取或保存当前步骤所需的数据到 name。
        auto *name = makeLabel(stat.first, "ValuesStatName");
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
    auto *leftColumn = new QWidget;
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *leftLayout = new QVBoxLayout(leftColumn);
    // 设置布局内边距，控制内容与容器边缘的留白。
    leftLayout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    leftLayout->setSpacing(14);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *libraryCard = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    libraryCard->setObjectName("ValuesCard");
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *libraryLayout = new QVBoxLayout(libraryCard);
    // 设置布局内边距，控制内容与容器边缘的留白。
    libraryLayout->setContentsMargins(18, 16, 18, 18);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    libraryLayout->setSpacing(10);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    libraryLayout->addWidget(makeLabel(QStringLiteral("第一步：挑出重要的价值"), "SectionTitle"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    libraryLayout->addWidget(makeLabel(
        QStringLiteral("先凭直觉选择，再用经历验证。不是选择听起来正确的词。"),
        "SectionMeta"));
    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *libraryContainer = new QWidget;
    // 创建 QVBoxLayout 对象，交由 Qt 父子对象机制管理生命周期。
    m_valueLibraryLayout = new QVBoxLayout(libraryContainer);
    // 设置布局内边距，控制内容与容器边缘的留白。
    m_valueLibraryLayout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    m_valueLibraryLayout->setSpacing(7);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    libraryLayout->addWidget(libraryContainer);

    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *customRow = new QHBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    customRow->setSpacing(8);
    // 创建 QLineEdit 对象，交由 Qt 父子对象机制管理生命周期。
    m_customValueEdit = new QLineEdit;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    m_customValueEdit->setObjectName("ValuesCustomEdit");
    // 调用 setMaxLength 设置控件属性，使其符合当前交互或视觉要求。
    m_customValueEdit->setMaxLength(12);
    // 设置输入提示，向用户说明该字段应填写的内容。
    m_customValueEdit->setPlaceholderText(QStringLiteral("没有合适的词？添加自己的价值"));
    // 计算、读取或保存当前步骤所需的数据到 customButton。
    auto *customButton = makeButton(QStringLiteral("添加价值"), "SecondaryButton");

    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(customButton, &QPushButton::clicked, this, &PersonIntroValuesPage::addCustomValue);

    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(m_customValueEdit, &QLineEdit::returnPressed, this, &PersonIntroValuesPage::addCustomValue);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    customRow->addWidget(m_customValueEdit, 1);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    customRow->addWidget(customButton);
    // 把子布局加入当前布局，形成分层的界面结构。
    libraryLayout->addLayout(customRow);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    leftLayout->addWidget(libraryCard);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *priorityCard = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    priorityCard->setObjectName("ValuesCard");
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *priorityLayout = new QVBoxLayout(priorityCard);
    // 设置布局内边距，控制内容与容器边缘的留白。
    priorityLayout->setContentsMargins(18, 16, 18, 18);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    priorityLayout->setSpacing(10);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    priorityLayout->addWidget(makeLabel(QStringLiteral("第二步：排出优先级"), "SectionTitle"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    priorityLayout->addWidget(makeLabel(
        QStringLiteral("当两个价值发生冲突时，排序会帮助你看清真正的选择标准。"),
        "SectionMeta"));
    // 计算、读取或保存当前步骤所需的数据到 dragHint。
    auto *dragHint = makeLabel(
        QStringLiteral("按住左侧拖动柄上下移动，顺序会自动保存。"),
        "ValueDragHint");
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    priorityLayout->addWidget(dragHint);
    // 创建 ValuePriorityList 对象，并保存引用供后续配置和布局使用。
    auto *priorityList = new ValuePriorityList;
    // 更新成员 m_valuePriorityList，供后续事件回调持续使用。
    m_valuePriorityList = priorityList;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    m_valuePriorityList->setObjectName("ValuePriorityList");
    // 调用 setDragDropMode 设置控件属性，使其符合当前交互或视觉要求。
    m_valuePriorityList->setDragDropMode(QAbstractItemView::NoDragDrop);
    // 调用 setDragEnabled 设置控件属性，使其符合当前交互或视觉要求。
    m_valuePriorityList->setDragEnabled(false);
    // 调用 setAcceptDrops 设置控件属性，使其符合当前交互或视觉要求。
    m_valuePriorityList->setAcceptDrops(false);
    // 调用 setDropIndicatorShown 设置控件属性，使其符合当前交互或视觉要求。
    m_valuePriorityList->setDropIndicatorShown(false);
    // 调用 setSelectionMode 设置控件属性，使其符合当前交互或视觉要求。
    m_valuePriorityList->setSelectionMode(QAbstractItemView::SingleSelection);
    // 调用 setUniformItemSizes 设置控件属性，使其符合当前交互或视觉要求。
    m_valuePriorityList->setUniformItemSizes(true);
    // 关闭文本或页面的水平滚动条。
    m_valuePriorityList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    // 设置垂直滚动条显示策略。
    m_valuePriorityList->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    m_valuePriorityList->setSpacing(6);
    priorityList->moveRequested = [this](int sourceRow, int targetRow) {
        // 调用 moveValueTo 完成本步骤对应的数据处理或界面更新。
        moveValueTo(sourceRow, targetRow);
    };
    priorityList->dragStatusChanged = [dragHint](const QString &text, bool active) {
        // 更新控件显示文本，使界面反映最新业务状态。
        dragHint->setText(text);
        // 设置动态属性，用于保存业务元数据或驱动 QSS 状态样式。
        dragHint->setProperty("dragActive", active);
        // 重新应用控件样式，使动态属性变化立即体现在界面上。
        dragHint->style()->unpolish(dragHint);
        // 重新应用控件样式，使动态属性变化立即体现在界面上。
        dragHint->style()->polish(dragHint);
    };
    // 固定控件尺寸，避免内容变化引起布局抖动。
    m_valuePriorityList->setFixedHeight(280);
    // 创建 QShortcut 对象，并保存引用供后续配置和布局使用。
    auto *moveUpShortcut = new QShortcut(
        // 调用 QKeySequence 完成本步骤对应的数据处理或界面更新。
        QKeySequence(Qt::CTRL | Qt::Key_Up), m_valuePriorityList);
    // 创建 QShortcut 对象，并保存引用供后续配置和布局使用。
    auto *moveDownShortcut = new QShortcut(
        // 调用 QKeySequence 完成本步骤对应的数据处理或界面更新。
        QKeySequence(Qt::CTRL | Qt::Key_Down), m_valuePriorityList);
    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(moveUpShortcut, &QShortcut::activated, this, [this]() {
        // 调用 currentRow 完成本步骤对应的数据处理或界面更新。
        moveValue(m_valuePriorityList->currentRow(), -1);
    });
    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(moveDownShortcut, &QShortcut::activated, this, [this]() {
        // 调用 currentRow 完成本步骤对应的数据处理或界面更新。
        moveValue(m_valuePriorityList->currentRow(), 1);
    });
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    priorityLayout->addWidget(m_valuePriorityList);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    leftLayout->addWidget(priorityCard);
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    leftLayout->addStretch();

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *rightColumn = new QWidget;
    // 固定控件尺寸，避免内容变化引起布局抖动。
    rightColumn->setFixedWidth(360);
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *rightLayout = new QVBoxLayout(rightColumn);
    // 设置布局内边距，控制内容与容器边缘的留白。
    rightLayout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    rightLayout->setSpacing(14);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *evidenceCard = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    evidenceCard->setObjectName("ValuesCard");
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *evidenceLayout = new QVBoxLayout(evidenceCard);
    // 设置布局内边距，控制内容与容器边缘的留白。
    evidenceLayout->setContentsMargins(18, 16, 18, 18);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    evidenceLayout->setSpacing(9);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    evidenceLayout->addWidget(makeLabel(QStringLiteral("第三步：用经历验证"), "SectionTitle"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    evidenceLayout->addWidget(makeLabel(
        QStringLiteral("写下一次你真正践行了这个价值的选择。"),
        "SectionMeta"));
    // 创建 QComboBox 对象，交由 Qt 父子对象机制管理生命周期。
    m_valueEvidenceCombo = new QComboBox;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    m_valueEvidenceCombo->setObjectName("ValuesEvidenceCombo");
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    evidenceLayout->addWidget(m_valueEvidenceCombo);
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *evidenceInputRow = new QHBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    evidenceInputRow->setSpacing(8);
    // 创建 QLineEdit 对象，交由 Qt 父子对象机制管理生命周期。
    m_valueEvidenceEdit = new QLineEdit;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    m_valueEvidenceEdit->setObjectName("ValuesEvidenceEdit");
    // 调用 setMaxLength 设置控件属性，使其符合当前交互或视觉要求。
    m_valueEvidenceEdit->setMaxLength(120);
    // 设置输入提示，向用户说明该字段应填写的内容。
    m_valueEvidenceEdit->setPlaceholderText(QStringLiteral("例如：拒绝不合理加班，守住健康"));
    // 更新成员 m_valueEvidenceButton，供后续事件回调持续使用。
    m_valueEvidenceButton = makeButton(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("添加证据"), "ValuesEvidenceButton");

    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(m_valueEvidenceButton, &QPushButton::clicked, this, &PersonIntroValuesPage::saveValueEvidence);

    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(m_valueEvidenceEdit, &QLineEdit::returnPressed, this, &PersonIntroValuesPage::saveValueEvidence);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    evidenceInputRow->addWidget(m_valueEvidenceEdit, 1);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    evidenceInputRow->addWidget(m_valueEvidenceButton);
    // 把子布局加入当前布局，形成分层的界面结构。
    evidenceLayout->addLayout(evidenceInputRow);
    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *evidenceContainer = new QWidget;
    // 创建 QVBoxLayout 对象，交由 Qt 父子对象机制管理生命周期。
    m_valueEvidenceLayout = new QVBoxLayout(evidenceContainer);
    // 设置布局内边距，控制内容与容器边缘的留白。
    m_valueEvidenceLayout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    m_valueEvidenceLayout->setSpacing(6);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    evidenceLayout->addWidget(evidenceContainer);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    rightLayout->addWidget(evidenceCard);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *conflictCard = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    conflictCard->setObjectName("ValuesCard");
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *conflictLayout = new QVBoxLayout(conflictCard);
    // 设置布局内边距，控制内容与容器边缘的留白。
    conflictLayout->setContentsMargins(18, 16, 18, 18);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    conflictLayout->setSpacing(8);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    conflictLayout->addWidget(makeLabel(QStringLiteral("价值冲突实验"), "SectionTitle"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    conflictLayout->addWidget(makeLabel(
        QStringLiteral("记录一次两种价值拉扯时，你最终如何取舍。"),
        "SectionMeta"));
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *comboRow = new QHBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    comboRow->setSpacing(7);
    // 创建 QComboBox 对象，交由 Qt 父子对象机制管理生命周期。
    m_conflictFirstCombo = new QComboBox;
    // 创建 QComboBox 对象，交由 Qt 父子对象机制管理生命周期。
    m_conflictSecondCombo = new QComboBox;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    m_conflictFirstCombo->setObjectName("ValuesConflictFirstCombo");
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    m_conflictSecondCombo->setObjectName("ValuesConflictSecondCombo");
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    comboRow->addWidget(m_conflictFirstCombo, 1);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    comboRow->addWidget(m_conflictSecondCombo, 1);
    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(m_conflictFirstCombo, &QComboBox::currentIndexChanged, this, [this](int index) {
        // 判断“index == m_conflictSecondCombo->currentIndex(”是否成立，成立时执行该分支。
        if (index == m_conflictSecondCombo->currentIndex()
            && m_conflictSecondCombo->count() > 1) {
            // 切换当前选中项，使控件定位到目标数据。
            m_conflictSecondCombo->setCurrentIndex(
                index == m_conflictSecondCombo->count() - 1 ? index - 1 : index + 1);
        }
    });
    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(m_conflictSecondCombo, &QComboBox::currentIndexChanged, this, [this](int index) {
        // 判断“index == m_conflictFirstCombo->currentIndex(”是否成立，成立时执行该分支。
        if (index == m_conflictFirstCombo->currentIndex()
            && m_conflictFirstCombo->count() > 1) {
            // 切换当前选中项，使控件定位到目标数据。
            m_conflictFirstCombo->setCurrentIndex(
                index == m_conflictFirstCombo->count() - 1 ? index - 1 : index + 1);
        }
    });
    // 把子布局加入当前布局，形成分层的界面结构。
    conflictLayout->addLayout(comboRow);
    // 创建 QLineEdit 对象，交由 Qt 父子对象机制管理生命周期。
    m_conflictScenarioEdit = new QLineEdit;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    m_conflictScenarioEdit->setObjectName("ValuesConflictScenarioEdit");
    // 调用 setMaxLength 设置控件属性，使其符合当前交互或视觉要求。
    m_conflictScenarioEdit->setMaxLength(80);
    // 设置输入提示，向用户说明该字段应填写的内容。
    m_conflictScenarioEdit->setPlaceholderText(QStringLiteral("发生冲突的具体场景"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    conflictLayout->addWidget(m_conflictScenarioEdit);
    // 创建 QLineEdit 对象，交由 Qt 父子对象机制管理生命周期。
    m_conflictDecisionEdit = new QLineEdit;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    m_conflictDecisionEdit->setObjectName("ValuesConflictDecisionEdit");
    // 调用 setMaxLength 设置控件属性，使其符合当前交互或视觉要求。
    m_conflictDecisionEdit->setMaxLength(120);
    // 设置输入提示，向用户说明该字段应填写的内容。
    m_conflictDecisionEdit->setPlaceholderText(QStringLiteral("你最终选择了什么，为什么"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    conflictLayout->addWidget(m_conflictDecisionEdit);
    // 更新成员 m_valueConflictButton，供后续事件回调持续使用。
    m_valueConflictButton = makeButton(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("保存这次取舍"), "ValuesConflictButton");

    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(m_valueConflictButton, &QPushButton::clicked, this, &PersonIntroValuesPage::saveValueConflict);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    conflictLayout->addWidget(m_valueConflictButton, 0, Qt::AlignRight);
    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *conflictContainer = new QWidget;
    // 创建 QVBoxLayout 对象，交由 Qt 父子对象机制管理生命周期。
    m_valueConflictLayout = new QVBoxLayout(conflictContainer);
    // 设置布局内边距，控制内容与容器边缘的留白。
    m_valueConflictLayout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    m_valueConflictLayout->setSpacing(6);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    conflictLayout->addWidget(conflictContainer);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    rightLayout->addWidget(conflictCard);
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    rightLayout->addStretch();

    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    workspaceLayout->addWidget(leftColumn, 1);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    workspaceLayout->addWidget(rightColumn);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    pageLayout->addWidget(workspace);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *declarationCard = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    declarationCard->setObjectName("ValuesDeclaration");
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *declarationLayout = new QHBoxLayout(declarationCard);
    // 设置布局内边距，控制内容与容器边缘的留白。
    declarationLayout->setContentsMargins(18, 16, 18, 16);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    declarationLayout->setSpacing(16);
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *declarationCopy = new QVBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    declarationCopy->setSpacing(4);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    declarationCopy->addWidget(makeLabel(QStringLiteral("我的选择声明"), "SectionTitle"));
    // 更新成员 m_valueSummary，供后续事件回调持续使用。
    m_valueSummary = makeLabel(
        QStringLiteral("选择核心价值并补充证据后，这里会形成你的价值摘要。"),
        "ValuesSummary");
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    declarationCopy->addWidget(m_valueSummary);
    // 把子布局加入当前布局，形成分层的界面结构。
    declarationLayout->addLayout(declarationCopy, 1);
    // 创建 QPlainTextEdit 对象，交由 Qt 父子对象机制管理生命周期。
    m_valueDeclarationEdit = new QPlainTextEdit;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    m_valueDeclarationEdit->setObjectName("ValuesDeclarationEdit");
    // 设置输入提示，向用户说明该字段应填写的内容。
    m_valueDeclarationEdit->setPlaceholderText(QStringLiteral("补充一句你希望长期遵守的选择原则"));
    // 读取上次保存的价值宣言，并回填到编辑器。
    m_valueDeclarationEdit->setPlainText(profileSettings().value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/values/declaration")).toString());
    // 固定控件尺寸，避免内容变化引起布局抖动。
    m_valueDeclarationEdit->setFixedSize(330, 72);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    declarationLayout->addWidget(m_valueDeclarationEdit);
    // 计算、读取或保存当前步骤所需的数据到 saveDeclaration。
    auto *saveDeclaration = makeButton(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("保存声明"), "ValuesDeclarationButton");

    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(saveDeclaration, &QPushButton::clicked, this, &PersonIntroValuesPage::saveValueDeclaration);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    declarationLayout->addWidget(saveDeclaration, 0, Qt::AlignBottom);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    pageLayout->addWidget(declarationCard);
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    pageLayout->addStretch();

    // 根据最新价值数据重新生成价值观工作区。
    rebuildValueWorkspace();
    // 将当前计算或创建结果返回给调用方。
    return page;
}

void PersonIntroValuesPage::toggleValue(const QString &value, bool checked)
{
    // 选择数量限制为五项；超限时立即恢复按钮状态并提示原因。
    auto settings = profileSettings();
    // 计算、读取或保存当前步骤所需的数据到 selected。
    QStringList selected = settings.value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/values/selected")).toStringList();
    // 判断“checked”是否成立，成立时执行该分支。
    if (checked) {
        // 判断“selected.contains(value)”是否成立，成立时执行该分支。
        if (selected.contains(value)) {
            // 将当前计算或创建结果返回给调用方。
            return;
        }
        // 判断“selected.size() >= 5”是否成立，成立时执行该分支。
        if (selected.size() >= 5) {
            // 判断“auto *button = qobject_cast<QPushButton *>(sender())”是否成立，成立时执行该分支。
            if (auto *button = qobject_cast<QPushButton *>(sender())) {
                // 调用 blockSignals 完成本步骤对应的数据处理或界面更新。
                button->blockSignals(true);
                // 同步控件选中状态，使视觉状态与业务数据保持一致。
                button->setChecked(false);
                // 调用 blockSignals 完成本步骤对应的数据处理或界面更新。
                button->blockSignals(false);
            }
            // 指定当前界面文案、对象键或持久化配置键。
            setStatus(m_valueStatus, QStringLiteral("最多保留 5 个核心价值"), true);
            // 将当前计算或创建结果返回给调用方。
            return;
        }
        // 把当前数据加入集合，并保持业务要求的顺序。
        selected.append(value);
    } else {
        // 调用 removeAll 从当前集合中移除目标元素。
        selected.removeAll(value);
    }
    // 把当前业务数据写入 QSettings 对应的持久化键。
    settings.setValue(QStringLiteral("personIntro/values/selected"), selected);
    // 立即同步本地设置，确保最新修改已经写入存储介质。
    settings.sync();
    // 指定当前界面文案、对象键或持久化配置键。
    setStatus(m_valueStatus, QStringLiteral("已选择 %1 / 5").arg(selected.size()));
    // 同步价值标签、优先级列表、统计和下拉框状态。
    refreshValueSelectionUi();
}

void PersonIntroValuesPage::addCustomValue()
{
    // 自定义价值先去重，再加入候选库并自动选中。
    const QString value = m_customValueEdit->text().trimmed();
    // 判断“value.isEmpty()”是否成立，成立时执行该分支。
    if (value.isEmpty()) {
        // 指定当前界面文案、对象键或持久化配置键。
        setStatus(m_valueStatus, QStringLiteral("先写下价值名称"), true);
        // 将当前计算或创建结果返回给调用方。
        return;
    }
    // 获取个人说明书统一设置对象，并保存到 settings。
    auto settings = profileSettings();
    // 计算、读取或保存当前步骤所需的数据到 custom。
    QStringList custom = settings.value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/values/custom")).toStringList();
    // 计算、读取或保存当前步骤所需的数据到 defaults。
    const QStringList defaults = {
        QStringLiteral("自由"), QStringLiteral("成长"), QStringLiteral("健康"),
        QStringLiteral("关系"), QStringLiteral("诚实"), QStringLiteral("稳定"),
        QStringLiteral("创造"), QStringLiteral("责任"), QStringLiteral("尊重"),
        QStringLiteral("独立"), QStringLiteral("安全"), QStringLiteral("贡献"),
        QStringLiteral("探索"), QStringLiteral("公平"), QStringLiteral("家庭"),
        QStringLiteral("成就")
    };
    // 判断“defaults.contains(value) || custom.contains(value)”是否成立，成立时执行该分支。
    if (defaults.contains(value) || custom.contains(value)) {
        // 指定当前界面文案、对象键或持久化配置键。
        setStatus(m_valueStatus, QStringLiteral("这个价值已经存在"), true);
        // 将当前计算或创建结果返回给调用方。
        return;
    }
    // 把当前数据加入集合，并保持业务要求的顺序。
    custom.append(value);
    // 把当前业务数据写入 QSettings 对应的持久化键。
    settings.setValue(QStringLiteral("personIntro/values/custom"), custom);
    // 立即同步本地设置，确保最新修改已经写入存储介质。
    settings.sync();
    // 清空旧内容或旧选择，避免与新数据混合。
    m_customValueEdit->clear();
    // 指定当前界面文案、对象键或持久化配置键。
    setStatus(m_valueStatus, QStringLiteral("已添加“%1”").arg(value));
    // 根据最新价值数据重新生成价值观工作区。
    rebuildValueWorkspace();
}

void PersonIntroValuesPage::rebuildValueWorkspace()
{
    // 候选库发生结构变化时才重建按钮，普通勾选不会销毁原控件。
    if (m_valueLibraryLayout == nullptr) {
        // 将当前计算或创建结果返回给调用方。
        return;
    }
    // 清空原有动态内容，准备根据最新数据重新构建界面。
    clearLayout(m_valueLibraryLayout);
    // 清空原有动态内容，准备根据最新数据重新构建界面。
    clearLayout(m_valueEvidenceLayout);
    // 清空原有动态内容，准备根据最新数据重新构建界面。
    clearLayout(m_valueConflictLayout);
    // 清空旧内容或旧选择，避免与新数据混合。
    m_valueButtons.clear();

    // 获取个人说明书统一设置对象，并保存到 settings。
    auto settings = profileSettings();
    // 计算、读取或保存当前步骤所需的数据到 defaults。
    const QStringList defaults = {
        QStringLiteral("自由"), QStringLiteral("成长"), QStringLiteral("健康"),
        QStringLiteral("关系"), QStringLiteral("诚实"), QStringLiteral("稳定"),
        QStringLiteral("创造"), QStringLiteral("责任"), QStringLiteral("尊重"),
        QStringLiteral("独立"), QStringLiteral("安全"), QStringLiteral("贡献"),
        QStringLiteral("探索"), QStringLiteral("公平"), QStringLiteral("家庭"),
        QStringLiteral("成就")
    };
    // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
    QStringList customValues;
    // 计算、读取或保存当前步骤所需的数据到 storedCustomValues。
    const QStringList storedCustomValues = settings.value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/values/custom")).toStringList();
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (const QString &storedValue : storedCustomValues) {
        // 计算、读取或保存当前步骤所需的数据到 value。
        const QString value = storedValue.trimmed();
        // 判断“!value.isEmpty() && !defaults.contains(value) && !customVal...”是否成立，成立时执行该分支。
        if (!value.isEmpty() && !defaults.contains(value) && !customValues.contains(value)) {
            // 把当前数据加入集合，并保持业务要求的顺序。
            customValues.append(value);
        }
    }

    // 计算、读取或保存当前步骤所需的数据到 values。
    QStringList values = defaults;
    // 把当前数据加入集合，并保持业务要求的顺序。
    values.append(customValues);

    // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
    QStringList selected;
    // 计算、读取或保存当前步骤所需的数据到 storedSelected。
    const QStringList storedSelected = settings.value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/values/selected")).toStringList();
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (const QString &storedValue : storedSelected) {
        // 计算、读取或保存当前步骤所需的数据到 value。
        const QString value = storedValue.trimmed();
        // 判断“values.contains(value) && !selected.contains(value) && sele...”是否成立，成立时执行该分支。
        if (values.contains(value) && !selected.contains(value) && selected.size() < 5) {
            // 把当前数据加入集合，并保持业务要求的顺序。
            selected.append(value);
        }
    }
    // 判断“customValues != storedCustomValues || selected != storedSel...”是否成立，成立时执行该分支。
    if (customValues != storedCustomValues || selected != storedSelected) {
        // 把当前业务数据写入 QSettings 对应的持久化键。
        settings.setValue(QStringLiteral("personIntro/values/custom"), customValues);
        // 把当前业务数据写入 QSettings 对应的持久化键。
        settings.setValue(QStringLiteral("personIntro/values/selected"), selected);
        // 立即同步本地设置，确保最新修改已经写入存储介质。
        settings.sync();
    }

    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int start = 0; start < values.size(); start += 4) {
        // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
        auto *row = new QHBoxLayout;
        // 设置布局中相邻元素的间距，保持视觉节奏一致。
        row->setSpacing(7);
        // 遍历当前数据集合，对每个元素执行相同处理。
        for (int index = start; index < qMin(start + 4, values.size()); ++index) {
            // 计算、读取或保存当前步骤所需的数据到 value。
            const QString value = values[index];
            // 计算、读取或保存当前步骤所需的数据到 button。
            auto *button = makeButton(value, "ValueChip");
            // 允许按钮保存选中状态，用于标签或模式选择。
            button->setCheckable(true);
            // 同步控件选中状态，使视觉状态与业务数据保持一致。
            button->setChecked(selected.contains(value));
            // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
            connect(button, &QPushButton::toggled, this, [this, value](bool checked) {
                // 调用 toggleValue 完成本步骤对应的数据处理或界面更新。
                toggleValue(value, checked);
            });
            // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
            row->addWidget(button, 1);
            // 把当前数据加入集合，并保持业务要求的顺序。
            m_valueButtons.append(button);
        }
        // 遍历当前数据集合，对每个元素执行相同处理。
        for (int missing = row->count(); missing < 4; ++missing) {
            // 加入可伸缩空白，把现有控件推向期望的对齐方向。
            row->addStretch(1);
        }
        // 把子布局加入当前布局，形成分层的界面结构。
        m_valueLibraryLayout->addLayout(row);
    }

    // 解析本地保存的 JSON 数据，并把结果存入 evidence。
    const QJsonArray evidence = QJsonDocument::fromJson(
        // 指定当前界面文案、对象键或持久化配置键。
        settings.value(QStringLiteral("personIntro/values/evidence")).toByteArray()).array();
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int index = 0; index < qMin(4, evidence.size()); ++index) {
        // 创建或读取 JSON 数据结构，并保存到 item。
        const QJsonObject item = evidence.at(index).toObject();
        // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
        auto *row = new QWidget;
        // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
        row->setObjectName("ValueEvidenceRow");
        // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
        auto *rowLayout = new QVBoxLayout(row);
        // 设置布局内边距，控制内容与容器边缘的留白。
        rowLayout->setContentsMargins(9, 7, 9, 7);
        // 设置布局中相邻元素的间距，保持视觉节奏一致。
        rowLayout->setSpacing(2);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        rowLayout->addWidget(makeLabel(
            // 指定当前界面文案、对象键或持久化配置键。
            item.value(QStringLiteral("value")).toString(),
            "ValueEvidenceName"));
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        rowLayout->addWidget(makeLabel(
            // 指定当前界面文案、对象键或持久化配置键。
            item.value(QStringLiteral("text")).toString(),
            "ValueEvidenceText"));
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        m_valueEvidenceLayout->addWidget(row);
    }

    // 解析本地保存的 JSON 数据，并把结果存入 conflicts。
    const QJsonArray conflicts = QJsonDocument::fromJson(
        // 指定当前界面文案、对象键或持久化配置键。
        settings.value(QStringLiteral("personIntro/values/conflicts")).toByteArray()).array();
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int index = 0; index < qMin(3, conflicts.size()); ++index) {
        // 创建或读取 JSON 数据结构，并保存到 item。
        const QJsonObject item = conflicts.at(index).toObject();
        // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
        auto *row = new QWidget;
        // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
        row->setObjectName("ValueConflictRow");
        // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
        auto *rowLayout = new QVBoxLayout(row);
        // 设置布局内边距，控制内容与容器边缘的留白。
        rowLayout->setContentsMargins(9, 7, 9, 7);
        // 设置布局中相邻元素的间距，保持视觉节奏一致。
        rowLayout->setSpacing(2);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        rowLayout->addWidget(makeLabel(
            QStringLiteral("%1 × %2").arg(
                // 指定当前界面文案、对象键或持久化配置键。
                item.value(QStringLiteral("first")).toString(),
                // 指定当前界面文案、对象键或持久化配置键。
                item.value(QStringLiteral("second")).toString()),
            "ValueConflictTitle"));
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        rowLayout->addWidget(makeLabel(
            // 指定当前界面文案、对象键或持久化配置键。
            item.value(QStringLiteral("decision")).toString(),
            "ValueConflictText"));
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        m_valueConflictLayout->addWidget(row);
    }

    // 更新控件显示文本，使界面反映最新业务状态。
    m_valueEvidenceCount->setText(QString::number(evidence.size()));
    // 更新控件显示文本，使界面反映最新业务状态。
    m_valueConflictCount->setText(QString::number(conflicts.size()));
    // 同步价值标签、优先级列表、统计和下拉框状态。
    refreshValueSelectionUi();
    // 发出 Qt 信号，通知外层组件同步相关状态。
    emit completionChanged();
}

void PersonIntroValuesPage::refreshValueSelectionUi(bool rebuildPriority)
{
    // 将存储顺序同步到标签、排序列表和两个价值选择下拉框。
    if (m_valuePriorityList == nullptr) {
        // 将当前计算或创建结果返回给调用方。
        return;
    }

    // 获取个人说明书统一设置对象，并保存到 settings。
    auto settings = profileSettings();
    // 计算、读取或保存当前步骤所需的数据到 selected。
    const QStringList selected = settings.value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/values/selected")).toStringList();
    // 计算、读取或保存当前步骤所需的数据到 previousEvidenceValue。
    const QString previousEvidenceValue = m_valueEvidenceCombo->currentText();
    // 计算、读取或保存当前步骤所需的数据到 previousConflictFirst。
    const QString previousConflictFirst = m_conflictFirstCombo->currentText();
    // 计算、读取或保存当前步骤所需的数据到 previousConflictSecond。
    const QString previousConflictSecond = m_conflictSecondCombo->currentText();

    // 判断“rebuildPriority”是否成立，成立时执行该分支。
    if (rebuildPriority) {
        // 调用 setUpdatesEnabled 设置控件属性，使其符合当前交互或视觉要求。
        m_valuePriorityList->setUpdatesEnabled(false);
        // 判断“selected.isEmpty()”是否成立，成立时执行该分支。
        if (selected.isEmpty()) {
            // 计算、读取或保存当前步骤所需的数据到 alreadyEmpty。
            const bool alreadyEmpty = m_valuePriorityList->count() == 1
                && m_valuePriorityList->item(0)->data(Qt::UserRole).toString().isEmpty();
            // 判断“!alreadyEmpty”是否成立，成立时执行该分支。
            if (!alreadyEmpty) {
                // 循环处理当前数据，直到循环条件不再成立。
                while (m_valuePriorityList->count() > 0) {
                    // 释放已经从布局中移除的动态对象，避免内存泄漏。
                    delete m_valuePriorityList->takeItem(0);
                }
                // 创建 QListWidgetItem 对象，并保存引用供后续配置和布局使用。
                auto *emptyItem = new QListWidgetItem(
                    // 指定当前界面文案、对象键或持久化配置键。
                    QStringLiteral("选择价值后，可在这里拖动调整优先级"));
                // 调用 setFlags 设置控件属性，使其符合当前交互或视觉要求。
                emptyItem->setFlags(Qt::NoItemFlags);
                // 调用 setTextAlignment 设置控件属性，使其符合当前交互或视觉要求。
                emptyItem->setTextAlignment(Qt::AlignCenter);
                // 计算或读取本步骤需要的 setSizeHint，供后续判断和界面更新使用。
                emptyItem->setSizeHint(QSize(0, 42));
                // 向当前列表或下拉框加入可选择的数据项。
                m_valuePriorityList->addItem(emptyItem);
            }
        } else {
            // 遍历当前数据集合，对每个元素执行相同处理。
            for (int row = m_valuePriorityList->count() - 1; row >= 0; --row) {
                // 计算、读取或保存当前步骤所需的数据到 value。
                const QString value = m_valuePriorityList->item(row)
                    ->data(Qt::UserRole).toString();
                // 判断“value.isEmpty() || !selected.contains(value)”是否成立，成立时执行该分支。
                if (value.isEmpty() || !selected.contains(value)) {
                    // 释放已经从布局中移除的动态对象，避免内存泄漏。
                    delete m_valuePriorityList->takeItem(row);
                }
            }

            // 遍历当前数据集合，对每个元素执行相同处理。
            for (int index = 0; index < selected.size(); ++index) {
                // 计算、读取或保存当前步骤所需的数据到 currentRow。
                int currentRow = -1;
                // 遍历当前数据集合，对每个元素执行相同处理。
                for (int row = 0; row < m_valuePriorityList->count(); ++row) {
                    // 判断“m_valuePriorityList->item(row)->data(Qt::UserRole).toString(”是否成立，成立时执行该分支。
                    if (m_valuePriorityList->item(row)->data(Qt::UserRole).toString()
                        == selected[index]) {
                        currentRow = row;
                        break;
                    }
                }

                QListWidgetItem *item = nullptr;
                // 判断“currentRow < 0”是否成立，成立时执行该分支。
                if (currentRow < 0) {
                    // 创建 QListWidgetItem 对象，交由 Qt 父子对象机制管理生命周期。
                    item = new QListWidgetItem;
                    // 调用 setData 设置控件属性，使其符合当前交互或视觉要求。
                    item->setData(Qt::UserRole, selected[index]);
                    // 调用 setToolTip 设置控件属性，使其符合当前交互或视觉要求。
                    item->setToolTip(
                        // 指定当前界面文案、对象键或持久化配置键。
                        QStringLiteral("拖动调整顺序，Ctrl+↑ / Ctrl+↓ 也可移动"));
                    // 调用 setFlags 设置控件属性，使其符合当前交互或视觉要求。
                    item->setFlags(
                        Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsDragEnabled);
                    // 计算或读取本步骤需要的 setSizeHint，供后续判断和界面更新使用。
                    item->setSizeHint(QSize(0, 42));
                    // 调用 insertItem 完成本步骤对应的数据处理或界面更新。
                    m_valuePriorityList->insertItem(index, item);
                } else if (currentRow != index) {
                    item = m_valuePriorityList->takeItem(currentRow);
                    // 调用 insertItem 完成本步骤对应的数据处理或界面更新。
                    m_valuePriorityList->insertItem(index, item);
                } else {
                    item = m_valuePriorityList->item(index);
                }
                // 更新控件显示文本，使界面反映最新业务状态。
                item->setText(QStringLiteral("⋮⋮   %1   %2")
                    .arg(index + 1)
                    .arg(selected[index]));
            }
        }
        // 调用 setUpdatesEnabled 设置控件属性，使其符合当前交互或视觉要求。
        m_valuePriorityList->setUpdatesEnabled(true);
        // 请求 Qt 在下一次绘制周期重绘当前控件。
        m_valuePriorityList->viewport()->update();
    }

    // 计算、读取或保存当前步骤所需的数据到 syncComboItems。
    const auto syncComboItems = [&selected](QComboBox *combo) {
        // 调用 setUpdatesEnabled 设置控件属性，使其符合当前交互或视觉要求。
        combo->setUpdatesEnabled(false);
        // 调用 blockSignals 完成本步骤对应的数据处理或界面更新。
        combo->blockSignals(true);
        // 遍历当前数据集合，对每个元素执行相同处理。
        for (int index = combo->count() - 1; index >= 0; --index) {
            // 判断“!selected.contains(combo->itemText(index))”是否成立，成立时执行该分支。
            if (!selected.contains(combo->itemText(index))) {
                // 调用 removeItem 从当前集合中移除目标元素。
                combo->removeItem(index);
            }
        }
        // 遍历当前数据集合，对每个元素执行相同处理。
        for (int index = 0; index < selected.size(); ++index) {
            // 计算、读取或保存当前步骤所需的数据到 currentIndex。
            const int currentIndex = combo->findText(selected[index]);
            // 判断“currentIndex < 0”是否成立，成立时执行该分支。
            if (currentIndex < 0) {
                // 调用 insertItem 完成本步骤对应的数据处理或界面更新。
                combo->insertItem(index, selected[index]);
            } else if (currentIndex != index) {
                // 计算、读取或保存当前步骤所需的数据到 text。
                const QString text = combo->itemText(currentIndex);
                // 调用 removeItem 从当前集合中移除目标元素。
                combo->removeItem(currentIndex);
                // 调用 insertItem 完成本步骤对应的数据处理或界面更新。
                combo->insertItem(index, text);
            }
        }
        // 调用 blockSignals 完成本步骤对应的数据处理或界面更新。
        combo->blockSignals(false);
        // 调用 setUpdatesEnabled 设置控件属性，使其符合当前交互或视觉要求。
        combo->setUpdatesEnabled(true);
        // 请求 Qt 在下一次绘制周期重绘当前控件。
        combo->update();
    };
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (auto *combo : {m_valueEvidenceCombo, m_conflictFirstCombo, m_conflictSecondCombo}) {
        // 调用 syncComboItems 完成本步骤对应的数据处理或界面更新。
        syncComboItems(combo);
    }

    // 计算、读取或保存当前步骤所需的数据到 restoreComboValue。
    const auto restoreComboValue = [](QComboBox *combo, const QString &value) {
        // 计算、读取或保存当前步骤所需的数据到 index。
        const int index = combo->findText(value);
        // 判断“index >= 0”是否成立，成立时执行该分支。
        if (index >= 0) {
            // 切换当前选中项，使控件定位到目标数据。
            combo->setCurrentIndex(index);
        }
    };
    // 调用 restoreComboValue 完成本步骤对应的数据处理或界面更新。
    restoreComboValue(m_valueEvidenceCombo, previousEvidenceValue);
    // 调用 restoreComboValue 完成本步骤对应的数据处理或界面更新。
    restoreComboValue(m_conflictFirstCombo, previousConflictFirst);
    // 调用 restoreComboValue 完成本步骤对应的数据处理或界面更新。
    restoreComboValue(m_conflictSecondCombo, previousConflictSecond);
    // 判断“m_conflictSecondCombo->currentIndex() == m_conflictFirstCom...”是否成立，成立时执行该分支。
    if (m_conflictSecondCombo->currentIndex() == m_conflictFirstCombo->currentIndex()
        && m_conflictSecondCombo->count() > 1) {
        // 切换当前选中项，使控件定位到目标数据。
        m_conflictSecondCombo->setCurrentIndex(
            // 调用 currentIndex 完成本步骤对应的数据处理或界面更新。
            m_conflictFirstCombo->currentIndex() == 0 ? 1 : 0);
    }

    // 计算、读取或保存当前步骤所需的数据到 hasValue。
    const bool hasValue = !selected.isEmpty();
    // 计算、读取或保存当前步骤所需的数据到 hasConflictPair。
    const bool hasConflictPair = selected.size() >= 2;
    // 根据当前业务条件启用或禁用控件。
    m_valueEvidenceCombo->setEnabled(hasValue);
    // 根据当前业务条件启用或禁用控件。
    m_valueEvidenceEdit->setEnabled(hasValue);
    // 根据当前业务条件启用或禁用控件。
    m_valueEvidenceButton->setEnabled(hasValue);
    // 根据当前业务条件启用或禁用控件。
    m_conflictFirstCombo->setEnabled(hasConflictPair);
    // 根据当前业务条件启用或禁用控件。
    m_conflictSecondCombo->setEnabled(hasConflictPair);
    // 根据当前业务条件启用或禁用控件。
    m_conflictScenarioEdit->setEnabled(hasConflictPair);
    // 根据当前业务条件启用或禁用控件。
    m_conflictDecisionEdit->setEnabled(hasConflictPair);
    // 根据当前业务条件启用或禁用控件。
    m_valueConflictButton->setEnabled(hasConflictPair);

    // 解析本地保存的 JSON 数据，并把结果存入 evidence。
    const QJsonArray evidence = QJsonDocument::fromJson(
        // 指定当前界面文案、对象键或持久化配置键。
        settings.value(QStringLiteral("personIntro/values/evidence")).toByteArray()).array();
    // 更新控件显示文本，使界面反映最新业务状态。
    m_valueSelectedCount->setText(QString::number(selected.size()));
    // 判断“selected.isEmpty()”是否成立，成立时执行该分支。
    if (selected.isEmpty()) {
        // 更新控件显示文本，使界面反映最新业务状态。
        m_valueSummary->setText(QStringLiteral(
            "选择核心价值并补充证据后，这里会形成你的价值摘要。"));
    } else {
        // 更新控件显示文本，使界面反映最新业务状态。
        m_valueSummary->setText(QStringLiteral(
            "当前最重要的是 %1。已有 %2 条真实经历支持这些选择。")
            .arg(selected.mid(0, 3).join(QStringLiteral("、")))
            .arg(evidence.size()));
    }
    // 发出 Qt 信号，通知外层组件同步相关状态。
    emit completionChanged();
}

void PersonIntroValuesPage::moveValue(int index, int direction)
{
    // 键盘快捷移动最终复用 moveValueTo，保证排序规则只有一个实现。
    const int target = index + direction;
    // 调用 moveValueTo 完成本步骤对应的数据处理或界面更新。
    moveValueTo(index, target);
}

void PersonIntroValuesPage::moveValueTo(int sourceIndex, int targetIndex)
{
    // 修改持久化顺序后重建排序视图，保证显示顺序与数据顺序一致。
    auto settings = profileSettings();
    // 计算、读取或保存当前步骤所需的数据到 selected。
    QStringList selected = settings.value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/values/selected")).toStringList();
    // 判断“sourceIndex < 0 || sourceIndex >= selected.size(”是否成立，成立时执行该分支。
    if (sourceIndex < 0 || sourceIndex >= selected.size()
        || targetIndex < 0 || targetIndex >= selected.size()
        || sourceIndex == targetIndex) {
        // 将当前计算或创建结果返回给调用方。
        return;
    }

    // 从集合中移除目标数据，并更新剩余元素顺序。
    const QString movedValue = selected.takeAt(sourceIndex);
    // 把当前数据加入集合，并保持业务要求的顺序。
    selected.insert(targetIndex, movedValue);
    // 把当前业务数据写入 QSettings 对应的持久化键。
    settings.setValue(QStringLiteral("personIntro/values/selected"), selected);
    // 立即同步本地设置，确保最新修改已经写入存储介质。
    settings.sync();
    // 同步价值标签、优先级列表、统计和下拉框状态。
    refreshValueSelectionUi();
    // 切换当前选中项，使控件定位到目标数据。
    m_valuePriorityList->setCurrentRow(targetIndex);
    // 指定当前界面文案、对象键或持久化配置键。
    setStatus(m_valueStatus, QStringLiteral("优先级已自动保存"));
}

void PersonIntroValuesPage::saveValueEvidence()
{
    // 证据必须绑定当前已选择的价值，避免生成失去上下文的记录。
    const QString value = m_valueEvidenceCombo->currentText();
    // 计算、读取或保存当前步骤所需的数据到 text。
    const QString text = m_valueEvidenceEdit->text().trimmed();
    // 判断“value.isEmpty() || text.isEmpty()”是否成立，成立时执行该分支。
    if (value.isEmpty() || text.isEmpty()) {
        // 指定当前界面文案、对象键或持久化配置键。
        setStatus(m_valueStatus, QStringLiteral("先选择价值并写下真实经历"), true);
        // 将当前计算或创建结果返回给调用方。
        return;
    }
    // 获取个人说明书统一设置对象，并保存到 settings。
    auto settings = profileSettings();
    // 解析本地保存的 JSON 数据，并把结果存入 evidence。
    QJsonArray evidence = QJsonDocument::fromJson(
        // 指定当前界面文案、对象键或持久化配置键。
        settings.value(QStringLiteral("personIntro/values/evidence")).toByteArray()).array();
    // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
    QJsonArray updated;
    // 把当前数据加入集合，并保持业务要求的顺序。
    updated.append(QJsonObject {
        {QStringLiteral("value"), value},
        {QStringLiteral("text"), text},
        {QStringLiteral("date"), QDate::currentDate().toString(Qt::ISODate)}
    });
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (const auto &item : evidence) {
        // 把当前数据加入集合，并保持业务要求的顺序。
        updated.append(item);
    }
    // 把当前业务数据写入 QSettings 对应的持久化键。
    settings.setValue(
        QStringLiteral("personIntro/values/evidence"),
        // 计算或读取本步骤需要的 QJsonDocument，供后续判断和界面更新使用。
        QJsonDocument(updated).toJson(QJsonDocument::Compact));
    // 立即同步本地设置，确保最新修改已经写入存储介质。
    settings.sync();
    // 清空旧内容或旧选择，避免与新数据混合。
    m_valueEvidenceEdit->clear();
    // 指定当前界面文案、对象键或持久化配置键。
    setStatus(m_valueStatus, QStringLiteral("价值证据已添加"));
    // 根据最新价值数据重新生成价值观工作区。
    rebuildValueWorkspace();
}

void PersonIntroValuesPage::saveValueConflict()
{
    // 冲突记录要求两个不同价值，并保存场景和最终取舍依据。
    const QString first = m_conflictFirstCombo->currentText();
    // 计算、读取或保存当前步骤所需的数据到 second。
    const QString second = m_conflictSecondCombo->currentText();
    // 计算、读取或保存当前步骤所需的数据到 scenario。
    const QString scenario = m_conflictScenarioEdit->text().trimmed();
    // 计算、读取或保存当前步骤所需的数据到 decision。
    const QString decision = m_conflictDecisionEdit->text().trimmed();
    // 判断“first.isEmpty() || second.isEmpty(”是否成立，成立时执行该分支。
    if (first.isEmpty() || second.isEmpty() || first == second
        || scenario.isEmpty() || decision.isEmpty()) {
        // 指定当前界面文案、对象键或持久化配置键。
        setStatus(m_valueStatus, QStringLiteral("请选择两个不同价值并完成取舍记录"), true);
        // 将当前计算或创建结果返回给调用方。
        return;
    }
    // 获取个人说明书统一设置对象，并保存到 settings。
    auto settings = profileSettings();
    // 解析本地保存的 JSON 数据，并把结果存入 conflicts。
    QJsonArray conflicts = QJsonDocument::fromJson(
        // 指定当前界面文案、对象键或持久化配置键。
        settings.value(QStringLiteral("personIntro/values/conflicts")).toByteArray()).array();
    // 计算或读取本步骤需要的 该数据，供后续判断和界面更新使用。
    QJsonArray updated;
    // 把当前数据加入集合，并保持业务要求的顺序。
    updated.append(QJsonObject {
        {QStringLiteral("first"), first},
        {QStringLiteral("second"), second},
        {QStringLiteral("scenario"), scenario},
        {QStringLiteral("decision"), decision}
    });
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (const auto &item : conflicts) {
        // 把当前数据加入集合，并保持业务要求的顺序。
        updated.append(item);
    }
    // 把当前业务数据写入 QSettings 对应的持久化键。
    settings.setValue(
        QStringLiteral("personIntro/values/conflicts"),
        // 计算或读取本步骤需要的 QJsonDocument，供后续判断和界面更新使用。
        QJsonDocument(updated).toJson(QJsonDocument::Compact));
    // 立即同步本地设置，确保最新修改已经写入存储介质。
    settings.sync();
    // 清空旧内容或旧选择，避免与新数据混合。
    m_conflictScenarioEdit->clear();
    // 清空旧内容或旧选择，避免与新数据混合。
    m_conflictDecisionEdit->clear();
    // 指定当前界面文案、对象键或持久化配置键。
    setStatus(m_valueStatus, QStringLiteral("这次取舍已保存"));
    // 根据最新价值数据重新生成价值观工作区。
    rebuildValueWorkspace();
}

void PersonIntroValuesPage::saveValueDeclaration()
{
    // 宣言是价值观专题的总结性输出，也是完成度判定条件之一。
    const QString declaration = m_valueDeclarationEdit->toPlainText().trimmed();
    // 判断“declaration.isEmpty()”是否成立，成立时执行该分支。
    if (declaration.isEmpty()) {
        // 指定当前界面文案、对象键或持久化配置键。
        setStatus(m_valueStatus, QStringLiteral("先写下一句选择原则"), true);
        // 将当前计算或创建结果返回给调用方。
        return;
    }
    // 获取个人说明书统一设置对象，并保存到 settings。
    auto settings = profileSettings();
    // 把当前业务数据写入 QSettings 对应的持久化键。
    settings.setValue(QStringLiteral("personIntro/values/declaration"), declaration);
    // 立即同步本地设置，确保最新修改已经写入存储介质。
    settings.sync();
    // 指定当前界面文案、对象键或持久化配置键。
    setStatus(m_valueStatus, QStringLiteral("选择声明已保存"));
    // 发出 Qt 信号，通知外层组件同步相关状态。
    emit completionChanged();
}
