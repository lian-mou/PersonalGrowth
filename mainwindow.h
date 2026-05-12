#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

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
#include <QStackedWidget>

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

//控件
private:
    /*================布局==================*/

    QHBoxLayout* mainHLayout;   //主布局
    QWidget* LeftSideBarWidget; //左侧窗口
    QWidget* TopBarWidget;  //顶部窗口

    //堆叠窗口
    QStackedWidget* stackPage;

    //全局控件
    QLabel* greet;




private:
    void switchPage(const QString& name);

    /*===================搭建UI================*/

    void InitAllUI();   //初始化UI
    void CreateLeftSideBar();   //创建左侧所有控件
    // void CreateCenterRightArea();   //创建右侧（顶部+中间+最右侧）所有控件

    void CreateTopBar();    //创建顶部所有控件
    QWidget* CreateCardWidget();    //通用卡片创建
    void SetGlobalStyle();  //全局QSS样式



//事件函数
protected:
    void keyPressEvent(QKeyEvent* event)override;
    void mousePressEvent(QMouseEvent* event)override;
    void mouseReleaseEvent(QMouseEvent* event)override;
    void mouseMoveEvent(QMouseEvent* event)override;


private:
    bool m_bDrag;
    QPoint m_mouseStartPos;
    QPoint m_windowTopLeftPos;

};
#endif // MAINWINDOW_H
