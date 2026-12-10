#pragma once

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include "AccountStore.h"

class LoginView : public QWidget {
    Q_OBJECT

public:
    explicit LoginView(QWidget* parent = nullptr);
    void resetForm();

signals:
    void loginSucceeded(const UserAccount& account);

private slots:
    void onRoleCashierSelected();
    void onRoleManagerSelected();
    void onSignInClicked();
    void onTogglePasswordVisibility();
    void onFillDemoClicked();

private:
    QString      m_selectedRole{"Cashier"};

    QPushButton* m_cashierRoleBtn{nullptr};
    QPushButton* m_managerRoleBtn{nullptr};
    QLineEdit*   m_usernameInput{nullptr};
    QLineEdit*   m_passwordInput{nullptr};
    QPushButton* m_togglePwdBtn{nullptr};
    QLabel*      m_errorLabel{nullptr};
    QPushButton* m_signInBtn{nullptr};
    QLabel*      m_demoHintLabel{nullptr};

    void setupUi();
    void updateRoleStyling();
};
