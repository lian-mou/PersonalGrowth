#include "mainwindow.h"
#include "homepage.h"
#include "personintropage.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    //设置窗格大小隐藏菜单栏
    this->setWindowFlags(Qt::FramelessWindowHint);
    this->setFixedSize(1080,700);
    QWidget* centralWidget = new QWidget(this);
    this->setCentralWidget(centralWidget);

    InitAllUI();
    SetGlobalStyle();
}

MainWindow::~MainWindow() = default;

void MainWindow::switchPage(const QString &name)
{
    if(name == "成长主页"){
        stackPage->setCurrentIndex(0);
        greet->setText("你好，用户名\n今天也在一点点长成更好的自己");
    }
    else if(name == "个人说明书"){
        stackPage->setCurrentIndex(1);
        greet->setText("个人说明书\n更好地理解自己，成为自己人生的主理人");
    }
}

/*========================初始化UI===================*/

void MainWindow::InitAllUI()
{
    mainHLayout = new QHBoxLayout(this->centralWidget());
    mainHLayout->setContentsMargins(0,0,0,0);   //设置无边框
    mainHLayout->setSpacing(0); //控件之间无间距

    /*
        位置划分：
            1.左侧栏：宽180，占最左边
            2.中间内容：剩余宽度自适应
            3.右侧栏：宽280，占最右边
    */

    CreateLeftSideBar();
    // 右侧区域：顶部固定 + 下方页面切换
    QWidget* rightArea = new QWidget;
    QVBoxLayout* rightLayout = new QVBoxLayout(rightArea);
    rightLayout->setContentsMargins(0,0,0,0);
    rightLayout->setSpacing(0);

    // 顶部固定
    CreateTopBar();

    // 堆叠页面（中间+右侧全部在这里切换）
    stackPage = new QStackedWidget;
    stackPage->addWidget(new HomePage); // 主页
    stackPage->addWidget(new PersonIntroPage);  //个人说明页

    rightLayout->addWidget(TopBarWidget);
    rightLayout->addWidget(stackPage, 1);

    mainHLayout->addWidget(LeftSideBarWidget);
    mainHLayout->addWidget(rightArea, 1);
}

/*=========================左侧侧边栏：宽：180 高：700=========================*/

void MainWindow::CreateLeftSideBar()
{
    LeftSideBarWidget = new QWidget;
    LeftSideBarWidget->setFixedWidth(180);
    LeftSideBarWidget->setObjectName("LeftSideBar");

    //左侧内部垂直布局
    QVBoxLayout* leftVLayout = new QVBoxLayout(LeftSideBarWidget);
    leftVLayout->setContentsMargins(15,30,15,20);
    leftVLayout->setSpacing(15);

    // 左上角标题标签 【位置：左侧顶部】
    QLabel* titleLab = new QLabel("序往");
    titleLab->setObjectName("Title_Lab");
    leftVLayout->addWidget(titleLab,0,Qt::AlignCenter);

    // 左侧导航栏按钮组 【位置：标题下方 垂直排列】
    QStringList menuList = {
                            "成长主页","个人说明书","成长知识库",
                            "场景工具箱","每日行动卡","成长记录","设置"
                        };

    for (const QString &txt : menuList) {
        QPushButton *menuBtn = new QPushButton(txt);
        menuBtn->setObjectName("Menu_Btn");
        leftVLayout->addWidget(menuBtn);

        connect(menuBtn, &QPushButton::clicked, this, [=]() {
            switchPage(txt);
        });
    }

    leftVLayout->addStretch(1);

    //左侧小卡片 【位置：导航栏下方 靠近底部】
    QWidget* recentCard = CreateCardWidget();
    recentCard->setObjectName("RencentCard");
    QVBoxLayout* recentLayout = new QVBoxLayout(recentCard);
    recentLayout->setSpacing(16);

    QLabel* recentTitle = new QLabel("最近记录");
    recentTitle->setObjectName("Card_Title");
    recentLayout->addWidget(recentTitle);

    QStringList records = {
        "情绪复盘：焦虑应对\n今天 21:30",
        "写下长期规划想法\n今天 12:10",
        "阅读笔记：《被讨厌的勇气》\n昨天 22:45"
    };

    for(const QString& s : records){
        QLabel* lab = new QLabel(s);
        lab->setWordWrap(true);
        recentLayout->addWidget(lab);
    }

    QPushButton* selectBtn = new QPushButton("查看全部记录");
    selectBtn->setObjectName("Select_Btn");
    recentLayout->addStretch(1);
    recentLayout->addWidget(selectBtn);

    leftVLayout->addWidget(recentCard);
}


/*==========================顶部窗口============================*/

void MainWindow::CreateTopBar()
{
    TopBarWidget = new QWidget;
    TopBarWidget->setFixedHeight(80);
    TopBarWidget->setObjectName("TopBar");

    QHBoxLayout* topLayout = new QHBoxLayout(TopBarWidget);
    topLayout->setContentsMargins(24,0,24,0);
    topLayout->setSpacing(16);

    //问候语
    greet = new QLabel("你好，用户名\n今天也在一点点长成更好的自己");
    greet->setObjectName("TopGreet");
    topLayout->addWidget(greet);
    topLayout->addStretch(1);

    //搜索框
    QLineEdit* searchEdit = new QLineEdit;
    searchEdit->setPlaceholderText("搜索知识库、工具、任务...");
    searchEdit->setFixedWidth(240);
    searchEdit->setFixedHeight(36);
    searchEdit->setObjectName("SearchEdit");

    QPushButton* bellBtn = new QPushButton("🔔");
    QPushButton* settingBtn = new QPushButton("⚙");
    QPushButton* closeBtn = new QPushButton("×");
    bellBtn->setFixedSize(46,36);
    settingBtn->setFixedSize(46,36);
    closeBtn->setFixedSize(46,36);
    bellBtn->setObjectName("IconBtn");
    settingBtn->setObjectName("IconBtn");
    closeBtn->setObjectName("IconBtn");

    connect(closeBtn,&QPushButton::clicked,this,&MainWindow::close);

    topLayout->addWidget(searchEdit);
    topLayout->addWidget(bellBtn);
    topLayout->addWidget(settingBtn);
    topLayout->addWidget(closeBtn);

}

/*==================通用：通用容器创建===============*/

QWidget *MainWindow::CreateCardWidget()
{
    QWidget* card =new QWidget;
    card->setObjectName("CardWidget");
    return card;
}

void MainWindow::SetGlobalStyle()
{
    this->setStyleSheet(R"(

        /* 全局背景 */
        QMainWindow { background-color: #F7F8FA; }

        /* 左侧边栏 */
        #LeftSideBar {
            background-color: #FFFFFF;
            border-right: 1px solid #EAEAEA;
        }

        /* 标题 */
        #Title_Lab {
            font-size: 22px;
            font-weight: bold;
            color: #2D3748;
        }

        /* 菜单按钮 */
        #Menu_Btn {
            border: none;
            text-align: left;
            padding: 10px 12px;
            font-size: 14px;
            color: #4A5568;
            border-radius: 6px;
        }
        #Menu_Btn:hover {
            background-color: #F0F4F8;
        }
        #Menu_Btn:checked {
            background-color: #E2F3EB;
            color: #2E5946;
            font-weight: bold;
        }

        /* 卡片通用样式 */
        #Card {
            background-color: #FFFFFF;
            border-radius: 12px;
        }

        /* 最近记录卡片 */
        #RecentCard {
            margin-top: 10px;
            padding: 4px;
        }

        /* 卡片标题 */
        #Card_Title {
            font-size: 15px;
            font-weight: bold;
            color: #2D3748;
        }

        /* 问候语 */
        #Greet_Lab {
            font-size: 18px;
            font-weight: bold;
            color: #2D3748;
        }

        /* 图片占位 */
        #Image_Place {
            background-color: #F0F4F8;
            border-radius: 8px;
        }

        /* 雷达图占位 */
        #Radar_Place {
            background-color: #F0F4F8;
            border-radius: 60px;
        }

        /* 环形进度 */
        #Circle_Progress {
            font-size: 18px;
            font-weight: bold;
            color: #2E5946;
            border: 3px solid #2E5946;
            border-radius: 40px;
            background-color: transparent;
        }

        /* 按钮通用 */
        QPushButton {
            padding: 8px 14px;
            border-radius: 6px;
            font-size: 14px;
        }

        QPushButton[text="查看个人说明书"] {
            background-color: #2E5946;
            color: white;
            border: none;
        }

        QPushButton[text="继续今日任务"] {
            background-color: #F0F4F8;
            color: #2D3748;
            border: none;
        }

        /* 进度条 */
        QProgressBar {
            background-color: #F0F4F8;
            border-radius: 4px;
        }
        QProgressBar::chunk {
            background-color: #2E5946;
            border-radius: 4px;
        }

        /* 列表 */
        QListWidget {
            border: none;
            outline: none;
            font-size:13px;
        }

        /* 文字通用 */
        QLabel {
            font-size:12px;
            color:#4A5568;
        }

    )");
}


void MainWindow::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Escape:
        this->close();
    }
}



void MainWindow::mousePressEvent(QMouseEvent *event)
{
    if(event->button() == Qt::LeftButton){
        m_bDrag = true;
        m_mouseStartPos = event->globalPosition().toPoint();
        m_windowTopLeftPos = this->frameGeometry().topLeft();
    }
}



void MainWindow::mouseReleaseEvent(QMouseEvent *event)
{
    if(event->button() == Qt::LeftButton){
        m_bDrag = false;
    }
}



void MainWindow::mouseMoveEvent(QMouseEvent *event)
{
    if(m_bDrag){
        QPoint currentMousePos = event->globalPosition().toPoint();
        QPoint newWindowPos = m_windowTopLeftPos + (currentMousePos - m_mouseStartPos);
        this->move(newWindowPos);
    }
}

