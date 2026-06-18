#include "personintropage.h"

#include "pages/personintroaiinsightpage.h"
#include "pages/personintrohealthpage.h"
#include "pages/personintrooverviewpage.h"
#include "pages/personintrostorypage.h"
#include "pages/personintrovaluespage.h"
#include "personintropage_p.h"

// 聚合页只创建并连接子页面，不持有任何具体表单控件。
PersonIntroPage::PersonIntroPage(QWidget *parent)
    : QWidget(parent)
{
    // 先装配子页面和信号，再应用样式、选择默认页签并计算完成度。
    initUi();
    // 应用个人说明书模块样式，使各专题页面继承统一视觉规则。
    setPageStyle();
    // 调用 switchTab 完成本步骤对应的数据处理或界面更新。
    switchTab(0);
    // 重新汇总各专题数据并刷新个人说明书完成度。
    updateCompletion();
}

void PersonIntroPage::initUi()
{
    // 所有子页面只创建一次，并由 QStackedWidget 管理显示状态。
    setObjectName("PersonIntroPage");

    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *rootLayout = new QVBoxLayout(this);
    // 设置布局内边距，控制内容与容器边缘的留白。
    rootLayout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    rootLayout->setSpacing(0);

    // 创建 QScrollArea 对象，并保存引用供后续配置和布局使用。
    auto *scrollArea = new QScrollArea;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    scrollArea->setObjectName("IntroScrollArea");
    // 允许滚动区域自动调整内部页面尺寸。
    scrollArea->setWidgetResizable(true);
    // 移除滚动区域默认边框，使页面视觉保持简洁。
    scrollArea->setFrameShape(QFrame::NoFrame);
    // 关闭文本或页面的水平滚动条。
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *canvas = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    canvas->setObjectName("IntroCanvas");
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *layout = new QVBoxLayout(canvas);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(
        UiMetrics::PageHorizontal, UiMetrics::PageTop,
        UiMetrics::PageHorizontal, UiMetrics::PageBottom);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    layout->setSpacing(UiMetrics::SectionGap);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(createPageHeader());
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(createTabBar());

    // 创建 PersonIntroOverviewPage 对象，交由 Qt 父子对象机制管理生命周期。
    m_overviewPage = new PersonIntroOverviewPage;
    // 创建 PersonIntroStoryPage 对象，交由 Qt 父子对象机制管理生命周期。
    m_storyPage = new PersonIntroStoryPage;
    // 创建 PersonIntroValuesPage 对象，交由 Qt 父子对象机制管理生命周期。
    m_valuesPage = new PersonIntroValuesPage;
    // 创建 PersonIntroHealthPage 对象，交由 Qt 父子对象机制管理生命周期。
    m_healthPage = new PersonIntroHealthPage;
    m_aiInsightPage = new PersonIntroAiInsightPage;

    // 创建 QStackedWidget 对象，交由 Qt 父子对象机制管理生命周期。
    m_contentStack = new QStackedWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    m_contentStack->setObjectName("IntroContentStack");
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    m_contentStack->addWidget(m_overviewPage);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    m_contentStack->addWidget(m_storyPage);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    m_contentStack->addWidget(m_valuesPage);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    m_contentStack->addWidget(m_healthPage);
    m_contentStack->addWidget(m_aiInsightPage);

    // 跨页协作统一使用语义信号，避免父类读取子页面内部控件。
    connect(m_overviewPage, &PersonIntroOverviewPage::tabRequested,
            this, &PersonIntroPage::switchTab);
    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(m_overviewPage, &PersonIntroOverviewPage::completionChanged,
            this, &PersonIntroPage::updateCompletion);
    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(m_overviewPage, &PersonIntroOverviewPage::editModeChanged,
            this, &PersonIntroPage::updateProfileStatus);
    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(m_overviewPage, &PersonIntroOverviewPage::profileSaved,
            this, &PersonIntroPage::handleProfileSaved);
    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(m_storyPage, &PersonIntroStoryPage::completionChanged,
            this, &PersonIntroPage::updateCompletion);
    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(m_valuesPage, &PersonIntroValuesPage::completionChanged,
            this, &PersonIntroPage::updateCompletion);
    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(m_healthPage, &PersonIntroHealthPage::completionChanged,
            this, &PersonIntroPage::updateCompletion);

    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(m_contentStack);
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    layout->addStretch();
    // 把内容页面设置为滚动区域承载的实际控件。
    scrollArea->setWidget(canvas);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    rootLayout->addWidget(scrollArea);
}

QWidget *PersonIntroPage::createPageHeader()
{
    // 页头汇总全模块状态，编辑动作委托给总览页执行。
    auto *header = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    header->setObjectName("PageHeader");
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *layout = new QHBoxLayout(header);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(22, 18, 20, 18);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    layout->setSpacing(24);

    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *copy = new QVBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    copy->setSpacing(4);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    copy->addWidget(makeLabel(QStringLiteral("个人说明书"), "PageTitle"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    copy->addWidget(makeLabel(
        QStringLiteral("记录自己的运行方式，在需要时更快找到方向。"),
        "PageSubtitle"));
    // 把子布局加入当前布局，形成分层的界面结构。
    layout->addLayout(copy, 1);

    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *statusLayout = new QVBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    statusLayout->setSpacing(4);
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *completionRow = new QHBoxLayout;
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    completionRow->setSpacing(5);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    completionRow->addWidget(makeLabel(QStringLiteral("已完善"), "HeaderStatusLabel"));
    // 更新成员 m_headerCompletion，供后续事件回调持续使用。
    m_headerCompletion = makeLabel(QStringLiteral("0%"), "HeaderCompletion");
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    completionRow->addWidget(m_headerCompletion);
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    completionRow->addStretch();
    // 把子布局加入当前布局，形成分层的界面结构。
    statusLayout->addLayout(completionRow);

    // 从本地 QSettings 读取持久化数据，并保存到 lastSaved。
    const QDateTime lastSaved = profileSettings().value(
        // 指定当前界面文案、对象键或持久化配置键。
        QStringLiteral("personIntro/profile/lastSaved")).toDateTime();
    // 更新成员 m_headerUpdated，供后续事件回调持续使用。
    m_headerUpdated = makeLabel(
        // 调用 isValid 完成本步骤对应的数据处理或界面更新。
        lastSaved.isValid()
            ? QStringLiteral("更新于 %1").arg(
                // 指定当前界面文案、对象键或持久化配置键。
                lastSaved.toString(QStringLiteral("M月d日 HH:mm")))
            : QStringLiteral("尚未保存修改"),
        "HeaderUpdated");
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    statusLayout->addWidget(m_headerUpdated);

    // 更新成员 m_saveStatus，供后续事件回调持续使用。
    m_saveStatus = makeLabel(QStringLiteral("内容保存在本机"), "SaveStatus");
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    statusLayout->addWidget(m_saveStatus);
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    layout->addStretch();
    // 把子布局加入当前布局，形成分层的界面结构。
    layout->addLayout(statusLayout);

    // 更新成员 m_headerEditButton，供后续事件回调持续使用。
    m_headerEditButton = makeButton(QStringLiteral("编辑说明书"), "TextButton");
    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(m_headerEditButton, &QPushButton::clicked, this, [this]() {
        // 调用 toggleEditMode 完成本步骤对应的数据处理或界面更新。
        m_overviewPage->toggleEditMode();
    });
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(m_headerEditButton, 0, Qt::AlignVCenter);
    // 将当前计算或创建结果返回给调用方。
    return header;
}

QWidget *PersonIntroPage::createTabBar()
{
    // 页签顺序与页面栈顺序保持一致，索引即为导航协议。
    auto *bar = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    bar->setObjectName("TabBar");
    // 固定控件尺寸，避免内容变化引起布局抖动。
    bar->setFixedHeight(42);
    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *layout = new QHBoxLayout(bar);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    layout->setSpacing(1);

    // 创建 QButtonGroup 对象，交由 Qt 父子对象机制管理生命周期。
    m_tabGroup = new QButtonGroup(this);
    // 启用互斥选择，保证按钮组中最多选中一项。
    m_tabGroup->setExclusive(true);
    // 计算、读取或保存当前步骤所需的数据到 tabs。
    const QStringList tabs = {
        QStringLiteral("自我总览"),
        QStringLiteral("人生事迹"),
        QStringLiteral("价值观提取"),
        QStringLiteral("健康状态"),
        QStringLiteral("AI深度解读")
    };
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int index = 0; index < tabs.size(); ++index) {
        // 计算、读取或保存当前步骤所需的数据到 button。
        auto *button = makeButton(tabs[index], "TabButton");
        // 允许按钮保存选中状态，用于标签或模式选择。
        button->setCheckable(true);
        // 设置动态属性，用于保存业务元数据或驱动 QSS 状态样式。
        button->setProperty(
            "tabPosition",
            index == 0 ? "first" : (index == tabs.size() - 1 ? "last" : "middle"));
        // 调用 addButton 把当前元素加入目标容器。
        m_tabGroup->addButton(button, index);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        layout->addWidget(button, 1);
    }

    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(m_tabGroup, &QButtonGroup::idClicked,
            this, &PersonIntroPage::switchTab);
    // 将当前计算或创建结果返回给调用方。
    return bar;
}

void PersonIntroPage::switchTab(int index)
{
    // 对索引做边界保护，防止无效导航破坏当前页面状态。
    if (index < 0 || m_contentStack == nullptr
        || index >= m_contentStack->count()) {
        // 将当前计算或创建结果返回给调用方。
        return;
    }
    // 切换当前选中项，使控件定位到目标数据。
    m_contentStack->setCurrentIndex(index);
    // 判断“m_tabGroup->button(index) != nullptr”是否成立，成立时执行该分支。
    if (m_tabGroup->button(index) != nullptr) {
        // 同步控件选中状态，使视觉状态与业务数据保持一致。
        m_tabGroup->button(index)->setChecked(true);
    }
}

void PersonIntroPage::updateCompletion()
{
    // 完成度按“总览字段 + 三个专题是否达标”计算，而非简单统计点击次数。
    if (m_overviewPage == nullptr) {
        // 将当前计算或创建结果返回给调用方。
        return;
    }

    // 计算、读取或保存当前步骤所需的数据到 completed。
    const int completed = m_overviewPage->completedManualCount()
        + (m_storyPage->hasContent() ? 1 : 0)
        + (m_valuesPage->hasContent() ? 1 : 0)
        + (m_healthPage->hasContent() ? 1 : 0);
    // 计算、读取或保存当前步骤所需的数据到 total。
    const int total = m_overviewPage->manualFieldCount() + 3;
    // 计算、读取或保存当前步骤所需的数据到 percent。
    const int percent = total == 0
        ? 0
        : qRound(100.0 * completed / total);

    // 调用 setCompletion 设置控件属性，使其符合当前交互或视觉要求。
    m_overviewPage->setCompletion(percent);
    // 更新控件显示文本，使界面反映最新业务状态。
    m_headerCompletion->setText(QStringLiteral("%1%").arg(percent));
}

void PersonIntroPage::updateProfileStatus(bool editing)
{
    // 将子页面编辑状态映射为页头按钮文案和保存提示。
    m_headerEditButton->setText(editing
        ? QStringLiteral("保存修改")
        : QStringLiteral("编辑说明书"));
    setStatus(
        m_saveStatus,
        editing
            ? QStringLiteral("编辑中，修改尚未保存")
            : QStringLiteral("内容保存在本机"));
}

void PersonIntroPage::handleProfileSaved()
{
    // 保存完成后统一更新时间和总完成度，保持页头信息一致。
    setStatus(m_saveStatus, QStringLiteral("说明书已保存"));
    // 更新控件显示文本，使界面反映最新业务状态。
    m_headerUpdated->setText(QStringLiteral("更新于 %1").arg(
        // 指定当前界面文案、对象键或持久化配置键。
        QDateTime::currentDateTime().toString(QStringLiteral("M月d日 HH:mm"))));
    // 重新汇总各专题数据并刷新个人说明书完成度。
    updateCompletion();
}
