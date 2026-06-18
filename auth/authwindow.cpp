#include "authwindow.h"
#include "settings/settingsstore.h"

#include <QCheckBox>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QIcon>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QParallelAnimationGroup>
#include <QPixmap>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QRegularExpression>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>

namespace {

constexpr int WindowWidth = 780;
constexpr int WindowHeight = 500;
constexpr int PanelWidth = 380;
constexpr int FormWidth = 300;

enum class AuthIcon {
    Eye,
    EyeOff,
    Minimize,
    Close
};

QIcon createIcon(AuthIcon type, const QColor &color)
{
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    QPen pen(color, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    if (type == AuthIcon::Eye || type == AuthIcon::EyeOff) {
        QPainterPath eye;
        eye.moveTo(5, 16);
        eye.cubicTo(10, 9, 22, 9, 27, 16);
        eye.cubicTo(22, 23, 10, 23, 5, 16);
        painter.drawPath(eye);
        painter.drawEllipse(QPointF(16, 16), 3.5, 3.5);
        if (type == AuthIcon::EyeOff) {
            painter.drawLine(QPointF(7, 7), QPointF(25, 25));
        }
    } else if (type == AuthIcon::Minimize) {
        painter.drawLine(QPointF(9, 20), QPointF(23, 20));
    } else {
        painter.drawLine(QPointF(10, 10), QPointF(22, 22));
        painter.drawLine(QPointF(22, 10), QPointF(10, 22));
    }
    return QIcon(pixmap);
}

class PasswordStrengthBar final : public QWidget
{
public:
    explicit PasswordStrengthBar(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setFixedHeight(8);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    void setStrength(int strength)
    {
        m_strength = qBound(0, strength, 4);
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const int gap = 5;
        const qreal segmentWidth = (width() - gap * 3) / 4.0;
        const QColor activeColors[] = {
            QColor(QStringLiteral("#D46A6A")),
            QColor(QStringLiteral("#D9904B")),
            QColor(QStringLiteral("#6E91DD")),
            QColor(QStringLiteral("#4C9A72"))
        };
        for (int index = 0; index < 4; ++index) {
            const QRectF segment(
                index * (segmentWidth + gap), 0, segmentWidth, height());
            painter.setPen(Qt::NoPen);
            painter.setBrush(index < m_strength
                ? activeColors[qMax(0, m_strength - 1)]
                : QColor(QStringLiteral("#E5E9F2")));
            painter.drawRoundedRect(segment, 4, 4);
        }
    }

private:
    int m_strength = 0;
};

void addPasswordToggle(QLineEdit *edit)
{
    auto *layout = new QHBoxLayout(edit);
    layout->setContentsMargins(0, 0, 7, 0);
    layout->addStretch();

    auto *button = new QPushButton(edit);
    button->setObjectName(QStringLiteral("PasswordToggle"));
    button->setCursor(Qt::PointingHandCursor);
    button->setCheckable(true);
    button->setIcon(createIcon(AuthIcon::Eye, QColor(QStringLiteral("#687FCC"))));
    button->setIconSize(QSize(18, 18));
    button->setFixedSize(34, 30);
    button->setToolTip(QStringLiteral("显示密码"));
    button->setAccessibleName(QStringLiteral("显示密码"));
    layout->addWidget(button);

    QObject::connect(button, &QPushButton::toggled, edit, [edit, button](bool visible) {
        edit->setEchoMode(visible ? QLineEdit::Normal : QLineEdit::Password);
        button->setIcon(createIcon(
            visible ? AuthIcon::EyeOff : AuthIcon::Eye,
            QColor(QStringLiteral("#687FCC"))));
        button->setToolTip(visible ? QStringLiteral("隐藏密码") : QStringLiteral("显示密码"));
        button->setAccessibleName(visible ? QStringLiteral("隐藏密码") : QStringLiteral("显示密码"));
    });
}

QLabel *createWelcomeTitle(const QString &text)
{
    auto *label = new QLabel(text);
    label->setObjectName(QStringLiteral("WelcomeTitle"));
    label->setAlignment(Qt::AlignCenter);
    return label;
}

QLabel *createWelcomeText(const QString &text)
{
    auto *label = new QLabel(text);
    label->setObjectName(QStringLiteral("WelcomeText"));
    label->setAlignment(Qt::AlignCenter);
    label->setWordWrap(true);
    return label;
}

}

AuthWindow::AuthWindow(QWidget *parent)
    : QWidget(parent)
{
    setWindowFlags(Qt::FramelessWindowHint | Qt::Window);
    setAttribute(Qt::WA_TranslucentBackground);
    setFixedSize(WindowWidth, WindowHeight);
    setObjectName(QStringLiteral("AuthWindow"));

    m_viewport = new QWidget(this);
    m_viewport->setObjectName(QStringLiteral("AuthViewport"));
    m_viewport->setGeometry(rect());

    m_loginPage = createLoginPage();
    m_loginPage->setParent(m_viewport);
    m_registerPage = createRegisterPage();
    m_registerPage->setParent(m_viewport);

    m_minimizeButton = new QPushButton(m_viewport);
    m_minimizeButton->setObjectName(QStringLiteral("AuthWindowButton"));
    m_minimizeButton->setIcon(createIcon(AuthIcon::Minimize, QColor(QStringLiteral("#44506A"))));
    m_minimizeButton->setIconSize(QSize(17, 17));
    m_minimizeButton->setFixedSize(34, 34);
    m_minimizeButton->setToolTip(QStringLiteral("最小化"));
    m_minimizeButton->setAccessibleName(QStringLiteral("最小化窗口"));
    m_minimizeButton->setCursor(Qt::PointingHandCursor);
    m_minimizeButton->move(WindowWidth - 82, 12);

    m_closeButton = new QPushButton(m_viewport);
    m_closeButton->setObjectName(QStringLiteral("AuthCloseButton"));
    m_closeButton->setIcon(createIcon(AuthIcon::Close, QColor(QStringLiteral("#44506A"))));
    m_closeButton->setIconSize(QSize(16, 16));
    m_closeButton->setFixedSize(34, 34);
    m_closeButton->setToolTip(QStringLiteral("关闭"));
    m_closeButton->setAccessibleName(QStringLiteral("关闭窗口"));
    m_closeButton->setCursor(Qt::PointingHandCursor);
    m_closeButton->move(WindowWidth - 44, 12);
    connect(m_minimizeButton, &QPushButton::clicked, this, &QWidget::showMinimized);
    connect(m_closeButton, &QPushButton::clicked, this, &QWidget::close);
    m_minimizeButton->raise();
    m_closeButton->raise();

    applyStyle();
    const QString previewMode = qEnvironmentVariable("PERSONALGROWTH_AUTH_PREVIEW");
    if (previewMode == QStringLiteral("login")) {
        setMode(false, false);
    } else if (previewMode == QStringLiteral("register")) {
        setMode(true, false);
    } else {
        setMode(!m_store.hasAccounts(), false);
    }
    if (m_store.hasRememberedSession()) {
        const AuthUser remembered = m_store.rememberedUser();
        m_loginIdentity->setText(remembered.username);
        m_rememberCheck->setChecked(true);
    }
    const QString previewPassword = qEnvironmentVariable(
        "PERSONALGROWTH_AUTH_PREVIEW_PASSWORD");
    if (!previewPassword.isEmpty()) {
        m_registerPassword->setText(previewPassword);
        m_registerConfirm->setText(previewPassword);
    }
}

QLineEdit *AuthWindow::createEdit(
    const QString &placeholder,
    bool password,
    int maxLength)
{
    auto *edit = new QLineEdit;
    edit->setPlaceholderText(placeholder);
    edit->setMaxLength(maxLength);
    edit->setFixedSize(FormWidth, 44);
    edit->setClearButtonEnabled(!password);
    if (password) {
        edit->setEchoMode(QLineEdit::Password);
        addPasswordToggle(edit);
    }
    return edit;
}

QWidget *AuthWindow::createLoginPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("AuthPage"));
    page->setFixedSize(WindowWidth, WindowHeight);

    auto *root = new QHBoxLayout(page);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *welcomePanel = new QWidget;
    welcomePanel->setObjectName(QStringLiteral("LoginWelcomePanel"));
    welcomePanel->setFixedWidth(PanelWidth);
    auto *welcomeLayout = new QVBoxLayout(welcomePanel);
    welcomeLayout->setContentsMargins(38, 72, 38, 72);
    welcomeLayout->setSpacing(12);
    welcomeLayout->addStretch();
    welcomeLayout->addWidget(createWelcomeTitle(QStringLiteral("Hello, Welcome!")));
    welcomeLayout->addWidget(createWelcomeText(QStringLiteral("还没有账号？创建账号后开始记录你的成长。")));
    welcomeLayout->addSpacing(8);
    m_registerSwitchButton = new QPushButton(QStringLiteral("注册账号"));
    m_registerSwitchButton->setObjectName(QStringLiteral("OutlineButton"));
    m_registerSwitchButton->setFixedSize(150, 44);
    m_registerSwitchButton->setCursor(Qt::PointingHandCursor);
    welcomeLayout->addWidget(m_registerSwitchButton, 0, Qt::AlignHCenter);
    welcomeLayout->addStretch();
    connect(m_registerSwitchButton, &QPushButton::clicked, this, [this]() {
        setMode(true);
    });

    auto *formPanel = new QWidget;
    formPanel->setObjectName(QStringLiteral("FormPanel"));
    auto *formLayout = new QVBoxLayout(formPanel);
    formLayout->setContentsMargins(50, 50, 50, 42);
    formLayout->setSpacing(12);
    formLayout->addStretch();
    auto *title = new QLabel(QStringLiteral("Login"));
    title->setObjectName(QStringLiteral("FormTitle"));
    title->setAlignment(Qt::AlignCenter);
    formLayout->addWidget(title);
    auto *subtitle = new QLabel(QStringLiteral("欢迎回来，继续整理你的成长记录"));
    subtitle->setObjectName(QStringLiteral("FormSubtitle"));
    subtitle->setAlignment(Qt::AlignCenter);
    formLayout->addWidget(subtitle);
    formLayout->addSpacing(4);

    m_loginIdentity = createEdit(QStringLiteral("用户名或邮箱"));
    m_loginIdentity->setObjectName(QStringLiteral("LoginIdentityEdit"));
    formLayout->addWidget(m_loginIdentity, 0, Qt::AlignHCenter);
    m_loginPassword = createEdit(QStringLiteral("密码"), true, 128);
    m_loginPassword->setObjectName(QStringLiteral("LoginPasswordEdit"));
    formLayout->addWidget(m_loginPassword, 0, Qt::AlignHCenter);

    auto *options = new QWidget;
    options->setFixedWidth(FormWidth);
    auto *optionsLayout = new QHBoxLayout(options);
    optionsLayout->setContentsMargins(0, 0, 0, 0);
    m_rememberCheck = new QCheckBox(QStringLiteral("记住用户名"));
    m_rememberCheck->setObjectName(QStringLiteral("RememberCheck"));
    m_rememberCheck->setChecked(true);
    optionsLayout->addWidget(m_rememberCheck);
    optionsLayout->addStretch();
    auto *localHint = new QLabel(QStringLiteral("本地安全验证"));
    localHint->setObjectName(QStringLiteral("InlineHint"));
    optionsLayout->addWidget(localHint);
    formLayout->addWidget(options, 0, Qt::AlignHCenter);

    m_loginStatus = new QLabel;
    m_loginStatus->setObjectName(QStringLiteral("FormStatus"));
    m_loginStatus->setFixedWidth(FormWidth);
    m_loginStatus->setWordWrap(true);
    m_loginStatus->hide();
    formLayout->addWidget(m_loginStatus, 0, Qt::AlignHCenter);

    m_loginButton = new QPushButton(QStringLiteral("登录"));
    m_loginButton->setObjectName(QStringLiteral("PrimaryButton"));
    m_loginButton->setFixedSize(FormWidth, 46);
    m_loginButton->setCursor(Qt::PointingHandCursor);
    formLayout->addWidget(m_loginButton, 0, Qt::AlignHCenter);
    formLayout->addStretch();

    connect(m_loginButton, &QPushButton::clicked, this, &AuthWindow::submitLogin);
    connect(m_loginIdentity, &QLineEdit::returnPressed, m_loginPassword, [this]() {
        m_loginPassword->setFocus();
    });
    connect(m_loginPassword, &QLineEdit::returnPressed, this, &AuthWindow::submitLogin);

    root->addWidget(welcomePanel);
    root->addWidget(formPanel, 1);
    return page;
}

QWidget *AuthWindow::createRegisterPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("AuthPage"));
    page->setFixedSize(WindowWidth, WindowHeight);

    auto *root = new QHBoxLayout(page);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *formPanel = new QWidget;
    formPanel->setObjectName(QStringLiteral("FormPanel"));
    auto *formLayout = new QVBoxLayout(formPanel);
    formLayout->setContentsMargins(50, 14, 50, 14);
    formLayout->setSpacing(6);

    auto *title = new QLabel(QStringLiteral("Registration"));
    title->setObjectName(QStringLiteral("RegisterTitle"));
    title->setAlignment(Qt::AlignCenter);
    formLayout->addWidget(title);
    auto *subtitle = new QLabel(QStringLiteral("创建当前设备的本地访问账号"));
    subtitle->setObjectName(QStringLiteral("FormSubtitle"));
    subtitle->setAlignment(Qt::AlignCenter);
    formLayout->addWidget(subtitle);

    m_registerUsername = createEdit(
        QStringLiteral("登录用户名（必填，创建后不可修改）"), false, 20);
    m_registerUsername->setObjectName(QStringLiteral("RegisterUsernameEdit"));
    formLayout->addWidget(m_registerUsername, 0, Qt::AlignHCenter);
    m_registerName = createEdit(
        QStringLiteral("显示昵称（选填，留空则使用用户名）"), false, 24);
    m_registerName->setObjectName(QStringLiteral("RegisterNameEdit"));
    formLayout->addWidget(m_registerName, 0, Qt::AlignHCenter);
    m_registerEmail = createEdit(QStringLiteral("邮箱（选填，可用于登录）"), false, 80);
    m_registerEmail->setObjectName(QStringLiteral("RegisterEmailEdit"));
    formLayout->addWidget(m_registerEmail, 0, Qt::AlignHCenter);
    m_registerPassword = createEdit(
        QStringLiteral("设置密码（至少 8 位，包含字母和数字）"), true, 128);
    m_registerPassword->setObjectName(QStringLiteral("RegisterPasswordEdit"));
    formLayout->addWidget(m_registerPassword, 0, Qt::AlignHCenter);
    m_registerConfirm = createEdit(QStringLiteral("再次输入密码"), true, 128);
    m_registerConfirm->setObjectName(QStringLiteral("RegisterConfirmEdit"));
    formLayout->addWidget(m_registerConfirm, 0, Qt::AlignHCenter);

    m_passwordStrengthBar = new PasswordStrengthBar;
    m_passwordStrengthBar->setFixedWidth(FormWidth);
    m_passwordStrengthBar->setObjectName(QStringLiteral("PasswordStrengthBar"));
    formLayout->addWidget(m_passwordStrengthBar, 0, Qt::AlignHCenter);
    m_passwordStrength = new QLabel(QStringLiteral("密码强度：尚未输入"));
    m_passwordStrength->setObjectName(QStringLiteral("PasswordHint"));
    m_passwordStrength->setFixedWidth(FormWidth);
    formLayout->addWidget(m_passwordStrength, 0, Qt::AlignHCenter);

    m_termsCheck = new QCheckBox(QStringLiteral("我了解账号与数据保存在当前设备"));
    m_termsCheck->setObjectName(QStringLiteral("LocalDataCheck"));
    m_termsCheck->setFixedWidth(FormWidth);
    formLayout->addWidget(m_termsCheck, 0, Qt::AlignHCenter);

    m_registerStatus = new QLabel;
    m_registerStatus->setObjectName(QStringLiteral("FormStatus"));
    m_registerStatus->setFixedWidth(FormWidth);
    m_registerStatus->setWordWrap(true);
    m_registerStatus->hide();
    formLayout->addWidget(m_registerStatus, 0, Qt::AlignHCenter);

    m_registerButton = new QPushButton(QStringLiteral("注册"));
    m_registerButton->setObjectName(QStringLiteral("PrimaryButton"));
    m_registerButton->setFixedSize(FormWidth, 44);
    m_registerButton->setCursor(Qt::PointingHandCursor);
    formLayout->addWidget(m_registerButton, 0, Qt::AlignHCenter);

    auto *welcomePanel = new QWidget;
    welcomePanel->setObjectName(QStringLiteral("RegisterWelcomePanel"));
    welcomePanel->setFixedWidth(PanelWidth);
    auto *welcomeLayout = new QVBoxLayout(welcomePanel);
    welcomeLayout->setContentsMargins(38, 72, 38, 72);
    welcomeLayout->setSpacing(12);
    welcomeLayout->addStretch();
    welcomeLayout->addWidget(createWelcomeTitle(QStringLiteral("Welcome Back!")));
    welcomeLayout->addWidget(createWelcomeText(QStringLiteral("已经有账号？返回登录并继续上一次的记录。")));
    welcomeLayout->addSpacing(8);
    m_loginSwitchButton = new QPushButton(QStringLiteral("返回登录"));
    m_loginSwitchButton->setObjectName(QStringLiteral("OutlineButton"));
    m_loginSwitchButton->setFixedSize(150, 44);
    m_loginSwitchButton->setCursor(Qt::PointingHandCursor);
    welcomeLayout->addWidget(m_loginSwitchButton, 0, Qt::AlignHCenter);
    welcomeLayout->addStretch();
    connect(m_loginSwitchButton, &QPushButton::clicked, this, [this]() {
        setMode(false);
    });

    connect(m_registerPassword, &QLineEdit::textChanged, this, &AuthWindow::updatePasswordStrength);
    connect(m_registerConfirm, &QLineEdit::textChanged, this, [this]() {
        if (!m_registerConfirm->text().isEmpty()
            && m_registerConfirm->text() != m_registerPassword->text()) {
            m_registerConfirm->setProperty("invalid", true);
            m_registerConfirm->setToolTip(QStringLiteral("两次输入的密码不一致"));
        } else {
            m_registerConfirm->setProperty("invalid", false);
            m_registerConfirm->setToolTip(QString());
        }
        m_registerConfirm->style()->unpolish(m_registerConfirm);
        m_registerConfirm->style()->polish(m_registerConfirm);
    });
    connect(m_registerConfirm, &QLineEdit::returnPressed, this, &AuthWindow::submitRegistration);
    connect(m_registerButton, &QPushButton::clicked, this, &AuthWindow::submitRegistration);

    root->addWidget(formPanel, 1);
    root->addWidget(welcomePanel);
    return page;
}

void AuthWindow::setMode(bool registration, bool animate)
{
    if (m_animating || (m_registrationMode == registration && animate)) {
        return;
    }

    m_registrationMode = registration;
    QWidget *incoming = registration ? m_registerPage : m_loginPage;
    QWidget *outgoing = registration ? m_loginPage : m_registerPage;
    const int incomingStart = registration ? WindowWidth : -WindowWidth;
    const int outgoingEnd = registration ? -WindowWidth : WindowWidth;

    if (!animate) {
        m_loginPage->move(registration ? -WindowWidth : 0, 0);
        m_registerPage->move(registration ? 0 : WindowWidth, 0);
        m_loginPage->setVisible(!registration);
        m_registerPage->setVisible(registration);
        (registration ? m_registerName : m_loginIdentity)->setFocus();
        return;
    }

    m_animating = true;
    m_loginSwitchButton->setEnabled(false);
    m_registerSwitchButton->setEnabled(false);
    incoming->setEnabled(false);
    outgoing->setEnabled(false);
    incoming->move(incomingStart, 0);
    incoming->show();
    outgoing->show();
    incoming->raise();
    m_minimizeButton->raise();
    m_closeButton->raise();

    auto *group = new QParallelAnimationGroup(this);
    auto *incomingEffect = new QGraphicsOpacityEffect(incoming);
    auto *outgoingEffect = new QGraphicsOpacityEffect(outgoing);
    incoming->setGraphicsEffect(incomingEffect);
    outgoing->setGraphicsEffect(outgoingEffect);
    auto *incomingAnimation = new QPropertyAnimation(incoming, "pos", group);
    incomingAnimation->setDuration(650);
    incomingAnimation->setStartValue(QPoint(incomingStart, 0));
    incomingAnimation->setEndValue(QPoint(0, 0));
    incomingAnimation->setEasingCurve(QEasingCurve::InOutQuart);
    auto *outgoingAnimation = new QPropertyAnimation(outgoing, "pos", group);
    outgoingAnimation->setDuration(650);
    outgoingAnimation->setStartValue(QPoint(0, 0));
    outgoingAnimation->setEndValue(QPoint(outgoingEnd, 0));
    outgoingAnimation->setEasingCurve(QEasingCurve::InOutQuart);
    auto *incomingOpacity = new QPropertyAnimation(incomingEffect, "opacity", group);
    incomingOpacity->setDuration(650);
    incomingOpacity->setStartValue(0.45);
    incomingOpacity->setEndValue(1.0);
    incomingOpacity->setEasingCurve(QEasingCurve::OutCubic);
    auto *outgoingOpacity = new QPropertyAnimation(outgoingEffect, "opacity", group);
    outgoingOpacity->setDuration(650);
    outgoingOpacity->setStartValue(1.0);
    outgoingOpacity->setEndValue(0.55);
    outgoingOpacity->setEasingCurve(QEasingCurve::InCubic);

    connect(group, &QParallelAnimationGroup::finished, this, [this, incoming, outgoing]() {
        outgoing->hide();
        incoming->setGraphicsEffect(nullptr);
        outgoing->setGraphicsEffect(nullptr);
        incoming->setEnabled(true);
        outgoing->setEnabled(true);
        m_loginSwitchButton->setEnabled(true);
        m_registerSwitchButton->setEnabled(true);
        incoming->raise();
        m_minimizeButton->raise();
        m_closeButton->raise();
        m_animating = false;
        (m_registrationMode ? m_registerName : m_loginIdentity)->setFocus();
    });
    group->start(QAbstractAnimation::DeleteWhenStopped);
}

void AuthWindow::submitLogin()
{
    const QString identity = m_loginIdentity->text().trimmed();
    if (identity.isEmpty() || m_loginPassword->text().isEmpty()) {
        setStatus(m_loginStatus, QStringLiteral("请填写用户名或邮箱和密码。"), true);
        return;
    }

    m_loginButton->setEnabled(false);
    m_loginButton->setText(QStringLiteral("正在登录..."));
    QTimer::singleShot(160, this, [this, identity]() {
        AuthUser user;
        QString error;
        if (!m_store.authenticate(identity, m_loginPassword->text(), &user, &error)) {
            setStatus(m_loginStatus, error, true);
            m_loginPassword->selectAll();
            m_loginPassword->setFocus();
            m_loginButton->setEnabled(true);
            m_loginButton->setText(QStringLiteral("登录"));
            return;
        }

        m_store.rememberSession(user, m_rememberCheck->isChecked());
        emit authenticated(user);
        m_loginButton->setEnabled(true);
        m_loginButton->setText(QStringLiteral("登录"));
    });
}

void AuthWindow::submitRegistration()
{
    if (!m_termsCheck->isChecked()) {
        setStatus(m_registerStatus, QStringLiteral("请先确认本地数据说明。"), true);
        return;
    }
    if (m_registerPassword->text() != m_registerConfirm->text()) {
        setStatus(m_registerStatus, QStringLiteral("两次输入的密码不一致。"), true);
        m_registerConfirm->selectAll();
        m_registerConfirm->setFocus();
        return;
    }

    QString error;
    if (!m_store.registerUser(
            m_registerName->text(),
            m_registerUsername->text(),
            m_registerEmail->text(),
            m_registerPassword->text(),
            &error)) {
        setStatus(m_registerStatus, error, true);
        return;
    }

    SettingsState state = SettingsStore().load();
    state.profileName = m_registerName->text().trimmed().isEmpty()
        ? m_registerUsername->text().trimmed().toLower()
        : m_registerName->text().trimmed();
    SettingsStore().save(state);
    m_loginIdentity->setText(m_registerUsername->text().trimmed());
    m_loginPassword->clear();
    m_registerPassword->clear();
    m_registerConfirm->clear();
    setMode(false);
    setStatus(m_loginStatus, QStringLiteral("账号已创建，请输入密码登录。"), false);
}

void AuthWindow::setStatus(QLabel *label, const QString &message, bool error)
{
    label->setProperty("error", error);
    label->setText(message);
    label->setVisible(!message.isEmpty());
    label->style()->unpolish(label);
    label->style()->polish(label);
}

void AuthWindow::updatePasswordStrength()
{
    const QString password = m_registerPassword->text();
    int score = 0;
    score += password.size() >= 8;
    score += password.size() >= 12;
    score += password.contains(QRegularExpression(QStringLiteral("[A-Z]")));
    score += password.contains(QRegularExpression(QStringLiteral("[0-9]")));
    score += password.contains(QRegularExpression(QStringLiteral("[^A-Za-z0-9]")));
    int strength = 0;
    QString level = QStringLiteral("empty");
    if (password.isEmpty()) {
        m_passwordStrength->setText(QStringLiteral("密码强度：尚未输入"));
    } else if (password.size() < 8
               || !password.contains(QRegularExpression(QStringLiteral("[A-Za-z]")))
               || !password.contains(QRegularExpression(QStringLiteral("[0-9]")))) {
        strength = 1;
        level = QStringLiteral("weak");
        m_passwordStrength->setText(QStringLiteral("较弱：至少 8 位，并同时包含字母和数字"));
    } else if (score <= 3) {
        strength = 2;
        level = QStringLiteral("medium");
        m_passwordStrength->setText(QStringLiteral("一般：可以增加长度、大写字母或符号"));
    } else if (score == 4) {
        strength = 3;
        level = QStringLiteral("good");
        m_passwordStrength->setText(QStringLiteral("良好：密码已满足安全要求"));
    } else {
        strength = 4;
        level = QStringLiteral("strong");
        m_passwordStrength->setText(QStringLiteral("很强：长度和字符组合都很好"));
    }
    static_cast<PasswordStrengthBar *>(m_passwordStrengthBar)->setStrength(strength);
    m_passwordStrength->setProperty("level", level);
    m_passwordStrength->style()->unpolish(m_passwordStrength);
    m_passwordStrength->style()->polish(m_passwordStrength);

    if (!m_registerConfirm->text().isEmpty()) {
        const bool invalid = m_registerConfirm->text() != password;
        m_registerConfirm->setProperty("invalid", invalid);
        m_registerConfirm->style()->unpolish(m_registerConfirm);
        m_registerConfirm->style()->polish(m_registerConfirm);
    }
}

void AuthWindow::prepareForLogin()
{
    m_loginPassword->clear();
    m_loginStatus->hide();
    setMode(false, false);
}

void AuthWindow::applyStyle()
{
    setStyleSheet(QStringLiteral(R"(
        #AuthWindow, #AuthViewport, #AuthPage, #FormPanel {
            background: #FFFFFF;
        }
        #LoginWelcomePanel {
            background: #7B96E4;
            border-top-right-radius: 100px;
            border-bottom-right-radius: 100px;
        }
        #RegisterWelcomePanel {
            background: #7B96E4;
            border-top-left-radius: 100px;
            border-bottom-left-radius: 100px;
        }
        #WelcomeTitle {
            color: #FFFFFF;
            font-size: 30px;
            font-weight: 700;
        }
        #WelcomeText {
            color: #F7F9FF;
            font-size: 13px;
        }
        #OutlineButton {
            color: #FFFFFF;
            background: transparent;
            border: 2px solid #FFFFFF;
            border-radius: 10px;
            font-size: 14px;
            font-weight: 600;
        }
        #OutlineButton:hover {
            color: #6B82CD;
            background: #FFFFFF;
        }
        #OutlineButton:pressed {
            color: #FFFFFF;
            background: #687FCC;
        }
        #FormTitle, #RegisterTitle {
            color: #2D3748;
            font-size: 32px;
            font-weight: 700;
        }
        #RegisterTitle {
            font-size: 27px;
        }
        #FormSubtitle {
            color: #778096;
            font-size: 11px;
        }
        #InlineHint {
            color: #7A849A;
            font-size: 10px;
        }
        QLineEdit {
            color: #2D3748;
            background: #FFFFFF;
            border: 1px solid #DCE2F0;
            border-radius: 7px;
            padding: 0 54px 0 12px;
            font-size: 13px;
            selection-background-color: #AEBEF0;
        }
        QLineEdit:hover {
            border-color: #B8C4E6;
        }
        QLineEdit:focus {
            border: 2px solid #7B96E4;
            padding-left: 11px;
        }
        QLineEdit[invalid="true"] {
            color: #8F4141;
            background: #FFF8F8;
            border: 2px solid #D46A6A;
            padding-left: 11px;
        }
        #PasswordToggle {
            color: #687FCC;
            background: transparent;
            border: none;
            border-radius: 5px;
            font-size: 11px;
        }
        #PasswordToggle:hover {
            background: #EEF1FC;
        }
        QCheckBox {
            color: #5B6579;
            spacing: 7px;
            font-size: 11px;
        }
        QCheckBox::indicator {
            width: 15px;
            height: 15px;
        }
        #PasswordHint {
            color: #70798D;
            font-size: 10px;
        }
        #PasswordHint[level="weak"] { color: #B65353; }
        #PasswordHint[level="medium"] { color: #A7652F; }
        #PasswordHint[level="good"] { color: #4F70B8; }
        #PasswordHint[level="strong"] { color: #397A58; }
        #FormStatus {
            color: #43664F;
            background: #EAF5ED;
            border-radius: 6px;
            padding: 6px 8px;
            font-size: 11px;
        }
        #FormStatus[error="true"] {
            color: #954747;
            background: #FDEAEA;
        }
        #PrimaryButton {
            color: #FFFFFF;
            background: #7B96E4;
            border: none;
            border-radius: 8px;
            font-size: 14px;
            font-weight: 600;
        }
        #PrimaryButton:hover {
            background: #6D86D3;
        }
        #PrimaryButton:pressed {
            background: #6078C2;
        }
        #PrimaryButton:disabled {
            color: #F1F3FA;
            background: #AEB9D8;
        }
        #AuthWindowButton, #AuthCloseButton {
            background: rgba(255, 255, 255, 205);
            border: none;
            border-radius: 8px;
        }
        #AuthWindowButton:hover {
            background: #EEF1FC;
        }
        #AuthCloseButton:hover {
            background: #F8DADA;
        }
        #AuthWindowButton:pressed, #AuthCloseButton:pressed {
            background: #DDE3F4;
        }
    )"));
}

void AuthWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        close();
        return;
    }
    QWidget::keyPressEvent(event);
}

void AuthWindow::mousePressEvent(QMouseEvent *event)
{
    QWidget *target = childAt(event->position().toPoint());
    if (event->button() == Qt::LeftButton
        && event->position().y() <= 54
        && qobject_cast<QPushButton *>(target) == nullptr) {
        m_dragging = true;
        m_mouseStartPos = event->globalPosition().toPoint();
        m_windowStartPos = frameGeometry().topLeft();
    }
    QWidget::mousePressEvent(event);
}

void AuthWindow::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragging = false;
    }
    QWidget::mouseReleaseEvent(event);
}

void AuthWindow::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging) {
        move(m_windowStartPos + event->globalPosition().toPoint() - m_mouseStartPos);
        event->accept();
        return;
    }
    QWidget::mouseMoveEvent(event);
}
