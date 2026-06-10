#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QHash>
#include <QMainWindow>
#include <QPoint>

class QButtonGroup;
class QHBoxLayout;
class QLabel;
class QMouseEvent;
class QPushButton;
class QStackedWidget;
class QWidget;
class HomePage;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

private:
    void initUi();
    void createLeftSideBar();
    void createTopBar();
    void setGlobalStyle();
    void switchPage(const QString &name);
    QWidget *createPlaceholderPage(const QString &title, const QString &description);

private:
    QHBoxLayout *m_mainLayout = nullptr;
    QWidget *m_leftSideBar = nullptr;
    QWidget *m_topBar = nullptr;
    QStackedWidget *m_stackPage = nullptr;
    QLabel *m_greeting = nullptr;
    QButtonGroup *m_menuGroup = nullptr;
    HomePage *m_homePage = nullptr;
    QHash<QString, int> m_pageIndexes;

    bool m_dragging = false;
    QPoint m_mouseStartPos;
    QPoint m_windowStartPos;
};

#endif // MAINWINDOW_H
