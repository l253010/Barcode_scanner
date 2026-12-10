#pragma once

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QFrame>
#include <functional>

class ProductBillingService;

class DashboardView : public QWidget {
    Q_OBJECT

public:
    explicit DashboardView(ProductBillingService* service = nullptr, QWidget* parent = nullptr);
    void configureForRole(const QString& role, const QString& displayName);
    void refreshMetrics();

signals:
    void navigateToCashier();
    void navigateToHeldOrders();
    void navigateToExistingOrders();
    void navigateToProductDescription();
    void navigateToOrders();
    void navigateToPayment();
    void navigateToManagerSection(int tabIndex);

private:
    ProductBillingService* m_service{nullptr};
    QString                m_role{"Cashier"};
    QString                m_displayName{"Cashier"};

    QLabel*      m_titleLabel{nullptr};
    QLabel*      m_subtitleLabel{nullptr};
    QLabel*      m_statusLeftLabel{nullptr};
    QLabel*      m_statusRightLabel{nullptr};

    QLabel*      m_kpi1Title{nullptr};
    QLabel*      m_kpi1Value{nullptr};
    QLabel*      m_kpi2Title{nullptr};
    QLabel*      m_kpi2Value{nullptr};
    QLabel*      m_kpi3Title{nullptr};
    QLabel*      m_kpi3Value{nullptr};
    QLabel*      m_kpi4Title{nullptr};
    QLabel*      m_kpi4Value{nullptr};

    QGridLayout* m_cardsGrid{nullptr};

    void setupUi();
    void rebuildCards();
    QFrame* createCard(const QString& tag,
                       const QString& tagColor,
                       const QString& title,
                       const QString& description,
                       const QString& buttonText,
                       const QString& btnColor,
                       std::function<void()> onClick);
};
