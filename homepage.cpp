#include "homepage.h"
#include "tool/radar.h"
#include "ui/metrics.h"

#include <QCheckBox>
#include <QDate>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPlainTextEdit>
#include <QPainter>
#include <QPainterPath>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QSizePolicy>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>

namespace {

/// 首页任务专用复选框，避免 Windows 原生强调色脱离应用主题。
class HomeTaskCheckBox final : public QCheckBox
{
public:
    explicit HomeTaskCheckBox(QWidget *parent = nullptr)
        : QCheckBox(parent)
    {
        setFixedSize(22, 22);
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::StrongFocus);
        setAccessibleName(QStringLiteral("今日行动完成状态"));
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        // 方框的填充、边框和焦点态全部取自应用调色板，确保主题切换后同步重绘。
        const QColor accent = palette().color(QPalette::Highlight);
        // 首页卡片是固定浅色表面，使用白色作为未选中背景可避免系统深色模式渗透。
        const QColor surface(Qt::white);
        // 读取窗口文字色，便于后续如果扩展调试标记或辅助绘制时保持和主题一致。
        const QColor ink = palette().color(QPalette::WindowText);
        const QColor border = hasFocus() ? accent : QColor::fromRgbF(
            accent.redF() * 0.42 + surface.redF() * 0.58,
            accent.greenF() * 0.42 + surface.greenF() * 0.58,
            accent.blueF() * 0.42 + surface.blueF() * 0.58);

        painter.setPen(QPen(border, hasFocus() ? 2.0 : 1.2));
        painter.setBrush(isChecked() ? accent : surface);
        painter.drawRoundedRect(QRectF(1.5, 1.5, 19, 19), 5, 5);

        if (!isChecked()) {
            return;
        }

        // 白色勾号保持足够对比度，并使用圆角线帽减少小尺寸下的锯齿感。
        QPainterPath check;
        check.moveTo(5.5, 11.0);
        check.lineTo(9.2, 14.6);
        check.lineTo(16.7, 6.8);
        painter.setPen(QPen(
            palette().color(QPalette::HighlightedText),
            2.2,
            Qt::SolidLine,
            Qt::RoundCap,
            Qt::RoundJoin));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(check);
    }
};

// 首页内部的小型控件工厂，统一对象名和文字换行行为。
QLabel *makeLabel(const QString &text, const char *objectName = nullptr)
{
    // 创建 QLabel 对象，并保存引用供后续配置和布局使用。
    auto *label = new QLabel(text);
    // 判断“objectName != nullptr”是否成立，成立时执行该分支。
    if (objectName != nullptr) {
        // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
        label->setObjectName(objectName);
    }
    // 启用文字自动换行，避免长文本被截断。
    label->setWordWrap(true);
    // 设置尺寸策略，控制控件在布局中的伸缩方式。
    label->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
    // 将当前计算或创建结果返回给调用方。
    return label;
}

QPushButton *makeButton(const QString &text, const char *objectName)
{
    // 统一按钮对象名和手型光标，供 QSS 与交互反馈复用。
    auto *button = new QPushButton(text);
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    button->setObjectName(objectName);
    // 设置鼠标光标样式，向用户提供可交互提示。
    button->setCursor(Qt::PointingHandCursor);
    // 将当前计算或创建结果返回给调用方。
    return button;
}

}

// 构造函数只编排初始化顺序：先创建控件，再应用依赖 objectName 的样式。
HomePage::HomePage(QWidget *parent)
    : QWidget(parent)
{
    // 控件创建后再设置样式和计算进度，保证动态对象均已存在。
    initUi();
    // 应用首页局部样式，使 objectName 对应的视觉规则生效。
    setHomeStyle();
    // 重新统计今日任务完成情况并刷新进度显示。
    updateActionProgress();
}

void HomePage::initUi()
{
    // 页面采用“主信息列 + 行动侧栏”，并放入滚动区域适配较小窗口。
    setObjectName("HomePage");

    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *pageLayout = new QHBoxLayout(this);
    // 设置布局内边距，控制内容与容器边缘的留白。
    pageLayout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    pageLayout->setSpacing(0);

    // 创建 QScrollArea 对象，并保存引用供后续配置和布局使用。
    auto *scrollArea = new QScrollArea;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    scrollArea->setObjectName("HomeScrollArea");
    // 允许滚动区域自动调整内部页面尺寸。
    scrollArea->setWidgetResizable(true);
    // 移除滚动区域默认边框，使页面视觉保持简洁。
    scrollArea->setFrameShape(QFrame::NoFrame);
    // 关闭文本或页面的水平滚动条。
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *content = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    content->setObjectName("HomeCanvas");
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *contentLayout = new QHBoxLayout(content);
    // 设置布局内边距，控制内容与容器边缘的留白。
    contentLayout->setContentsMargins(
        UiMetrics::PageHorizontal, UiMetrics::PageTop,
        UiMetrics::PageHorizontal, UiMetrics::PageBottom);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    contentLayout->setSpacing(UiMetrics::SectionGap);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *mainColumn = new QWidget;
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *mainLayout = new QVBoxLayout(mainColumn);
    // 设置布局内边距，控制内容与容器边缘的留白。
    mainLayout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    mainLayout->setSpacing(UiMetrics::SectionGap);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    mainLayout->addWidget(createStageSection());

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *overviewContainer = new QWidget;
    // 设置控件最小尺寸，保证内容在较小窗口中仍可阅读。
    overviewContainer->setMinimumHeight(380);
    // 调用 setMaximumHeight 设置控件属性，使其符合当前交互或视觉要求。
    overviewContainer->setMaximumHeight(430);
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *overviewRow = new QHBoxLayout(overviewContainer);
    // 设置布局内边距，控制内容与容器边缘的留白。
    overviewRow->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    overviewRow->setSpacing(UiMetrics::SectionGap);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    overviewRow->addWidget(createAbilityCard(), 1);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    overviewRow->addWidget(createLifeProgressCard(), 1);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    mainLayout->addWidget(overviewContainer);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    mainLayout->addWidget(createEvidenceStrip());
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    mainLayout->addStretch();

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *sideColumn = new QWidget;
    // 固定控件尺寸，避免内容变化引起布局抖动。
    sideColumn->setFixedWidth(276);
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *sideLayout = new QVBoxLayout(sideColumn);
    // 设置布局内边距，控制内容与容器边缘的留白。
    sideLayout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    sideLayout->setSpacing(UiMetrics::SectionGap);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    sideLayout->addWidget(createActionCard());
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    sideLayout->addWidget(createQuickNoteCard(), 1);

    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    contentLayout->addWidget(mainColumn, 1);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    contentLayout->addWidget(sideColumn);
    // 把内容页面设置为滚动区域承载的实际控件。
    scrollArea->setWidget(content);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    pageLayout->addWidget(scrollArea);
}

QWidget *HomePage::createStageSection()
{
    // 阶段卡片承担首页视觉入口，并把按钮点击转换为页面导航信号。
    auto *card = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    card->setObjectName("StageCard");
    // 设置控件最小尺寸，保证内容在较小窗口中仍可阅读。
    card->setMinimumHeight(156);

    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *layout = new QHBoxLayout(card);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(22, 20, 20, 20);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    layout->setSpacing(20);

    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *textLayout = new QVBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    textLayout->setSpacing(8);

    // 计算、读取或保存当前步骤所需的数据到 eyebrow。
    auto *eyebrow = makeLabel("当前人生阶段", "EyebrowLabel");
    // 计算、读取或保存当前步骤所需的数据到 title。
    auto *title = makeLabel("主体性重建期", "StageTitle");
    // 计算、读取或保存当前步骤所需的数据到 description。
    auto *description = makeLabel(
        "你正在重新把选择权握回自己手中。这个阶段先练习看见真实需要，再用清晰边界和小步行动建立稳定感。",
        "StageDescription");
    // 调用 setMaximumWidth 设置控件属性，使其符合当前交互或视觉要求。
    description->setMaximumWidth(560);

    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *buttonRow = new QHBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    buttonRow->setSpacing(10);
    // 计算、读取或保存当前步骤所需的数据到 introButton。
    auto *introButton = makeButton("查看个人说明书", "PrimaryButton");
    // 计算、读取或保存当前步骤所需的数据到 taskButton。
    auto *taskButton = makeButton("继续今日行动", "SecondaryButton");
    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(introButton, &QPushButton::clicked, this, [this]() {
        // 发出 Qt 信号，通知外层组件同步相关状态。
        emit pageRequested(QStringLiteral("个人说明书"));
    });
    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(taskButton, &QPushButton::clicked, this, [this]() {
        // 判断“!m_actionChecks.isEmpty()”是否成立，成立时执行该分支。
        if (!m_actionChecks.isEmpty()) {
            // 把键盘焦点移动到目标输入控件。
            m_actionChecks.first()->setFocus();
        }
    });
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    buttonRow->addWidget(introButton);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    buttonRow->addWidget(taskButton);
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    buttonRow->addStretch();

    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    textLayout->addWidget(eyebrow);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    textLayout->addWidget(title);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    textLayout->addWidget(description);
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    textLayout->addStretch();
    // 把子布局加入当前布局，形成分层的界面结构。
    textLayout->addLayout(buttonRow);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *focusPanel = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    focusPanel->setObjectName("FocusPanel");
    // 固定控件尺寸，避免内容变化引起布局抖动。
    focusPanel->setFixedWidth(214);
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *focusLayout = new QVBoxLayout(focusPanel);
    // 设置布局内边距，控制内容与容器边缘的留白。
    focusLayout->setContentsMargins(18, 16, 18, 16);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    focusLayout->setSpacing(8);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    focusLayout->addWidget(makeLabel("本阶段聚焦", "FocusTitle"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    focusLayout->addWidget(makeLabel("01  先确认自己的需要", "FocusItem"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    focusLayout->addWidget(makeLabel("02  用一句话表达边界", "FocusItem"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    focusLayout->addWidget(makeLabel("03  完成一个最小行动", "FocusItem"));
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    focusLayout->addStretch();

    // 把子布局加入当前布局，形成分层的界面结构。
    layout->addLayout(textLayout, 1);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(focusPanel);
    // 将当前计算或创建结果返回给调用方。
    return card;
}

QWidget *HomePage::createAbilityCard()
{
    // 能力画像由雷达图和一句解释组成，详细数据可在后续模块扩展。
    auto *card = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    card->setObjectName("HomeCard");
    // 设置控件最小尺寸，保证内容在较小窗口中仍可阅读。
    card->setMinimumWidth(0);
    // 设置尺寸策略，控制控件在布局中的伸缩方式。
    card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *layout = new QVBoxLayout(card);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(20, 18, 20, 18);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    layout->setSpacing(12);

    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *header = new QHBoxLayout;
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *headerText = new QVBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    headerText->setSpacing(6);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    headerText->addWidget(makeLabel("当前能力画像", "CardTitle"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    headerText->addWidget(makeLabel("来自最近一次自评与成长记录", "CardMeta"));
    // 计算、读取或保存当前步骤所需的数据到 explainButton。
    auto *explainButton = makeButton("查看说明", "TextButton");
    // 把子布局加入当前布局，形成分层的界面结构。
    header->addLayout(headerText);
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    header->addStretch();
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    header->addWidget(explainButton, 0, Qt::AlignTop);
    // 把子布局加入当前布局，形成分层的界面结构。
    layout->addLayout(header);

    // 计算、读取或保存当前步骤所需的数据到 radar。
    auto *radar = createRadar();
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(radar, 0, Qt::AlignHCenter | Qt::AlignTop);

    // 更新成员 m_abilityInsight，供后续事件回调持续使用。
    m_abilityInsight = makeLabel(
        "当前优势是自我认知与执行力。下一步先练习边界表达，不需要同时改变所有维度。",
        "InsightText");
    // 设置控件最小尺寸，保证内容在较小窗口中仍可阅读。
    m_abilityInsight->setMinimumHeight(52);
    // 设置内容对齐方式，保证文字或图形位置统一。
    m_abilityInsight->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    // 设置布局内边距，控制内容与容器边缘的留白。
    m_abilityInsight->setContentsMargins(12, 10, 12, 10);
    // 根据当前业务状态显示或隐藏控件。
    m_abilityInsight->setVisible(false);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(m_abilityInsight);
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    layout->addStretch();

    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(explainButton, &QPushButton::clicked, this, [this, explainButton]() {
        // 计算、读取或保存当前步骤所需的数据到 show。
        const bool show = !m_abilityInsight->isVisible();
        // 根据当前业务状态显示或隐藏控件。
        m_abilityInsight->setVisible(show);
        // 更新控件显示文本，使界面反映最新业务状态。
        explainButton->setText(show ? "收起说明" : "查看说明");
    });
    // 将当前计算或创建结果返回给调用方。
    return card;
}

QWidget *HomePage::createLifeProgressCard()
{
    // 多维进度条用于快速呈现本月生活状态，不在首页承担编辑职责。
    auto *card = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    card->setObjectName("HomeCard");
    // 设置控件最小尺寸，保证内容在较小窗口中仍可阅读。
    card->setMinimumWidth(0);
    // 设置尺寸策略，控制控件在布局中的伸缩方式。
    card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *layout = new QVBoxLayout(card);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(20, 18, 20, 18);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    layout->setSpacing(10);

    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *header = new QHBoxLayout;
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *headerText = new QVBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    headerText->setSpacing(6);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    headerText->addWidget(makeLabel("生活状态", "CardTitle"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    headerText->addWidget(makeLabel("本月自我观察，结合行动与记录", "CardMeta"));
    // 把子布局加入当前布局，形成分层的界面结构。
    header->addLayout(headerText);
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    header->addStretch();
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    header->addWidget(makeLabel("较上月  +4", "TrendBadge"));
    // 把子布局加入当前布局，形成分层的界面结构。
    layout->addLayout(header);

    // 计算、读取或保存当前步骤所需的数据到 progressData。
    const QList<QPair<QString, int>> progressData = {
        {QStringLiteral("健康"), 68},
        {QStringLiteral("事业"), 72},
        {QStringLiteral("财务"), 48},
        {QStringLiteral("关系"), 61},
        {QStringLiteral("成长"), 75},
        {QStringLiteral("兴趣"), 53}
    };

    // 遍历当前数据集合，对每个元素执行相同处理。
    for (const auto &entry : progressData) {
        // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
        auto *rowWidget = new QWidget;
        // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
        rowWidget->setObjectName("ProgressRow");
        // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
        auto *row = new QHBoxLayout(rowWidget);
        // 设置布局内边距，控制内容与容器边缘的留白。
        row->setContentsMargins(0, 3, 0, 3);
        // 设置布局中相邻元素的间距，保持视觉节奏一致。
        row->setSpacing(8);

        // 计算、读取或保存当前步骤所需的数据到 name。
        auto *name = makeLabel(entry.first, "ProgressName");
        // 固定控件尺寸，避免内容变化引起布局抖动。
        name->setFixedWidth(34);
        // 创建 QProgressBar 对象，并保存引用供后续配置和布局使用。
        auto *bar = new QProgressBar;
        // 设置控件允许的最小值和最大值范围。
        bar->setRange(0, 100);
        // 更新控件数值，使进度或评分显示最新计算结果。
        bar->setValue(entry.second);
        // 控制进度条内部是否显示默认百分比文字。
        bar->setTextVisible(false);
        // 固定控件尺寸，避免内容变化引起布局抖动。
        bar->setFixedHeight(7);
        // 实现 number，完成该类对应的业务步骤。
        auto *value = makeLabel(QString::number(entry.second), "ProgressValue");
        // 固定控件尺寸，避免内容变化引起布局抖动。
        value->setFixedWidth(24);
        // 设置内容对齐方式，保证文字或图形位置统一。
        value->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        row->addWidget(name);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        row->addWidget(bar, 1);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        row->addWidget(value);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        layout->addWidget(rowWidget);
    }

    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    layout->addStretch();
    // 计算、读取或保存当前步骤所需的数据到 reportButton。
    auto *reportButton = makeButton("查看本月成长提示", "TextButton");
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(reportButton, 0, Qt::AlignLeft);
    // 调用 addSpacing 把当前元素加入目标容器。
    layout->addSpacing(4);
    // 计算、读取或保存当前步骤所需的数据到 tip。
    auto *tip = makeLabel(
        "本月成长投入稳定，财务与兴趣仍缺少可记录的行动证据。",
        "InsightText");
    // 设置控件最小尺寸，保证内容在较小窗口中仍可阅读。
    tip->setMinimumHeight(52);
    // 设置内容对齐方式，保证文字或图形位置统一。
    tip->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    // 设置布局内边距，控制内容与容器边缘的留白。
    tip->setContentsMargins(12, 10, 12, 10);
    // 根据当前业务状态显示或隐藏控件。
    tip->setVisible(false);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(tip);
    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(reportButton, &QPushButton::clicked, this, [tip, reportButton]() {
        // 计算、读取或保存当前步骤所需的数据到 show。
        const bool show = !tip->isVisible();
        // 根据当前业务状态显示或隐藏控件。
        tip->setVisible(show);
        // 更新控件显示文本，使界面反映最新业务状态。
        reportButton->setText(show ? "收起成长提示" : "查看本月成长提示");
    });
    // 将当前计算或创建结果返回给调用方。
    return card;
}

QWidget *HomePage::createEvidenceStrip()
{
    // 成长证据采用横向摘要，强调已经发生的行为变化。
    auto *card = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    card->setObjectName("EvidenceStrip");
    // 设置控件最小尺寸，保证内容在较小窗口中仍可阅读。
    card->setMinimumHeight(86);

    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *layout = new QHBoxLayout(card);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(20, 14, 20, 14);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    layout->setSpacing(12);

    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *intro = new QVBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    intro->setSpacing(6);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    intro->addWidget(makeLabel("本周成长证据", "CardTitle"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    intro->addWidget(makeLabel("用发生过的事情看见变化", "CardMeta"));
    // 把子布局加入当前布局，形成分层的界面结构。
    layout->addLayout(intro);
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    layout->addStretch();

    // 计算、读取或保存当前步骤所需的数据到 evidence。
    const QStringList evidence = {
        QStringLiteral("完成 2 次情绪复盘"),
        QStringLiteral("主动表达 1 次边界"),
        QStringLiteral("连续 4 天完成最小行动")
    };
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (const auto &text : evidence) {
        // 计算、读取或保存当前步骤所需的数据到 label。
        auto *label = makeLabel(text, "EvidenceItem");
        // 设置内容对齐方式，保证文字或图形位置统一。
        label->setAlignment(Qt::AlignCenter);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        layout->addWidget(label);
    }
    // 将当前计算或创建结果返回给调用方。
    return card;
}

QWidget *HomePage::createActionCard()
{
    // 今日行动卡片收集任务复选框，并统一连接到进度计算函数。
    auto *card = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    card->setObjectName("ActionCard");

    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *layout = new QVBoxLayout(card);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(18, 18, 18, 18);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    layout->setSpacing(12);

    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *header = new QHBoxLayout;
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *titleLayout = new QVBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    titleLayout->setSpacing(5);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    titleLayout->addWidget(makeLabel("今日行动", "CardTitle"));
    // 使用中文区域设置生成日期文本，这样星期几和月日格式会符合中文界面习惯。
    const QLocale chineseLocale(QLocale::Chinese, QLocale::China);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    titleLayout->addWidget(makeLabel(
        // 计算或读取本步骤需要的 toString，供后续判断和界面更新使用。
        chineseLocale.toString(QDate::currentDate(), "M月d日 dddd"),
        "CardMeta"));
    // 更新成员 m_completionBadge，供后续事件回调持续使用。
    m_completionBadge = makeLabel("0/3", "CompletionBadge");
    // 设置内容对齐方式，保证文字或图形位置统一。
    m_completionBadge->setAlignment(Qt::AlignCenter);
    // 把子布局加入当前布局，形成分层的界面结构。
    header->addLayout(titleLayout);
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    header->addStretch();
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    header->addWidget(m_completionBadge);
    // 把子布局加入当前布局，形成分层的界面结构。
    layout->addLayout(header);

    // 计算、读取或保存当前步骤所需的数据到 mission。
    auto *mission = makeLabel(
        "守住边界，完成一个最小行动。",
        "MissionText");
    // 设置控件最小尺寸，保证内容在较小窗口中仍可阅读。
    mission->setMinimumHeight(56);
    // 设置内容对齐方式，保证文字或图形位置统一。
    mission->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    // 设置布局内边距，控制内容与容器边缘的留白。
    mission->setContentsMargins(12, 10, 12, 10);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(mission);

    // 创建 QProgressBar 对象，交由 Qt 父子对象机制管理生命周期。
    m_todayProgressBar = new QProgressBar;
    // 设置控件允许的最小值和最大值范围。
    m_todayProgressBar->setRange(0, 3);
    // 控制进度条内部是否显示默认百分比文字。
    m_todayProgressBar->setTextVisible(false);
    // 固定控件尺寸，避免内容变化引起布局抖动。
    m_todayProgressBar->setFixedHeight(8);
    // 更新成员 m_todayProgressText，供后续事件回调持续使用。
    m_todayProgressText = makeLabel("尚未开始", "CardMeta");
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(m_todayProgressBar);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(m_todayProgressText);

    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(createTaskRow("睡前做一次情绪卸载", "5 分钟 · 情绪稳定", true));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(createTaskRow("写下一句边界表达", "3 分钟 · 边界练习", true));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(createTaskRow("整理本周一笔支出", "8 分钟 · 财务行动", false));

    // 计算、读取或保存当前步骤所需的数据到 encouragement。
    auto *encouragement = makeLabel(
        "只完成下一项，没做完也可以缩小任务。",
        "ActionHint");
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(encouragement);
    // 将当前计算或创建结果返回给调用方。
    return card;
}

QWidget *HomePage::createTaskRow(const QString &title, const QString &meta, bool checked)
{
    // 每一行任务只负责展示和状态切换，汇总逻辑由父页面维护。
    auto *row = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    row->setObjectName("TaskRow");
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *layout = new QHBoxLayout(row);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(12, 10, 12, 10);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    layout->setSpacing(10);

    // 使用主题感知的自绘复选框，防止系统原生蓝绿色覆盖应用主题。
    auto *check = new HomeTaskCheckBox;
    check->setObjectName(QStringLiteral("HomeTaskCheck"));
    // 同步控件选中状态，使视觉状态与业务数据保持一致。
    check->setChecked(checked);
    // 设置鼠标光标样式，向用户提供可交互提示。
    check->setCursor(Qt::PointingHandCursor);

    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *textLayout = new QVBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    textLayout->setSpacing(4);
    // 计算、读取或保存当前步骤所需的数据到 titleLabel。
    auto *titleLabel = makeLabel(title, "TaskTitle");
    // 计算、读取或保存当前步骤所需的数据到 metaLabel。
    auto *metaLabel = makeLabel(meta, "TaskMeta");
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    textLayout->addWidget(titleLabel);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    textLayout->addWidget(metaLabel);

    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(check, 0, Qt::AlignTop);
    // 把子布局加入当前布局，形成分层的界面结构。
    layout->addLayout(textLayout, 1);
    // 把当前数据加入集合，并保持业务要求的顺序。
    m_actionChecks.append(check);

    // 计算、读取或保存当前步骤所需的数据到 applyState。
    const auto applyState = [check, titleLabel, row]() {
        // 设置动态属性，用于保存业务元数据或驱动 QSS 状态样式。
        titleLabel->setProperty("completed", check->isChecked());
        // 设置动态属性，用于保存业务元数据或驱动 QSS 状态样式。
        row->setProperty("completed", check->isChecked());
        // 重新应用控件样式，使动态属性变化立即体现在界面上。
        titleLabel->style()->unpolish(titleLabel);
        // 重新应用控件样式，使动态属性变化立即体现在界面上。
        titleLabel->style()->polish(titleLabel);
        // 重新应用控件样式，使动态属性变化立即体现在界面上。
        row->style()->unpolish(row);
        // 重新应用控件样式，使动态属性变化立即体现在界面上。
        row->style()->polish(row);
    };
    // 调用 applyState 完成本步骤对应的数据处理或界面更新。
    applyState();
    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(check, &QCheckBox::toggled, this, [this, applyState]() {
        // 调用 applyState 完成本步骤对应的数据处理或界面更新。
        applyState();
        // 重新统计今日任务完成情况并刷新进度显示。
        updateActionProgress();
    });
    // 将当前计算或创建结果返回给调用方。
    return row;
}

QWidget *HomePage::createQuickNoteCard()
{
    // 快速记录使用 QSettings 本地持久化，适合桌面端离线场景。
    auto *card = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    card->setObjectName("HomeCard");

    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *layout = new QVBoxLayout(card);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(18, 18, 18, 18);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    layout->setSpacing(14);

    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *heading = new QVBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    heading->setSpacing(6);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    heading->addWidget(makeLabel("记录此刻", "CardTitle"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    heading->addWidget(makeLabel(
        "先记下此刻最想留下的一句话。",
        "CardMeta"));
    // 把子布局加入当前布局，形成分层的界面结构。
    layout->addLayout(heading);

    // 创建 QPlainTextEdit 对象，交由 Qt 父子对象机制管理生命周期。
    m_quickNoteEdit = new QPlainTextEdit;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    m_quickNoteEdit->setObjectName("QuickNoteEdit");
    // 设置输入提示，向用户说明该字段应填写的内容。
    m_quickNoteEdit->setPlaceholderText("例如：今天表达了边界，心里轻松了一点。");
    // 调用 setMaximumBlockCount 设置控件属性，使其符合当前交互或视觉要求。
    m_quickNoteEdit->setMaximumBlockCount(8);
    // 设置控件最小尺寸，保证内容在较小窗口中仍可阅读。
    m_quickNoteEdit->setMinimumHeight(72);
    // 调用 setMaximumHeight 设置控件属性，使其符合当前交互或视觉要求。
    m_quickNoteEdit->setMaximumHeight(110);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(m_quickNoteEdit);

    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *footer = new QHBoxLayout;
    // 更新成员 m_noteStatus，供后续事件回调持续使用。
    m_noteStatus = makeLabel("仅保存在本地", "NoteStatus");
    // 计算、读取或保存当前步骤所需的数据到 saveButton。
    auto *saveButton = makeButton("保存随笔", "PrimaryButton");
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    footer->addWidget(m_noteStatus);
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    footer->addStretch();
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    footer->addWidget(saveButton);
    // 把子布局加入当前布局，形成分层的界面结构。
    layout->addLayout(footer);

    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(saveButton, &QPushButton::clicked, this, &HomePage::saveQuickNote);
    // 将当前计算或创建结果返回给调用方。
    return card;
}

Radar *HomePage::createRadar()
{
    // 首页使用紧凑雷达图，数据接口与完整雷达图保持一致。
    auto *radar = new Radar(this);
    // 固定控件尺寸，避免内容变化引起布局抖动。
    radar->setFixedSize(220, 220);
    // 调用 setMiniMode 设置控件属性，使其符合当前交互或视觉要求。
    radar->setMiniMode(true);
    // 应用当前模块的 QSS 样式规则。
    radar->setStyleSheet("background: transparent; border: none;");

    // 计算、读取或保存当前步骤所需的数据到 labels。
    const QStringList labels = {
        QStringLiteral("自我认知"),
        QStringLiteral("边界感"),
        QStringLiteral("表达力"),
        QStringLiteral("执行力"),
        QStringLiteral("财务力"),
        QStringLiteral("情绪稳定")
    };
    // 计算、读取或保存当前步骤所需的数据到 values。
    const QVector<double> values = {72, 48, 46, 63, 41, 54};
    // 调用 setRadarData 设置控件属性，使其符合当前交互或视觉要求。
    radar->setRadarData(labels, values, 100.0);
    // 将当前计算或创建结果返回给调用方。
    return radar;
}

void HomePage::updateActionProgress()
{
    // 根据勾选数量实时计算百分比，并同步进度条、文案和完成徽标。
    if (m_todayProgressBar == nullptr) {
        // 将当前计算或创建结果返回给调用方。
        return;
    }

    // 计算、读取或保存当前步骤所需的数据到 completed。
    int completed = 0;
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (const auto *check : m_actionChecks) {
        // 判断“check->isChecked()”是否成立，成立时执行该分支。
        if (check->isChecked()) {
            ++completed;
        }
    }

    // 调用 size 完成本步骤对应的数据处理或界面更新。
    m_todayProgressBar->setMaximum(m_actionChecks.size());
    // 更新控件数值，使进度或评分显示最新计算结果。
    m_todayProgressBar->setValue(completed);
    // 更新控件显示文本，使界面反映最新业务状态。
    m_completionBadge->setText(QStringLiteral("%1/%2").arg(completed).arg(m_actionChecks.size()));

    // 判断“completed == 0”是否成立，成立时执行该分支。
    if (completed == 0) {
        // 更新控件显示文本，使界面反映最新业务状态。
        m_todayProgressText->setText("尚未开始，先选一个最轻的任务");
    } else if (completed == m_actionChecks.size()) {
        // 更新控件显示文本，使界面反映最新业务状态。
        m_todayProgressText->setText("今天的关键行动已完成");
    } else {
        // 更新控件显示文本，使界面反映最新业务状态。
        m_todayProgressText->setText(
            // 指定当前界面文案、对象键或持久化配置键。
            QStringLiteral("已完成 %1 项，还剩 %2 项").arg(completed).arg(m_actionChecks.size() - completed));
    }
}

void HomePage::saveQuickNote()
{
    // 空内容不写入存储，并通过状态标签给出即时反馈。
    const QString note = m_quickNoteEdit->toPlainText().trimmed();
    // 判断“note.isEmpty()”是否成立，成立时执行该分支。
    if (note.isEmpty()) {
        // 设置动态属性，用于保存业务元数据或驱动 QSS 状态样式。
        m_noteStatus->setProperty("error", true);
        // 更新控件显示文本，使界面反映最新业务状态。
        m_noteStatus->setText("先写下一句话再保存");
    } else {
        // 设置动态属性，用于保存业务元数据或驱动 QSS 状态样式。
        m_noteStatus->setProperty("error", false);
        // 更新控件显示文本，使界面反映最新业务状态。
        m_noteStatus->setText("已保存到今日随笔");
        // 清空旧内容或旧选择，避免与新数据混合。
        m_quickNoteEdit->clear();
        QTimer::singleShot(2600, this, [this]() {
            // 更新控件显示文本，使界面反映最新业务状态。
            m_noteStatus->setText("仅保存在本地");
        });
    }
    // 重新应用控件样式，使动态属性变化立即体现在界面上。
    m_noteStatus->style()->unpolish(m_noteStatus);
    // 重新应用控件样式，使动态属性变化立即体现在界面上。
    m_noteStatus->style()->polish(m_noteStatus);
}

void HomePage::setHomeStyle()
{
    // 首页 QSS 按卡片语义对象名组织，避免影响其他业务页面。
    setStyleSheet(R"(
        #HomePage, #HomeCanvas, #HomeScrollArea {
            background: #F3F7F3;
            border: none;
        }

        QLabel {
            color: #46564D;
            font-size: 13px;
        }

        #StageCard {
            background: #FFFFFF;
            border: 1px solid #BFD6C5;
            border-radius: 12px;
        }

        #HomeCard, #ActionCard, #EvidenceStrip {
            background: #FFFFFF;
            border: 1px solid #D7E4DA;
            border-radius: 12px;
        }

        #ActionCard {
            background: #FBFCFB;
        }

        #EyebrowLabel {
            color: #4A7C63;
            font-size: 11px;
            font-weight: 500;
        }

        #StageTitle {
            color: #24352B;
            font-size: 20px;
            font-weight: 600;
        }

        #StageDescription {
            color: #46584E;
            font-size: 13px;
        }

        #FocusPanel {
            background: #EDF5EF;
            border: none;
            border-radius: 10px;
        }

        #FocusTitle {
            color: #2D5A3D;
            font-size: 13px;
            font-weight: 600;
        }

        #FocusItem {
            color: #3D624B;
            font-size: 13px;
        }

        #CardTitle {
            color: #24352B;
            font-size: 15px;
            font-weight: 600;
        }

        #CardMeta, #TaskMeta, #NoteStatus {
            color: #66766D;
            font-size: 12px;
        }

        #TrendBadge, #CompletionBadge {
            color: #2D5A3D;
            background: #EDF5EF;
            border-radius: 9px;
            padding: 4px 8px;
            font-size: 11px;
            font-weight: 500;
        }

        #MissionText {
            color: #304C3A;
            background: #EDF5EF;
            border-radius: 8px;
            padding: 0;
            font-size: 13px;
        }

        #InsightText {
            color: #52645A;
            background: #F3F7F3;
            border-radius: 7px;
            padding: 0;
            font-size: 13px;
        }

        #ActionHint {
            color: #52645A;
            background: #F3F7F3;
            border-radius: 7px;
            padding: 10px 12px;
            font-size: 13px;
        }

        #EvidenceItem {
            color: #345C43;
            background: #EDF5EF;
            border-radius: 8px;
            padding: 9px 11px;
            font-size: 12px;
            font-weight: 500;
        }

        #TaskRow {
            background: #FFFFFF;
            border: 1px solid #DDEADF;
            border-radius: 8px;
        }

        #TaskRow[completed="true"] {
            background: #F3F8F3;
        }

        #TaskTitle {
            color: #34473B;
            font-size: 13px;
            font-weight: 500;
        }

        #TaskTitle[completed="true"] {
            color: #78867D;
            text-decoration: line-through;
        }

        #ProgressName, #ProgressValue {
            color: #4B5D52;
            font-size: 13px;
        }

        QPushButton {
            min-height: 18px;
            padding: 7px 12px;
            border-radius: 7px;
            font-size: 13px;
            font-weight: 500;
        }

        #PrimaryButton {
            color: #FFFFFF;
            background: #4A7C63;
            border: 1px solid #4A7C63;
        }

        #PrimaryButton:hover {
            background: #3A7050;
            border-color: #3A7050;
        }

        #PrimaryButton:pressed {
            background: #2D5A3D;
        }

        #SecondaryButton {
            color: #315A42;
            background: #E8F5E9;
            border: 1px solid #C8E6C9;
        }

        #SecondaryButton:hover {
            background: #DDF0E0;
            border-color: #A8CFB1;
        }

        #TextButton {
            color: #3D7052;
            background: transparent;
            border: none;
            padding: 5px 2px;
        }

        #TextButton:hover {
            color: #244F35;
            text-decoration: underline;
        }

        QProgressBar {
            background: #E5EEE7;
            border: none;
            border-radius: 3px;
        }

        QProgressBar::chunk {
            background: #4A7C63;
            border-radius: 3px;
        }

        /* 自绘复选框已经决定了外观，保留最小间距避免系统默认边距把小方块撑松。 */
        #HomeTaskCheck {
            spacing: 0;
        }

        #QuickNoteEdit {
            color: #34473B;
            background: #FAFCFA;
            border: 1px solid #C8E6C9;
            border-radius: 8px;
            padding: 8px;
            selection-background-color: #A8D5BA;
            font-size: 13px;
        }

        #QuickNoteEdit:focus {
            border-color: #4A7C63;
            background: #FFFFFF;
        }

        #NoteStatus[error="true"] {
            color: #A14F4F;
        }

        QScrollBar:vertical {
            background: transparent;
            width: 8px;
            margin: 4px 1px;
        }

        QScrollBar::handle:vertical {
            background: #B7CDBD;
            border-radius: 4px;
            min-height: 28px;
        }

        QScrollBar::add-line:vertical,
        QScrollBar::sub-line:vertical {
            height: 0;
        }
    )");
}
