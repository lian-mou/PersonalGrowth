#include "personintropage.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDateTime>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QStackedWidget>
#include <QStyle>
#include <QTextDocument>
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
    return label;
}

QPushButton *makeButton(const QString &text, const char *objectName)
{
    auto *button = new QPushButton(text);
    button->setObjectName(objectName);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

QSettings profileSettings()
{
    return QSettings(QStringLiteral("Sequence"), QStringLiteral("PersonalGrowthSystem"));
}

}

PersonIntroPage::PersonIntroPage(QWidget *parent)
    : QWidget(parent)
{
    initUi();
    setPageStyle();
    switchTab(0);
    updateCompletion();
}

void PersonIntroPage::initUi()
{
    setObjectName("PersonIntroPage");

    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    auto *scrollArea = new QScrollArea;
    scrollArea->setObjectName("IntroScrollArea");
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto *canvas = new QWidget;
    canvas->setObjectName("IntroCanvas");
    auto *layout = new QVBoxLayout(canvas);
    layout->setContentsMargins(24, 18, 24, 24);
    layout->setSpacing(14);
    layout->addWidget(createPageHeader());
    layout->addWidget(createTabBar());

    m_contentStack = new QStackedWidget;
    m_contentStack->setObjectName("IntroContentStack");
    m_contentStack->addWidget(createOverviewPage());
    m_contentStack->addWidget(createLifeStoryPage());
    m_contentStack->addWidget(createTopicPage(
        QStringLiteral("values"),
        QStringLiteral("价值观提取"),
        QStringLiteral("明确选择标准，让重要决定不再只依赖当下情绪。"),
        {
            {QStringLiteral("真正重要的事"), QStringLiteral("什么值得你长期投入时间？")},
            {QStringLiteral("选择原则"), QStringLiteral("面对两难时，你希望依据什么判断？")},
            {QStringLiteral("不可妥协的边界"), QStringLiteral("哪些代价是你不愿再支付的？")},
            {QStringLiteral("理想生活的样子"), QStringLiteral("怎样的日常会让你觉得生活属于自己？")}
        }));
    m_contentStack->addWidget(createTopicPage(
        QStringLiteral("health"),
        QStringLiteral("健康状态"),
        QStringLiteral("记录身体和情绪信号，形成自己的恢复说明。"),
        {
            {QStringLiteral("过载信号"), QStringLiteral("哪些身体或行为变化说明你需要停下来？")},
            {QStringLiteral("有效恢复方式"), QStringLiteral("什么能真正帮助你恢复，而不是暂时逃避？")},
            {QStringLiteral("需要避免的模式"), QStringLiteral("哪些习惯会持续消耗你的精力？")},
            {QStringLiteral("健康底线"), QStringLiteral("再忙也希望守住哪些基本习惯？")}
        }));

    layout->addWidget(m_contentStack);
    layout->addStretch();
    scrollArea->setWidget(canvas);
    rootLayout->addWidget(scrollArea);
}

QWidget *PersonIntroPage::createPageHeader()
{
    auto *header = new QWidget;
    header->setObjectName("PageHeader");
    auto *layout = new QHBoxLayout(header);
    layout->setContentsMargins(20, 15, 18, 15);
    layout->setSpacing(22);

    auto *copy = new QVBoxLayout;
    copy->setSpacing(4);
    copy->addWidget(makeLabel(QStringLiteral("个人说明书"), "PageTitle"));
    copy->addWidget(makeLabel(
        QStringLiteral("记录自己的运行方式，在需要时更快找到方向。"),
        "PageSubtitle"));
    layout->addLayout(copy, 1);

    auto *purposeRow = new QHBoxLayout;
    purposeRow->setSpacing(8);
    const QList<QPair<QString, QString>> purposes = {
        {QStringLiteral("了解自己"), QStringLiteral("经历与优势")},
        {QStringLiteral("应对状态"), QStringLiteral("信号与恢复")},
        {QStringLiteral("做出选择"), QStringLiteral("价值与边界")}
    };
    for (const auto &purpose : purposes) {
        auto *item = new QWidget;
        item->setObjectName("HeaderPurpose");
        auto *itemLayout = new QVBoxLayout(item);
        itemLayout->setContentsMargins(12, 7, 12, 7);
        itemLayout->setSpacing(1);
        itemLayout->addWidget(makeLabel(purpose.first, "HeaderPurposeTitle"));
        itemLayout->addWidget(makeLabel(purpose.second, "HeaderPurposeMeta"));
        purposeRow->addWidget(item);
    }
    layout->addLayout(purposeRow);

    auto *statusLayout = new QVBoxLayout;
    statusLayout->setSpacing(4);
    auto *completionRow = new QHBoxLayout;
    completionRow->setSpacing(5);
    completionRow->addWidget(makeLabel(QStringLiteral("已完善"), "HeaderStatusLabel"));
    m_headerCompletion = makeLabel(QStringLiteral("0%"), "HeaderCompletion");
    completionRow->addWidget(m_headerCompletion);
    completionRow->addStretch();
    statusLayout->addLayout(completionRow);

    const QDateTime lastSaved = profileSettings().value(
        QStringLiteral("personIntro/profile/lastSaved")).toDateTime();
    m_headerUpdated = makeLabel(
        lastSaved.isValid()
            ? QStringLiteral("更新于 %1").arg(lastSaved.toString(QStringLiteral("M月d日 HH:mm")))
            : QStringLiteral("尚未保存修改"),
        "HeaderUpdated");
    statusLayout->addWidget(m_headerUpdated);

    m_saveStatus = makeLabel(QStringLiteral("内容保存在本机"), "SaveStatus");
    statusLayout->addWidget(m_saveStatus);
    layout->addStretch();
    layout->addLayout(statusLayout);
    layout->addWidget(createEditButton(), 0, Qt::AlignVCenter);
    return header;
}

QWidget *PersonIntroPage::createTabBar()
{
    auto *bar = new QWidget;
    bar->setObjectName("TabBar");
    bar->setFixedHeight(42);
    auto *layout = new QHBoxLayout(bar);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(1);

    m_tabGroup = new QButtonGroup(this);
    m_tabGroup->setExclusive(true);
    const QStringList tabs = {
        QStringLiteral("自我总览"),
        QStringLiteral("人生事迹"),
        QStringLiteral("价值观提取"),
        QStringLiteral("健康状态")
    };
    for (int index = 0; index < tabs.size(); ++index) {
        auto *button = makeButton(tabs[index], "TabButton");
        button->setCheckable(true);
        button->setProperty(
            "tabPosition",
            index == 0 ? "first" : (index == tabs.size() - 1 ? "last" : "middle"));
        m_tabGroup->addButton(button, index);
        layout->addWidget(button, 1);
    }
    connect(m_tabGroup, &QButtonGroup::idClicked, this, &PersonIntroPage::switchTab);
    return bar;
}

QWidget *PersonIntroPage::createOverviewPage()
{
    auto *page = new QWidget;
    auto *layout = new QHBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(14);

    auto *mainColumn = new QWidget;
    auto *mainLayout = new QVBoxLayout(mainColumn);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(14);
    mainLayout->addWidget(createCheckInCard());
    mainLayout->addWidget(createManualCard());
    mainLayout->addWidget(createEvidenceCard());
    mainLayout->addStretch();

    auto *sideColumn = new QWidget;
    sideColumn->setFixedWidth(278);
    auto *sideLayout = new QVBoxLayout(sideColumn);
    sideLayout->setContentsMargins(0, 0, 0, 0);
    sideLayout->setSpacing(14);
    sideLayout->addWidget(createCompletionCard());
    sideLayout->addWidget(createActionCard());
    sideLayout->addStretch();

    layout->addWidget(mainColumn, 1);
    layout->addWidget(sideColumn);
    return page;
}

QWidget *PersonIntroPage::createCheckInCard()
{
    auto *card = new QWidget;
    card->setObjectName("HeroCard");
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(20, 17, 20, 18);
    layout->setSpacing(10);

    auto *header = new QHBoxLayout;
    auto *title = new QVBoxLayout;
    title->setSpacing(2);
    title->addWidget(makeLabel(QStringLiteral("今天的我"), "SectionTitle"));
    title->addWidget(makeLabel(
        QDate::currentDate().toString(QStringLiteral("M月d日")),
        "SectionMeta"));
    m_checkInStatus = makeLabel(QString(), "InlineStatus");
    header->addLayout(title);
    header->addStretch();
    header->addWidget(m_checkInStatus, 0, Qt::AlignVCenter);
    layout->addLayout(header);

    layout->addWidget(makeLabel(
        QStringLiteral("先记录此刻状态，再决定今天需要怎样照顾自己。"),
        "BodyText"));

    auto *moodRow = new QHBoxLayout;
    moodRow->setSpacing(8);
    m_moodGroup = new QButtonGroup(this);
    m_moodGroup->setExclusive(true);
    const QStringList moods = {
        QStringLiteral("精力充足"),
        QStringLiteral("基本稳定"),
        QStringLiteral("有些疲惫"),
        QStringLiteral("需要缓一缓")
    };
    const QString savedMood = profileSettings().value(
        QStringLiteral("personIntro/checkIn/mood")).toString();
    for (int index = 0; index < moods.size(); ++index) {
        auto *button = makeButton(moods[index], "MoodButton");
        button->setCheckable(true);
        button->setProperty("moodValue", moods[index]);
        button->setChecked(savedMood == moods[index]);
        m_moodGroup->addButton(button, index);
        moodRow->addWidget(button, 1);
    }
    layout->addLayout(moodRow);

    auto *focusRow = new QHBoxLayout;
    focusRow->setSpacing(9);
    m_focusEdit = new QLineEdit;
    m_focusEdit->setObjectName("FocusEdit");
    m_focusEdit->setPlaceholderText(QStringLiteral("今天最需要守住的一件事"));
    m_focusEdit->setText(profileSettings().value(
        QStringLiteral("personIntro/checkIn/focus")).toString());
    auto *saveButton = makeButton(QStringLiteral("记录状态"), "PrimaryButton");
    connect(saveButton, &QPushButton::clicked, this, &PersonIntroPage::saveCheckIn);
    focusRow->addWidget(m_focusEdit, 1);
    focusRow->addWidget(saveButton);
    layout->addLayout(focusRow);
    return card;
}

QWidget *PersonIntroPage::createCompletionCard()
{
    auto *card = new QWidget;
    card->setObjectName("SideCard");
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(17, 16, 17, 16);
    layout->setSpacing(9);

    auto *header = new QHBoxLayout;
    header->addWidget(makeLabel(QStringLiteral("说明书完成度"), "CardTitle"));
    header->addStretch();
    m_completionValue = makeLabel(QStringLiteral("0%"), "CompletionValue");
    header->addWidget(m_completionValue);
    layout->addLayout(header);

    m_completionBar = new QProgressBar;
    m_completionBar->setRange(0, 100);
    m_completionBar->setTextVisible(false);
    m_completionBar->setFixedHeight(7);
    layout->addWidget(m_completionBar);
    layout->addWidget(makeLabel(
        QStringLiteral("完成度来自各专题中已经填写的内容。"),
        "SectionMeta"));

    const QList<QPair<QString, int>> entries = {
        {QStringLiteral("自我总览"), 0},
        {QStringLiteral("人生事迹"), 1},
        {QStringLiteral("价值观提取"), 2},
        {QStringLiteral("健康状态"), 3}
    };
    for (const auto &entry : entries) {
        auto *button = makeButton(entry.first + QStringLiteral("  →"), "JumpButton");
        connect(button, &QPushButton::clicked, this, [this, index = entry.second]() {
            switchTab(index);
        });
        layout->addWidget(button);
    }
    return card;
}

QWidget *PersonIntroPage::createManualCard()
{
    auto *card = new QWidget;
    card->setObjectName("ContentCard");
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 18);
    layout->setSpacing(12);

    auto *header = new QHBoxLayout;
    header->addWidget(makeLabel(QStringLiteral("我的应对手册"), "SectionTitle"));
    header->addStretch();
    header->addWidget(createEditButton());
    layout->addLayout(header);
    layout->addWidget(makeLabel(
        QStringLiteral("把真正有用的经验留下来，状态不好时可以直接照着做。"),
        "SectionMeta"));

    auto *grid = new QWidget;
    auto *gridLayout = new QHBoxLayout(grid);
    gridLayout->setContentsMargins(0, 0, 0, 0);
    gridLayout->setSpacing(12);
    gridLayout->addWidget(createTopicSection(
        QStringLiteral("manual/strength"),
        QStringLiteral("我擅长的"),
        QStringLiteral("遇到问题时，哪些能力最可靠？"),
        QStringLiteral("梳理复杂信息，并把问题拆成可以行动的小步骤。")), 1);
    gridLayout->addWidget(createTopicSection(
        QStringLiteral("manual/overload"),
        QStringLiteral("过载信号"),
        QStringLiteral("出现什么变化说明该停下来？"),
        QStringLiteral("反复拖延、肩颈紧张、对小事失去耐心。")), 1);
    gridLayout->addWidget(createTopicSection(
        QStringLiteral("manual/recovery"),
        QStringLiteral("有效恢复"),
        QStringLiteral("什么做法能真正恢复精力？"),
        QStringLiteral("短时散步、减少信息输入、只保留一个关键任务。")), 1);
    layout->addWidget(grid);
    return card;
}

QWidget *PersonIntroPage::createEvidenceCard()
{
    auto *card = new QWidget;
    card->setObjectName("ContentCard");
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 18);
    layout->setSpacing(10);

    auto *header = new QHBoxLayout;
    header->addWidget(makeLabel(QStringLiteral("成长证据"), "SectionTitle"));
    header->addStretch();
    m_evidenceStatus = makeLabel(QString(), "InlineStatus");
    header->addWidget(m_evidenceStatus);
    layout->addLayout(header);
    layout->addWidget(makeLabel(
        QStringLiteral("记录真实发生过的改变，避免只凭感受评价自己。"),
        "SectionMeta"));

    m_evidenceListLayout = new QVBoxLayout;
    m_evidenceListLayout->setSpacing(7);
    layout->addLayout(m_evidenceListLayout);
    loadEvidence();

    auto *inputRow = new QHBoxLayout;
    inputRow->setSpacing(9);
    m_evidenceEdit = new QLineEdit;
    m_evidenceEdit->setObjectName("EvidenceEdit");
    m_evidenceEdit->setPlaceholderText(QStringLiteral("例如：今天主动拒绝了一项不属于我的工作"));
    auto *addButton = makeButton(QStringLiteral("添加证据"), "SecondaryButton");
    connect(addButton, &QPushButton::clicked, this, &PersonIntroPage::saveEvidence);
    connect(m_evidenceEdit, &QLineEdit::returnPressed, this, &PersonIntroPage::saveEvidence);
    inputRow->addWidget(m_evidenceEdit, 1);
    inputRow->addWidget(addButton);
    layout->addLayout(inputRow);
    return card;
}

QWidget *PersonIntroPage::createActionCard()
{
    auto *card = new QWidget;
    card->setObjectName("ActionCard");
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(17, 16, 17, 17);
    layout->setSpacing(9);
    layout->addWidget(makeLabel(QStringLiteral("下一步行动"), "CardTitle"));
    layout->addWidget(makeLabel(
        QStringLiteral("只留一个现在愿意完成的小行动。"),
        "SectionMeta"));

    const auto settings = profileSettings();
    m_actionDisplay = makeLabel(
        settings.value(
            QStringLiteral("personIntro/action/text"),
            QStringLiteral("还没有设置行动")).toString(),
        "ActionText");
    layout->addWidget(m_actionDisplay);

    m_actionEdit = new QLineEdit;
    m_actionEdit->setObjectName("ActionEdit");
    m_actionEdit->setPlaceholderText(QStringLiteral("写下一个可在 15 分钟内开始的行动"));
    layout->addWidget(m_actionEdit);

    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(7);
    auto *saveButton = makeButton(QStringLiteral("设为下一步"), "SecondaryButton");
    auto *completeButton = makeButton(QStringLiteral("标记完成"), "PrimaryButton");
    connect(saveButton, &QPushButton::clicked, this, &PersonIntroPage::saveAction);
    connect(completeButton, &QPushButton::clicked, this, &PersonIntroPage::completeAction);
    buttons->addWidget(saveButton);
    buttons->addWidget(completeButton);
    layout->addLayout(buttons);
    m_actionStatus = makeLabel(QString(), "InlineStatus");
    layout->addWidget(m_actionStatus);
    return card;
}

QWidget *PersonIntroPage::createLifeStoryPage()
{
    auto *page = new QWidget;
    auto *pageLayout = new QVBoxLayout(page);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->setSpacing(14);

    auto *intro = new QWidget;
    intro->setObjectName("StoryHeader");
    auto *introLayout = new QHBoxLayout(intro);
    introLayout->setContentsMargins(20, 16, 18, 16);
    introLayout->setSpacing(16);

    auto *copy = new QVBoxLayout;
    copy->setSpacing(4);
    copy->addWidget(makeLabel(QStringLiteral("人生事迹"), "StoryTitle"));
    copy->addWidget(makeLabel(
        QStringLiteral("记录塑造过你的经历，把事件、转折和获得的能力连接起来。"),
        "BodyText"));
    introLayout->addLayout(copy, 1);

    auto *newButton = makeButton(QStringLiteral("新建人生事件"), "PrimaryButton");
    connect(newButton, &QPushButton::clicked, this, &PersonIntroPage::clearStoryForm);
    introLayout->addWidget(newButton, 0, Qt::AlignVCenter);
    pageLayout->addWidget(intro);

    auto *stats = new QWidget;
    stats->setObjectName("StoryStats");
    auto *statsLayout = new QHBoxLayout(stats);
    statsLayout->setContentsMargins(0, 0, 0, 0);
    statsLayout->setSpacing(1);

    const QList<QPair<QString, QLabel **>> statItems = {
        {QStringLiteral("已记录事件"), &m_storyCount},
        {QStringLiteral("关键转折"), &m_storyTurningCount},
        {QStringLiteral("沉淀能力"), &m_storyAbilityCount}
    };
    for (const auto &stat : statItems) {
        auto *item = new QWidget;
        item->setObjectName("StoryStatItem");
        auto *itemLayout = new QVBoxLayout(item);
        itemLayout->setContentsMargins(14, 10, 14, 10);
        itemLayout->setSpacing(2);
        *stat.second = makeLabel(QStringLiteral("0"), "StoryStatValue");
        (*stat.second)->setAlignment(Qt::AlignCenter);
        auto *name = makeLabel(stat.first, "StoryStatName");
        name->setAlignment(Qt::AlignCenter);
        itemLayout->addWidget(*stat.second);
        itemLayout->addWidget(name);
        statsLayout->addWidget(item, 1);
    }
    pageLayout->addWidget(stats);

    auto *workspace = new QWidget;
    auto *workspaceLayout = new QHBoxLayout(workspace);
    workspaceLayout->setContentsMargins(0, 0, 0, 0);
    workspaceLayout->setSpacing(14);

    auto *timelineCard = new QWidget;
    timelineCard->setObjectName("StoryTimelineCard");
    auto *timelineCardLayout = new QVBoxLayout(timelineCard);
    timelineCardLayout->setContentsMargins(18, 16, 18, 18);
    timelineCardLayout->setSpacing(10);

    auto *timelineHeader = new QHBoxLayout;
    timelineHeader->addWidget(makeLabel(QStringLiteral("成长时间线"), "SectionTitle"));
    timelineHeader->addStretch();
    timelineHeader->addWidget(makeLabel(
        QStringLiteral("按时间记录，点击事件继续整理"),
        "SectionMeta"));
    timelineCardLayout->addLayout(timelineHeader);

    auto *timelineContainer = new QWidget;
    m_storyTimelineLayout = new QVBoxLayout(timelineContainer);
    m_storyTimelineLayout->setContentsMargins(0, 0, 0, 0);
    m_storyTimelineLayout->setSpacing(8);
    timelineCardLayout->addWidget(timelineContainer);
    timelineCardLayout->addStretch();

    auto *editorCard = new QWidget;
    editorCard->setObjectName("StoryEditorCard");
    editorCard->setFixedWidth(330);
    auto *editorLayout = new QVBoxLayout(editorCard);
    editorLayout->setContentsMargins(18, 16, 18, 18);
    editorLayout->setSpacing(9);

    auto *editorHeader = new QHBoxLayout;
    editorHeader->addWidget(makeLabel(QStringLiteral("事件整理"), "SectionTitle"));
    editorHeader->addStretch();
    m_storyStatus = makeLabel(QStringLiteral("新事件"), "InlineStatus");
    editorHeader->addWidget(m_storyStatus);
    editorLayout->addLayout(editorHeader);

    editorLayout->addWidget(makeLabel(QStringLiteral("发生时间"), "FieldLabel"));
    m_storyDateEdit = new QDateEdit(QDate::currentDate());
    m_storyDateEdit->setObjectName("StoryDateEdit");
    m_storyDateEdit->setCalendarPopup(true);
    m_storyDateEdit->setDisplayFormat(QStringLiteral("yyyy年M月d日"));
    editorLayout->addWidget(m_storyDateEdit);

    editorLayout->addWidget(makeLabel(QStringLiteral("事件名称"), "FieldLabel"));
    m_storyTitleEdit = new QLineEdit;
    m_storyTitleEdit->setObjectName("StoryLineEdit");
    m_storyTitleEdit->setPlaceholderText(QStringLiteral("例如：第一次独立做出重要选择"));
    editorLayout->addWidget(m_storyTitleEdit);

    editorLayout->addWidget(makeLabel(QStringLiteral("事件类型"), "FieldLabel"));
    m_storyTypeCombo = new QComboBox;
    m_storyTypeCombo->setObjectName("StoryTypeCombo");
    m_storyTypeCombo->addItems({
        QStringLiteral("成长"),
        QStringLiteral("转折"),
        QStringLiteral("关系"),
        QStringLiteral("学习"),
        QStringLiteral("工作"),
        QStringLiteral("失去与告别")
    });
    editorLayout->addWidget(m_storyTypeCombo);

    editorLayout->addWidget(makeLabel(QStringLiteral("发生了什么"), "FieldLabel"));
    m_storyDetailEdit = new QPlainTextEdit;
    m_storyDetailEdit->setObjectName("StoryTextEdit");
    m_storyDetailEdit->setPlaceholderText(QStringLiteral("只写事实：发生了什么，你当时做了什么。"));
    m_storyDetailEdit->setFixedHeight(88);
    editorLayout->addWidget(m_storyDetailEdit);

    editorLayout->addWidget(makeLabel(QStringLiteral("它留下了什么"), "FieldLabel"));
    m_storyLearningEdit = new QPlainTextEdit;
    m_storyLearningEdit->setObjectName("StoryTextEdit");
    m_storyLearningEdit->setPlaceholderText(QStringLiteral("写下转折、影响，或你从中形成的能力。"));
    m_storyLearningEdit->setFixedHeight(88);
    editorLayout->addWidget(m_storyLearningEdit);

    auto *editorButtons = new QHBoxLayout;
    editorButtons->setSpacing(8);
    m_storyDeleteButton = makeButton(QStringLiteral("删除事件"), "DangerTextButton");
    m_storyDeleteButton->setVisible(false);
    auto *saveButton = makeButton(QStringLiteral("保存事件"), "PrimaryButton");
    connect(m_storyDeleteButton, &QPushButton::clicked, this, &PersonIntroPage::deleteStoryEvent);
    connect(saveButton, &QPushButton::clicked, this, &PersonIntroPage::saveStoryEvent);
    editorButtons->addWidget(m_storyDeleteButton);
    editorButtons->addStretch();
    editorButtons->addWidget(saveButton);
    editorLayout->addLayout(editorButtons);

    workspaceLayout->addWidget(timelineCard, 1);
    workspaceLayout->addWidget(editorCard);
    pageLayout->addWidget(workspace);
    pageLayout->addStretch();

    rebuildStoryTimeline();
    return page;
}

QWidget *PersonIntroPage::createTopicPage(
    const QString &pageKey,
    const QString &title,
    const QString &description,
    const QList<QPair<QString, QString>> &sections)
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(14);

    auto *intro = new QWidget;
    intro->setObjectName("TopicHeader");
    auto *introLayout = new QHBoxLayout(intro);
    introLayout->setContentsMargins(19, 16, 19, 16);
    auto *copy = new QVBoxLayout;
    copy->setSpacing(3);
    copy->addWidget(makeLabel(title, "SectionTitle"));
    copy->addWidget(makeLabel(description, "BodyText"));
    introLayout->addLayout(copy);
    introLayout->addStretch();
    introLayout->addWidget(createEditButton());
    layout->addWidget(intro);

    auto *grid = new QWidget;
    auto *gridLayout = new QHBoxLayout(grid);
    gridLayout->setContentsMargins(0, 0, 0, 0);
    gridLayout->setSpacing(12);
    for (int index = 0; index < sections.size(); ++index) {
        gridLayout->addWidget(createTopicSection(
            QStringLiteral("%1/section%2").arg(pageKey).arg(index),
            sections[index].first,
            sections[index].second,
            QString()), 1);
    }
    layout->addWidget(grid);
    layout->addStretch();
    return page;
}

QWidget *PersonIntroPage::createTopicSection(
    const QString &storageKey,
    const QString &title,
    const QString &prompt,
    const QString &defaultText)
{
    auto *card = new QWidget;
    card->setObjectName("TopicCard");
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(15, 14, 15, 14);
    layout->setSpacing(6);
    layout->addWidget(makeLabel(title, "TopicTitle"));
    layout->addWidget(makeLabel(prompt, "TopicPrompt"));
    layout->addWidget(createEditor(storageKey, defaultText));
    return card;
}

QPlainTextEdit *PersonIntroPage::createEditor(
    const QString &storageKey,
    const QString &defaultText,
    int minHeight)
{
    auto settings = profileSettings();
    auto *editor = new QPlainTextEdit;
    editor->setObjectName("ProfileEditor");
    editor->setProperty("storageKey", storageKey);
    editor->setProperty("defaultText", defaultText);
    editor->setReadOnly(true);
    editor->setTabChangesFocus(true);
    editor->setPlaceholderText(QStringLiteral("点击编辑后填写"));
    editor->setPlainText(settings.value(
        QStringLiteral("personIntro/profile/%1").arg(storageKey),
        defaultText).toString());
    editor->document()->setDocumentMargin(0);
    editor->setMinimumHeight(minHeight);
    connect(editor->document(), &QTextDocument::contentsChanged, this, [this, editor]() {
        updateEditorHeight(editor);
        if (m_editMode) {
            setStatus(m_saveStatus, QStringLiteral("有尚未保存的修改"));
        }
        updateCompletion();
    });
    m_editors.append(editor);
    QTimer::singleShot(0, this, [this, editor]() {
        updateEditorHeight(editor);
    });
    return editor;
}

QPushButton *PersonIntroPage::createEditButton()
{
    auto *button = makeButton(
        m_editMode ? QStringLiteral("保存修改") : QStringLiteral("编辑说明书"),
        "TextButton");
    connect(button, &QPushButton::clicked, this, [this]() {
        m_editMode ? saveProfile() : setEditMode(true);
    });
    m_editButtons.append(button);
    return button;
}

void PersonIntroPage::switchTab(int index)
{
    if (index < 0 || m_contentStack == nullptr || index >= m_contentStack->count()) {
        return;
    }
    m_contentStack->setCurrentIndex(index);
    if (m_tabGroup->button(index) != nullptr) {
        m_tabGroup->button(index)->setChecked(true);
    }
}

void PersonIntroPage::setEditMode(bool enabled)
{
    m_editMode = enabled;
    for (auto *editor : m_editors) {
        editor->setReadOnly(!enabled);
        editor->style()->unpolish(editor);
        editor->style()->polish(editor);
    }
    for (auto *button : m_editButtons) {
        button->setText(enabled ? QStringLiteral("保存修改") : QStringLiteral("编辑说明书"));
    }
    setStatus(
        m_saveStatus,
        enabled ? QStringLiteral("编辑中，修改尚未保存") : QStringLiteral("内容保存在本机"));
}

void PersonIntroPage::saveProfile()
{
    auto settings = profileSettings();
    for (auto *editor : m_editors) {
        settings.setValue(
            QStringLiteral("personIntro/profile/%1").arg(
                editor->property("storageKey").toString()),
            editor->toPlainText().trimmed());
    }
    settings.setValue(QStringLiteral("personIntro/profile/lastSaved"), QDateTime::currentDateTime());
    settings.sync();
    setEditMode(false);
    setStatus(m_saveStatus, QStringLiteral("说明书已保存"));
    if (m_headerUpdated != nullptr) {
        m_headerUpdated->setText(QStringLiteral("更新于 %1").arg(
            QDateTime::currentDateTime().toString(QStringLiteral("M月d日 HH:mm"))));
    }
    updateCompletion();
}

void PersonIntroPage::saveCheckIn()
{
    const auto *moodButton = m_moodGroup->checkedButton();
    const QString focus = m_focusEdit->text().trimmed();
    if (moodButton == nullptr && focus.isEmpty()) {
        setStatus(m_checkInStatus, QStringLiteral("选择状态或写下今日重点"), true);
        return;
    }
    auto settings = profileSettings();
    settings.setValue(
        QStringLiteral("personIntro/checkIn/mood"),
        moodButton == nullptr ? QString() : moodButton->property("moodValue").toString());
    settings.setValue(QStringLiteral("personIntro/checkIn/focus"), focus);
    settings.setValue(QStringLiteral("personIntro/checkIn/date"), QDate::currentDate());
    settings.sync();
    setStatus(m_checkInStatus, QStringLiteral("今日状态已记录"));
}

void PersonIntroPage::saveEvidence()
{
    const QString text = m_evidenceEdit->text().trimmed();
    if (text.isEmpty()) {
        setStatus(m_evidenceStatus, QStringLiteral("先写下一件真实发生的事"), true);
        return;
    }
    auto settings = profileSettings();
    QStringList evidence = settings.value(QStringLiteral("personIntro/evidence")).toStringList();
    evidence.prepend(QStringLiteral("%1|%2").arg(
        QDate::currentDate().toString(QStringLiteral("M月d日")),
        text));
    while (evidence.size() > 5) {
        evidence.removeLast();
    }
    settings.setValue(QStringLiteral("personIntro/evidence"), evidence);
    settings.sync();
    m_evidenceEdit->clear();
    loadEvidence();
    setStatus(m_evidenceStatus, QStringLiteral("已添加"));
}

void PersonIntroPage::loadEvidence()
{
    if (m_evidenceListLayout == nullptr) {
        return;
    }
    while (auto *item = m_evidenceListLayout->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    QStringList evidence = profileSettings().value(
        QStringLiteral("personIntro/evidence")).toStringList();
    if (evidence.isEmpty()) {
        evidence = {
            QStringLiteral("本周|主动表达了一次边界"),
            QStringLiteral("本周|连续三天完成最小行动")
        };
    }
    for (const auto &entry : evidence) {
        const int separator = entry.indexOf('|');
        const QString date = separator >= 0 ? entry.left(separator) : QStringLiteral("最近");
        const QString text = separator >= 0 ? entry.mid(separator + 1) : entry;
        auto *row = new QWidget;
        row->setObjectName("EvidenceRow");
        auto *layout = new QHBoxLayout(row);
        layout->setContentsMargins(10, 8, 10, 8);
        layout->setSpacing(10);
        auto *dateLabel = makeLabel(date, "EvidenceDate");
        dateLabel->setFixedWidth(42);
        layout->addWidget(dateLabel);
        layout->addWidget(makeLabel(text, "EvidenceText"), 1);
        m_evidenceListLayout->addWidget(row);
    }
}

void PersonIntroPage::saveAction()
{
    const QString action = m_actionEdit->text().trimmed();
    if (action.isEmpty()) {
        setStatus(m_actionStatus, QStringLiteral("先写下一个具体行动"), true);
        return;
    }
    auto settings = profileSettings();
    settings.setValue(QStringLiteral("personIntro/action/text"), action);
    settings.setValue(QStringLiteral("personIntro/action/completed"), false);
    settings.sync();
    m_actionDisplay->setText(action);
    m_actionEdit->clear();
    setStatus(m_actionStatus, QStringLiteral("下一步已更新"));
}

void PersonIntroPage::completeAction()
{
    const QString action = profileSettings().value(
        QStringLiteral("personIntro/action/text")).toString();
    if (action.isEmpty()) {
        setStatus(m_actionStatus, QStringLiteral("还没有可以完成的行动"), true);
        return;
    }
    auto settings = profileSettings();
    settings.setValue(QStringLiteral("personIntro/action/completed"), true);
    QStringList evidence = settings.value(QStringLiteral("personIntro/evidence")).toStringList();
    evidence.prepend(QStringLiteral("%1|完成行动：%2").arg(
        QDate::currentDate().toString(QStringLiteral("M月d日")),
        action));
    while (evidence.size() > 5) {
        evidence.removeLast();
    }
    settings.setValue(QStringLiteral("personIntro/evidence"), evidence);
    settings.sync();
    m_actionDisplay->setText(QStringLiteral("已完成：%1").arg(action));
    loadEvidence();
    setStatus(m_actionStatus, QStringLiteral("已加入成长证据"));
}

void PersonIntroPage::saveStoryEvent()
{
    const QString title = m_storyTitleEdit->text().trimmed();
    const QString detail = m_storyDetailEdit->toPlainText().trimmed();
    const QString learning = m_storyLearningEdit->toPlainText().trimmed();
    if (title.isEmpty() || detail.isEmpty()) {
        setStatus(m_storyStatus, QStringLiteral("请填写事件名称和经过"), true);
        return;
    }

    auto settings = profileSettings();
    QJsonArray events = QJsonDocument::fromJson(
        settings.value(QStringLiteral("personIntro/story/events")).toByteArray()).array();
    QJsonObject event {
        {QStringLiteral("date"), m_storyDateEdit->date().toString(Qt::ISODate)},
        {QStringLiteral("title"), title},
        {QStringLiteral("type"), m_storyTypeCombo->currentText()},
        {QStringLiteral("detail"), detail},
        {QStringLiteral("learning"), learning}
    };

    if (m_selectedStoryIndex >= 0 && m_selectedStoryIndex < events.size()) {
        events.replace(m_selectedStoryIndex, event);
    } else {
        QJsonArray updated;
        updated.append(event);
        for (const auto &existing : events) {
            updated.append(existing);
        }
        events = updated;
    }

    settings.setValue(
        QStringLiteral("personIntro/story/events"),
        QJsonDocument(events).toJson(QJsonDocument::Compact));
    settings.sync();
    m_selectedStoryIndex = 0;
    rebuildStoryTimeline();
    selectStoryEvent(0);
    setStatus(m_storyStatus, QStringLiteral("事件已保存"));
    updateCompletion();
}

void PersonIntroPage::deleteStoryEvent()
{
    auto settings = profileSettings();
    QJsonArray events = QJsonDocument::fromJson(
        settings.value(QStringLiteral("personIntro/story/events")).toByteArray()).array();
    if (m_selectedStoryIndex < 0 || m_selectedStoryIndex >= events.size()) {
        return;
    }

    events.removeAt(m_selectedStoryIndex);
    settings.setValue(
        QStringLiteral("personIntro/story/events"),
        QJsonDocument(events).toJson(QJsonDocument::Compact));
    settings.sync();
    clearStoryForm();
    rebuildStoryTimeline();
    setStatus(m_storyStatus, QStringLiteral("事件已删除"));
    updateCompletion();
}

void PersonIntroPage::clearStoryForm()
{
    m_selectedStoryIndex = -1;
    m_storyDateEdit->setDate(QDate::currentDate());
    m_storyTitleEdit->clear();
    m_storyTypeCombo->setCurrentIndex(0);
    m_storyDetailEdit->clear();
    m_storyLearningEdit->clear();
    m_storyDeleteButton->setVisible(false);
    setStatus(m_storyStatus, QStringLiteral("新事件"));
    rebuildStoryTimeline();
    m_storyTitleEdit->setFocus();
}

void PersonIntroPage::selectStoryEvent(int index)
{
    const QJsonArray events = QJsonDocument::fromJson(
        profileSettings().value(
            QStringLiteral("personIntro/story/events")).toByteArray()).array();
    if (index < 0 || index >= events.size()) {
        return;
    }

    const QJsonObject event = events.at(index).toObject();
    m_selectedStoryIndex = index;
    m_storyDateEdit->setDate(QDate::fromString(
        event.value(QStringLiteral("date")).toString(),
        Qt::ISODate));
    m_storyTitleEdit->setText(event.value(QStringLiteral("title")).toString());
    const int typeIndex = m_storyTypeCombo->findText(
        event.value(QStringLiteral("type")).toString());
    m_storyTypeCombo->setCurrentIndex(qMax(0, typeIndex));
    m_storyDetailEdit->setPlainText(event.value(QStringLiteral("detail")).toString());
    m_storyLearningEdit->setPlainText(event.value(QStringLiteral("learning")).toString());
    m_storyDeleteButton->setVisible(true);
    setStatus(m_storyStatus, QStringLiteral("正在编辑"));
    rebuildStoryTimeline();
}

void PersonIntroPage::rebuildStoryTimeline()
{
    if (m_storyTimelineLayout == nullptr) {
        return;
    }
    while (auto *item = m_storyTimelineLayout->takeAt(0)) {
        delete item->widget();
        delete item;
    }

    const QJsonArray events = QJsonDocument::fromJson(
        profileSettings().value(
            QStringLiteral("personIntro/story/events")).toByteArray()).array();
    int turningCount = 0;
    int abilityCount = 0;

    if (events.isEmpty()) {
        auto *empty = new QWidget;
        empty->setObjectName("StoryEmpty");
        auto *emptyLayout = new QVBoxLayout(empty);
        emptyLayout->setContentsMargins(18, 24, 18, 24);
        emptyLayout->setSpacing(5);
        auto *title = makeLabel(QStringLiteral("时间线还没有内容"), "CardTitle");
        title->setAlignment(Qt::AlignCenter);
        auto *text = makeLabel(
            QStringLiteral("从一个改变过你的选择开始，不需要一次写完整个人生。"),
            "SectionMeta");
        text->setAlignment(Qt::AlignCenter);
        emptyLayout->addWidget(title);
        emptyLayout->addWidget(text);
        m_storyTimelineLayout->addWidget(empty);
    }

    for (int index = 0; index < events.size(); ++index) {
        const QJsonObject event = events.at(index).toObject();
        const QString type = event.value(QStringLiteral("type")).toString();
        const QString learning = event.value(QStringLiteral("learning")).toString();
        if (type == QStringLiteral("转折")) {
            ++turningCount;
        }
        if (!learning.trimmed().isEmpty()) {
            ++abilityCount;
        }

        auto *row = new QWidget;
        row->setObjectName("StoryEventRow");
        row->setProperty("selected", index == m_selectedStoryIndex);
        auto *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(12, 11, 10, 11);
        rowLayout->setSpacing(12);

        auto *dateColumn = new QVBoxLayout;
        dateColumn->setSpacing(1);
        const QDate date = QDate::fromString(
            event.value(QStringLiteral("date")).toString(),
            Qt::ISODate);
        auto *year = makeLabel(date.toString(QStringLiteral("yyyy")), "StoryYear");
        auto *month = makeLabel(date.toString(QStringLiteral("M月d日")), "StoryDate");
        year->setAlignment(Qt::AlignCenter);
        month->setAlignment(Qt::AlignCenter);
        dateColumn->addWidget(year);
        dateColumn->addWidget(month);

        auto *content = new QVBoxLayout;
        content->setSpacing(3);
        auto *titleRow = new QHBoxLayout;
        titleRow->setSpacing(7);
        titleRow->addWidget(makeLabel(
            event.value(QStringLiteral("title")).toString(),
            "StoryEventTitle"));
        titleRow->addWidget(makeLabel(type, "StoryTypeTag"));
        titleRow->addStretch();
        content->addLayout(titleRow);

        QString excerpt = event.value(QStringLiteral("detail")).toString();
        if (excerpt.size() > 52) {
            excerpt = excerpt.left(52) + QStringLiteral("…");
        }
        content->addWidget(makeLabel(excerpt, "StoryExcerpt"));
        if (!learning.isEmpty()) {
            content->addWidget(makeLabel(
                QStringLiteral("留下：%1").arg(learning),
                "StoryLearning"));
        }

        auto *openButton = makeButton(
            index == m_selectedStoryIndex ? QStringLiteral("编辑中") : QStringLiteral("查看"),
            "StoryOpenButton");
        connect(openButton, &QPushButton::clicked, this, [this, index]() {
            selectStoryEvent(index);
        });

        rowLayout->addLayout(dateColumn);
        rowLayout->addLayout(content, 1);
        rowLayout->addWidget(openButton, 0, Qt::AlignVCenter);
        m_storyTimelineLayout->addWidget(row);
    }

    m_storyCount->setText(QString::number(events.size()));
    m_storyTurningCount->setText(QString::number(turningCount));
    m_storyAbilityCount->setText(QString::number(abilityCount));
}

void PersonIntroPage::updateCompletion()
{
    if (m_completionBar == nullptr || m_completionValue == nullptr) {
        return;
    }
    int completed = 0;
    for (auto *editor : m_editors) {
        if (!editor->toPlainText().trimmed().isEmpty()) {
            ++completed;
        }
    }
    const QJsonArray storyEvents = QJsonDocument::fromJson(
        profileSettings().value(
            QStringLiteral("personIntro/story/events")).toByteArray()).array();
    const int storyWeight = storyEvents.isEmpty() ? 0 : 1;
    const int total = m_editors.size() + 1;
    const int percent = total == 0
        ? 0
        : qRound(100.0 * (completed + storyWeight) / total);
    m_completionBar->setValue(percent);
    m_completionValue->setText(QStringLiteral("%1%").arg(percent));
    if (m_headerCompletion != nullptr) {
        m_headerCompletion->setText(QStringLiteral("%1%").arg(percent));
    }
}

void PersonIntroPage::updateEditorHeight(QPlainTextEdit *editor)
{
    if (editor == nullptr) {
        return;
    }
    const int contentHeight = qRound(editor->document()->size().height()) + 16;
    editor->setFixedHeight(qBound(editor->minimumHeight(), contentHeight, 145));
}

void PersonIntroPage::setStatus(QLabel *label, const QString &text, bool error)
{
    if (label == nullptr) {
        return;
    }
    label->setProperty("error", error);
    label->setText(text);
    label->style()->unpolish(label);
    label->style()->polish(label);
}

void PersonIntroPage::setPageStyle()
{
    setStyleSheet(R"(
        #PersonIntroPage, #IntroCanvas, #IntroScrollArea, #IntroContentStack {
            background: #F0F7F0;
            border: none;
        }

        QLabel, QPushButton, QLineEdit, QPlainTextEdit, QDateEdit, QComboBox {
            font-family: "Microsoft YaHei";
        }

        QLabel {
            color: #4A5568;
            font-size: 12px;
        }

        #PageTitle {
            color: #24352B;
            font-size: 20px;
            font-weight: 700;
        }

        #PageHeader {
            background: #F8FBF8;
            border: 1px solid #C9DECD;
            border-radius: 10px;
        }

        #PageSubtitle, #SectionMeta {
            color: #718078;
            font-size: 10px;
        }

        #HeaderPurpose {
            background: #FFFFFF;
            border: 1px solid #D8E6DA;
            border-radius: 8px;
        }

        #HeaderPurposeTitle {
            color: #315A42;
            font-size: 10px;
            font-weight: 700;
        }

        #HeaderPurposeMeta, #HeaderUpdated, #HeaderStatusLabel {
            color: #718078;
            font-size: 9px;
        }

        #HeaderCompletion {
            color: #2D5A3D;
            font-size: 13px;
            font-weight: 700;
        }

        #SaveStatus, #InlineStatus {
            color: #5A7563;
            font-size: 10px;
        }

        #SaveStatus[error="true"], #InlineStatus[error="true"] {
            color: #A14F4F;
        }

        #TabBar {
            background: #DCE7DE;
            border: none;
            border-radius: 8px;
        }

        #TabButton {
            min-height: 42px;
            padding: 0 12px;
            color: #405148;
            background: #FBFCFA;
            border: none;
            border-radius: 0;
            font-size: 12px;
            font-weight: 500;
        }

        #TabButton[tabPosition="first"] {
            border-top-left-radius: 8px;
            border-bottom-left-radius: 8px;
        }

        #TabButton[tabPosition="last"] {
            border-top-right-radius: 8px;
            border-bottom-right-radius: 8px;
        }

        #TabButton:hover {
            color: #2D5A3D;
            background: #EEF5EF;
        }

        #TabButton:checked {
            color: #FFFFFF;
            background: #477F67;
            font-weight: 700;
        }

        #HeroCard, #ContentCard, #SideCard, #ActionCard, #TopicHeader, #TopicCard {
            background: #FFFFFF;
            border: 1px solid #D0E2D3;
            border-radius: 10px;
        }

        #StoryHeader, #StoryTimelineCard, #StoryEditorCard {
            background: #FFFFFF;
            border: 1px solid #D0E2D3;
            border-radius: 10px;
        }

        #StoryHeader {
            background: #F8FBF8;
            border-color: #BCD7C1;
        }

        #StoryTitle {
            color: #24352B;
            font-size: 18px;
            font-weight: 700;
        }

        #StoryStats {
            background: #DCE7DE;
            border: none;
            border-radius: 9px;
        }

        #StoryStatItem {
            background: #FFFFFF;
            border: none;
        }

        #StoryStatValue {
            color: #2D5A3D;
            font-size: 18px;
            font-weight: 700;
        }

        #StoryStatName {
            color: #718078;
            font-size: 9px;
        }

        #StoryEventRow {
            background: #FAFCFA;
            border: 1px solid #DFEAE1;
            border-radius: 8px;
        }

        #StoryEventRow:hover {
            background: #F3F8F3;
            border-color: #BED7C3;
        }

        #StoryEventRow[selected="true"] {
            background: #EDF5EE;
            border: 1px solid #8DB79A;
        }

        #StoryYear {
            color: #315A42;
            font-size: 11px;
            font-weight: 700;
        }

        #StoryDate {
            color: #718078;
            font-size: 9px;
        }

        #StoryEventTitle {
            color: #2F4437;
            font-size: 12px;
            font-weight: 700;
        }

        #StoryTypeTag {
            color: #3D7052;
            background: #E8F5E9;
            border-radius: 7px;
            padding: 2px 7px;
            font-size: 9px;
            font-weight: 600;
        }

        #StoryExcerpt {
            color: #52645A;
            font-size: 10px;
        }

        #StoryLearning {
            color: #3D7052;
            font-size: 9px;
        }

        #StoryOpenButton {
            min-height: 26px;
            color: #315A42;
            background: transparent;
            border: none;
            padding: 4px 7px;
            font-size: 10px;
        }

        #StoryOpenButton:hover {
            background: #E4F0E6;
        }

        #StoryEmpty {
            background: #F8FBF8;
            border: 1px dashed #C5D9C9;
            border-radius: 8px;
        }

        #FieldLabel {
            color: #405148;
            font-size: 10px;
            font-weight: 600;
        }

        #StoryDateEdit, #StoryLineEdit, #StoryTypeCombo, #StoryTextEdit {
            color: #405148;
            background: #FAFCFA;
            border: 1px solid #D4E3D6;
            border-radius: 7px;
            padding: 7px 9px;
            selection-background-color: #A8D5BA;
            font-size: 10px;
        }

        #StoryDateEdit, #StoryLineEdit, #StoryTypeCombo {
            min-height: 20px;
        }

        #StoryDateEdit:focus, #StoryLineEdit:focus,
        #StoryTypeCombo:focus, #StoryTextEdit:focus {
            background: #FFFFFF;
            border-color: #4A7C63;
        }

        #StoryTypeCombo::drop-down {
            border: none;
            width: 24px;
        }

        #DangerTextButton {
            color: #9A5151;
            background: transparent;
            border: none;
            padding: 6px 2px;
        }

        #DangerTextButton:hover {
            color: #7C3838;
            text-decoration: underline;
        }

        #HeroCard {
            background: #F8FBF8;
            border-color: #BCD7C1;
        }

        #ActionCard {
            background: #F8FBF8;
        }

        #PageTitle, #SectionTitle, #CardTitle, #TopicTitle {
            color: #24352B;
        }

        #SectionTitle {
            font-size: 15px;
            font-weight: 700;
        }

        #CardTitle, #TopicTitle {
            font-size: 13px;
            font-weight: 700;
        }

        #BodyText {
            color: #52645A;
            font-size: 11px;
        }

        #MoodButton {
            min-height: 34px;
            color: #52645A;
            background: #FFFFFF;
            border: 1px solid #D4E3D6;
            border-radius: 8px;
            font-size: 10px;
            font-weight: 500;
        }

        #MoodButton:hover {
            color: #315A42;
            background: #EEF5EF;
        }

        #MoodButton:checked {
            color: #FFFFFF;
            background: #4A7C63;
            border-color: #4A7C63;
            font-weight: 600;
        }

        #FocusEdit, #EvidenceEdit, #ActionEdit, #ProfileEditor {
            color: #405148;
            background: #FAFCFA;
            border: 1px solid #D4E3D6;
            border-radius: 8px;
            padding: 8px 10px;
            selection-background-color: #A8D5BA;
            font-size: 11px;
        }

        #FocusEdit, #EvidenceEdit, #ActionEdit {
            min-height: 20px;
        }

        #FocusEdit:focus, #EvidenceEdit:focus, #ActionEdit:focus, #ProfileEditor:focus {
            background: #FFFFFF;
            border-color: #4A7C63;
        }

        #ProfileEditor[readOnly="true"] {
            color: #4E6055;
            background: transparent;
            border-color: transparent;
            padding: 4px 0;
        }

        #TopicPrompt {
            color: #718078;
            font-size: 10px;
        }

        #CompletionValue {
            color: #2D5A3D;
            font-size: 14px;
            font-weight: 700;
        }

        QProgressBar {
            background: #E4ECE6;
            border: none;
            border-radius: 3px;
        }

        QProgressBar::chunk {
            background: #4A7C63;
            border-radius: 3px;
        }

        #JumpButton {
            min-height: 28px;
            color: #405148;
            background: transparent;
            border: none;
            border-bottom: 1px solid #E4ECE6;
            border-radius: 0;
            padding: 6px 2px;
            text-align: left;
            font-size: 10px;
            font-weight: 500;
        }

        #JumpButton:hover {
            color: #2D5A3D;
            background: #F2F7F3;
        }

        #EvidenceRow {
            background: #F7FAF7;
            border: 1px solid #E0EBE2;
            border-radius: 7px;
        }

        #EvidenceDate {
            color: #718078;
            font-size: 9px;
        }

        #EvidenceText {
            color: #405148;
            font-size: 10px;
        }

        #ActionText {
            color: #304C3A;
            background: #EAF3EB;
            border-radius: 8px;
            padding: 10px;
            font-size: 11px;
            font-weight: 600;
        }

        QPushButton {
            min-height: 20px;
            padding: 7px 12px;
            border-radius: 8px;
            font-size: 11px;
            font-weight: 600;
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
