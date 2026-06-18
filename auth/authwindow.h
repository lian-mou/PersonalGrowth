#ifndef AUTH_AUTHWINDOW_H
#define AUTH_AUTHWINDOW_H

#include "authstore.h"

#include <QPoint>
#include <QWidget>

class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;

class AuthWindow : public QWidget
{
    Q_OBJECT

public:
    explicit AuthWindow(QWidget *parent = nullptr);
    void prepareForLogin();

signals:
    void authenticated(const AuthUser &user);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

private:
    QWidget *createLoginPage();
    QWidget *createRegisterPage();
    QLineEdit *createEdit(
        const QString &placeholder,
        bool password = false,
        int maxLength = 64);
    void setMode(bool registration, bool animate = true);
    void submitLogin();
    void submitRegistration();
    void setStatus(QLabel *label, const QString &message, bool error);
    void updatePasswordStrength();
    void applyStyle();

    AuthStore m_store;
    QWidget *m_viewport = nullptr;
    QWidget *m_loginPage = nullptr;
    QWidget *m_registerPage = nullptr;
    QPushButton *m_minimizeButton = nullptr;
    QPushButton *m_closeButton = nullptr;
    QPushButton *m_loginSwitchButton = nullptr;
    QPushButton *m_registerSwitchButton = nullptr;
    QLineEdit *m_loginIdentity = nullptr;
    QLineEdit *m_loginPassword = nullptr;
    QCheckBox *m_rememberCheck = nullptr;
    QLabel *m_loginStatus = nullptr;
    QPushButton *m_loginButton = nullptr;
    QLineEdit *m_registerName = nullptr;
    QLineEdit *m_registerUsername = nullptr;
    QLineEdit *m_registerEmail = nullptr;
    QLineEdit *m_registerPassword = nullptr;
    QLineEdit *m_registerConfirm = nullptr;
    QCheckBox *m_termsCheck = nullptr;
    QWidget *m_passwordStrengthBar = nullptr;
    QLabel *m_passwordStrength = nullptr;
    QLabel *m_registerStatus = nullptr;
    QPushButton *m_registerButton = nullptr;
    bool m_registrationMode = false;
    bool m_animating = false;
    bool m_dragging = false;
    QPoint m_mouseStartPos;
    QPoint m_windowStartPos;
};

#endif // AUTH_AUTHWINDOW_H
