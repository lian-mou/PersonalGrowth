#include "personintropage.h"

PersonIntroPage::PersonIntroPage(QWidget *parent)
    : QWidget{parent}
{
    InitUI();
    SetPageStyle();
}

void PersonIntroPage::InitUI()
{
    QHBoxLayout* mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(24,0,24,24);
    mainLayout->setSpacing(12);

    createLeftArea();
    createRightArea();

    mainLayout->addWidget(leftContainer, 1);
    mainLayout->addWidget(rightContainer);
}

void PersonIntroPage::createLeftArea()
{
    leftContainer = new QWidget;
    leftLayout = new QVBoxLayout(leftContainer);
    leftLayout->setSpacing(0);
    leftLayout->setContentsMargins(0, 0, 0, 0);

    createTabSection();
    createStatusCard();
    createStatsSection();
    createInfoCards();
}

void PersonIntroPage::createRightArea()
{
    rightContainer = new QWidget;
    rightContainer->setFixedWidth(260);
    rightLayout = new QVBoxLayout(rightContainer);
    rightLayout->setSpacing(12);

    //AI卡片
    QWidget* aiCard = new QWidget;
    aiCard->setFixedHeight(240);
    QVBoxLayout* aiVLayout = new QVBoxLayout(aiCard);

    QWidget* aiTitleWidget = new QWidget;
    QHBoxLayout* aiHLayout = new QHBoxLayout(aiTitleWidget);
    aiHLayout->addWidget(new QLabel("AI深度解读"),1);
    aiHLayout->addWidget(new QPushButton("查看全部 →"));
    aiVLayout->addWidget(aiTitleWidget);

    QLabel* content = new QLabel("你具有敏锐的洞察力与成长意愿，正在走向更稳定自由的状态。");
    content->setWordWrap(true);
    aiVLayout->addWidget(content);
    aiVLayout->addWidget(new QPushButton("查看完整解读"));

    rightLayout->addWidget(aiCard);

    //知识路径卡片
    QWidget* pathCard = new QWidget;
    pathCard->setObjectName("card");
    QVBoxLayout* pathVLayout = new QVBoxLayout(pathCard);
    pathVLayout->setAlignment(Qt::AlignTop);

    QWidget* pathTitleWidget = new QWidget;
    QHBoxLayout* pathHLayout = new QHBoxLayout(pathTitleWidget);
    pathHLayout->addWidget(new QLabel("适合你的知识路径"),1);
    pathHLayout->addWidget(new QPushButton("查看全部 →"));

    pathVLayout->addWidget(pathTitleWidget);
    pathVLayout->addWidget(new QPushButton("进入知识库探索"));

    rightLayout->addWidget(pathCard);
}

/*=========================标签栏============================*/

void PersonIntroPage::createTabSection()
{
    QWidget* tabCard = new QWidget;
    tabCard->setFixedHeight(60);
    QHBoxLayout* tabHLayout = new QHBoxLayout(tabCard);
    tabHLayout->setSpacing(0);

    QStringList tabs = {"八字命理","人生事迹","价值观提取","健康状态"};
    for(const QString& tab : tabs){
        QPushButton* tabBtn = new QPushButton(tab);
        tabHLayout->addWidget(tabBtn);
    }
    leftLayout->addWidget(tabCard);
}

/*=================================状态栏=======================*/

void PersonIntroPage::createStatusCard()
{
    QWidget* statusCard = new QWidget;
    statusCard->setObjectName("card");
    statusCard->setFixedHeight(160);
    QHBoxLayout* statusHLayout = new QHBoxLayout(statusCard);
    statusHLayout->setSpacing(16);

    QVBoxLayout* statusVLayout = new QVBoxLayout;
    QLabel* title = new QLabel("当前人生状态总览");
    title->setObjectName("cardTitle");

    QLabel* desc = new QLabel("你正处于自我重建与成长跃迁的关键阶段。内在力量逐渐清晰，外在环境正在重整步伐。");
    desc->setWordWrap(true);
    QPushButton* interpretationBtn = new QPushButton("查看详细解读");
    interpretationBtn->setObjectName("primaryBtn");

    statusVLayout->addWidget(title);
    statusVLayout->addWidget(desc);
    statusVLayout->addWidget(interpretationBtn);

    QLabel* img = new QLabel;
    img->setFixedSize(320,120);
    img->setObjectName("imageBg");

    statusHLayout->addLayout(statusVLayout,1);
    statusHLayout->addWidget(img);
    leftLayout->addWidget(statusCard);
}

/*===============================统计数据===============================*/

void PersonIntroPage::createStatsSection()
{
    QWidget* container = new QWidget;
    container->setFixedHeight(90);
    QHBoxLayout* sectionLayout = new QHBoxLayout(container);
    sectionLayout->setSpacing(0);

    createSingleStat(sectionLayout,"❤️",72,"生命能量");
    createSingleStat(sectionLayout,"🍃",46,"情绪稳定度");
    createSingleStat(sectionLayout,"📊",58,"思维灵活度");
    createSingleStat(sectionLayout,"👥",63,"人际与支持");
    createSingleStat(sectionLayout,"🛡️",63,"健康状态");

    leftLayout->addWidget(container);

}

/*==============================三列信息卡片===============================*/

void PersonIntroPage::createInfoCards()
{
    QWidget* infoCards = new QWidget;
    QHBoxLayout* infoHLayout = new QHBoxLayout(infoCards);
    infoHLayout->setSpacing(12);

    createInfoCard(infoHLayout,"优势与天赋","理性思维强，擅长结构化分析\n共情力佳，学习能力强\n有责任感，做事可靠");
    createInfoCard(infoHLayout,"成长中的挑战","容易过度思考，内耗大\n对自己要求高\n边界感薄弱");
    createInfoCard(infoHLayout,"成长方向建议","建立情绪调节机制\n练习稳定输出\n学会设立边界");

    leftLayout->addWidget(infoCards);
}

/*==============================创建统计卡片===============================*/

void PersonIntroPage::createSingleStat(QHBoxLayout* parentLayout,const QString &icon, int val, const QString &text)
{
    QWidget* singleStatCard = new QWidget;
    singleStatCard->setObjectName("statCard");
    QVBoxLayout* singleStatLayout = new QVBoxLayout(singleStatCard);
    singleStatLayout->setAlignment(Qt::AlignCenter);

    singleStatLayout->addWidget(new QLabel(icon));
    singleStatLayout->addWidget(new QLabel(QString::number(val)));
    singleStatLayout->addWidget(new QLabel(text));

    parentLayout->addWidget(singleStatCard);
}

/*============================创建介绍小卡片==================================*/

void PersonIntroPage::createInfoCard(QHBoxLayout* parentLayout,const QString &title, const QString &content)
{
    QWidget* card = new QWidget;
    card->setObjectName("card");
    QVBoxLayout* cardVLayout = new QVBoxLayout(card);
    cardVLayout->setAlignment(Qt::AlignTop);

    QLabel* t = new QLabel(title);
    t->setObjectName("cardTitle");
    QLabel* c = new QLabel(content);
    c->setWordWrap(true);

    cardVLayout->addWidget(t);
    cardVLayout->addWidget(c);

    parentLayout->addWidget(card);
}
/*===========================样式表===========================*/

void PersonIntroPage::SetPageStyle()
{
    this->setStyleSheet(R"(
        PersonIntroPage{
            background-color: #F8F7F3;
        }
        #pageTitle{
            font-size:26px;
            font-weight:bold;
            color:#2D3748;
        }
        #subTitle{
            font-size:14px;
            color:#666;
        }
        #card{
            background:#fff;
            border-radius:12px;
            padding:20px;
        }
        #cardTitle{
            font-size:16px;
            font-weight:bold;
            color:#2D3748;
        }
        #tabActive{
            background:#4A7C63;
            color:white; border:none;
            padding:10px 24px;
        }
        #tabNormal{
            background:transparent;
            color:#444; border:none;
            padding:10px 24px;
        }
        #imageBg{
            background:#F0F4F8;
            border-radius:8px;
        }
        #statCard{
            background:#fff;
            border:1px solid #eee;
            padding:12px;
        }
        #primaryBtn{
            background:#4A7C63;
            color:white;
            border:none;
            border-radius:6px;
            padding:8px 16px;
        }
    )");
}

