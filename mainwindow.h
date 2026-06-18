#ifndef MAINWINDOW_H
#define MAINWINDOW_H

// 应用主窗口：负责无边框窗口交互、一级导航和页面容器管理。
// 业务页面只通过 pageRequested 信号请求跳转，避免页面之间直接依赖。

#include <QHash>
#include <QMainWindow>
#include <QPoint>

class QButtonGroup;
class QHBoxLayout;
class QFrame;
class QLabel;
class QKeyEvent;
class QMouseEvent;
class QPushButton;
class QResizeEvent;
class QStackedWidget;
class QWidget;
class HomePage;
class ReminderService;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    /// 创建主窗口并初始化导航栏、标题栏和业务页面栈。
    explicit MainWindow(QWidget *parent = nullptr);
    /// 释放由 Qt 父子对象树管理的窗口资源。
    ~MainWindow() override;

signals:
    void logoutRequested();

protected:
    /// 处理 Esc 等窗口级快捷键。
    void keyPressEvent(QKeyEvent *event) override;
    /// 记录标题栏拖动开始时的鼠标和窗口位置。
    void mousePressEvent(QMouseEvent *event) override;
    /// 结束窗口拖动状态。
    void mouseReleaseEvent(QMouseEvent *event) override;
    /// 根据鼠标位移移动无边框窗口。
    void mouseMoveEvent(QMouseEvent *event) override;
    /// 窗口尺寸变化时保持提醒浮层贴合内容区右上角。
    void resizeEvent(QResizeEvent *event) override;

private:
    /// 创建主布局、注册业务页面并连接页面导航信号。
    void initUi();
    /// 构建品牌区、一级菜单和最近访问区域。
    void createLeftSideBar();
    /// 构建问候语、搜索框和窗口控制按钮。
    void createTopBar();
    /// 应用主窗口、导航栏和占位页面的局部样式。
    void setGlobalStyle();
    /// 根据稳定页面键切换页面栈，并同步菜单选中状态。
    void switchPage(const QString &name);
    /// 为尚未开发的模块生成统一占位页面。
    QWidget *createPlaceholderPage(const QString &title, const QString &description);
    /// 显示到点提醒浮层，并提供停止声音和确认关闭入口。
    void showReminderAlert();
    /// 根据正式提醒的播放状态更新浮层文案与停止按钮。
    void updateReminderAlertPlayback(bool playing);
    /// 停止提醒声音并关闭提醒浮层。
    void dismissReminderAlert();
    /// 将提醒浮层定位在业务内容区右上方。
    void positionReminderAlert();

    // 主体布局、导航区域和页面容器。
    QHBoxLayout *m_mainLayout = nullptr;
    QWidget *m_leftSideBar = nullptr;
    QWidget *m_topBar = nullptr;
    QStackedWidget *m_stackPage = nullptr;
    QLabel *m_greeting = nullptr;
    QButtonGroup *m_menuGroup = nullptr;
    HomePage *m_homePage = nullptr;
    ReminderService *m_reminderService = nullptr;
    QFrame *m_reminderAlert = nullptr;
    QLabel *m_reminderAlertStatus = nullptr;
    QPushButton *m_stopReminderButton = nullptr;
    QString m_userDisplayName;

    // 页面键到页面栈索引的映射，是一级导航的稳定协议。
    QHash<QString, int> m_pageIndexes;

    // 无边框窗口拖动状态。
    bool m_dragging = false;
    QPoint m_mouseStartPos;
    QPoint m_windowStartPos;
};

#endif // MAINWINDOW_H
