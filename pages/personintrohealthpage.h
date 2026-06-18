#pragma once

// 健康状态页：记录四项健康评分、恢复行动、健康底线和个人恢复手册。
// 页面根据快照历史与手册填写情况向外提供完成状态。

#include <QList>
#include <QWidget>

class QCheckBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QSlider;
class QVBoxLayout;

class PersonIntroHealthPage final : public QWidget
{
    Q_OBJECT

public:
    /// 创建健康评分、摘要、恢复行动、底线、手册和历史节律区域。
    explicit PersonIntroHealthPage(QWidget *parent = nullptr);
    /// 判断是否已有健康快照且至少填写两项恢复手册。
    bool hasContent() const;

signals:
    /// 快照或手册保存后通知容器重新计算总体完成度。
    void completionChanged();

private:
    /// 创建页面全部控件并加载本地健康数据。
    QWidget *createContent();
    /// 将当前评分、底线和恢复行动保存为带时间戳的 JSON 快照。
    void saveHealthSnapshot();
    /// 按固定存储键保存三项个人恢复手册内容。
    void saveHealthManual();
    /// 根据四项评分平均值更新分数、状态等级和行动建议。
    void updateHealthSummary();
    /// 根据历史快照重建最近健康节律列表。
    void rebuildHealthRhythm();

    // 健康摘要动态文案。
    QLabel *m_healthScore = nullptr;
    QLabel *m_healthState = nullptr;
    QLabel *m_healthGuidance = nullptr;
    QLabel *m_healthStatus = nullptr;

    // 历史节律展示区域。
    QLabel *m_healthRhythmMeta = nullptr;
    QVBoxLayout *m_healthRhythmLayout = nullptr;

    // 四项健康指标及其数值标签。
    QList<QSlider *> m_healthSliders;
    QList<QLabel *> m_healthSliderValues;

    // 最多选择两项的恢复行动和四项健康底线。
    QList<QPushButton *> m_healthRecoveryButtons;
    QList<QCheckBox *> m_healthBaselineChecks;

    // 个人恢复手册的三个文本字段。
    QList<QPlainTextEdit *> m_healthManualEdits;
};
