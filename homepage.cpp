#include "homepage.h"

HomePage::HomePage(QWidget *parent)
    : QWidget{parent}
{
    InitUI();
}

void HomePage::InitUI()
{
    QHBoxLayout* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0,0,0,0);
    layout->setSpacing(0);

    CreateCenterContent();
    CreateRightSideBar();

    layout->addWidget(CenterContent, 1);
    layout->addWidget(RightSideBarWidget);
}

/*===========================主题内容=====================================*/

void HomePage::CreateCenterContent()
{
    CenterContent = new QWidget;
    QVBoxLayout* mainLayout = new QVBoxLayout(CenterContent);
    mainLayout->setContentsMargins(24,24,24,24);
    mainLayout->setSpacing(18);


    //人生阶段卡片
    QWidget* stageCard = CreateCardWidget();
    QHBoxLayout* stageLayout = new QHBoxLayout(stageCard);
    stageLayout->setContentsMargins(20,20,20,20);

    QVBoxLayout* textLayout = new QVBoxLayout;
    QLabel* stageTitle = new QLabel("当前人生阶段：主体性重建期");
    stageTitle->setObjectName("Card_Title");
    QLabel* desc = new QLabel("你正在重新把人生的方向盘握回自己手中。这个阶段的关键词是：觉察、选择、行动、边界。");
    desc->setWordWrap(true);

    textLayout->addWidget(stageTitle);
    textLayout->addWidget(desc);

    QHBoxLayout* btnLayout = new QHBoxLayout;
    QPushButton* viewSelfBtn = new QPushButton("查看个人说明书");
    QPushButton* continueTaskBtn = new QPushButton("继续今日任务");
    btnLayout->addWidget(viewSelfBtn);
    btnLayout->addWidget(continueTaskBtn);

    textLayout->addLayout(btnLayout);
    stageLayout->addLayout(textLayout,1);

    QLabel* imagePlace = new QLabel;
    imagePlace->setFixedSize(300,160);
    imagePlace->setObjectName("Image_Place");
    stageLayout->addWidget(imagePlace);

    mainLayout->addWidget(stageCard);

    // 三列小卡片
    QHBoxLayout* threeLayout = new QHBoxLayout;
    threeLayout->setSpacing(16);

    //  1.能力卡片
    QWidget* abilityCard = new QWidget;
    QVBoxLayout* aLayout = new QVBoxLayout(abilityCard);
    aLayout->setContentsMargins(16,16,16,16);

    QHBoxLayout* aHLayout = new QHBoxLayout;

    aHLayout->addWidget(new QLabel("当前能力画像"));
    QPushButton* explainBtn = new QPushButton("说明");
    aHLayout->addWidget(explainBtn,1);
    aLayout->addLayout(aHLayout);

    QLabel* radar = new QLabel;
    radar->setFixedSize(120,120);
    radar->setObjectName("Radar_Palce");
    aLayout->addWidget(radar,0,Qt::AlignCenter);
    threeLayout->addWidget(abilityCard);

    //  2.任务卡片
    QWidget* taskCard = new QWidget;
    QVBoxLayout* tLayout = new QVBoxLayout(taskCard);
    tLayout->setContentsMargins(16,16,16,16);

    tLayout->addWidget(new QLabel("主线问题"));
    tLayout->addWidget(new QLabel("影响你的3个方向：边界感薄弱 情绪行动力不足 情绪内耗"));
    tLayout->setSpacing(10);
    tLayout->addWidget(new QLabel("今日任务 2/3 已完成"));

    QListWidget* list = new QListWidget;
    list->addItems({"✅ 完成一次睡前练习","○ 学习《边界感入门》8分钟","○ 写下1条情绪复盘记录"});
    list->setWordWrap(true);
    tLayout->addWidget(list);
    tLayout->addWidget(new QPushButton("查看全部任务 →"));
    threeLayout->addWidget(taskCard);

    //  3.进度卡片
    QWidget* progressCard = new QWidget;
    QVBoxLayout* pLayout = new QVBoxLayout(progressCard);
    pLayout->setContentsMargins(16,16,16,16);
    pLayout->setAlignment(Qt::AlignTop);
    pLayout->setSpacing(16);

    pLayout->addWidget(new QLabel("学习进度"));

    QStringList listData = {"健康 68","事业 72","财务 48","关系 61","成长 75","兴趣 53"};
    for(const QString& s : listData){
        QString name = s.section(" ",0,0);
        int val = s.section(" ",1,1).toInt();
        QHBoxLayout* row = new QHBoxLayout;
        row->addWidget(new QLabel(name));
        QProgressBar* bar = new QProgressBar;
        bar->setRange(0,100);
        bar->setValue(val);
        bar->setTextVisible(false);
        bar->setFixedHeight(8);
        row->addWidget(bar,1);
        pLayout->addLayout(row);
    }
    pLayout->addWidget(new QPushButton("查看学习报告 →"));
    threeLayout->addWidget(progressCard);

    mainLayout->addLayout(threeLayout);

}

/*==========================主题内容右侧==================================*/

void HomePage::CreateRightSideBar()
{
    RightSideBarWidget = new QWidget;
    RightSideBarWidget->setFixedWidth(260);
    QVBoxLayout* rightLayout = new QVBoxLayout(RightSideBarWidget);
    rightLayout->setContentsMargins(16,24,16,24);
    rightLayout->setSpacing(16);

    //行动卡
    QWidget* actionCard = CreateCardWidget();
    QVBoxLayout* acLayout = new QVBoxLayout(actionCard);
    acLayout->setContentsMargins(16,16,16,16);

    QHBoxLayout* todayRow = new QHBoxLayout;
    todayRow->addWidget(new QLabel("今日行动卡"));
    QPushButton* recordBtn = new QPushButton("查看全部");
    recordBtn->setObjectName("Record_Btn");
    todayRow->addStretch(1);
    todayRow->addWidget(recordBtn);
    acLayout->addLayout(todayRow);

    QHBoxLayout* circleHLayout = new QHBoxLayout;
    QLabel* circle = new QLabel("67%");
    circle->setAlignment(Qt::AlignCenter);
    circle->setFixedSize(80,80);
    circle->setObjectName("Circle_Progress");
    circleHLayout->addWidget(circle);

    circleHLayout->addSpacing(28);

    QLabel* missionLab = new QLabel("今日使命\n为自己而活，守住边界，小步前进");
    missionLab->setWordWrap(true);
    circleHLayout->addWidget(missionLab);
    // circleHLayout->addWidget();
    acLayout->addLayout(circleHLayout);

    QHBoxLayout* row = new QHBoxLayout;
    row->addWidget(new QLabel("今日进度"));
    QProgressBar* bar = new QProgressBar;
    bar->setRange(0,3);
    bar->setValue(2);
    bar->setFixedHeight(8);
    row->addWidget(bar,1);
    acLayout->addLayout(row);

    acLayout->addWidget(new QPushButton("打开今日行动卡"));
    rightLayout->addWidget(actionCard,0);

    //随笔
    QWidget* noteCard = CreateCardWidget();
    QVBoxLayout* nLayout = new QVBoxLayout(noteCard);
    nLayout->setContentsMargins(16,16,16,16);
    nLayout->setAlignment(Qt::AlignTop);
    nLayout->setSpacing(16);

    nLayout->addWidget(new QLabel("今日随笔"));
    QLabel* courageLab = new QLabel("你无法在“拒绝”这件事上有进步，继续练习会让你更轻松。");
    courageLab->setWordWrap(true);

    nLayout->addWidget(courageLab);
    nLayout->addWidget(new QPushButton("记录此刻的想法 →"));

    rightLayout->addWidget(noteCard,1);
}

QWidget *HomePage::CreateCardWidget()
{
    QWidget* card =new QWidget;
    card->setObjectName("CardWidget");
    return card;
}

