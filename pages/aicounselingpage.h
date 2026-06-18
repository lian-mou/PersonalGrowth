#ifndef AICOUNSELINGPAGE_H
#define AICOUNSELINGPAGE_H

#include "ai/aiengine.h"

#include <QWidget>

class QButtonGroup;
class QLabel;
class QNetworkAccessManager;
class QNetworkReply;
class QPlainTextEdit;
class QPushButton;
class QTimer;
class QVBoxLayout;

class AiCounselingPage final : public QWidget
{
    Q_OBJECT

public:
    /// 构造页面并准备网络请求、超时计时器和基础 UI。
    explicit AiCounselingPage(QWidget *parent = nullptr);

private:
    /// 搭建页面主体结构：页头、状态选择、对话区、摘要区和输入区。
    void initUi();
    /// 应用页面自己的局部样式，再交给主题系统做统一映射。
    void setPageStyle();
    /// 创建说明性的页头区域，强调这是支持性陪伴而非诊断。
    QWidget *createHeader();
    /// 创建情绪/状态按钮组，作为本次辅导的上下文标签。
    QWidget *createStateSelector();
    /// 创建对话区，展示历史消息、加载态和 AI 回复内容。
    QWidget *createConversationPanel();
    /// 创建结构化摘要区，把情绪、需求和行动提炼出来。
    QWidget *createSummaryPanel();
    /// 创建输入区，收集用户本次要说的话并触发发送。
    QWidget *createComposer();
    /// 统一生成一条用户或 AI 消息气泡，减少重复布局代码。
    QWidget *createMessage(const QString &speaker, const QString &text, bool assistant);
    /// 创建摘要卡片中的单个信息块，并把动态标签地址传回调用者。
    QWidget *createSummaryBlock(const QString &title, QLabel **bodyLabel, const QString &body);
    /// 处理“发送”点击，决定走真实 AI 请求还是本地 fallback。
    void appendCounselingReply();
    /// 组装 DeepSeek 请求并发起网络调用，同时记录 fallback 内容。
    void startRemoteCounseling(
        const QString &text,
        const QString &state,
        const QString &mode,
        const AiCounselingResult &fallback);
    /// 统一收尾网络请求，把成功/失败结果交给 finishCounseling。
    void handleRemoteCounselingFinished();
    /// 完成一次辅导：写入消息、更新摘要、保存会话和状态文案。
    void finishCounseling(
        const QString &input,
        const AiCounselingResult &result,
        const QString &status);
    /// 根据隐私授权和设置范围，决定是否把个人说明书摘要放进请求。
    QString counselingContextForRequest() const;
    /// 读取按钮组中当前选中的文字，没有选中时返回兜底值。
    QString checkedButtonText(const QButtonGroup *group, const QString &fallback) const;

    // 状态选择与回复模式按钮组，分别描述“我现在什么状态”和“我想怎么被支持”。
    QButtonGroup *m_stateGroup = nullptr;
    QButtonGroup *m_modeGroup = nullptr;
    // 网络请求对象、当前活跃的回复和超时计时器，共同管理 loading、失败和超时。
    QNetworkAccessManager *m_networkManager = nullptr;
    QNetworkReply *m_activeReply = nullptr;
    QTimer *m_requestTimeout = nullptr;
    // 消息容器和输入区控件，用来驱动对话流和发送按钮状态。
    QVBoxLayout *m_messageLayout = nullptr;
    QPlainTextEdit *m_inputEdit = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLabel *m_emotionSummary = nullptr;
    QLabel *m_needSummary = nullptr;
    QLabel *m_actionSummary = nullptr;
    QPushButton *m_sendButton = nullptr;
    // 暂存本次请求的输入和本地 fallback，避免网络返回时丢失上下文。
    QString m_pendingInput;
    AiCounselingResult m_pendingFallback;
};

#endif // AICOUNSELINGPAGE_H
