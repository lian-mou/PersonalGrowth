#ifndef HOMEPAGE_H
#define HOMEPAGE_H

#include <QWidget>

//控件
#include <QListWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLineEdit>
#include <QLabel>
#include <QProgressBar>

//事件
#include <QKeyEvent>
#include <QMouseEvent>

//算法
#include <QStringList>

class HomePage : public QWidget
{
    Q_OBJECT
public:
    explicit HomePage(QWidget *parent = nullptr);

private:
    QWidget* CenterContent;
    QWidget* RightSideBarWidget;

private:
    /*===================搭建UI================*/

    void InitUI();   //初始化UI

    void CreateCenterContent(); //创建中间所有控件
    void CreateRightSideBar();  //创建右侧所有控件
    QWidget* CreateCardWidget();    //通用卡片创建


signals:
};

#endif // HOMEPAGE_H
