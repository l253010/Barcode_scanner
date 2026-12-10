#pragma once

#include <QMainWindow>
#include <QStackedWidget>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QTimer>
#include <memory>
#include <vector>

#include "POSInterfaces.h"
#include "MockDataService.h"
#include "ProductBillingService.h"
#include "CameraScannerService.h"
#include "AccountStore.h"

// Forward screen declarations
class LoginView;
class DashboardView;
class CashierOrderView;
class ProductDescriptionView;
class BillPreviewView;
class PaymentView;
class ManagerView;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override = default;

public slots:
    void navigateToScreen(int index, int subTab = -1);
    void onLoginSucceeded(const UserAccount& account);
    void onLogoutRequested();
    void onBillGenerated(const BillInfo& bill);
    void onInspectProductRequested(const std::string& barcode);
    void onProceedToPaymentRequested(const BillInfo& bill);
    void onPaymentCompleted(const BillInfo& updatedBill);
    void onAddProductToCartRequested(const ProductInfo& product);
    void updateTopDiscountBanner();

private:
    std::unique_ptr<MockDataService>       m_mockService;
    std::unique_ptr<ProductBillingService> m_productBillingService;
    std::unique_ptr<CameraScannerService>  m_cameraService;
    BillInfo                               m_activeBill;
    UserAccount                            m_currentUser;

    // Top-level Root Stack (0 = LoginView, 1 = Authenticated Shell)
    QStackedWidget*           m_rootStack{nullptr};
    QWidget*                  m_appShell{nullptr};
    QStackedWidget*           m_stack{nullptr};

    // Dynamic Sidebar
    QWidget*                  m_sidebarFrame{nullptr};
    QVBoxLayout*              m_navLayout{nullptr};
    QLabel*                   m_userNameLabel{nullptr};
    QLabel*                   m_userRoleBadge{nullptr};
    QPushButton*              m_logoutBtn{nullptr};

    struct NavTarget {
        QPushButton* button{nullptr};
        int          screenIndex{0};
        int          subTab{-1};
        QString      title;
    };
    std::vector<NavTarget>    m_navTargets;

    // Top Context Header Bar
    QLabel*                   m_topTitleLabel{nullptr};
    QLabel*                   m_activeDiscountPill{nullptr};
    QLabel*                   m_clockLabel{nullptr};
    QTimer*                   m_clockTimer{nullptr};

    // Screens
    LoginView*                m_loginView{nullptr};
    DashboardView*            m_dashboardView{nullptr};
    CashierOrderView*         m_cashierView{nullptr};
    ProductDescriptionView*   m_descView{nullptr};
    BillPreviewView*          m_billView{nullptr};
    PaymentView*              m_paymentView{nullptr};
    ManagerView*              m_managerView{nullptr};

    void setupUi();
    void rebuildSidebarForRole(const QString& role);
    void syncActiveBill();
    void updateNavHighlights(int activeScreen, int subTab = -1);

protected:
    void closeEvent(QCloseEvent* event) override;
};
