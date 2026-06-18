#include "aicounselingpage.h"

#include "ai/aiengine.h"
#include "settings/settingsstore.h"
#include "ui/metrics.h"
#include "ui/theme.h"

#include <QButtonGroup>
#include <QFrame>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QNetworkRequest>

namespace {

/// 统一创建文本标签，确保 AI 页面内的说明文字都会自动换行。
QLabel *aiLabel(const QString &text, const char *objectName)
{
    auto *label = new QLabel(text);
    label->setObjectName(objectName);
    label->setWordWrap(true);
    return label;
}

/// 统一创建按钮，保持光标和对象名一致，便于样式与测试定位。
QPushButton *aiButton(const QString &text, const char *objectName)
{
    auto *button = new QPushButton(text);
    button->setObjectName(objectName);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

/// 统一创建卡片容器，方便后续给不同区域套同样的页面级视觉。
QFrame *aiCard(const char *objectName)
{
    auto *card = new QFrame;
    card->setObjectName(objectName);
    return card;
}

}

AiCounselingPage::AiCounselingPage(QWidget *parent)
    : QWidget(parent)
{
    // 网络管理器负责真实 AI 请求；计时器负责把长时间无响应转成可见超时。
    m_networkManager = new QNetworkAccessManager(this);
    m_requestTimeout = new QTimer(this);
    m_requestTimeout->setSingleShot(true);
    // 超时时间到了就中断当前请求，后续统一走本地 fallback 收尾。
    connect(m_requestTimeout, &QTimer::timeout, this, [this]() {
        if (m_activeReply != nullptr) {
            m_activeReply->abort();
        }
    });
    initUi();
    setPageStyle();
}

void AiCounselingPage::initUi()
{
    setObjectName(QStringLiteral("AiCounselingPage"));

    // 顶层使用纵向滚动容器，避免辅导内容在小窗口里被截断。
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    auto *scrollArea = new QScrollArea;
    scrollArea->setObjectName(QStringLiteral("AiCounselingScrollArea"));
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto *canvas = new QWidget;
    canvas->setObjectName(QStringLiteral("AiCounselingCanvas"));
    auto *layout = new QVBoxLayout(canvas);
    // 页面边距沿用全局度量，保证和其他一级页面统一。
    layout->setContentsMargins(
        UiMetrics::PageHorizontal, UiMetrics::PageTop,
        UiMetrics::PageHorizontal, UiMetrics::PageBottom);
    layout->setSpacing(UiMetrics::SectionGap);

    layout->addWidget(createHeader());
    layout->addWidget(createStateSelector());

    auto *workspace = new QWidget;
    workspace->setObjectName(QStringLiteral("AiWorkspace"));
    auto *workspaceLayout = new QHBoxLayout(workspace);
    workspaceLayout->setContentsMargins(0, 0, 0, 0);
    workspaceLayout->setSpacing(16);
    // 左侧看对话，右侧看总结，符合心理辅导“先表达、再归纳”的节奏。
    workspaceLayout->addWidget(createConversationPanel(), 2);
    workspaceLayout->addWidget(createSummaryPanel(), 1);
    layout->addWidget(workspace);
    layout->addWidget(createComposer());
    layout->addStretch();

    scrollArea->setWidget(canvas);
    rootLayout->addWidget(scrollArea);
}

QWidget *AiCounselingPage::createHeader()
{
    // 头部先说明能力边界，避免用户把它理解成诊断或医疗结论。
    auto *header = aiCard("AiHeader");
    auto *layout = new QHBoxLayout(header);
    layout->setContentsMargins(22, 18, 22, 18);
    layout->setSpacing(18);

    auto *copy = new QVBoxLayout;
    copy->setSpacing(5);
    copy->addWidget(aiLabel(QStringLiteral("AI心理辅导"), "AiPageTitle"));
    copy->addWidget(aiLabel(
        QStringLiteral("把当下的困扰先放到桌面上，梳理情绪、需要和下一步小行动。"),
        "AiPageSubtitle"));
    layout->addLayout(copy, 1);

    auto *notice = aiCard("AiNotice");
    auto *noticeLayout = new QVBoxLayout(notice);
    noticeLayout->setContentsMargins(14, 10, 14, 10);
    noticeLayout->setSpacing(4);
    noticeLayout->addWidget(aiLabel(QStringLiteral("支持性陪伴"), "AiNoticeTitle"));
    noticeLayout->addWidget(aiLabel(
        QStringLiteral("此处不会做诊断，也不能替代专业心理咨询或医疗建议。"),
        "AiNoticeText"));
    layout->addWidget(notice);

    return header;
}

QWidget *AiCounselingPage::createStateSelector()
{
    // 状态按钮是给模型的轻量上下文，不是诊断标签。
    auto *card = aiCard("AiCard");
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(12);

    layout->addWidget(aiLabel(QStringLiteral("现在更接近哪种状态"), "AiSectionTitle"));
    auto *row = new QHBoxLayout;
    row->setSpacing(8);

    m_stateGroup = new QButtonGroup(card);
    m_stateGroup->setExclusive(true);
    const QStringList states = {
        QStringLiteral("焦虑"),
        QStringLiteral("低落"),
        QStringLiteral("压力大"),
        QStringLiteral("纠结"),
        QStringLiteral("拖延"),
        QStringLiteral("关系困扰")
    };
    for (int index = 0; index < states.size(); ++index) {
        auto *button = aiButton(states[index], "AiChipButton");
        button->setCheckable(true);
        m_stateGroup->addButton(button, index);
        row->addWidget(button);
        if (index == 0) {
            button->setChecked(true);
        }
    }
    row->addStretch();
    layout->addLayout(row);

    return card;
}

QWidget *AiCounselingPage::createConversationPanel()
{
    // 对话区直接展示历史示例，帮助用户理解这里是“对话 + 归纳”的工作流。
    auto *card = aiCard("AiConversationCard");
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(14);

    auto *header = new QHBoxLayout;
    header->setSpacing(8);
    header->addWidget(aiLabel(QStringLiteral("对话"), "AiSectionTitle"));
    header->addStretch();
    header->addWidget(aiLabel(QStringLiteral("本地结构化辅导，后续可接入云端模型"), "AiMeta"));
    layout->addLayout(header);

    auto *messageArea = new QScrollArea;
    messageArea->setObjectName(QStringLiteral("AiMessageArea"));
    messageArea->setWidgetResizable(true);
    messageArea->setFrameShape(QFrame::NoFrame);
    messageArea->setMinimumHeight(310);

    auto *messageCanvas = new QWidget;
    messageCanvas->setObjectName(QStringLiteral("AiMessageCanvas"));
    m_messageLayout = new QVBoxLayout(messageCanvas);
    m_messageLayout->setContentsMargins(0, 0, 0, 0);
    m_messageLayout->setSpacing(10);
    m_messageLayout->addWidget(createMessage(
        QStringLiteral("你"),
        QStringLiteral("最近脑子一直停不下来，明明有计划，却总觉得很累。"),
        false));
    m_messageLayout->addWidget(createMessage(
        QStringLiteral("AI心理辅导"),
        QStringLiteral("我先接住这个状态。它听起来不只是任务多，也像是你一直在用力维持秩序。我们可以先把今天最消耗你的一个点说清楚。"),
        true));
    m_messageLayout->addWidget(createMessage(
        QStringLiteral("你"),
        QStringLiteral("我怕自己又拖延，然后晚上开始自责。"),
        false));
    m_messageLayout->addWidget(createMessage(
        QStringLiteral("AI心理辅导"),
        QStringLiteral("这里有一个循环：担心拖延，压力升高，身体更想躲开，晚上再自责。今天可以先不追求完整解决，只选一个十分钟能开始的动作。"),
        true));
    m_messageLayout->addStretch();

    messageArea->setWidget(messageCanvas);
    layout->addWidget(messageArea, 1);

    return card;
}

QWidget *AiCounselingPage::createSummaryPanel()
{
    // 右侧摘要区把情绪、需求和下一步动作压缩成可复用的结构化结果。
    auto *card = aiCard("AiSummaryCard");
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(12);
    layout->addWidget(aiLabel(QStringLiteral("本次整理"), "AiSectionTitle"));

    layout->addWidget(createSummaryBlock(
        QStringLiteral("情绪线索"),
        &m_emotionSummary,
        QStringLiteral("压力感、担心失控、对晚间自责的预期。")));
    layout->addWidget(createSummaryBlock(
        QStringLiteral("可能需求"),
        &m_needSummary,
        QStringLiteral("需要更低门槛的开始方式，也需要减少自我攻击。")));
    layout->addWidget(createSummaryBlock(
        QStringLiteral("下一步小行动"),
        &m_actionSummary,
        QStringLiteral("先做 10 分钟任务入口，不评价成果，只记录是否开始。")));
    layout->addWidget(createSummaryBlock(
        QStringLiteral("风险提醒"),
        nullptr,
        QStringLiteral("如果出现持续伤害自己的想法，请优先联系身边可信赖的人或当地紧急服务。")));
    layout->addStretch();

    return card;
}

QWidget *AiCounselingPage::createComposer()
{
    // 输入区负责收集用户当前最想说的一句话，并在发送前维持可控状态。
    auto *card = aiCard("AiComposerCard");
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(12);

    m_inputEdit = new QPlainTextEdit;
    m_inputEdit->setObjectName(QStringLiteral("AiInputEdit"));
    m_inputEdit->setPlaceholderText(QStringLiteral("现在最困扰你的是什么？先写一句也可以。"));
    m_inputEdit->setFixedHeight(92);
    layout->addWidget(m_inputEdit);

    auto *row = new QHBoxLayout;
    row->setSpacing(8);

    m_modeGroup = new QButtonGroup(card);
    m_modeGroup->setExclusive(true);
    const QStringList modes = {
        QStringLiteral("陪伴式"),
        QStringLiteral("结构化"),
        QStringLiteral("行动建议")
    };
    for (int index = 0; index < modes.size(); ++index) {
        auto *button = aiButton(modes[index], "AiModeButton");
        button->setCheckable(true);
        m_modeGroup->addButton(button, index);
        row->addWidget(button);
        if (index == 0) {
            button->setChecked(true);
        }
    }
    row->addStretch();

    m_statusLabel = aiLabel(QStringLiteral("本地辅导引擎已启用，会自动保存最近 20 次会话。"), "AiInlineStatus");
    row->addWidget(m_statusLabel);

    m_sendButton = aiButton(QStringLiteral("发送"), "AiPrimaryButton");
    // 发送按钮会先触发本地 fallback，再根据配置决定是否升级为真实 AI 请求。
    connect(m_sendButton, &QPushButton::clicked, this, &AiCounselingPage::appendCounselingReply);
    row->addWidget(m_sendButton);
    layout->addLayout(row);

    return card;
}

QWidget *AiCounselingPage::createMessage(
    const QString &speaker,
    const QString &text,
    bool assistant)
{
    auto *message = aiCard(assistant ? "AiAssistantMessage" : "AiUserMessage");
    auto *layout = new QVBoxLayout(message);
    layout->setContentsMargins(12, 10, 12, 10);
    layout->setSpacing(4);
    layout->addWidget(aiLabel(speaker, assistant ? "AiAssistantName" : "AiUserName"));
    layout->addWidget(aiLabel(text, "AiMessageText"));
    return message;
}

QWidget *AiCounselingPage::createSummaryBlock(
    const QString &title,
    QLabel **bodyLabel,
    const QString &body)
{
    auto *block = aiCard("AiSummaryBlock");
    auto *layout = new QVBoxLayout(block);
    layout->setContentsMargins(12, 10, 12, 10);
    layout->setSpacing(5);
    layout->addWidget(aiLabel(title, "AiSummaryTitle"));
    auto *label = aiLabel(body, "AiSummaryBody");
    if (bodyLabel != nullptr) {
        *bodyLabel = label;
    }
    layout->addWidget(label);
    return block;
}

void AiCounselingPage::appendCounselingReply()
{
    // 先取出用户输入，空内容直接提示，不启动网络请求。
    const QString text = m_inputEdit->toPlainText().trimmed();
    if (text.isEmpty()) {
        m_statusLabel->setText(QStringLiteral("可以先写一句当前最明显的感受。"));
        return;
    }

    const QString state = checkedButtonText(m_stateGroup, QStringLiteral("焦虑"));
    const QString mode = checkedButtonText(m_modeGroup, QStringLiteral("陪伴式"));
    // 先把用户消息写入对话区，让界面立刻产生反馈。
    m_messageLayout->insertWidget(
        qMax(0, m_messageLayout->count() - 1),
        createMessage(QStringLiteral("你"), text, false));
    m_inputEdit->clear();

    // 本地 fallback 永远可用，它保证网络失败时页面仍能产出一条可解释的回应。
    const AiCounselingResult fallback = AiEngine().generateCounseling(text, state, mode);
    // 从设置中读取 API Key；没有配置时直接使用本地辅导，不强行发网请求。
    const SettingsState settings = SettingsStore().load();
    if (settings.aiApiKey.trimmed().isEmpty()) {
        finishCounseling(text, fallback, QStringLiteral("未配置 API Key，已使用本地辅导引擎并保存会话。"));
        return;
    }

    // 有 API Key 时才走真实 AI 请求，并把 fallback 结果留作兜底。
    startRemoteCounseling(text, state, mode, fallback);
}

void AiCounselingPage::startRemoteCounseling(
    const QString &text,
    const QString &state,
    const QString &mode,
    const AiCounselingResult &fallback)
{
    // 如果上一条请求还没返回，先阻止重复提交，避免并发请求把状态打乱。
    if (m_activeReply != nullptr) {
        m_statusLabel->setText(QStringLiteral("上一条请求还在处理中，请稍等。"));
        return;
    }

    const SettingsState settings = SettingsStore().load();
    m_pendingInput = text;
    m_pendingFallback = fallback;
    // loading 状态要直接可见，按钮禁用后避免用户连续点发造成重复请求。
    m_statusLabel->setText(QStringLiteral("正在请求真实 AI…"));
    if (m_sendButton != nullptr) {
        m_sendButton->setEnabled(false);
        m_sendButton->setText(QStringLiteral("生成中…"));
    }

    // 请求体采用 DeepSeek chat/completions 风格的 messages 结构。
    QJsonArray messages;
    messages.append(QJsonObject{
        {QStringLiteral("role"), QStringLiteral("system")},
        {QStringLiteral("content"),
         QStringLiteral("你是一个支持性心理辅导助手，不做诊断，不替代专业咨询。请用温和中文回答，并返回 JSON：reply、emotionClue、possibleNeed、nextStep、riskNotice。")}
    });
    // 个人说明书摘要只有在用户明确允许且设置范围开放时才加入。
    const QString context = counselingContextForRequest();
    if (!context.isEmpty()) {
        messages.append(QJsonObject{
            {QStringLiteral("role"), QStringLiteral("system")},
            {QStringLiteral("content"), QStringLiteral("用户已授权读取的个人说明书摘要：%1").arg(context)}
        });
    }
    // 用户输入连同状态和模式一起送到模型，便于它按当前场景回复。
    messages.append(QJsonObject{
        {QStringLiteral("role"), QStringLiteral("user")},
        {QStringLiteral("content"),
         QStringLiteral("当前状态：%1\n回复模式：%2\n用户输入：%3").arg(state, mode, text)}
    });

    // 这里把模型名、消息数组和温度拼成标准 JSON 请求体。
    QJsonObject body;
    body.insert(QStringLiteral("model"), settings.aiModel.trimmed().isEmpty()
        ? QStringLiteral("deepseek-chat")
        : settings.aiModel.trimmed());
    body.insert(QStringLiteral("messages"), messages);
    body.insert(QStringLiteral("temperature"), 0.5);

    QNetworkRequest request(QUrl(QStringLiteral("https://api.deepseek.com/chat/completions")));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    // Authorization 头直接使用设置里的 API Key。
    request.setRawHeader("Authorization", QStringLiteral("Bearer %1")
        .arg(settings.aiApiKey.trimmed()).toUtf8());

    // 发送请求后进入等待态，回复完成或失败都由 handleRemoteCounselingFinished 收尾。
    m_activeReply = m_networkManager->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(m_activeReply, &QNetworkReply::finished, this, &AiCounselingPage::handleRemoteCounselingFinished);
    // 超时后 abort，避免界面长时间卡在 loading。
    m_requestTimeout->start(20000);
}

void AiCounselingPage::handleRemoteCounselingFinished()
{
    // finished 只负责把请求对象收尾，真正的结果解析放在这里统一处理。
    QNetworkReply *reply = m_activeReply;
    m_activeReply = nullptr;
    m_requestTimeout->stop();
    if (m_sendButton != nullptr) {
        m_sendButton->setEnabled(true);
        m_sendButton->setText(QStringLiteral("发送"));
    }
    if (reply == nullptr) {
        return;
    }

    // 读取原始响应，先看网络层是否成功，再决定是远端结果还是 fallback。
    const QByteArray payload = reply->readAll();
    const bool success = reply->error() == QNetworkReply::NoError;
    reply->deleteLater();
    if (!success) {
        finishCounseling(
            m_pendingInput,
            m_pendingFallback,
            QStringLiteral("真实 AI 请求失败或超时，已使用本地回应保存。"));
        return;
    }

    // DeepSeek 会返回 choices[0].message.content，这里再尝试把 content 解析成 JSON。
    const QJsonObject root = QJsonDocument::fromJson(payload).object();
    const QJsonArray choices = root.value(QStringLiteral("choices")).toArray();
    const QString content = choices.isEmpty()
        ? QString()
        : choices.at(0).toObject()
              .value(QStringLiteral("message")).toObject()
              .value(QStringLiteral("content")).toString();
    AiCounselingResult result = m_pendingFallback;
    // 如果模型严格按 JSON 返回，就逐字段覆盖 fallback；否则至少保留文本回复。
    const QJsonDocument contentDocument = QJsonDocument::fromJson(content.toUtf8());
    if (contentDocument.isObject()) {
        const QJsonObject object = contentDocument.object();
        result.reply = object.value(QStringLiteral("reply")).toString(result.reply);
        result.emotionClue = object.value(QStringLiteral("emotionClue")).toString(result.emotionClue);
        result.possibleNeed = object.value(QStringLiteral("possibleNeed")).toString(result.possibleNeed);
        result.nextStep = object.value(QStringLiteral("nextStep")).toString(result.nextStep);
        result.riskNotice = object.value(QStringLiteral("riskNotice")).toString(result.riskNotice);
    } else if (!content.trimmed().isEmpty()) {
        result.reply = content.trimmed();
    }
    finishCounseling(m_pendingInput, result, QStringLiteral("真实 AI 已生成回应，并保存到最近会话。"));
}

void AiCounselingPage::finishCounseling(
    const QString &input,
    const AiCounselingResult &result,
    const QString &status)
{
    // 把最终回复写回消息区，并同步摘要区三个关键字段。
    m_messageLayout->insertWidget(
        qMax(0, m_messageLayout->count() - 1),
        createMessage(QStringLiteral("AI心理辅导"), result.reply, true));
    m_emotionSummary->setText(result.emotionClue);
    m_needSummary->setText(result.possibleNeed);
    m_actionSummary->setText(result.nextStep);
    // 无论是远端还是本地，最终都按同一接口保存到本地会话。
    AiEngine().saveCounselingSession(input, result);
    m_statusLabel->setText(status);
}

QString AiCounselingPage::counselingContextForRequest() const
{
    // 隐私授权是双重门槛：本页允许 + 设置范围开放，缺一就不读取个人说明书。
    const SettingsState settings = SettingsStore().load();
    if (!settings.counselingContextEnabled || settings.aiScopeIndex >= 2) {
        return QString();
    }
    // 从个人说明书中取摘要，但只提炼与辅导相关的几个字段，不直接暴露原始数据。
    const AiContextSnapshot context = AiEngine().collectContext(settings.aiScopeIndex);
    if (!context.available) {
        return QString();
    }
    QStringList parts;
    if (!context.mood.isEmpty()) {
        parts.append(QStringLiteral("状态：%1").arg(context.mood));
    }
    if (!context.focus.isEmpty()) {
        parts.append(QStringLiteral("近期重点：%1").arg(context.focus));
    }
    if (!context.selectedValues.isEmpty()) {
        parts.append(QStringLiteral("价值观：%1").arg(context.selectedValues.join(QStringLiteral("、"))));
    }
    if (context.healthAverage > 0) {
        parts.append(QStringLiteral("健康均分：%1/10").arg(context.healthAverage));
    }
    return parts.join(QStringLiteral("；"));
}

QString AiCounselingPage::checkedButtonText(
    const QButtonGroup *group,
    const QString &fallback) const
{
    // 按钮组为空或没有选中项时，使用页面默认值，避免请求体出现空字段。
    if (group == nullptr || group->checkedButton() == nullptr) {
        return fallback;
    }
    return group->checkedButton()->text();
}

void AiCounselingPage::setPageStyle()
{
    // 页面先保留自己的视觉语言，再交给全局主题映射当前配色。
    setStyleSheet(R"(
        #AiCounselingPage, #AiCounselingCanvas, #AiCounselingScrollArea {
            background: #F3F7F3;
            border: none;
        }

        QLabel {
            color: #46564D;
            font-size: 13px;
        }

        #AiHeader, #AiCard, #AiConversationCard, #AiSummaryCard, #AiComposerCard {
            background: #FFFFFF;
            border: 1px solid #D7E4DA;
            border-radius: 10px;
        }

        #AiHeader {
            background: #FBFCFB;
            border-color: #BCD7C1;
        }

        #AiPageTitle {
            color: #24352B;
            font-size: 20px;
            font-weight: 600;
        }

        #AiPageSubtitle, #AiMeta, #AiNoticeText, #AiInlineStatus {
            color: #66766D;
            font-size: 12px;
        }

        #AiNotice {
            background: #F4F8F4;
            border: 1px solid #D7E4DA;
            border-radius: 8px;
        }

        #AiNoticeTitle, #AiSectionTitle {
            color: #24352B;
            font-size: 15px;
            font-weight: 600;
        }

        #AiMessageArea, #AiMessageCanvas {
            background: #FAFCFA;
            border: none;
        }

        #AiAssistantMessage, #AiUserMessage {
            border-radius: 8px;
        }

        #AiAssistantMessage {
            background: #F3F8F3;
            border: 1px solid #D8E6DA;
        }

        #AiUserMessage {
            background: #FFFFFF;
            border: 1px solid #E0EBE2;
        }

        #AiAssistantName, #AiUserName, #AiSummaryTitle {
            color: #315A42;
            font-size: 12px;
            font-weight: 600;
        }

        #AiMessageText, #AiSummaryBody {
            color: #405148;
            font-size: 13px;
        }

        #AiSummaryBlock {
            background: #F8FBF8;
            border: 1px solid #E0EBE2;
            border-radius: 8px;
        }

        #AiChipButton, #AiModeButton {
            min-height: 34px;
            color: #52645A;
            background: #FFFFFF;
            border: 1px solid #D4E3D6;
            border-radius: 8px;
            padding: 5px 10px;
            font-size: 12px;
            font-weight: 500;
        }

        #AiChipButton:hover, #AiModeButton:hover {
            color: #315A42;
            background: #EEF5EF;
        }

        #AiChipButton:checked, #AiModeButton:checked {
            color: #FFFFFF;
            background: #4A7C63;
            border-color: #4A7C63;
            font-weight: 600;
        }

        #AiInputEdit {
            color: #405148;
            background: #FAFCFA;
            border: 1px solid #D4E3D6;
            border-radius: 8px;
            padding: 8px 10px;
            selection-background-color: #A8D5BA;
            font-size: 13px;
        }

        #AiInputEdit:focus {
            background: #FFFFFF;
            border-color: #4A7C63;
        }

        #AiPrimaryButton {
            min-height: 34px;
            color: #FFFFFF;
            background: #4A7C63;
            border: 1px solid #4A7C63;
            border-radius: 8px;
            padding: 7px 14px;
            font-size: 13px;
            font-weight: 500;
        }

        #AiPrimaryButton:hover {
            background: #3A7050;
            border-color: #3A7050;
        }

        QScrollBar:vertical {
            background: transparent;
            width: 8px;
            margin: 4px 1px;
        }

        QScrollBar::handle:vertical {
            background: #B7CDBD;
            border-radius: 4px;
            min-height: 28px;
        }

        QScrollBar::add-line:vertical,
        QScrollBar::sub-line:vertical {
            height: 0;
        }
    )");
    // 记录原始样式，方便 UiTheme::themedStyle 在主题切换时统一替换颜色令牌。
    const QString baseStyle = styleSheet();
    setProperty("uiThemeBaseStyle", baseStyle);
    setStyleSheet(UiTheme::themedStyle(baseStyle, SettingsStore().load()));
}
