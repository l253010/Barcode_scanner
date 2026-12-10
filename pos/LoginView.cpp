#include "LoginView.h"
#include "Theme.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QSpacerItem>

LoginView::LoginView(QWidget* parent) : QWidget(parent) {
    setupUi();
    updateRoleStyling();
}

void LoginView::setupUi() {
    setStyleSheet("QWidget#LoginRoot { background-color: #EEF2F7; }");
    setObjectName("LoginRoot");

    auto* outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(32, 32, 32, 32);
    outerLayout->addStretch();

    auto* centerRow = new QHBoxLayout();
    centerRow->addStretch();

    // Main Elevated Split Card
    auto* mainCard = new QFrame(this);
    mainCard->setFixedWidth(920);
    mainCard->setMinimumHeight(540);
    mainCard->setStyleSheet(
        ".QFrame {"
        "  background-color: #FFFFFF;"
        "  border: 1px solid #CBD5E1;"
        "  border-radius: 14px;"
        "}"
        "QLabel { border: none; background: transparent; padding: 0px; }"
    );

    auto* cardLayout = new QHBoxLayout(mainCard);
    cardLayout->setContentsMargins(0, 0, 0, 0);
    cardLayout->setSpacing(0);

    // -----------------------------------------------------------------------
    // Left Hero Brand Panel
    // -----------------------------------------------------------------------
    auto* heroPanel = new QFrame(mainCard);
    heroPanel->setFixedWidth(380);
    heroPanel->setStyleSheet(
        ".QFrame {"
        "  background-color: #0F172A;"
        "  border: none;"
        "  border-top-left-radius: 14px;"
        "  border-bottom-left-radius: 14px;"
        "}"
        "QLabel { border: none; background: transparent; padding: 0px; }"
    );
    auto* heroLayout = new QVBoxLayout(heroPanel);
    heroLayout->setContentsMargins(34, 38, 34, 34);
    heroLayout->setSpacing(16);

    auto* badge = new QLabel("RETAIL POS SYSTEM v2.0", heroPanel);
    badge->setStyleSheet(
        "background-color: #1E293B; color: #60A5FA; font-size: 11px; font-weight: 700;"
        "letter-spacing: 1px; padding: 6px 12px; border-radius: 4px;"
    );
    badge->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    heroLayout->addWidget(badge);

    heroLayout->addSpacing(8);

    auto* heroTitle = new QLabel("Store Checkout &\nOperations Portal", heroPanel);
    heroTitle->setStyleSheet("font-size: 26px; font-weight: 800; color: #FFFFFF; line-height: 1.25;");
    heroLayout->addWidget(heroTitle);

    auto* heroDesc = new QLabel(
        "Sign in with your assigned role account to access your dedicated workspace.",
        heroPanel);
    heroDesc->setStyleSheet("font-size: 13px; color: #94A3B8; line-height: 1.5;");
    heroDesc->setWordWrap(true);
    heroLayout->addWidget(heroDesc);

    heroLayout->addSpacing(12);

    auto addFeature = [&](const QString& title, const QString& desc) {
        auto* box = new QFrame(heroPanel);
        box->setStyleSheet(
            ".QFrame { background-color: #1E293B; border: 1px solid #334155; border-radius: 8px; }"
            "QLabel { border: none; background: transparent; }"
        );
        auto* bl = new QVBoxLayout(box);
        bl->setContentsMargins(14, 10, 14, 10);
        bl->setSpacing(3);
        auto* t = new QLabel(title, box);
        t->setStyleSheet("font-size: 13px; font-weight: 700; color: #F8FAFC;");
        auto* d = new QLabel(desc, box);
        d->setStyleSheet("font-size: 11px; color: #CBD5E1;");
        d->setWordWrap(true);
        bl->addWidget(t);
        bl->addWidget(d);
        heroLayout->addWidget(box);
    };

    addFeature("Cashier Terminal",
               "Barcode & camera scanning, active cart, hold/resume orders, invoices, and payment.");
    addFeature("Manager Console",
               "Categories, catalog, auto barcode PNGs, stock control, seasonal/special discounts & reports.");

    heroLayout->addStretch();

    auto* statusFooter = new QLabel("● All Modules Online  |  Accounts Verified", heroPanel);
    statusFooter->setStyleSheet("font-size: 11px; font-weight: 600; color: #34D399;");
    heroLayout->addWidget(statusFooter);

    cardLayout->addWidget(heroPanel);

    // -----------------------------------------------------------------------
    // Right Sign-In Form Panel
    // -----------------------------------------------------------------------
    auto* formPanel = new QWidget(mainCard);
    auto* formLayout = new QVBoxLayout(formPanel);
    formLayout->setContentsMargins(42, 36, 42, 32);
    formLayout->setSpacing(14);

    auto* formTitle = new QLabel("Choose Account Type", formPanel);
    formTitle->setStyleSheet("font-size: 20px; font-weight: 800; color: #0F172A;");
    formLayout->addWidget(formTitle);

    auto* formSub = new QLabel("Select Cashier or Manager and enter your credentials below.", formPanel);
    formSub->setStyleSheet("font-size: 13px; color: #64748B;");
    formLayout->addWidget(formSub);

    // Role Selection Cards
    auto* roleRow = new QHBoxLayout();
    roleRow->setSpacing(12);

    m_cashierRoleBtn = new QPushButton("Cashier\nCheckout Terminal", formPanel);
    m_cashierRoleBtn->setCheckable(true);
    m_cashierRoleBtn->setCursor(Qt::PointingHandCursor);
    m_cashierRoleBtn->setMinimumHeight(64);
    connect(m_cashierRoleBtn, &QPushButton::clicked, this, &LoginView::onRoleCashierSelected);

    m_managerRoleBtn = new QPushButton("Manager\nStore Admin Panel", formPanel);
    m_managerRoleBtn->setCheckable(true);
    m_managerRoleBtn->setCursor(Qt::PointingHandCursor);
    m_managerRoleBtn->setMinimumHeight(64);
    connect(m_managerRoleBtn, &QPushButton::clicked, this, &LoginView::onRoleManagerSelected);

    roleRow->addWidget(m_cashierRoleBtn, 1);
    roleRow->addWidget(m_managerRoleBtn, 1);
    formLayout->addLayout(roleRow);

    formLayout->addSpacing(6);

    // Username
    auto* uLbl = new QLabel("Username", formPanel);
    uLbl->setStyleSheet("font-size: 12px; font-weight: 700; color: #334155;");
    formLayout->addWidget(uLbl);

    m_usernameInput = new QLineEdit(formPanel);
    m_usernameInput->setPlaceholderText("Enter username (e.g. cashier or manager)");
    m_usernameInput->setMinimumHeight(40);
    m_usernameInput->setStyleSheet(POSTheme::inputStyle());
    connect(m_usernameInput, &QLineEdit::returnPressed, this, &LoginView::onSignInClicked);
    formLayout->addWidget(m_usernameInput);

    // Password
    auto* pLbl = new QLabel("Password", formPanel);
    pLbl->setStyleSheet("font-size: 12px; font-weight: 700; color: #334155;");
    formLayout->addWidget(pLbl);

    auto* pwdRow = new QHBoxLayout();
    pwdRow->setSpacing(8);
    m_passwordInput = new QLineEdit(formPanel);
    m_passwordInput->setEchoMode(QLineEdit::Password);
    m_passwordInput->setPlaceholderText("Enter password");
    m_passwordInput->setMinimumHeight(40);
    m_passwordInput->setStyleSheet(POSTheme::inputStyle());
    connect(m_passwordInput, &QLineEdit::returnPressed, this, &LoginView::onSignInClicked);

    m_togglePwdBtn = new QPushButton("Show", formPanel);
    m_togglePwdBtn->setCursor(Qt::PointingHandCursor);
    m_togglePwdBtn->setFixedSize(68, 40);
    m_togglePwdBtn->setStyleSheet(POSTheme::buttonStyle("#FFFFFF", "#334155", "#CBD5E1", 6, 10, 6, 12));
    connect(m_togglePwdBtn, &QPushButton::clicked, this, &LoginView::onTogglePasswordVisibility);

    pwdRow->addWidget(m_passwordInput, 1);
    pwdRow->addWidget(m_togglePwdBtn);
    formLayout->addLayout(pwdRow);

    // Error Banner
    m_errorLabel = new QLabel("", formPanel);
    m_errorLabel->setWordWrap(true);
    m_errorLabel->setVisible(false);
    m_errorLabel->setStyleSheet(
        "background-color: #FEF2F2; color: #B91C1C; border: 1px solid #FECACA;"
        "border-radius: 6px; padding: 8px 12px; font-size: 12px; font-weight: 600;"
    );
    formLayout->addWidget(m_errorLabel);

    // Sign In Button
    m_signInBtn = new QPushButton("Sign In to Cashier Terminal", formPanel);
    m_signInBtn->setCursor(Qt::PointingHandCursor);
    m_signInBtn->setMinimumHeight(44);
    connect(m_signInBtn, &QPushButton::clicked, this, &LoginView::onSignInClicked);
    formLayout->addWidget(m_signInBtn);

    // Demo Credentials Card
    auto* demoBox = new QFrame(formPanel);
    demoBox->setStyleSheet(
        ".QFrame { background-color: #F8FAFC; border: 1px solid #E2E8F0; border-radius: 8px; }"
        "QLabel { border: none; background: transparent; }"
    );
    auto* demoLayout = new QHBoxLayout(demoBox);
    demoLayout->setContentsMargins(12, 10, 12, 10);

    m_demoHintLabel = new QLabel("", demoBox);
    m_demoHintLabel->setStyleSheet("font-size: 12px; color: #475569;");
    m_demoHintLabel->setWordWrap(true);

    auto* fillBtn = new QPushButton("Auto-Fill Demo", demoBox);
    fillBtn->setCursor(Qt::PointingHandCursor);
    fillBtn->setStyleSheet(POSTheme::buttonStyle("#FFFFFF", "#1E3A5F", "#CBD5E1", 5, 12, 5, 11));
    connect(fillBtn, &QPushButton::clicked, this, &LoginView::onFillDemoClicked);

    demoLayout->addWidget(m_demoHintLabel, 1);
    demoLayout->addWidget(fillBtn);
    formLayout->addWidget(demoBox);

    formLayout->addStretch();
    cardLayout->addWidget(formPanel, 1);

    centerRow->addWidget(mainCard);
    centerRow->addStretch();
    outerLayout->addLayout(centerRow);
    outerLayout->addStretch();
}

void LoginView::updateRoleStyling() {
    bool isCashier = (m_selectedRole == "Cashier");
    m_cashierRoleBtn->setChecked(isCashier);
    m_managerRoleBtn->setChecked(!isCashier);

    QString activeCashierStyle =
        "QPushButton { background-color: #ECFDF5; color: #065F46; border: 2px solid #059669;"
        "  border-radius: 8px; font-size: 13px; font-weight: 700; padding: 10px; text-align: center; }";
    QString inactiveStyle =
        "QPushButton { background-color: #F8FAFC; color: #475569; border: 1px solid #CBD5E1;"
        "  border-radius: 8px; font-size: 13px; font-weight: 600; padding: 10px; text-align: center; }"
        "QPushButton:hover { background-color: #F1F5F9; border-color: #94A3B8; }";
    QString activeManagerStyle =
        "QPushButton { background-color: #EFF6FF; color: #1E3A5F; border: 2px solid #2563EB;"
        "  border-radius: 8px; font-size: 13px; font-weight: 700; padding: 10px; text-align: center; }";

    m_cashierRoleBtn->setStyleSheet(isCashier ? activeCashierStyle : inactiveStyle);
    m_managerRoleBtn->setStyleSheet(!isCashier ? activeManagerStyle : inactiveStyle);

    if (isCashier) {
        m_signInBtn->setText("Sign In to Cashier Terminal  →");
        m_signInBtn->setStyleSheet(POSTheme::buttonStyle("#059669", "#FFFFFF", "", 10, 18, 8, 14));
        m_demoHintLabel->setText("<b>Demo Cashier:</b> <code>cashier</code> &nbsp;|&nbsp; <b>Password:</b> <code>cash123</code>");
    } else {
        m_signInBtn->setText("Sign In to Manager Console  →");
        m_signInBtn->setStyleSheet(POSTheme::buttonStyle("#1E3A5F", "#FFFFFF", "", 10, 18, 8, 14));
        m_demoHintLabel->setText("<b>Demo Manager:</b> <code>manager</code> &nbsp;|&nbsp; <b>Password:</b> <code>admin123</code>");
    }
}

void LoginView::onRoleCashierSelected() {
    m_selectedRole = "Cashier";
    m_errorLabel->setVisible(false);
    updateRoleStyling();
    m_usernameInput->setFocus();
}

void LoginView::onRoleManagerSelected() {
    m_selectedRole = "Manager";
    m_errorLabel->setVisible(false);
    updateRoleStyling();
    m_usernameInput->setFocus();
}

void LoginView::onTogglePasswordVisibility() {
    if (m_passwordInput->echoMode() == QLineEdit::Password) {
        m_passwordInput->setEchoMode(QLineEdit::Normal);
        m_togglePwdBtn->setText("Hide");
    } else {
        m_passwordInput->setEchoMode(QLineEdit::Password);
        m_togglePwdBtn->setText("Show");
    }
}

void LoginView::onFillDemoClicked() {
    m_errorLabel->setVisible(false);
    if (m_selectedRole == "Cashier") {
        m_usernameInput->setText("cashier");
        m_passwordInput->setText("cash123");
    } else {
        m_usernameInput->setText("manager");
        m_passwordInput->setText("admin123");
    }
    m_signInBtn->setFocus();
}

void LoginView::onSignInClicked() {
    m_errorLabel->setVisible(false);
    std::string username = m_usernameInput->text().trimmed().toStdString();
    std::string password = m_passwordInput->text().toStdString();
    std::string role = m_selectedRole.toStdString();

    UserAccount account;
    std::string err;
    if (!AccountStore::authenticate(username, password, role, account, &err)) {
        m_errorLabel->setText(QString::fromStdString(err));
        m_errorLabel->setVisible(true);
        return;
    }

    emit loginSucceeded(account);
}

void LoginView::resetForm() {
    m_usernameInput->clear();
    m_passwordInput->clear();
    m_passwordInput->setEchoMode(QLineEdit::Password);
    m_togglePwdBtn->setText("Show");
    m_errorLabel->setVisible(false);
    updateRoleStyling();
    m_usernameInput->setFocus();
}
