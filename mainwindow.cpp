#include "mainwindow.h"
#include "pages/aicounselingpage.h"
#include "homepage.h"
#include "personintropage.h"
#include "settingpage.h"
#include "settings/settingsstore.h"
#include "settings/reminderservice.h"
#include "ui/theme.h"
#include "ui/metrics.h"

#include <QButtonGroup>
#include <QApplication>
#include <QDate>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPushButton>
#include <QResizeEvent>
#include <QStackedWidget>
#include <QVBoxLayout>

// 主窗口启动时一次性完成页面装配和窗口级样式设置。
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    // 提醒服务跟随主窗口存在，切换页面后仍会继续等待并播放到点提示音。
    m_reminderService = new ReminderService(this);
    m_userDisplayName = SettingsStore().load().profileName.trimmed();
    // 初始化顺序为窗口属性、业务界面、局部样式，最后显示默认页面。
    setWindowFlags(Qt::FramelessWindowHint | Qt::Window);
    // 设置测试页面尺寸，模拟目标窗口显示环境。
    resize(1180, 760);
    // 设置控件最小尺寸，保证内容在较小窗口中仍可阅读。
    setMinimumSize(1040, 680);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *centralWidget = new QWidget(this);
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    centralWidget->setObjectName("AppRoot");
    // 调用 setCentralWidget 设置控件属性，使其符合当前交互或视觉要求。
    setCentralWidget(centralWidget);

    // 初始化页面的控件、布局和信号连接。
    initUi();
    // 调用 setGlobalStyle 设置控件属性，使其符合当前交互或视觉要求。
    setGlobalStyle();

    const QStringList startupPages = {
        QStringLiteral("成长主页"),
        QStringLiteral("个人说明书"),
        QStringLiteral("每日行动卡"),
        QStringLiteral("成长记录")
    };
    const int startupIndex = SettingsStore().load().startPageIndex;
    if (startupIndex >= 0 && startupIndex < startupPages.size()) {
        switchPage(startupPages[startupIndex]);
    }
}

// MainWindow 没有手工分配的非 Qt 资源，默认析构即可由父子对象树完成清理。
MainWindow::~MainWindow() = default;

void MainWindow::initUi()
{
    // 使用左侧导航 + 右侧页面栈结构，页面切换不会反复创建业务对象。
    m_mainLayout = new QHBoxLayout(centralWidget());
    // 设置布局内边距，控制内容与容器边缘的留白。
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    m_mainLayout->setSpacing(0);

    // 调用 createLeftSideBar 创建对应界面区块，并返回给当前布局使用。
    createLeftSideBar();

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *rightArea = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    rightArea->setObjectName("RightArea");
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *rightLayout = new QVBoxLayout(rightArea);
    // 设置布局内边距，控制内容与容器边缘的留白。
    rightLayout->setContentsMargins(0, 0, 0, 0);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    rightLayout->setSpacing(0);

    // 调用 createTopBar 创建对应界面区块，并返回给当前布局使用。
    createTopBar();

    // 创建 QStackedWidget 对象，交由 Qt 父子对象机制管理生命周期。
    m_stackPage = new QStackedWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    m_stackPage->setObjectName("PageStack");

    // 计算、读取或保存当前步骤所需的数据到 menuNames。
    const QStringList menuNames = {
        QStringLiteral("成长主页"),
        QStringLiteral("个人说明书"),
        QStringLiteral("成长知识库"),
        QStringLiteral("场景工具箱"),
        QStringLiteral("AI心理辅导"),
        QStringLiteral("每日行动卡"),
        QStringLiteral("成长记录"),
        QStringLiteral("设置")
    };

    // 创建 HomePage 对象，交由 Qt 父子对象机制管理生命周期。
    m_homePage = new HomePage;
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    m_stackPage->addWidget(m_homePage);
    // 创建 PersonIntroPage 对象，并保存引用供后续配置和布局使用。
    auto *personIntroPage = new PersonIntroPage;
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    m_stackPage->addWidget(personIntroPage);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    m_stackPage->addWidget(createPlaceholderPage(
        "成长知识库",
        "这里将沉淀与你当前阶段相关的知识、练习和学习路径。"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    m_stackPage->addWidget(createPlaceholderPage(
        "场景工具箱",
        "遇到焦虑、拖延、沟通或决策问题时，可以在这里快速找到结构化工具。"));
    m_stackPage->addWidget(new AiCounselingPage);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    m_stackPage->addWidget(createPlaceholderPage(
        "每日行动卡",
        "完整行动管理页正在建设中，首页已经可以勾选并跟踪今天的三个关键行动。"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    m_stackPage->addWidget(createPlaceholderPage(
        "成长记录",
        "这里将保存随笔、情绪复盘、重要事件和每周回顾。"));
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    m_stackPage->addWidget(createPlaceholderPage(
        "设置",
        "这里将管理提醒、外观、数据备份、隐私和 AI 服务范围。"));

    // 遍历当前数据集合，对每个元素执行相同处理。
    auto *settingPage = new SettingPage(m_reminderService);
    connect(settingPage, &SettingPage::appearanceChanged, this, &MainWindow::setGlobalStyle);
    connect(settingPage, &SettingPage::settingsChanged, m_reminderService, &ReminderService::reload);
    connect(m_reminderService, &ReminderService::reminderTriggered, this, [this]() {
        QApplication::alert(this, 5000);
        showReminderAlert();
    });
    connect(
        m_reminderService,
        &ReminderService::reminderPlaybackStateChanged,
        this,
        &MainWindow::updateReminderAlertPlayback);
    QWidget *settingPlaceholder = m_stackPage->widget(7);
    m_stackPage->removeWidget(settingPlaceholder);
    settingPlaceholder->deleteLater();
    m_stackPage->insertWidget(7, settingPage);

    for (int index = 0; index < menuNames.size(); ++index) {
        // 把当前数据加入集合，并保持业务要求的顺序。
        m_pageIndexes.insert(menuNames[index], index);
    }

    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(m_homePage, &HomePage::pageRequested, this, &MainWindow::switchPage);
    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(personIntroPage, &PersonIntroPage::pageRequested, this, &MainWindow::switchPage);

    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    rightLayout->addWidget(m_topBar);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    rightLayout->addWidget(m_stackPage, 1);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    m_mainLayout->addWidget(m_leftSideBar);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    m_mainLayout->addWidget(rightArea, 1);
}

void MainWindow::createLeftSideBar()
{
    // 菜单按钮统一加入按钮组，保证同一时间只有一个一级页面处于选中状态。
    m_leftSideBar = new QWidget;
    // 固定控件尺寸，避免内容变化引起布局抖动。
    m_leftSideBar->setFixedWidth(188);
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    m_leftSideBar->setObjectName("LeftSideBar");

    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *layout = new QVBoxLayout(m_leftSideBar);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(
        UiMetrics::SpaceMd, UiMetrics::SpaceLg,
        UiMetrics::SpaceMd, UiMetrics::SpaceLg);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    layout->setSpacing(UiMetrics::SpaceXs);

    // 创建 QLabel 对象，并保存引用供后续配置和布局使用。
    auto *brand = new QLabel("序往");
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    brand->setObjectName("BrandTitle");
    // 创建 QLabel 对象，并保存引用供后续配置和布局使用。
    auto *brandTagline = new QLabel("成为自己人生的主理人");
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    brandTagline->setObjectName("BrandTagline");
    // 启用文字自动换行，避免长文本被截断。
    brandTagline->setWordWrap(true);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(brand);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(brandTagline);
    // 调用 addSpacing 把当前元素加入目标容器。
    layout->addSpacing(UiMetrics::SpaceMd);

    // 创建 QButtonGroup 对象，交由 Qt 父子对象机制管理生命周期。
    m_menuGroup = new QButtonGroup(this);
    // 启用互斥选择，保证按钮组中最多选中一项。
    m_menuGroup->setExclusive(true);

    // 计算、读取或保存当前步骤所需的数据到 menuNames。
    const QStringList menuNames = {
        QStringLiteral("成长主页"),
        QStringLiteral("个人说明书"),
        QStringLiteral("成长知识库"),
        QStringLiteral("场景工具箱"),
        QStringLiteral("AI心理辅导"),
        QStringLiteral("每日行动卡"),
        QStringLiteral("成长记录"),
        QStringLiteral("设置")
    };

    // 遍历当前数据集合，对每个元素执行相同处理。
    for (int index = 0; index < menuNames.size(); ++index) {
        // 创建 QPushButton 对象，并保存引用供后续配置和布局使用。
        auto *button = new QPushButton(menuNames[index]);
        // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
        button->setObjectName("MenuButton");
        // 允许按钮保存选中状态，用于标签或模式选择。
        button->setCheckable(true);
        // 设置鼠标光标样式，向用户提供可交互提示。
        button->setCursor(Qt::PointingHandCursor);
        // 设置动态属性，用于保存业务元数据或驱动 QSS 状态样式。
        button->setProperty("pageName", menuNames[index]);
        // 调用 addButton 把当前元素加入目标容器。
        m_menuGroup->addButton(button, index);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        layout->addWidget(button);
        // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
        connect(button, &QPushButton::clicked, this, [this, button]() {
            // 调用 toString 完成本步骤对应的数据处理或界面更新。
            switchPage(button->property("pageName").toString());
        });
    }
    // 同步控件选中状态，使视觉状态与业务数据保持一致。
    m_menuGroup->button(0)->setChecked(true);

    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    layout->addStretch();

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *recent = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    recent->setObjectName("RecentPanel");
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *recentLayout = new QVBoxLayout(recent);
    // 设置布局内边距，控制内容与容器边缘的留白。
    recentLayout->setContentsMargins(
        UiMetrics::SpaceSm, UiMetrics::SpaceSm,
        UiMetrics::SpaceSm, UiMetrics::SpaceSm);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    recentLayout->setSpacing(UiMetrics::SpaceXs);
    // 创建 QLabel 对象，并保存引用供后续配置和布局使用。
    auto *title = new QLabel("最近记录");
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    title->setObjectName("RecentTitle");
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    recentLayout->addWidget(title);

    // 计算、读取或保存当前步骤所需的数据到 records。
    const QStringList records = {
        QStringLiteral("情绪复盘：焦虑应对"),
        QStringLiteral("长期规划的新想法"),
        QStringLiteral("阅读笔记：被讨厌的勇气")
    };
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (const auto &record : records) {
        // 创建 QLabel 对象，并保存引用供后续配置和布局使用。
        auto *label = new QLabel(record);
        // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
        label->setObjectName("RecentRecord");
        // 启用文字自动换行，避免长文本被截断。
        label->setWordWrap(true);
        // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
        recentLayout->addWidget(label);
    }
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(recent);

    auto *logoutButton = new QPushButton(QStringLiteral("退出账号"));
    logoutButton->setObjectName(QStringLiteral("LogoutButton"));
    logoutButton->setCursor(Qt::PointingHandCursor);
    logoutButton->setFixedHeight(38);
    connect(logoutButton, &QPushButton::clicked, this, &MainWindow::logoutRequested);
    layout->addWidget(logoutButton);
}

void MainWindow::createTopBar()
{
    // 自绘标题栏提供搜索入口和最小化、最大化、关闭窗口操作。
    m_topBar = new QWidget;
    // 固定控件尺寸，避免内容变化引起布局抖动。
    m_topBar->setFixedHeight(64);
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    m_topBar->setObjectName("TopBar");

    // 创建 QHBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *layout = new QHBoxLayout(m_topBar);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(
        UiMetrics::PageHorizontal, UiMetrics::SpaceXs,
        UiMetrics::SpaceMd, UiMetrics::SpaceXs);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    layout->setSpacing(UiMetrics::SpaceSm);

    // 创建 QLabel 对象，交由 Qt 父子对象机制管理生命周期。
    m_greeting = new QLabel;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    m_greeting->setObjectName("TopGreeting");
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(m_greeting);
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    layout->addStretch();

    // 创建 QLineEdit 对象，并保存引用供后续配置和布局使用。
    auto *search = new QLineEdit;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    search->setObjectName("SearchEdit");
    // 设置输入提示，向用户说明该字段应填写的内容。
    search->setPlaceholderText("搜索知识、工具、行动或记录");
    // 固定控件尺寸，避免内容变化引起布局抖动。
    search->setFixedSize(250, 36);
    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(search, &QLineEdit::returnPressed, this, [this, search]() {
        // 计算、读取或保存当前步骤所需的数据到 keyword。
        const QString keyword = search->text().trimmed();
        // 判断“!keyword.isEmpty()”是否成立，成立时执行该分支。
        if (!keyword.isEmpty()) {
            // 更新控件显示文本，使界面反映最新业务状态。
            m_greeting->setText(QStringLiteral("正在搜索“%1”\n全局搜索将在知识库版本中开放").arg(keyword));
        }
    });

    // 创建 QPushButton 对象，并保存引用供后续配置和布局使用。
    auto *minimizeButton = new QPushButton("−");
    // 创建 QPushButton 对象，并保存引用供后续配置和布局使用。
    auto *maximizeButton = new QPushButton("□");
    // 创建 QPushButton 对象，并保存引用供后续配置和布局使用。
    auto *closeButton = new QPushButton("×");
    // 遍历当前数据集合，对每个元素执行相同处理。
    for (auto *button : {minimizeButton, maximizeButton, closeButton}) {
        // 固定控件尺寸，避免内容变化引起布局抖动。
        button->setFixedSize(34, 34);
        // 设置鼠标光标样式，向用户提供可交互提示。
        button->setCursor(Qt::PointingHandCursor);
        // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
        button->setObjectName("WindowButton");
    }
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    closeButton->setObjectName("CloseButton");

    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(minimizeButton, &QPushButton::clicked, this, &MainWindow::showMinimized);
    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(maximizeButton, &QPushButton::clicked, this, [this, maximizeButton]() {
        // 判断“isMaximized()”是否成立，成立时执行该分支。
        if (isMaximized()) {
            // 调用 showNormal 完成本步骤对应的数据处理或界面更新。
            showNormal();
            // 更新控件显示文本，使界面反映最新业务状态。
            maximizeButton->setText("□");
        } else {
            // 调用 showMaximized 完成本步骤对应的数据处理或界面更新。
            showMaximized();
            // 更新控件显示文本，使界面反映最新业务状态。
            maximizeButton->setText("❐");
        }
    });
    // 建立 Qt 信号与槽连接，使用户操作能够触发业务逻辑。
    connect(closeButton, &QPushButton::clicked, this, &MainWindow::close);

    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(search);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(minimizeButton);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(maximizeButton);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(closeButton);
}

void MainWindow::switchPage(const QString &name)
{
    // 页面名称先映射为稳定索引，再驱动 QStackedWidget 切换。
    const auto page = m_pageIndexes.constFind(name);
    // 判断“page == m_pageIndexes.cend()”是否成立，成立时执行该分支。
    if (page == m_pageIndexes.cend()) {
        // 将当前计算或创建结果返回给调用方。
        return;
    }

    // 切换当前选中项，使控件定位到目标数据。
    m_stackPage->setCurrentIndex(page.value());
    // 判断“m_menuGroup != nullptr && m_menuGroup->button(page.value())...”是否成立，成立时执行该分支。
    if (m_menuGroup != nullptr && m_menuGroup->button(page.value()) != nullptr) {
        // 同步控件选中状态，使视觉状态与业务数据保持一致。
        m_menuGroup->button(page.value())->setChecked(true);
    }

    // 判断“name == "成长主页"”是否成立，成立时执行该分支。
    if (name == "成长主页") {
        // 更新控件显示文本，使界面反映最新业务状态。
        m_greeting->setText(m_userDisplayName.isEmpty()
            ? QStringLiteral("早上好\n今天也从一个清晰的小行动开始")
            : QStringLiteral("早上好，%1\n今天也从一个清晰的小行动开始").arg(m_userDisplayName));
    } else if (name == "个人说明书") {
        // 更新控件显示文本，使界面反映最新业务状态。
        m_greeting->setText("个人说明书\n理解自己，也允许自己持续变化");
    } else if (name == "设置") {
        m_greeting->setText("设置\n管理资料、提醒、隐私与本地数据");
    } else {
        // 更新控件显示文本，使界面反映最新业务状态。
        m_greeting->setText(QStringLiteral("%1\n这个模块正在逐步完善").arg(name));
    }
}

QWidget *MainWindow::createPlaceholderPage(const QString &title, const QString &description)
{
    // 尚未实现的一级模块使用统一占位页，保证整体导航结构可演示。
    auto *page = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    page->setObjectName("PlaceholderPage");
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *layout = new QVBoxLayout(page);
    // 设置布局内边距，控制内容与容器边缘的留白。
    layout->setContentsMargins(
        UiMetrics::Space2Xl, UiMetrics::Space2Xl,
        UiMetrics::Space2Xl, UiMetrics::Space2Xl);

    // 创建 QWidget 对象，并保存引用供后续配置和布局使用。
    auto *panel = new QWidget;
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    panel->setObjectName("PlaceholderPanel");
    // 调用 setMaximumWidth 设置控件属性，使其符合当前交互或视觉要求。
    panel->setMaximumWidth(620);
    // 创建 QVBoxLayout 对象，并保存引用供后续配置和布局使用。
    auto *panelLayout = new QVBoxLayout(panel);
    // 设置布局内边距，控制内容与容器边缘的留白。
    panelLayout->setContentsMargins(
        UiMetrics::SpaceXl, UiMetrics::SpaceLg,
        UiMetrics::SpaceXl, UiMetrics::SpaceLg);
    // 设置布局中相邻元素的间距，保持视觉节奏一致。
    panelLayout->setSpacing(UiMetrics::SpaceSm);

    // 创建 QLabel 对象，并保存引用供后续配置和布局使用。
    auto *titleLabel = new QLabel(title);
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    titleLabel->setObjectName("PlaceholderTitle");
    // 创建 QLabel 对象，并保存引用供后续配置和布局使用。
    auto *descriptionLabel = new QLabel(description);
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    descriptionLabel->setObjectName("PlaceholderDescription");
    // 启用文字自动换行，避免长文本被截断。
    descriptionLabel->setWordWrap(true);
    // 创建 QLabel 对象，并保存引用供后续配置和布局使用。
    auto *statusLabel = new QLabel("当前版本先完成首页核心成长闭环");
    // 设置稳定对象名，供 QSS 样式选择器和自动化测试定位。
    statusLabel->setObjectName("PlaceholderStatus");

    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    panelLayout->addWidget(titleLabel);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    panelLayout->addWidget(descriptionLabel);
    // 调用 addSpacing 把当前元素加入目标容器。
    panelLayout->addSpacing(4);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    panelLayout->addWidget(statusLabel);
    // 把控件加入当前布局，并按指定伸缩比例或对齐方式显示。
    layout->addWidget(panel, 0, Qt::AlignTop | Qt::AlignHCenter);
    // 加入可伸缩空白，把现有控件推向期望的对齐方向。
    layout->addStretch();
    // 将当前计算或创建结果返回给调用方。
    return page;
}

void MainWindow::setGlobalStyle()
{
    // 主窗口样式集中管理导航、标题栏和通用卡片的视觉状态。
    const QString baseStyle = QStringLiteral(R"(
        #AppRoot, #RightArea, #PageStack {
            background: #F0F7F0;
        }

        #LeftSideBar {
            background: #2D5A3D;
        }

        #BrandTitle {
            color: #FFFFFF;
            font-size: 20px;
            font-weight: 600;
        }

        #BrandTagline {
            color: #BFDCC8;
            font-size: 12px;
        }

        #MenuButton {
            min-height: 22px;
            padding: 9px 11px;
            color: #C8E2D0;
            background: transparent;
            border: none;
            border-radius: 7px;
            text-align: left;
            font-size: 13px;
        }

        #MenuButton:hover {
            color: #FFFFFF;
            background: #386B4B;
        }

        #MenuButton:checked {
            color: #FFFFFF;
            background: #467A58;
            font-weight: 600;
        }

        #RecentPanel {
            background: #386B4B;
            border-radius: 10px;
        }

        #RecentTitle {
            color: #D9EDDF;
            font-size: 12px;
            font-weight: 600;
        }

        #RecentRecord {
            color: #FFFFFF;
            font-size: 12px;
        }

        #LogoutButton {
            color: #D9EDDF;
            background: transparent;
            border: 1px solid #5F8B6D;
            border-radius: 7px;
            text-align: left;
            padding: 0 11px;
            font-size: 12px;
        }

        #LogoutButton:hover {
            color: #FFFFFF;
            background: #386B4B;
            border-color: #8FB69A;
        }

        #LogoutButton:pressed {
            background: #24462F;
        }

        #TopBar {
            background: #F7FBF7;
            border-bottom: 1px solid #D7E8DA;
        }

        #TopGreeting {
            color: #304C3A;
            font-size: 13px;
            font-weight: 500;
        }

        #SearchEdit {
            color: #34473B;
            background: #FFFFFF;
            border: 1px solid #C8E6C9;
            border-radius: 8px;
            padding: 0 11px;
            font-size: 13px;
        }

        #SearchEdit:focus {
            border-color: #4A7C63;
        }

        #WindowButton, #CloseButton {
            color: #466050;
            background: #FFFFFF;
            border: 1px solid #C8E6C9;
            border-radius: 7px;
            font-size: 15px;
        }

        #WindowButton:hover {
            background: #E8F5E9;
        }

        #CloseButton {
            color: #8C4444;
            background: #FDE8E8;
            border-color: #F4D0D0;
        }

        #CloseButton:hover {
            color: #FFFFFF;
            background: #B85C5C;
            border-color: #B85C5C;
        }

        #PlaceholderPage {
            background: #F0F7F0;
        }

        #PlaceholderPanel {
            background: #FFFFFF;
            border: 1px solid #C8E6C9;
            border-radius: 12px;
        }

        #PlaceholderTitle {
            color: #24352B;
            font-size: 20px;
            font-weight: 600;
        }

        #PlaceholderDescription {
            color: #52645A;
            font-size: 13px;
        }

        #PlaceholderStatus {
            color: #3D7052;
            background: #E8F5E9;
            border-radius: 7px;
            padding: 8px;
            font-size: 12px;
        }

        #ReminderAlert {
            background: #FFFFFF;
            border: 1px solid #C8E6C9;
            border-radius: 12px;
        }

        #ReminderAlertTitle {
            color: #24352B;
            font-size: 17px;
            font-weight: 600;
        }

        #ReminderAlertMessage {
            color: #52645A;
            font-size: 13px;
        }

        #ReminderAlertStatus {
            color: #3D7052;
            font-size: 12px;
        }

        #ReminderStopButton, #ReminderDismissButton {
            min-height: 36px;
            padding: 0 16px;
            border-radius: 8px;
            font-size: 13px;
            font-weight: 600;
        }

        #ReminderStopButton {
            color: #2D5A3D;
            background: #E8F5E9;
            border: 1px solid #C8E6C9;
        }

        #ReminderStopButton:hover {
            background: #DDEFE1;
        }

        #ReminderStopButton:disabled {
            color: #8B9C91;
            background: #F1F5F2;
        }

        #ReminderDismissButton {
            color: #FFFFFF;
            background: #4A7C63;
            border: 1px solid #4A7C63;
        }

        #ReminderDismissButton:hover {
            background: #3D7052;
        }
    )");
    setProperty("uiThemeBaseStyle", baseStyle);
    setStyleSheet(UiTheme::themedStyle(baseStyle, SettingsStore().load()));
}

void MainWindow::showReminderAlert()
{
    if (m_reminderAlert == nullptr) {
        // 浮层直接挂在主窗口上，切换业务页面时仍保持可见和可操作。
        m_reminderAlert = new QFrame(this);
        m_reminderAlert->setObjectName(QStringLiteral("ReminderAlert"));
        m_reminderAlert->setFixedSize(390, 174);

        auto *layout = new QVBoxLayout(m_reminderAlert);
        layout->setContentsMargins(20, 18, 20, 18);
        layout->setSpacing(8);

        auto *title = new QLabel(QStringLiteral("每日行动提醒"));
        title->setObjectName(QStringLiteral("ReminderAlertTitle"));
        auto *message = new QLabel(QStringLiteral("到时间了，完成今天的行动与复盘。"));
        message->setObjectName(QStringLiteral("ReminderAlertMessage"));
        m_reminderAlertStatus = new QLabel;
        m_reminderAlertStatus->setObjectName(QStringLiteral("ReminderAlertStatus"));

        auto *buttonLayout = new QHBoxLayout;
        buttonLayout->setSpacing(10);
        buttonLayout->addStretch();
        m_stopReminderButton = new QPushButton(QStringLiteral("停止声音"));
        m_stopReminderButton->setObjectName(QStringLiteral("ReminderStopButton"));
        m_stopReminderButton->setCursor(Qt::PointingHandCursor);
        auto *dismissButton = new QPushButton(QStringLiteral("我知道了"));
        dismissButton->setObjectName(QStringLiteral("ReminderDismissButton"));
        dismissButton->setCursor(Qt::PointingHandCursor);
        buttonLayout->addWidget(m_stopReminderButton);
        buttonLayout->addWidget(dismissButton);

        layout->addWidget(title);
        layout->addWidget(message);
        layout->addWidget(m_reminderAlertStatus);
        layout->addStretch();
        layout->addLayout(buttonLayout);

        connect(m_stopReminderButton, &QPushButton::clicked, this, [this]() {
            m_reminderService->stopCurrentSound();
            updateReminderAlertPlayback(false);
        });
        connect(dismissButton, &QPushButton::clicked, this, &MainWindow::dismissReminderAlert);
    }

    updateReminderAlertPlayback(m_reminderService->isReminderPlaying());
    positionReminderAlert();
    m_reminderAlert->show();
    m_reminderAlert->raise();
}

void MainWindow::updateReminderAlertPlayback(bool playing)
{
    if (m_reminderAlertStatus == nullptr || m_stopReminderButton == nullptr) {
        return;
    }

    const SettingsState state = SettingsStore().load();
    m_reminderAlertStatus->setText(
        playing
            ? QStringLiteral("正在播放：%1").arg(ReminderService::soundName(state))
            : QStringLiteral("提醒声音已停止"));
    m_stopReminderButton->setEnabled(playing);
    m_stopReminderButton->setText(playing ? QStringLiteral("停止声音") : QStringLiteral("已停止"));
}

void MainWindow::dismissReminderAlert()
{
    m_reminderService->stopCurrentSound();
    if (m_reminderAlert != nullptr) {
        m_reminderAlert->hide();
    }
}

void MainWindow::positionReminderAlert()
{
    if (m_reminderAlert == nullptr) {
        return;
    }

    const int margin = 20;
    const int x = qMax(margin, width() - m_reminderAlert->width() - margin);
    const int y = (m_topBar != nullptr ? m_topBar->height() : 0) + margin;
    m_reminderAlert->move(x, y);
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    // Esc 提供无边框桌面应用常见的快速退出交互。
    if (event->key() == Qt::Key_Escape) {
        if (m_reminderAlert != nullptr && m_reminderAlert->isVisible()) {
            dismissReminderAlert();
            event->accept();
            return;
        }
        // 调用 close 完成本步骤对应的数据处理或界面更新。
        close();
        // 将当前计算或创建结果返回给调用方。
        return;
    }
    // 调用 keyPressEvent 完成本步骤对应的数据处理或界面更新。
    QMainWindow::keyPressEvent(event);
}

void MainWindow::mousePressEvent(QMouseEvent *event)
{
    // 仅允许从顶部标题栏开始拖动，避免业务区域误触移动窗口。
    if (event->button() == Qt::LeftButton && event->position().y() <= m_topBar->height()) {
        // 更新成员 m_dragging，供后续事件回调持续使用。
        m_dragging = true;
        // 更新成员 m_mouseStartPos，供后续事件回调持续使用。
        m_mouseStartPos = event->globalPosition().toPoint();
        // 更新成员 m_windowStartPos，供后续事件回调持续使用。
        m_windowStartPos = frameGeometry().topLeft();
        // 接受当前输入事件，阻止事件继续传播。
        event->accept();
        // 将当前计算或创建结果返回给调用方。
        return;
    }
    // 调用 mousePressEvent 完成本步骤对应的数据处理或界面更新。
    QMainWindow::mousePressEvent(event);
}

void MainWindow::mouseReleaseEvent(QMouseEvent *event)
{
    // 左键松开后终止拖动，后续移动事件不再改变窗口位置。
    if (event->button() == Qt::LeftButton) {
        // 更新成员 m_dragging，供后续事件回调持续使用。
        m_dragging = false;
    }
    // 调用 mouseReleaseEvent 完成本步骤对应的数据处理或界面更新。
    QMainWindow::mouseReleaseEvent(event);
}

void MainWindow::mouseMoveEvent(QMouseEvent *event)
{
    // 使用全局鼠标位移叠加窗口起点，避免连续 move 造成累计误差。
    if (m_dragging && !isMaximized()) {
        // 计算、读取或保存当前步骤所需的数据到 delta。
        const QPoint delta = event->globalPosition().toPoint() - m_mouseStartPos;
        // 调用 move 完成本步骤对应的数据处理或界面更新。
        move(m_windowStartPos + delta);
        // 接受当前输入事件，阻止事件继续传播。
        event->accept();
        // 将当前计算或创建结果返回给调用方。
        return;
    }
    // 调用 mouseMoveEvent 完成本步骤对应的数据处理或界面更新。
    QMainWindow::mouseMoveEvent(event);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    positionReminderAlert();
}
