#include "DashboardView.h"
#include "Theme.h"
#include "ProductBillingService.h"
#include "CategoryStore.h"
#include <QHBoxLayout>
#include <QLayoutItem>

DashboardView::DashboardView(ProductBillingService* service, QWidget* parent)
    : QWidget(parent), m_service(service) {
    setupUi();
    configureForRole("Cashier", "Cashier");
}

void DashboardView::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(32, 26, 32, 26);
    mainLayout->setSpacing(20);

    // Header Section
    auto* headerLayout = new QVBoxLayout();
    headerLayout->setSpacing(4);

    m_titleLabel = new QLabel("Store Dashboard", this);
    m_titleLabel->setStyleSheet("font-size: 23px; font-weight: 800; color: #0F172A;");

    m_subtitleLabel = new QLabel("Point of Sale Operations", this);
    m_subtitleLabel->setStyleSheet("font-size: 13px; color: #64748B;");

    headerLayout->addWidget(m_titleLabel);
    headerLayout->addWidget(m_subtitleLabel);
    mainLayout->addLayout(headerLayout);

    // Status Banner
    auto* statusBanner = new QFrame(this);
    statusBanner->setStyleSheet(POSTheme::cardStyle("#FFFFFF", "#E2E8F0", 10));
    auto* bannerLayout = new QHBoxLayout(statusBanner);
    bannerLayout->setContentsMargins(18, 12, 18, 12);

    m_statusLeftLabel = new QLabel("Register Status: <b>Online</b>", statusBanner);
    m_statusLeftLabel->setStyleSheet("font-size: 13px; color: #0F172A;");

    m_statusRightLabel = new QLabel("Session Active", statusBanner);
    m_statusRightLabel->setStyleSheet("font-size: 12px; font-weight: 600; color: #059669;");

    bannerLayout->addWidget(m_statusLeftLabel);
    bannerLayout->addStretch();
    bannerLayout->addWidget(m_statusRightLabel);
    mainLayout->addWidget(statusBanner);

    // 4-Column Live KPI Row
    auto* kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(14);

    auto makeKpiCard = [&](QLabel*& titleOut, QLabel*& valOut, const QString& accentHex) {
        auto* card = new QFrame(this);
        card->setStyleSheet(
            QString(".QFrame { background-color: #FFFFFF; border: 1px solid #E2E8F0; border-left: 4px solid %1; border-radius: 8px; }"
                    "QLabel { border: none; background: transparent; padding: 0px; }").arg(accentHex)
        );
        auto* l = new QVBoxLayout(card);
        l->setContentsMargins(16, 14, 16, 14);
        l->setSpacing(4);
        titleOut = new QLabel("-", card);
        titleOut->setStyleSheet("font-size: 11px; font-weight: 700; color: #64748B; text-transform: uppercase;");
        valOut = new QLabel("0", card);
        valOut->setStyleSheet("font-size: 20px; font-weight: 800; color: #0F172A;");
        l->addWidget(titleOut);
        l->addWidget(valOut);
        kpiRow->addWidget(card, 1);
    };

    makeKpiCard(m_kpi1Title, m_kpi1Value, "#2563EB");
    makeKpiCard(m_kpi2Title, m_kpi2Value, "#059669");
    makeKpiCard(m_kpi3Title, m_kpi3Value, "#D97706");
    makeKpiCard(m_kpi4Title, m_kpi4Value, "#7C3AED");
    mainLayout->addLayout(kpiRow);

    // Quick Action Cards Grid
    m_cardsGrid = new QGridLayout();
    m_cardsGrid->setSpacing(18);
    mainLayout->addLayout(m_cardsGrid);
    mainLayout->addStretch();
}

void DashboardView::configureForRole(const QString& role, const QString& displayName) {
    m_role = role;
    m_displayName = displayName;
    refreshMetrics();
    rebuildCards();
}

void DashboardView::refreshMetrics() {
    int totalProducts = 0;
    int lowStock = 0;
    if (m_service) {
        auto products = m_service->getAllProducts();
        totalProducts = static_cast<int>(products.size());
        for (const auto& p : products) {
            if (p.availableQuantity <= 5) ++lowStock;
        }
    }
    int catCount = static_cast<int>(CategoryStore::loadCategories().size());
    double promoPct = m_service ? m_service->getTotalBillDiscountPercent() : 0.0;

    if (m_role == "Manager") {
        m_titleLabel->setText(QString("Manager Executive Overview — %1").arg(m_displayName));
        m_subtitleLabel->setText("Store Administration · Catalog, Categories, Inventory, Discounts, Staff & Reports");
        m_statusLeftLabel->setText("Console: <b>Store Manager Admin</b> (Full Control Enabled)");
        m_statusRightLabel->setText("● Persistence Synced: Product.txt · PCategory.txt · Accounts.txt");

        m_kpi1Title->setText("CATALOG PRODUCTS");
        m_kpi1Value->setText(QString::number(totalProducts));
        m_kpi2Title->setText("CATEGORIES");
        m_kpi2Value->setText(QString::number(catCount));
        m_kpi3Title->setText("LOW STOCK ITEMS (<=5)");
        m_kpi3Value->setText(QString::number(lowStock));
        m_kpi4Title->setText("ACTIVE STORE DISCOUNT");
        m_kpi4Value->setText(promoPct > 0.0 ? QString("%1% OFF").arg(promoPct, 0, 'f', 1) : "None (0%)");
    } else {
        m_titleLabel->setText(QString("Cashier Terminal Overview — %1").arg(m_displayName));
        m_subtitleLabel->setText("Counter #01 · Fast Barcode Checkout, Order Management & Payment Settlement");
        m_statusLeftLabel->setText("Terminal Status: <b>Online</b> (Cash Register #01)");
        m_statusRightLabel->setText(promoPct > 0.0
            ? QString("● Active Promo: %1% Store Discount Applied").arg(promoPct, 0, 'f', 1)
            : "● Ready for New Checkout");

        m_kpi1Title->setText("CATALOG ITEMS");
        m_kpi1Value->setText(QString::number(totalProducts));
        m_kpi2Title->setText("REGISTER");
        m_kpi2Value->setText("#01 Online");
        m_kpi3Title->setText("CATEGORIES");
        m_kpi3Value->setText(QString::number(catCount));
        m_kpi4Title->setText("STORE PROMO");
        m_kpi4Value->setText(promoPct > 0.0 ? QString("%1% OFF").arg(promoPct, 0, 'f', 1) : "Standard");
    }
}

void DashboardView::rebuildCards() {
    while (QLayoutItem* item = m_cardsGrid->takeAt(0)) {
        if (QWidget* w = item->widget()) {
            w->hide();
            w->setParent(nullptr);
            w->deleteLater();
        }
        delete item;
    }

    if (m_role == "Manager") {
        m_cardsGrid->addWidget(createCard(
            "CATEGORIES", "#2563EB",
            "Category Management",
            "Create and organize product categories with 2-digit prefixes & acronyms synced directly to PCategory.txt.",
            "Manage Categories", "#2563EB",
            [this]() { emit navigateToManagerSection(0); }), 0, 0);

        m_cardsGrid->addWidget(createCard(
            "CATALOG", "#059669",
            "Product Catalog & Barcodes",
            "Add or update products in Product.txt, auto-generate category-linked 6-digit barcodes and Code 39 PNGs.",
            "Manage Products", "#059669",
            [this]() { emit navigateToManagerSection(1); }), 0, 1);

        m_cardsGrid->addWidget(createCard(
            "STOCK", "#D97706",
            "Inventory & Stock Control",
            "Monitor out-of-stock or low-stock items and update warehouse stock quantities with instant disk sync.",
            "Inspect Inventory", "#D97706",
            [this]() { emit navigateToManagerSection(2); }), 0, 2);

        m_cardsGrid->addWidget(createCard(
            "PROMOTIONS", "#7C3AED",
            "Discounts & Seasonal Sales",
            "Configure seasonal campaigns and global special discounts applied automatically across cashier checkouts.",
            "Configure Discounts", "#7C3AED",
            [this]() { emit navigateToManagerSection(3); }), 1, 0);

        m_cardsGrid->addWidget(createCard(
            "ANALYTICS", "#1E3A5F",
            "Sales & Order Reports",
            "Generate revenue summaries, incomplete/completed order logs, date-range filters, and top-selling analytics.",
            "View Reports", "#1E3A5F",
            [this]() { emit navigateToManagerSection(4); }), 1, 1);

        m_cardsGrid->addWidget(createCard(
            "ACCOUNTS", "#0284C7",
            "Staff Account Management",
            "Create, reset passwords, or remove Cashier and Manager accounts stored in Accounts.txt.",
            "Manage Accounts", "#0284C7",
            [this]() { emit navigateToManagerSection(5); }), 1, 2);
    } else {
        m_cardsGrid->addWidget(createCard(
            "CHECKOUT", "#059669",
            "New Order / Checkout",
            "Scan barcodes via keyboard, camera or uploaded image, update cart quantities, and generate customer bills.",
            "Open POS Checkout", "#059669",
            [this]() { emit navigateToCashier(); }), 0, 0);

        m_cardsGrid->addWidget(createCard(
            "HOLD & RESUME", "#D97706",
            "Held & Parked Orders",
            "Park active carts cleanly when a customer steps away, and resume held orders with zero data loss.",
            "View Held Orders", "#D97706",
            [this]() { emit navigateToHeldOrders(); }), 0, 1);

        m_cardsGrid->addWidget(createCard(
            "LOOKUP", "#0284C7",
            "Product & Barcode Lookup",
            "Inspect unit price, tax rate, discount per unit, live stock count, and rendered Code 39 barcode.",
            "Lookup Products", "#0284C7",
            [this]() { emit navigateToProductDescription(); }), 1, 0);

        m_cardsGrid->addWidget(createCard(
            "BILLING", "#1E3A5F",
            "Invoice & Payment Settlement",
            "Preview itemized receipts with product, seasonal, and special discounts, and finalize Cash/Card/Wallet pay.",
            "Open Invoice Preview", "#1E3A5F",
            [this]() { emit navigateToOrders(); }), 1, 1);
    }
}

QFrame* DashboardView::createCard(const QString& tag,
                                  const QString& tagColor,
                                  const QString& title,
                                  const QString& description,
                                  const QString& buttonText,
                                  const QString& btnColor,
                                  std::function<void()> onClick) {
    auto* card = new QFrame(this);
    card->setStyleSheet(
        ".QFrame {"
        "  background-color: #FFFFFF;"
        "  border: 1px solid #E2E8F0;"
        "  border-radius: 10px;"
        "}"
        ".QFrame:hover {"
        "  border: 1px solid #94A3B8;"
        "}"
        "QLabel {"
        "  border: none;"
        "  background: transparent;"
        "  padding: 0px;"
        "}"
    );

    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(20, 18, 20, 18);
    cardLayout->setSpacing(10);

    auto* tagLbl = new QLabel(tag, card);
    tagLbl->setStyleSheet(
        QString("background-color: #F1F5F9; color: %1; font-size: 10px; font-weight: 800;"
                "letter-spacing: 0.8px; padding: 3px 8px; border-radius: 4px;").arg(tagColor)
    );
    tagLbl->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);

    auto* cardTitle = new QLabel(title, card);
    cardTitle->setStyleSheet("font-size: 16px; font-weight: 700; color: #0F172A;");

    auto* cardDesc = new QLabel(description, card);
    cardDesc->setStyleSheet("font-size: 12.5px; color: #475569; line-height: 1.45;");
    cardDesc->setWordWrap(true);

    auto* actionBtn = new QPushButton(buttonText, card);
    actionBtn->setStyleSheet(POSTheme::buttonStyle(btnColor, "#FFFFFF", "", 9, 16, 6, 13));
    actionBtn->setCursor(Qt::PointingHandCursor);
    connect(actionBtn, &QPushButton::clicked, this, onClick);

    cardLayout->addWidget(tagLbl);
    cardLayout->addWidget(cardTitle);
    cardLayout->addWidget(cardDesc);
    cardLayout->addStretch();
    cardLayout->addWidget(actionBtn, 0, Qt::AlignLeft);

    return card;
}
