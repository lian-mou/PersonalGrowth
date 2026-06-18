#pragma once

// “个人说明书”聚合容器。
// 本类只负责页头、页签、页面装配和跨页面完成度协调；
// 故事、价值观、健康等业务状态分别归属独立页面类。

#include <QWidget>

class QLabel;
class QPushButton;
class QStackedWidget;
class QButtonGroup;
class PersonIntroAiInsightPage;
class PersonIntroHealthPage;
class PersonIntroOverviewPage;
class PersonIntroStoryPage;
class PersonIntroValuesPage;

class PersonIntroPage final : public QWidget
{
    Q_OBJECT

public:
    /// 创建聚合页，装配四个专题页面并初始化完成度。
    explicit PersonIntroPage(QWidget *parent = nullptr);

signals:
    /// 请求外层主窗口跳转到指定一级页面。
    void pageRequested(const QString &pageName);

private:
    /// 创建滚动画布、页头、页签和子页面栈，并连接跨页信号。
    void initUi();
    /// 应用个人说明书模块的集中 QSS 样式。
    void setPageStyle();
    /// 创建显示完成度、更新时间和编辑入口的公共页头。
    QWidget *createPageHeader();
    /// 创建与四个子页面一一对应的页签导航。
    QWidget *createTabBar();
    /// 校验索引并切换页面，同时同步页签选中状态。
    void switchTab(int index);
    /// 汇总总览字段和三个专题达标状态，计算整体完成百分比。
    void updateCompletion();
    /// 将总览页编辑状态同步到公共页头。
    void updateProfileStatus(bool editing);
    /// 在资料保存后更新时间、提示文案和完成度。
    void handleProfileSaved();

    // 导航控件。
    QButtonGroup *m_tabGroup = nullptr;
    QStackedWidget *m_contentStack = nullptr;

    // 四个独立业务页面；跨页协作只使用查询接口和 Qt 信号。
    PersonIntroOverviewPage *m_overviewPage = nullptr;
    PersonIntroStoryPage *m_storyPage = nullptr;
    PersonIntroValuesPage *m_valuesPage = nullptr;
    PersonIntroHealthPage *m_healthPage = nullptr;
    PersonIntroAiInsightPage *m_aiInsightPage = nullptr;

    // 公共页头中的动态状态控件。
    QLabel *m_headerCompletion = nullptr;
    QLabel *m_headerUpdated = nullptr;
    QLabel *m_saveStatus = nullptr;
    QPushButton *m_headerEditButton = nullptr;
};
