#ifndef PERSONINTROAIINSIGHTPAGE_H
#define PERSONINTROAIINSIGHTPAGE_H

// “AI 深度解读”子页。
// 页面负责把个人说明书中已经授权的数据交给 AiEngine 汇总，
// 再根据设置决定使用本地规则解读或远程真实 AI 解读。
// 这里不直接读写表单控件内部状态，而是通过 AiContextSnapshot 传递整理后的上下文。

#include "ai/aiengine.h"

#include <QList>
#include <QWidget>

// 前置声明减少头文件依赖，让实现细节留在 .cpp 中。
class QCheckBox;
class QLabel;
class QNetworkAccessManager;
class QNetworkReply;
class QPushButton;
class QTimer;

class PersonIntroAiInsightPage final : public QWidget
{
    Q_OBJECT

public:
    /// 创建 AI 深度解读页，并在构造阶段初始化网络对象、超时控制和页面 UI。
    explicit PersonIntroAiInsightPage(QWidget *parent = nullptr);

private:
    /// 创建页头、数据来源选择区、报告区，并立即生成一次默认解读。
    void initUi();
    /// 创建顶部说明区，展示页面标题和当前生成状态。
    QWidget *createHero();
    /// 创建数据来源复选框和生成/保存按钮。
    QWidget *createSourcePanel();
    /// 创建主题、四类洞察卡片和继续观察问题区。
    QWidget *createInsightReport();
    /// 创建一张洞察卡片，并把卡片内标签保存到对应列表，便于后续刷新文本。
    QWidget *createInsightCard(const QString &title, const QStringList &items);
    /// 创建一个观察问题行，并保存标签指针，便于远程或本地结果覆盖默认问题。
    QWidget *createQuestionRow(const QString &text);
    /// 根据设置和勾选的数据来源重新生成解读。
    void refreshInsight();
    /// 使用授权上下文请求远程 AI；fallback 用于失败、超时或解析异常时回退。
    void startRemoteInsight(const AiContextSnapshot &context, const AiDeepInsight &fallback);
    /// 处理远程 AI 响应，解析 JSON 字段并刷新页面；失败时显示本地 fallback。
    void handleRemoteInsightFinished();
    /// 把当前解读写入成长记录，持久化键由 AiEngine 统一维护。
    void saveCurrentInsight();
    /// 将 AiDeepInsight 的结构化字段逐项显示到页面标签。
    void displayInsight(const AiDeepInsight &insight);
    /// 用字符串列表刷新一组 QLabel，多余标签隐藏，避免残留旧内容。
    void setLabelList(const QList<QLabel *> &labels, const QStringList &items);
    /// 把 AiContextSnapshot 转成远程模型可读的中文提示词。
    QString contextPrompt(const AiContextSnapshot &context) const;

    // 当前已展示或待保存的解读结果。
    AiDeepInsight m_currentInsight;
    // 远程请求失败时使用的本地规则解读备份。
    AiDeepInsight m_pendingFallback;
    // Qt 网络管理器负责发起 HTTPS 请求，生命周期跟随页面。
    QNetworkAccessManager *m_networkManager = nullptr;
    // 当前未完成的网络响应；非空表示正在生成中。
    QNetworkReply *m_activeReply = nullptr;
    // 请求超时定时器，避免远程 AI 长时间无响应卡住页面状态。
    QTimer *m_requestTimeout = nullptr;
    // 页头状态文案，用来提示数据范围、生成中、失败回退或保存成功。
    QLabel *m_statusLabel = nullptr;
    // 报告中的“当前阶段主题”正文标签。
    QLabel *m_stageTheme = nullptr;
    // 生成按钮需要在远程请求期间禁用并显示“生成中”。
    QPushButton *m_generateButton = nullptr;
    // 重新生成按钮同样需要在请求期间禁用，防止重复请求。
    QPushButton *m_refreshButton = nullptr;
    // 数据来源复选框，顺序对应总览、故事、价值观、健康状态。
    QList<QCheckBox *> m_sourceChecks;
    // 四类报告标签列表分别保存，便于 displayInsight 定向填充。
    QList<QLabel *> m_patternLabels;
    QList<QLabel *> m_conflictLabels;
    QList<QLabel *> m_needLabels;
    QList<QLabel *> m_actionLabels;
    // 继续观察问题标签列表。
    QList<QLabel *> m_questionLabels;
};

#endif // PERSONINTROAIINSIGHTPAGE_H
