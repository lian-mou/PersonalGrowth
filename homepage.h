#ifndef HOMEPAGE_H
#define HOMEPAGE_H

// 首页仪表盘：聚合阶段目标、能力画像、成长证据和今日行动。
// 首页只展示摘要数据，并通过信号把深层页面导航交给主窗口。

#include <QVector>
#include <QWidget>

class QLabel;
class QCheckBox;
class QPlainTextEdit;
class QProgressBar;
class Radar;

class HomePage : public QWidget
{
    Q_OBJECT

public:
    /// 创建首页并完成所有摘要卡片和交互信号的装配。
    explicit HomePage(QWidget *parent = nullptr);

signals:
    /// 请求主窗口切换到 pageName 对应的一级业务页面。
    void pageRequested(const QString &pageName);

private:
    /// 构建滚动区域以及主列、侧栏的整体布局。
    void initUi();
    /// 应用首页卡片、按钮和进度组件的局部样式。
    void setHomeStyle();
    /// 创建当前成长阶段卡片，并提供深层页面入口。
    QWidget *createStageSection();
    /// 创建包含雷达图和能力说明的能力画像卡片。
    QWidget *createAbilityCard();
    /// 创建多维生活状态进度卡片。
    QWidget *createLifeProgressCard();
    /// 创建近期成长证据摘要条。
    QWidget *createEvidenceStrip();
    /// 创建今日任务列表、完成度和鼓励文案。
    QWidget *createActionCard();
    /// 创建可本地保存的快速记录卡片。
    QWidget *createQuickNoteCard();
    /// 创建一行可勾选任务，并把复选框加入统一进度统计。
    QWidget *createTaskRow(const QString &title, const QString &meta, bool checked);
    /// 创建首页紧凑模式雷达图并注入能力数据。
    Radar *createRadar();
    /// 根据已勾选任务数量更新进度条、百分比和完成徽标。
    void updateActionProgress();
    /// 校验并使用 QSettings 保存快速记录。
    void saveQuickNote();

    // 今日行动状态，共同驱动进度显示。
    QVector<QCheckBox *> m_actionChecks;
    QProgressBar *m_todayProgressBar = nullptr;
    QLabel *m_todayProgressText = nullptr;
    QLabel *m_completionBadge = nullptr;

    // 快速记录和能力画像的动态展示控件。
    QPlainTextEdit *m_quickNoteEdit = nullptr;
    QLabel *m_noteStatus = nullptr;
    QLabel *m_abilityInsight = nullptr;
};

#endif // HOMEPAGE_H
