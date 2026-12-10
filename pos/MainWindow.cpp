#include "MainWindow.h"
#include "Theme.h"
#include "LoginView.h"
#include "DashboardView.h"
#include "CashierOrderView.h"
#include "ProductDescriptionView.h"
#include "BillPreviewView.h"
#include "PaymentView.h"
#include "ManagerView.h"
#include "OrderModule.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFrame>
#include <QApplication>
#include <QMessageBox>
#include <QCloseEvent>
#include <QDateTime>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    m_mockService = std::make_unique<MockDataService>();
    m_productBillingService = std::make_unique<ProductBillingService>();
    m_cameraService = std::make_unique<CameraScannerService>();
    setupUi();
    // Launch on the Startup Role Login Portal
    m_rootStack->setCurrentIndex(0);
}

void MainWindow::setupUi() {
    setWindowTitle("RETAIL POS — Store Operations & Checkout System");
    resize(1280, 820);
    setMinimumSize(1060, 680);

    // Global application stylesheet
    setStyleSheet(
        "QMainWindow { background-color: #F8FAFC; }"
        "QWidget { font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, Helvetica, Arial, sans-serif; color: #0F172A; }"
        "QLabel { border: none; background: transparent; padding: 0px; }"
        + POSTheme::inputStyle() +
        "QComboBox QAbstractItemView {"
        "  background-color: #FFFFFF !important;"
        "  color: #0F172A !important;"
        "  selection-background-color: #DBEAFE;"
        "  selection-color: #1E3A5F;"
        "  border: 1px solid #CBD5E1;"
        "}"
        "QScrollBar:vertical { background: #F1F5F9; width: 10px; margin: 0px; }"
        "QScrollBar::handle:vertical { background: #CBD5E1; min-height: 24px; border-radius: 5px; }"
        "QScrollBar::handle:vertical:hover { background: #94A3B8; }"
    );

    m_rootStack = new QStackedWidget(this);
    setCentralWidget(m_rootStack);

    // =======================================================================
    // Page 0: Startup Role Selection & Account Login Portal
    // =======================================================================
    m_loginView = new LoginView(this);
    connect(m_loginView, &LoginView::loginSucceeded, this, &MainWindow::onLoginSucceeded);
    m_rootStack->addWidget(m_loginView);

    // =======================================================================
    // Page 1: Authenticated Role-Scoped Workspace Shell
    // =======================================================================
    m_appShell = new QWidget(this);
    auto* shellLayout = new QHBoxLayout(m_appShell);
    shellLayout->setContentsMargins(0, 0, 0, 0);
    shellLayout->setSpacing(0);

    // ---- Dark Slate Sidebar ----
    m_sidebarFrame = new QFrame(m_appShell);
    m_sidebarFrame->setFixedWidth(252);
    m_sidebarFrame->setStyleSheet(
        ".QFrame {"
        "  background-color: #0F172A;"
        "  border-right: 1px solid #1E293B;"
        "}"
        "QLabel { border: none; background: transparent; padding: 0px; }"
    );
    auto* sidebarLayout = new QVBoxLayout(m_sidebarFrame);
    sidebarLayout->setContentsMargins(0, 0, 0, 18);
    sidebarLayout->setSpacing(4);

    // Brand Header in Sidebar
    auto* brandBox = new QFrame(m_sidebarFrame);
    brandBox->setStyleSheet(".QFrame { background-color: #1E293B; border-bottom: 1px solid #334155; }");
    auto* brandLayout = new QVBoxLayout(brandBox);
    brandLayout->setContentsMargins(20, 18, 20, 16);
    brandLayout->setSpacing(4);

    auto* brandTitle = new QLabel("RETAIL POS", brandBox);
    brandTitle->setStyleSheet("font-size: 19px; font-weight: 800; color: #FFFFFF; letter-spacing: 1px;");
    auto* brandSub = new QLabel("Role-Based Store System", brandBox);
    brandSub->setStyleSheet("font-size: 11px; color: #93C5FD; font-weight: 600;");
    brandLayout->addWidget(brandTitle);
    brandLayout->addWidget(brandSub);
    sidebarLayout->addWidget(brandBox);

    // Signed-in Profile Card
    auto* profileCard = new QFrame(m_sidebarFrame);
    profileCard->setStyleSheet(
        ".QFrame { background-color: #1E293B; border: 1px solid #334155; border-radius: 8px; }"
    );
    auto* profileWrapper = new QVBoxLayout();
    profileWrapper->setContentsMargins(14, 12, 14, 8);
    auto* profileLayout = new QVBoxLayout(profileCard);
    profileLayout->setContentsMargins(14, 12, 14, 12);
    profileLayout->setSpacing(4);

    m_userRoleBadge = new QLabel("ROLE", profileCard);
    m_userRoleBadge->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    m_userRoleBadge->setStyleSheet(
        "background-color: #059669; color: #FFFFFF; font-size: 10px; font-weight: 800;"
        "padding: 3px 8px; border-radius: 4px;"
    );
    m_userNameLabel = new QLabel("Signed In User", profileCard);
    m_userNameLabel->setStyleSheet("font-size: 13.5px; font-weight: 700; color: #F8FAFC;");
    m_userNameLabel->setWordWrap(true);

    profileLayout->addWidget(m_userRoleBadge);
    profileLayout->addWidget(m_userNameLabel);
    profileWrapper->addWidget(profileCard);
    sidebarLayout->addLayout(profileWrapper);

    sidebarLayout->addSpacing(6);

    // Dynamic Role Navigation Container
    auto* navContainer = new QWidget(m_sidebarFrame);
    m_navLayout = new QVBoxLayout(navContainer);
    m_navLayout->setContentsMargins(10, 4, 10, 4);
    m_navLayout->setSpacing(4);
    sidebarLayout->addWidget(navContainer);

    sidebarLayout->addStretch();

    // Logout / Switch Account Button at Sidebar Bottom
    auto* logoutWrap = new QVBoxLayout();
    logoutWrap->setContentsMargins(14, 8, 14, 4);
    m_logoutBtn = new QPushButton("Switch Account / Logout", m_sidebarFrame);
    m_logoutBtn->setCursor(Qt::PointingHandCursor);
    m_logoutBtn->setStyleSheet(
        "QPushButton {"
        "  background-color: #1E293B;"
        "  color: #E2E8F0;"
        "  border: 1px solid #334155;"
        "  border-radius: 8px;"
        "  padding: 10px 14px;"
        "  font-size: 12.5px;"
        "  font-weight: 600;"
        "}"
        "QPushButton:hover { background-color: #DC2626; color: #FFFFFF; border-color: #DC2626; }"
    );
    connect(m_logoutBtn, &QPushButton::clicked, this, &MainWindow::onLogoutRequested);
    logoutWrap->addWidget(m_logoutBtn);
    sidebarLayout->addLayout(logoutWrap);

    shellLayout->addWidget(m_sidebarFrame);

    // ---- Right Content Area: Top Context Header + Stacked Views ----
    auto* rightArea = new QWidget(m_appShell);
    auto* rightLayout = new QVBoxLayout(rightArea);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(0);

    // Global Top Context Bar
    auto* topBar = new QFrame(rightArea);
    topBar->setFixedHeight(52);
    topBar->setStyleSheet(
        ".QFrame { background-color: #FFFFFF; border-bottom: 1px solid #E2E8F0; }"
        "QLabel { border: none; background: transparent; padding: 0px; }"
    );
    auto* topBarLayout = new QHBoxLayout(topBar);
    topBarLayout->setContentsMargins(24, 0, 24, 0);
    topBarLayout->setSpacing(14);

    m_topTitleLabel = new QLabel("Dashboard", topBar);
    m_topTitleLabel->setStyleSheet("font-size: 15px; font-weight: 700; color: #0F172A;");

    m_activeDiscountPill = new QLabel("Standard Pricing (0% Store Promo)", topBar);
    m_activeDiscountPill->setStyleSheet(
        "background-color: #F1F5F9; color: #475569; font-size: 11.5px; font-weight: 600;"
        "padding: 5px 12px; border-radius: 12px;"
    );

    m_clockLabel = new QLabel(QDateTime::currentDateTime().toString("ddd, dd MMM yyyy  |  hh:mm AP"), topBar);
    m_clockLabel->setStyleSheet("font-size: 12px; color: #64748B; font-weight: 600;");

    topBarLayout->addWidget(m_topTitleLabel);
    topBarLayout->addStretch();
    topBarLayout->addWidget(m_activeDiscountPill);
    topBarLayout->addWidget(m_clockLabel);
    rightLayout->addWidget(topBar);

    m_clockTimer = new QTimer(this);
    connect(m_clockTimer, &QTimer::timeout, this, [this]() {
        m_clockLabel->setText(QDateTime::currentDateTime().toString("ddd, dd MMM yyyy  |  hh:mm AP"));
    });
    m_clockTimer->start(15000);

    m_stack = new QStackedWidget(rightArea);

    // Screen 0: Role-Adaptive Dashboard
    m_dashboardView = new DashboardView(m_productBillingService.get(), this);
    connect(m_dashboardView, &DashboardView::navigateToCashier, [this]() { navigateToScreen(1, 1); });
    connect(m_dashboardView, &DashboardView::navigateToHeldOrders, [this]() { navigateToScreen(1, 2); });
    connect(m_dashboardView, &DashboardView::navigateToExistingOrders, [this]() { navigateToScreen(1, 3); });
    connect(m_dashboardView, &DashboardView::navigateToProductDescription, [this]() { navigateToScreen(2); });
    connect(m_dashboardView, &DashboardView::navigateToOrders, [this]() { navigateToScreen(3); });
    connect(m_dashboardView, &DashboardView::navigateToPayment, [this]() { navigateToScreen(4); });
    connect(m_dashboardView, &DashboardView::navigateToManagerSection, [this](int tabIdx) {
        navigateToScreen(5, tabIdx);
    });
    m_stack->addWidget(m_dashboardView);

    // Screen 1: Cashier / New Order
    m_cashierView = new CashierOrderView(m_productBillingService.get(), m_productBillingService.get(), m_cameraService.get(), this);
    connect(m_cashierView, &CashierOrderView::billGenerated, this, &MainWindow::onBillGenerated);
    connect(m_cashierView, &CashierOrderView::inspectProductRequested, this, &MainWindow::onInspectProductRequested);
    connect(m_cashierView, &CashierOrderView::sectionChanged, [this](int tabIdx) {
        if (m_stack->currentIndex() == 1) {
            updateNavHighlights(1, tabIdx);
        }
    });
    m_stack->addWidget(m_cashierView);

    // Screen 2: Product Description
    m_descView = new ProductDescriptionView(m_productBillingService.get(), m_cameraService.get(), this);
    connect(m_descView, &ProductDescriptionView::addProductToCart, this, &MainWindow::onAddProductToCartRequested);
    connect(m_descView, &ProductDescriptionView::backToCashierRequested, [this]() {
        if (m_currentUser.role == "Manager") {
            navigateToScreen(5, 1);
        } else {
            navigateToScreen(1, 1);
        }
    });
    m_stack->addWidget(m_descView);

    // Screen 3: Bill Preview
    m_billView = new BillPreviewView(m_mockService.get(), this);
    connect(m_billView, &BillPreviewView::proceedToPaymentRequested, this, &MainWindow::onProceedToPaymentRequested);
    connect(m_billView, &BillPreviewView::backToCashierRequested, [this]() { navigateToScreen(1, 1); });
    m_stack->addWidget(m_billView);

    // Screen 4: Payment
    m_paymentView = new PaymentView(m_mockService.get(), m_productBillingService.get(), this);
    connect(m_paymentView, &PaymentView::paymentCompleted, this, &MainWindow::onPaymentCompleted);
    connect(m_paymentView, &PaymentView::backToBillRequested, [this](const BillInfo& b) {
        m_activeBill = b;
        m_billView->loadBill(b);
        navigateToScreen(3);
    });
    connect(m_paymentView, &PaymentView::navigateToCashierRequested, [this]() {
        navigateToScreen(1, 1);
    });
    m_stack->addWidget(m_paymentView);

    // Screen 5: Manager View
    m_managerView = new ManagerView(m_productBillingService.get(), m_productBillingService.get(), this);
    connect(m_managerView, &ManagerView::inspectProductRequested, this, &MainWindow::onInspectProductRequested);
    connect(m_managerView, &ManagerView::backToDashboardRequested, [this]() { navigateToScreen(0); });
    connect(m_managerView, &ManagerView::sectionChanged, [this](int tabIdx) {
        if (m_stack->currentIndex() == 5) {
            updateNavHighlights(5, tabIdx);
        }
    });
    connect(m_managerView, &ManagerView::catalogUpdated, [this]() {
        m_cashierView->refreshCatalogQuickAdd();
        m_descView->refreshCatalog();
        m_dashboardView->refreshMetrics();
    });
    connect(m_managerView, &ManagerView::discountsUpdated, [this]() {
        m_cashierView->refreshDiscountSummary();
        m_dashboardView->refreshMetrics();
        updateTopDiscountBanner();
    });
    m_stack->addWidget(m_managerView);

    rightLayout->addWidget(m_stack, 1);
    shellLayout->addWidget(rightArea, 1);
    m_rootStack->addWidget(m_appShell);

    updateTopDiscountBanner();
}

void MainWindow::rebuildSidebarForRole(const QString& role) {
    // Clear existing nav buttons immediately from child hierarchy
    for (const auto& t : m_navTargets) {
        if (t.button) {
            t.button->hide();
            m_navLayout->removeWidget(t.button);
            t.button->setParent(nullptr);
            t.button->deleteLater();
        }
    }
    m_navTargets.clear();

    bool isManager = (role == "Manager");
    QString accentBg    = isManager ? "#1E3A5F" : "#065F46";
    QString accentBorder = isManager ? "#3B82F6" : "#10B981";

    struct MenuDef {
        QString label;
        int     screenIdx;
        int     subTab;
        QString headerTitle;
    };

    std::vector<MenuDef> items;
    if (isManager) {
        items = {
            {"Manager Overview",      0, -1, "Manager Console  ›  Overview"},
            {"Categories",            5,  0, "Manager Console  ›  Categories (PCategory.txt)"},
            {"Product Catalog",       5,  1, "Manager Console  ›  Products (Product.txt)"},
            {"Inventory & Stock",     5,  2, "Manager Console  ›  Inventory Management"},
            {"Discounts & Seasons",   5,  3, "Manager Console  ›  Seasonal & Special Discounts"},
            {"Sales & Order Reports", 5,  4, "Manager Console  ›  Analytics & Reports"},
            {"Staff Accounts",        5,  5, "Manager Console  ›  Staff Accounts (Accounts.txt)"},
            {"Barcode Inspector",     2, -1, "Manager Console  ›  Barcode & Product Inspector"}
        };
    } else {
        items = {
            {"Cashier Overview",      0, -1, "Cashier Terminal  ›  Overview"},
            {"POS Checkout",          1,  1, "Cashier Terminal  ›  Order Recording & Scan"},
            {"Held Orders",           1,  2, "Cashier Terminal  ›  Parked / Held Orders"},
            {"Existing Orders",       1,  3, "Cashier Terminal  ›  Order Retrieval"},
            {"Product Lookup",        2, -1, "Cashier Terminal  ›  Product & Barcode Lookup"},
            {"Bill Preview",          3, -1, "Cashier Terminal  ›  Invoice Preview"},
            {"Payment Processing",    4, -1, "Cashier Terminal  ›  Payment Settlement"}
        };
    }

    QString btnStyle = QString(
        "QPushButton {"
        "  text-align: left;"
        "  padding: 11px 16px;"
        "  font-size: 13px;"
        "  font-weight: 600;"
        "  color: #CBD5E1;"
        "  background-color: transparent;"
        "  border: none;"
        "  border-radius: 8px;"
        "  border-left: 3px solid transparent;"
        "}"
        "QPushButton:hover {"
        "  background-color: #1E293B;"
        "  color: #FFFFFF;"
        "}"
        "QPushButton:checked {"
        "  background-color: %1;"
        "  color: #FFFFFF;"
        "  border-left: 3px solid %2;"
        "  font-weight: 700;"
        "}"
    ).arg(accentBg, accentBorder);

    for (const auto& def : items) {
        auto* btn = new QPushButton(def.label, m_sidebarFrame);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setCheckable(true);
        btn->setStyleSheet(btnStyle);

        int sIdx = def.screenIdx;
        int sub  = def.subTab;
        connect(btn, &QPushButton::clicked, [this, sIdx, sub]() {
            navigateToScreen(sIdx, sub);
        });
        m_navLayout->addWidget(btn);
        m_navTargets.push_back({btn, sIdx, sub, def.headerTitle});
    }
}

void MainWindow::onLoginSucceeded(const UserAccount& account) {
    m_currentUser = account;
    QString role = QString::fromStdString(account.role);
    QString disp = QString::fromStdString(account.displayName);

    m_userRoleBadge->setText(role.toUpper());
    m_userRoleBadge->setStyleSheet(
        QString("background-color: %1; color: #FFFFFF; font-size: 10px; font-weight: 800;"
                "padding: 3px 8px; border-radius: 4px;")
            .arg(role == "Manager" ? "#2563EB" : "#059669")
    );
    m_userNameLabel->setText(disp);

    m_descView->setManagerMode(role == "Manager");
    m_dashboardView->configureForRole(role, disp);
    m_cashierView->refreshCatalogQuickAdd();
    m_cashierView->refreshDiscountSummary();
    m_managerView->refreshCatalog();
    m_managerView->refreshAccounts();
    updateTopDiscountBanner();

    rebuildSidebarForRole(role);
    m_rootStack->setCurrentIndex(1);

    // Manager opens Manager Overview; Cashier opens Cashier Overview
    navigateToScreen(0);
}

void MainWindow::onLogoutRequested() {
    if (m_currentUser.role == "Cashier" && m_cashierView && !m_cashierView->getCartItems().empty()) {
        auto res = QMessageBox::question(
            this,
            "Active Cart Items",
            "There are unsaved items in the active cashier cart.\n"
            "Do you want to clear the cart and switch accounts?",
            QMessageBox::Yes | QMessageBox::No
        );
        if (res != QMessageBox::Yes) return;
    }

    m_activeBill = BillInfo{};
    if (m_cashierView) m_cashierView->resetOrder();
    m_loginView->resetForm();
    m_rootStack->setCurrentIndex(0);
}

void MainWindow::updateTopDiscountBanner() {
    if (!m_activeDiscountPill || !m_productBillingService) return;
    double sea = m_productBillingService->getSeasonalDiscountPercent();
    double spe = m_productBillingService->getSpecialDiscountPercent();
    double tot = m_productBillingService->getTotalBillDiscountPercent();

    if (tot > 0.0) {
        QStringList parts;
        if (sea > 0.0) {
            std::string sName = m_productBillingService->getActiveSeasonName();
            parts << QString("%1 %2%")
                         .arg(sName.empty() ? "Season" : QString::fromStdString(sName))
                         .arg(sea, 0, 'f', 1);
        }
        if (spe > 0.0) {
            parts << QString("Special %1%").arg(spe, 0, 'f', 1);
        }
        m_activeDiscountPill->setText("Store Discount Live: " + parts.join(" + "));
        m_activeDiscountPill->setStyleSheet(
            "background-color: #ECFDF5; color: #065F46; border: 1px solid #A7F3D0;"
            "font-size: 11.5px; font-weight: 700; padding: 5px 12px; border-radius: 12px;"
        );
    } else {
        m_activeDiscountPill->setText("Standard Pricing (No Global Promo)");
        m_activeDiscountPill->setStyleSheet(
            "background-color: #F1F5F9; color: #64748B; border: 1px solid #E2E8F0;"
            "font-size: 11.5px; font-weight: 600; padding: 5px 12px; border-radius: 12px;"
        );
    }
}

void MainWindow::syncActiveBill() {
    if (m_activeBill.items.empty() && m_cashierView && !m_cashierView->getCartItems().empty()) {
        m_activeBill = m_productBillingService->generateBill("Walk-in Customer", "", m_cashierView->getCartItems());
    }

    if (!m_activeBill.items.empty()) {
        m_billView->loadBill(m_activeBill);
        m_paymentView->loadBill(m_activeBill);
    }
}

void MainWindow::navigateToScreen(int index, int subTab) {
    if (index >= 0 && index < m_stack->count()) {
        if (index == 0) {
            m_dashboardView->refreshMetrics();
        }
        if (index == 3 || index == 4) {
            syncActiveBill();
        }
        if (index == 1 && subTab >= 0) {
            m_cashierView->setCurrentSection(subTab);
        }
        if (index == 5 && subTab >= 0) {
            m_managerView->setCurrentSection(subTab);
        }
        m_stack->setCurrentIndex(index);

        int effectiveSub = subTab;
        if (effectiveSub < 0 && index == 1) effectiveSub = m_cashierView->currentSection();
        if (effectiveSub < 0 && index == 5) effectiveSub = m_managerView->currentSection();
        updateNavHighlights(index, effectiveSub);
    }
}

void MainWindow::updateNavHighlights(int activeScreen, int subTab) {
    QString matchedTitle;
    for (const auto& t : m_navTargets) {
        bool match = (t.screenIndex == activeScreen) &&
                     (t.subTab == -1 || t.subTab == subTab);
        if (t.button) {
            t.button->setChecked(match);
        }
        if (match) {
            matchedTitle = t.title;
        }
    }
    if (matchedTitle.isEmpty()) {
        matchedTitle = (m_currentUser.role == "Manager") ? "Manager Console" : "Cashier Terminal";
    }
    if (m_topTitleLabel) {
        m_topTitleLabel->setText(matchedTitle);
    }
}

void MainWindow::onBillGenerated(const BillInfo& bill) {
    m_activeBill = bill;
    m_billView->loadBill(bill);
    m_paymentView->loadBill(bill);
    navigateToScreen(3); // Navigate to Bill Preview
}

void MainWindow::onInspectProductRequested(const std::string& barcode) {
    m_descView->displayProduct(barcode);
    navigateToScreen(2); // Navigate to Product Description / Inspector
}

void MainWindow::onProceedToPaymentRequested(const BillInfo& bill) {
    m_activeBill = bill;
    m_paymentView->loadBill(bill);
    navigateToScreen(4); // Navigate to Payment screen
}

void MainWindow::onPaymentCompleted(const BillInfo& updatedBill) {
    m_activeBill = updatedBill;

    // Refresh manager catalog and dashboard KPIs with updated stock levels
    m_managerView->refreshCatalog();
    m_cashierView->refreshCatalogQuickAdd();
    m_dashboardView->refreshMetrics();

    // Persist finalized transaction into OrderModule (Order.txt, OrderDetail.txt, Bill.txt, BillDetail.txt)
    std::string method = updatedBill.paymentMode;
    if (method == "Wallet") {
        method = "Online";
    } else if (method != "Cash" && method != "Card" && method != "Online") {
        method = "Cash";
    }

    int ordId = 0;
    try {
        if (!updatedBill.orderId.empty() && updatedBill.orderId.find("ORD-") == std::string::npos) {
            ordId = std::stoi(updatedBill.orderId);
        }
    } catch (...) {
        ordId = 0;
    }

    if (ordId <= 0) {
        ordId = createOrder(updatedBill.customerName, method);
    } else {
        updatePayment(ordId, method, "Paid");
    }

    if (ordId > 0) {
        for (const auto& item : updatedBill.items) {
            std::string prodId = "PRD-" + std::to_string(item.product.id > 0 ? item.product.id : 100);
            addOrderDetail(ordId, prodId, item.product.barcode, item.quantity);
        }
        double subtotal = updatedBill.totalPayable + updatedBill.totalDiscount;
        int bId = createBill(ordId, subtotal, updatedBill.totalDiscount, updatedBill.amountTendered, method);
        if (bId > 0) {
            for (const auto& item : updatedBill.items) {
                std::string prodId = "PRD-" + std::to_string(item.product.id > 0 ? item.product.id : 100);
                addBillDetail(bId, prodId, item.product.barcode, item.quantity, item.product.unitPrice, item.getSubtotal());
            }
        }
    }

    m_billView->loadBill(updatedBill);
    m_cashierView->resetOrder(); // Clear cart for next customer
    navigateToScreen(3);         // Navigate to Bill Preview showing the finalized PAID receipt
}

void MainWindow::onAddProductToCartRequested(const ProductInfo& product) {
    m_cashierView->addProductToOrder(product, 1);
}

void MainWindow::closeEvent(QCloseEvent* event) {
    event->accept();
    QApplication::quit();
}
