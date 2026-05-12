#ifndef PERSONINTROPAGE_H
#define PERSONINTROPAGE_H

//控件
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QFrame>

//算法
#include <QStringList>

class PersonIntroPage : public QWidget
{
    Q_OBJECT
public:
    explicit PersonIntroPage(QWidget *parent = nullptr);

    /*=======================布局=============================*/

private:
    QVBoxLayout* leftLayout;   // 左边总布局
    QVBoxLayout* rightLayout;  // 右边总布局
    QWidget* leftContainer;
    QWidget* rightContainer;

private:
    void InitUI();  //初始化UI

    /*===========================左右两部分============================*/

    void createLeftArea();  //创建左半区域
    void createRightArea(); //创建右半区域

    /*=========================主内容区域==============================*/

    void createTabSection();    //顶部标签栏
    void createStatusCard();    //状态卡片
    void createStatsSection();  //统计卡片
    void createInfoCards(); //创建三列卡片

    // 工具函数
    void createSingleStat(QHBoxLayout* parentLayout,const QString& icon, int val, const QString& text);
    void createInfoCard(QHBoxLayout* parentLayout,const QString& title, const QString& content);

    //样式表
    void SetPageStyle();


signals:
};

#endif // PERSONINTROPAGE_H
