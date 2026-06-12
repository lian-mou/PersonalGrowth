#include "mainwindow.h"
#include "homepage.h"
#include "personintropage.h"
#include "ui/metrics.h"

#include <QButtonGroup>
#include <QDate>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowFlags(Qt::FramelessWindowHint | Qt::Window);
    resize(1180, 760);
    setMinimumSize(1040, 680);

    auto *centralWidget = new QWidget(this);
    centralWidget->setObjectName("AppRoot");
    setCentralWidget(centralWidget);

    initUi();
    setGlobalStyle();
}

MainWindow::~MainWindow() = default;

void MainWindow::initUi()
{
    m_mainLayout = new QHBoxLayout(centralWidget());
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->setSpacing(0);

    createLeftSideBar();

    auto *rightArea = new QWidget;
    rightArea->setObjectName("RightArea");
    auto *rightLayout = new QVBoxLayout(rightArea);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(0);

    createTopBar();

    m_stackPage = new QStackedWidget;
    m_stackPage->setObjectName("PageStack");

    const QStringList menuNames = {
        QStringLiteral("成长主页"),
        QStringLiteral("个人说明书"),
        QStringLiteral("成长知识库"),
        QStringLiteral("场景工具箱"),
        QStringLiteral("每日行动卡"),
        QStringLiteral("成长记录"),
        QStringLiteral("设置")
    };

    m_homePage = new HomePage;
    m_stackPage->addWidget(m_homePage);
    auto *personIntroPage = new PersonIntroPage;
    m_stackPage->addWidget(personIntroPage);
    m_stackPage->addWidget(createPlaceholderPage(
        "成长知识库",
        "这里将沉淀与你当前阶段相关的知识、练习和学习路径。"));
    m_stackPage->addWidget(createPlaceholderPage(
        "场景工具箱",
        "遇到焦虑、拖延、沟通或决策问题时，可以在这里快速找到结构化工具。"));
    m_stackPage->addWidget(createPlaceholderPage(
        "每日行动卡",
        "完整行动管理页正在建设中，首页已经可以勾选并跟踪今天的三个关键行动。"));
    m_stackPage->addWidget(createPlaceholderPage(
        "成长记录",
        "这里将保存随笔、情绪复盘、重要事件和每周回顾。"));
    m_stackPage->addWidget(createPlaceholderPage(
        "设置",
        "这里将管理提醒、外观、数据备份、隐私和 AI 服务范围。"));

    for (int index = 0; index < menuNames.size(); ++index) {
        m_pageIndexes.insert(menuNames[index], index);
    }

    connect(m_homePage, &HomePage::pageRequested, this, &MainWindow::switchPage);
    connect(personIntroPage, &PersonIntroPage::pageRequested, this, &MainWindow::switchPage);

    rightLayout->addWidget(m_topBar);
    rightLayout->addWidget(m_stackPage, 1);
    m_mainLayout->addWidget(m_leftSideBar);
    m_mainLayout->addWidget(rightArea, 1);
}

void MainWindow::createLeftSideBar()
{
    m_leftSideBar = new QWidget;
    m_leftSideBar->setFixedWidth(188);
    m_leftSideBar->setObjectName("LeftSideBar");

    auto *layout = new QVBoxLayout(m_leftSideBar);
    layout->setContentsMargins(
        UiMetrics::SpaceMd, UiMetrics::SpaceLg,
        UiMetrics::SpaceMd, UiMetrics::SpaceLg);
    layout->setSpacing(UiMetrics::SpaceXs);

    auto *brand = new QLabel("序往");
    brand->setObjectName("BrandTitle");
    auto *brandTagline = new QLabel("成为自己人生的主理人");
    brandTagline->setObjectName("BrandTagline");
    brandTagline->setWordWrap(true);
    layout->addWidget(brand);
    layout->addWidget(brandTagline);
    layout->addSpacing(UiMetrics::SpaceMd);

    m_menuGroup = new QButtonGroup(this);
    m_menuGroup->setExclusive(true);

    const QStringList menuNames = {
        QStringLiteral("成长主页"),
        QStringLiteral("个人说明书"),
        QStringLiteral("成长知识库"),
        QStringLiteral("场景工具箱"),
        QStringLiteral("每日行动卡"),
        QStringLiteral("成长记录"),
        QStringLiteral("设置")
    };

    for (int index = 0; index < menuNames.size(); ++index) {
        auto *button = new QPushButton(menuNames[index]);
        button->setObjectName("MenuButton");
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        button->setProperty("pageName", menuNames[index]);
        m_menuGroup->addButton(button, index);
        layout->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, button]() {
            switchPage(button->property("pageName").toString());
        });
    }
    m_menuGroup->button(0)->setChecked(true);

    layout->addStretch();

    auto *recent = new QWidget;
    recent->setObjectName("RecentPanel");
    auto *recentLayout = new QVBoxLayout(recent);
    recentLayout->setContentsMargins(
        UiMetrics::SpaceSm, UiMetrics::SpaceSm,
        UiMetrics::SpaceSm, UiMetrics::SpaceSm);
    recentLayout->setSpacing(UiMetrics::SpaceXs);
    auto *title = new QLabel("最近记录");
    title->setObjectName("RecentTitle");
    recentLayout->addWidget(title);

    const QStringList records = {
        QStringLiteral("情绪复盘：焦虑应对"),
        QStringLiteral("长期规划的新想法"),
        QStringLiteral("阅读笔记：被讨厌的勇气")
    };
    for (const auto &record : records) {
        auto *label = new QLabel(record);
        label->setObjectName("RecentRecord");
        label->setWordWrap(true);
        recentLayout->addWidget(label);
    }
    layout->addWidget(recent);
}

void MainWindow::createTopBar()
{
    m_topBar = new QWidget;
    m_topBar->setFixedHeight(64);
    m_topBar->setObjectName("TopBar");

    auto *layout = new QHBoxLayout(m_topBar);
    layout->setContentsMargins(
        UiMetrics::PageHorizontal, UiMetrics::SpaceXs,
        UiMetrics::SpaceMd, UiMetrics::SpaceXs);
    layout->setSpacing(UiMetrics::SpaceSm);

    m_greeting = new QLabel("早上好\n今天也从一个清晰的小行动开始");
    m_greeting->setObjectName("TopGreeting");
    layout->addWidget(m_greeting);
    layout->addStretch();

    auto *search = new QLineEdit;
    search->setObjectName("SearchEdit");
    search->setPlaceholderText("搜索知识、工具、行动或记录");
    search->setFixedSize(250, 36);
    connect(search, &QLineEdit::returnPressed, this, [this, search]() {
        const QString keyword = search->text().trimmed();
        if (!keyword.isEmpty()) {
            m_greeting->setText(QStringLiteral("正在搜索“%1”\n全局搜索将在知识库版本中开放").arg(keyword));
        }
    });

    auto *minimizeButton = new QPushButton("−");
    auto *maximizeButton = new QPushButton("□");
    auto *closeButton = new QPushButton("×");
    for (auto *button : {minimizeButton, maximizeButton, closeButton}) {
        button->setFixedSize(34, 34);
        button->setCursor(Qt::PointingHandCursor);
        button->setObjectName("WindowButton");
    }
    closeButton->setObjectName("CloseButton");

    connect(minimizeButton, &QPushButton::clicked, this, &MainWindow::showMinimized);
    connect(maximizeButton, &QPushButton::clicked, this, [this, maximizeButton]() {
        if (isMaximized()) {
            showNormal();
            maximizeButton->setText("□");
        } else {
            showMaximized();
            maximizeButton->setText("❐");
        }
    });
    connect(closeButton, &QPushButton::clicked, this, &MainWindow::close);

    layout->addWidget(search);
    layout->addWidget(minimizeButton);
    layout->addWidget(maximizeButton);
    layout->addWidget(closeButton);
}

void MainWindow::switchPage(const QString &name)
{
    const auto page = m_pageIndexes.constFind(name);
    if (page == m_pageIndexes.cend()) {
        return;
    }

    m_stackPage->setCurrentIndex(page.value());
    if (m_menuGroup != nullptr && m_menuGroup->button(page.value()) != nullptr) {
        m_menuGroup->button(page.value())->setChecked(true);
    }

    if (name == "成长主页") {
        m_greeting->setText("早上好\n今天也从一个清晰的小行动开始");
    } else if (name == "个人说明书") {
        m_greeting->setText("个人说明书\n理解自己，也允许自己持续变化");
    } else {
        m_greeting->setText(QStringLiteral("%1\n这个模块正在逐步完善").arg(name));
    }
}

QWidget *MainWindow::createPlaceholderPage(const QString &title, const QString &description)
{
    auto *page = new QWidget;
    page->setObjectName("PlaceholderPage");
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(
        UiMetrics::Space2Xl, UiMetrics::Space2Xl,
        UiMetrics::Space2Xl, UiMetrics::Space2Xl);

    auto *panel = new QWidget;
    panel->setObjectName("PlaceholderPanel");
    panel->setMaximumWidth(620);
    auto *panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(
        UiMetrics::SpaceXl, UiMetrics::SpaceLg,
        UiMetrics::SpaceXl, UiMetrics::SpaceLg);
    panelLayout->setSpacing(UiMetrics::SpaceSm);

    auto *titleLabel = new QLabel(title);
    titleLabel->setObjectName("PlaceholderTitle");
    auto *descriptionLabel = new QLabel(description);
    descriptionLabel->setObjectName("PlaceholderDescription");
    descriptionLabel->setWordWrap(true);
    auto *statusLabel = new QLabel("当前版本先完成首页核心成长闭环");
    statusLabel->setObjectName("PlaceholderStatus");

    panelLayout->addWidget(titleLabel);
    panelLayout->addWidget(descriptionLabel);
    panelLayout->addSpacing(4);
    panelLayout->addWidget(statusLabel);
    layout->addWidget(panel, 0, Qt::AlignTop | Qt::AlignHCenter);
    layout->addStretch();
    return page;
}

void MainWindow::setGlobalStyle()
{
    setStyleSheet(R"(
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
    )");
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        close();
        return;
    }
    QMainWindow::keyPressEvent(event);
}

void MainWindow::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && event->position().y() <= m_topBar->height()) {
        m_dragging = true;
        m_mouseStartPos = event->globalPosition().toPoint();
        m_windowStartPos = frameGeometry().topLeft();
        event->accept();
        return;
    }
    QMainWindow::mousePressEvent(event);
}

void MainWindow::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragging = false;
    }
    QMainWindow::mouseReleaseEvent(event);
}

void MainWindow::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging && !isMaximized()) {
        const QPoint delta = event->globalPosition().toPoint() - m_mouseStartPos;
        move(m_windowStartPos + delta);
        event->accept();
        return;
    }
    QMainWindow::mouseMoveEvent(event);
}
