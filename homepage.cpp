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
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QSizePolicy>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>

namespace {

QLabel *makeLabel(const QString &text, const char *objectName = nullptr)
{
    auto *label = new QLabel(text);
    if (objectName != nullptr) {
        label->setObjectName(objectName);
    }
    label->setWordWrap(true);
    label->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
    return label;
}

QPushButton *makeButton(const QString &text, const char *objectName)
{
    auto *button = new QPushButton(text);
    button->setObjectName(objectName);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

}

HomePage::HomePage(QWidget *parent)
    : QWidget(parent)
{
    initUi();
    setHomeStyle();
    updateActionProgress();
}

void HomePage::initUi()
{
    setObjectName("HomePage");

    auto *pageLayout = new QHBoxLayout(this);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->setSpacing(0);

    auto *scrollArea = new QScrollArea;
    scrollArea->setObjectName("HomeScrollArea");
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto *content = new QWidget;
    content->setObjectName("HomeCanvas");
    auto *contentLayout = new QHBoxLayout(content);
    contentLayout->setContentsMargins(
        UiMetrics::PageHorizontal, UiMetrics::PageTop,
        UiMetrics::PageHorizontal, UiMetrics::PageBottom);
    contentLayout->setSpacing(UiMetrics::SectionGap);

    auto *mainColumn = new QWidget;
    auto *mainLayout = new QVBoxLayout(mainColumn);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(UiMetrics::SectionGap);
    mainLayout->addWidget(createStageSection());

    auto *overviewContainer = new QWidget;
    overviewContainer->setMinimumHeight(380);
    overviewContainer->setMaximumHeight(430);
    auto *overviewRow = new QHBoxLayout(overviewContainer);
    overviewRow->setContentsMargins(0, 0, 0, 0);
    overviewRow->setSpacing(UiMetrics::SectionGap);
    overviewRow->addWidget(createAbilityCard(), 1);
    overviewRow->addWidget(createLifeProgressCard(), 1);
    mainLayout->addWidget(overviewContainer);
    mainLayout->addWidget(createEvidenceStrip());
    mainLayout->addStretch();

    auto *sideColumn = new QWidget;
    sideColumn->setFixedWidth(276);
    auto *sideLayout = new QVBoxLayout(sideColumn);
    sideLayout->setContentsMargins(0, 0, 0, 0);
    sideLayout->setSpacing(UiMetrics::SectionGap);
    sideLayout->addWidget(createActionCard());
    sideLayout->addWidget(createQuickNoteCard(), 1);

    contentLayout->addWidget(mainColumn, 1);
    contentLayout->addWidget(sideColumn);
    scrollArea->setWidget(content);
    pageLayout->addWidget(scrollArea);
}

QWidget *HomePage::createStageSection()
{
    auto *card = new QWidget;
    card->setObjectName("StageCard");
    card->setMinimumHeight(156);

    auto *layout = new QHBoxLayout(card);
    layout->setContentsMargins(22, 20, 20, 20);
    layout->setSpacing(20);

    auto *textLayout = new QVBoxLayout;
    textLayout->setSpacing(8);

    auto *eyebrow = makeLabel("当前人生阶段", "EyebrowLabel");
    auto *title = makeLabel("主体性重建期", "StageTitle");
    auto *description = makeLabel(
        "你正在重新把选择权握回自己手中。这个阶段先练习看见真实需要，再用清晰边界和小步行动建立稳定感。",
        "StageDescription");
    description->setMaximumWidth(560);

    auto *buttonRow = new QHBoxLayout;
    buttonRow->setSpacing(10);
    auto *introButton = makeButton("查看个人说明书", "PrimaryButton");
    auto *taskButton = makeButton("继续今日行动", "SecondaryButton");
    connect(introButton, &QPushButton::clicked, this, [this]() {
        emit pageRequested(QStringLiteral("个人说明书"));
    });
    connect(taskButton, &QPushButton::clicked, this, [this]() {
        if (!m_actionChecks.isEmpty()) {
            m_actionChecks.first()->setFocus();
        }
    });
    buttonRow->addWidget(introButton);
    buttonRow->addWidget(taskButton);
    buttonRow->addStretch();

    textLayout->addWidget(eyebrow);
    textLayout->addWidget(title);
    textLayout->addWidget(description);
    textLayout->addStretch();
    textLayout->addLayout(buttonRow);

    auto *focusPanel = new QWidget;
    focusPanel->setObjectName("FocusPanel");
    focusPanel->setFixedWidth(214);
    auto *focusLayout = new QVBoxLayout(focusPanel);
    focusLayout->setContentsMargins(18, 16, 18, 16);
    focusLayout->setSpacing(8);
    focusLayout->addWidget(makeLabel("本阶段聚焦", "FocusTitle"));
    focusLayout->addWidget(makeLabel("01  先确认自己的需要", "FocusItem"));
    focusLayout->addWidget(makeLabel("02  用一句话表达边界", "FocusItem"));
    focusLayout->addWidget(makeLabel("03  完成一个最小行动", "FocusItem"));
    focusLayout->addStretch();

    layout->addLayout(textLayout, 1);
    layout->addWidget(focusPanel);
    return card;
}

QWidget *HomePage::createAbilityCard()
{
    auto *card = new QWidget;
    card->setObjectName("HomeCard");
    card->setMinimumWidth(0);
    card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->setSpacing(12);

    auto *header = new QHBoxLayout;
    auto *headerText = new QVBoxLayout;
    headerText->setSpacing(6);
    headerText->addWidget(makeLabel("当前能力画像", "CardTitle"));
    headerText->addWidget(makeLabel("来自最近一次自评与成长记录", "CardMeta"));
    auto *explainButton = makeButton("查看说明", "TextButton");
    header->addLayout(headerText);
    header->addStretch();
    header->addWidget(explainButton, 0, Qt::AlignTop);
    layout->addLayout(header);

    auto *radar = createRadar();
    layout->addWidget(radar, 0, Qt::AlignHCenter | Qt::AlignTop);

    m_abilityInsight = makeLabel(
        "当前优势是自我认知与执行力。下一步先练习边界表达，不需要同时改变所有维度。",
        "InsightText");
    m_abilityInsight->setMinimumHeight(52);
    m_abilityInsight->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_abilityInsight->setContentsMargins(12, 10, 12, 10);
    m_abilityInsight->setVisible(false);
    layout->addWidget(m_abilityInsight);
    layout->addStretch();

    connect(explainButton, &QPushButton::clicked, this, [this, explainButton]() {
        const bool show = !m_abilityInsight->isVisible();
        m_abilityInsight->setVisible(show);
        explainButton->setText(show ? "收起说明" : "查看说明");
    });
    return card;
}

QWidget *HomePage::createLifeProgressCard()
{
    auto *card = new QWidget;
    card->setObjectName("HomeCard");
    card->setMinimumWidth(0);
    card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->setSpacing(10);

    auto *header = new QHBoxLayout;
    auto *headerText = new QVBoxLayout;
    headerText->setSpacing(6);
    headerText->addWidget(makeLabel("生活状态", "CardTitle"));
    headerText->addWidget(makeLabel("本月自我观察，结合行动与记录", "CardMeta"));
    header->addLayout(headerText);
    header->addStretch();
    header->addWidget(makeLabel("较上月  +4", "TrendBadge"));
    layout->addLayout(header);

    const QList<QPair<QString, int>> progressData = {
        {QStringLiteral("健康"), 68},
        {QStringLiteral("事业"), 72},
        {QStringLiteral("财务"), 48},
        {QStringLiteral("关系"), 61},
        {QStringLiteral("成长"), 75},
        {QStringLiteral("兴趣"), 53}
    };

    for (const auto &entry : progressData) {
        auto *rowWidget = new QWidget;
        rowWidget->setObjectName("ProgressRow");
        auto *row = new QHBoxLayout(rowWidget);
        row->setContentsMargins(0, 3, 0, 3);
        row->setSpacing(8);

        auto *name = makeLabel(entry.first, "ProgressName");
        name->setFixedWidth(34);
        auto *bar = new QProgressBar;
        bar->setRange(0, 100);
        bar->setValue(entry.second);
        bar->setTextVisible(false);
        bar->setFixedHeight(7);
        auto *value = makeLabel(QString::number(entry.second), "ProgressValue");
        value->setFixedWidth(24);
        value->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

        row->addWidget(name);
        row->addWidget(bar, 1);
        row->addWidget(value);
        layout->addWidget(rowWidget);
    }

    layout->addStretch();
    auto *reportButton = makeButton("查看本月成长提示", "TextButton");
    layout->addWidget(reportButton, 0, Qt::AlignLeft);
    layout->addSpacing(4);
    auto *tip = makeLabel(
        "本月成长投入稳定，财务与兴趣仍缺少可记录的行动证据。",
        "InsightText");
    tip->setMinimumHeight(52);
    tip->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    tip->setContentsMargins(12, 10, 12, 10);
    tip->setVisible(false);
    layout->addWidget(tip);
    connect(reportButton, &QPushButton::clicked, this, [tip, reportButton]() {
        const bool show = !tip->isVisible();
        tip->setVisible(show);
        reportButton->setText(show ? "收起成长提示" : "查看本月成长提示");
    });
    return card;
}

QWidget *HomePage::createEvidenceStrip()
{
    auto *card = new QWidget;
    card->setObjectName("EvidenceStrip");
    card->setMinimumHeight(86);

    auto *layout = new QHBoxLayout(card);
    layout->setContentsMargins(20, 14, 20, 14);
    layout->setSpacing(12);

    auto *intro = new QVBoxLayout;
    intro->setSpacing(6);
    intro->addWidget(makeLabel("本周成长证据", "CardTitle"));
    intro->addWidget(makeLabel("用发生过的事情看见变化", "CardMeta"));
    layout->addLayout(intro);
    layout->addStretch();

    const QStringList evidence = {
        QStringLiteral("完成 2 次情绪复盘"),
        QStringLiteral("主动表达 1 次边界"),
        QStringLiteral("连续 4 天完成最小行动")
    };
    for (const auto &text : evidence) {
        auto *label = makeLabel(text, "EvidenceItem");
        label->setAlignment(Qt::AlignCenter);
        layout->addWidget(label);
    }
    return card;
}

QWidget *HomePage::createActionCard()
{
    auto *card = new QWidget;
    card->setObjectName("ActionCard");

    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 18, 18, 18);
    layout->setSpacing(12);

    auto *header = new QHBoxLayout;
    auto *titleLayout = new QVBoxLayout;
    titleLayout->setSpacing(5);
    titleLayout->addWidget(makeLabel("今日行动", "CardTitle"));
    const QLocale chineseLocale(QLocale::Chinese, QLocale::China);
    titleLayout->addWidget(makeLabel(
        chineseLocale.toString(QDate::currentDate(), "M月d日 dddd"),
        "CardMeta"));
    m_completionBadge = makeLabel("0/3", "CompletionBadge");
    m_completionBadge->setAlignment(Qt::AlignCenter);
    header->addLayout(titleLayout);
    header->addStretch();
    header->addWidget(m_completionBadge);
    layout->addLayout(header);

    auto *mission = makeLabel(
        "守住边界，完成一个最小行动。",
        "MissionText");
    mission->setMinimumHeight(56);
    mission->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    mission->setContentsMargins(12, 10, 12, 10);
    layout->addWidget(mission);

    m_todayProgressBar = new QProgressBar;
    m_todayProgressBar->setRange(0, 3);
    m_todayProgressBar->setTextVisible(false);
    m_todayProgressBar->setFixedHeight(8);
    m_todayProgressText = makeLabel("尚未开始", "CardMeta");
    layout->addWidget(m_todayProgressBar);
    layout->addWidget(m_todayProgressText);

    layout->addWidget(createTaskRow("睡前做一次情绪卸载", "5 分钟 · 情绪稳定", true));
    layout->addWidget(createTaskRow("写下一句边界表达", "3 分钟 · 边界练习", true));
    layout->addWidget(createTaskRow("整理本周一笔支出", "8 分钟 · 财务行动", false));

    auto *encouragement = makeLabel(
        "只完成下一项，没做完也可以缩小任务。",
        "ActionHint");
    layout->addWidget(encouragement);
    return card;
}

QWidget *HomePage::createTaskRow(const QString &title, const QString &meta, bool checked)
{
    auto *row = new QWidget;
    row->setObjectName("TaskRow");
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(12, 10, 12, 10);
    layout->setSpacing(10);

    auto *check = new QCheckBox;
    check->setChecked(checked);
    check->setCursor(Qt::PointingHandCursor);

    auto *textLayout = new QVBoxLayout;
    textLayout->setSpacing(4);
    auto *titleLabel = makeLabel(title, "TaskTitle");
    auto *metaLabel = makeLabel(meta, "TaskMeta");
    textLayout->addWidget(titleLabel);
    textLayout->addWidget(metaLabel);

    layout->addWidget(check, 0, Qt::AlignTop);
    layout->addLayout(textLayout, 1);
    m_actionChecks.append(check);

    const auto applyState = [check, titleLabel, row]() {
        titleLabel->setProperty("completed", check->isChecked());
        row->setProperty("completed", check->isChecked());
        titleLabel->style()->unpolish(titleLabel);
        titleLabel->style()->polish(titleLabel);
        row->style()->unpolish(row);
        row->style()->polish(row);
    };
    applyState();
    connect(check, &QCheckBox::toggled, this, [this, applyState]() {
        applyState();
        updateActionProgress();
    });
    return row;
}

QWidget *HomePage::createQuickNoteCard()
{
    auto *card = new QWidget;
    card->setObjectName("HomeCard");

    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 18, 18, 18);
    layout->setSpacing(14);

    auto *heading = new QVBoxLayout;
    heading->setSpacing(6);
    heading->addWidget(makeLabel("记录此刻", "CardTitle"));
    heading->addWidget(makeLabel(
        "先记下此刻最想留下的一句话。",
        "CardMeta"));
    layout->addLayout(heading);

    m_quickNoteEdit = new QPlainTextEdit;
    m_quickNoteEdit->setObjectName("QuickNoteEdit");
    m_quickNoteEdit->setPlaceholderText("例如：今天表达了边界，心里轻松了一点。");
    m_quickNoteEdit->setMaximumBlockCount(8);
    m_quickNoteEdit->setMinimumHeight(72);
    m_quickNoteEdit->setMaximumHeight(110);
    layout->addWidget(m_quickNoteEdit);

    auto *footer = new QHBoxLayout;
    m_noteStatus = makeLabel("仅保存在本地", "NoteStatus");
    auto *saveButton = makeButton("保存随笔", "PrimaryButton");
    footer->addWidget(m_noteStatus);
    footer->addStretch();
    footer->addWidget(saveButton);
    layout->addLayout(footer);

    connect(saveButton, &QPushButton::clicked, this, &HomePage::saveQuickNote);
    return card;
}

Radar *HomePage::createRadar()
{
    auto *radar = new Radar(this);
    radar->setFixedSize(220, 220);
    radar->setMiniMode(true);
    radar->setStyleSheet("background: transparent; border: none;");

    const QStringList labels = {
        QStringLiteral("自我认知"),
        QStringLiteral("边界感"),
        QStringLiteral("表达力"),
        QStringLiteral("执行力"),
        QStringLiteral("财务力"),
        QStringLiteral("情绪稳定")
    };
    const QVector<double> values = {72, 48, 46, 63, 41, 54};
    radar->setRadarData(labels, values, 100.0);
    return radar;
}

void HomePage::updateActionProgress()
{
    if (m_todayProgressBar == nullptr) {
        return;
    }

    int completed = 0;
    for (const auto *check : m_actionChecks) {
        if (check->isChecked()) {
            ++completed;
        }
    }

    m_todayProgressBar->setMaximum(m_actionChecks.size());
    m_todayProgressBar->setValue(completed);
    m_completionBadge->setText(QStringLiteral("%1/%2").arg(completed).arg(m_actionChecks.size()));

    if (completed == 0) {
        m_todayProgressText->setText("尚未开始，先选一个最轻的任务");
    } else if (completed == m_actionChecks.size()) {
        m_todayProgressText->setText("今天的关键行动已完成");
    } else {
        m_todayProgressText->setText(
            QStringLiteral("已完成 %1 项，还剩 %2 项").arg(completed).arg(m_actionChecks.size() - completed));
    }
}

void HomePage::saveQuickNote()
{
    const QString note = m_quickNoteEdit->toPlainText().trimmed();
    if (note.isEmpty()) {
        m_noteStatus->setProperty("error", true);
        m_noteStatus->setText("先写下一句话再保存");
    } else {
        m_noteStatus->setProperty("error", false);
        m_noteStatus->setText("已保存到今日随笔");
        m_quickNoteEdit->clear();
        QTimer::singleShot(2600, this, [this]() {
            m_noteStatus->setText("仅保存在本地");
        });
    }
    m_noteStatus->style()->unpolish(m_noteStatus);
    m_noteStatus->style()->polish(m_noteStatus);
}

void HomePage::setHomeStyle()
{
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

        QCheckBox {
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
