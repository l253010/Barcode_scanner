#include "ProductDescriptionView.h"
#include "Theme.h"
#include "BarcodeDecoder.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QPainter>
#include <QMessageBox>
#include <QFileDialog>

// ============================================================================
// BarcodeDisplayWidget Implementation
// ============================================================================

BarcodeDisplayWidget::BarcodeDisplayWidget(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(115);
    setStyleSheet("background-color: #FFFFFF; border: 1px solid #D1D5DB; border-radius: 4px;");
}

void BarcodeDisplayWidget::setBarcode(const std::string& code) {
    m_code = code;
    ValidationResult val = BarcodeGenerator::validate(code);
    if (val.valid) {
        m_elements = BarcodeGenerator::encode(code);
        m_hasData = true;
    } else {
        m_elements.clear();
        m_hasData = false;
    }
    update();
}

void BarcodeDisplayWidget::clear() {
    m_code.clear();
    m_elements.clear();
    m_hasData = false;
    update();
}

void BarcodeDisplayWidget::paintEvent(QPaintEvent* /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, false);

    painter.fillRect(rect(), QColor("#FFFFFF"));
    painter.setPen(QColor("#D1D5DB"));
    painter.drawRect(0, 0, width() - 1, height() - 1);

    if (!m_hasData || m_elements.empty()) {
        painter.setPen(QColor("#9CA3AF"));
        painter.setFont(QFont("Arial", 11));
        painter.drawText(rect(), Qt::AlignCenter, "No barcode data available");
        return;
    }

    int totalUnits = 0;
    for (const auto& elem : m_elements) {
        totalUnits += elem.width;
    }

    int marginX = 24;
    int availableWidth = width() - (2 * marginX);
    if (availableWidth < 100) availableWidth = 100;

    double unitWidth = static_cast<double>(availableWidth) / static_cast<double>(totalUnits);
    if (unitWidth < 1.0) unitWidth = 1.0;

    double currentX = (width() - (totalUnits * unitWidth)) / 2.0;
    if (currentX < marginX) currentX = marginX;

    int barTop = 15;
    int barHeight = height() - 42;

    for (const auto& elem : m_elements) {
        double w = elem.width * unitWidth;
        if (elem.isBar) {
            painter.fillRect(QRectF(currentX, barTop, w, barHeight), QColor("#000000"));
        } else {
            painter.fillRect(QRectF(currentX, barTop, w, barHeight), QColor("#FFFFFF"));
        }
        currentX += w;
    }

    painter.setPen(QColor("#1F2937"));
    QFont font("Arial", 12, QFont::Bold);
    font.setLetterSpacing(QFont::AbsoluteSpacing, 3);
    painter.setFont(font);

    QRect textRect(0, height() - 25, width(), 20);
    painter.drawText(textRect, Qt::AlignCenter, QString("*%1*").arg(QString::fromStdString(m_code)));
}

// ============================================================================
// ProductDescriptionView Implementation
// ============================================================================

ProductDescriptionView::ProductDescriptionView(IProductService* productService, ICameraScannerService* cameraService, QWidget* parent)
    : QWidget(parent), m_productService(productService), m_cameraService(cameraService) {
    setupUi();
    populateDropdown();
    if (m_productService && !m_productService->getAllProducts().empty()) {
        displayProduct(m_productService->getAllProducts().front().barcode);
    }
}

void ProductDescriptionView::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(28, 24, 28, 24);
    mainLayout->setSpacing(20);

    // Header
    auto* headerLayout = new QHBoxLayout();
    auto* titleCol = new QVBoxLayout();
    auto* titleLabel = new QLabel("Product Description & Specification", this);
    titleLabel->setStyleSheet("font-size: 20px; font-weight: bold; color: #1E3A5F;");
    auto* subtitleLabel = new QLabel("Lookup detailed product data, inventory stock, and barcode verification", this);
    subtitleLabel->setStyleSheet("font-size: 13px; color: #4B5563;");
    titleCol->addWidget(titleLabel);
    titleCol->addWidget(subtitleLabel);

    m_backBtn = new QPushButton("← Back to Cashier", this);
    m_backBtn->setCursor(Qt::PointingHandCursor);
    m_backBtn->setStyleSheet(POSTheme::buttonStyle("#FFFFFF", "#1E3A5F", "#CBD5E1", 8, 16, 6, 13));
    connect(m_backBtn, &QPushButton::clicked, this, &ProductDescriptionView::backToCashierRequested);

    headerLayout->addLayout(titleCol);
    headerLayout->addStretch();
    headerLayout->addWidget(m_backBtn);
    mainLayout->addLayout(headerLayout);

    // Barcode Lookup Card
    auto* lookupCard = new QFrame(this);
    lookupCard->setStyleSheet(POSTheme::cardStyle("#FFFFFF", "#E2E8F0", 10));
    auto* lookupLayout = new QVBoxLayout(lookupCard);
    lookupLayout->setContentsMargins(16, 14, 16, 14);
    lookupLayout->setSpacing(10);

    auto* lookupRow = new QHBoxLayout();
    lookupRow->setSpacing(12);

    auto* lookupTitle = new QLabel("Barcode Lookup:", lookupCard);
    lookupTitle->setStyleSheet("font-weight: bold; color: #1E3A5F; font-size: 13px;");

    m_lookupInput = new QLineEdit(lookupCard);
    m_lookupInput->setPlaceholderText("Enter 6-digit barcode (e.g. 100001)...");
    m_lookupInput->setStyleSheet(
        "background-color: #FFFFFF !important;"
        "color: #111827 !important;"
        "border: 1px solid #D1D5DB;"
        "border-radius: 4px;"
        "padding: 7px 12px;"
        "font-size: 13px;"
    );

    auto* lookupBtn = new QPushButton("Lookup", lookupCard);
    lookupBtn->setStyleSheet(
        "QPushButton {"
        "  background-color: #1E3A5F;"
        "  color: white;"
        "  font-weight: 600;"
        "  padding: 7px 18px;"
        "  border-radius: 4px;"
        "  border: none;"
        "}"
        "QPushButton:hover { background-color: #2B4C7E; }"
    );
    connect(lookupBtn, &QPushButton::clicked, this, &ProductDescriptionView::onLookupClicked);
    connect(m_lookupInput, &QLineEdit::returnPressed, this, &ProductDescriptionView::onLookupClicked);

    auto* scanCameraBtn = new QPushButton("Scan with Camera", lookupCard);
    scanCameraBtn->setStyleSheet(
        "QPushButton {"
        "  background-color: #166534;"
        "  color: white;"
        "  font-weight: 600;"
        "  padding: 7px 14px;"
        "  border-radius: 4px;"
        "  border: none;"
        "}"
        "QPushButton:hover { background-color: #15803D; }"
    );
    connect(scanCameraBtn, &QPushButton::clicked, this, &ProductDescriptionView::onScanCameraClicked);

    auto* uploadImgBtn = new QPushButton("Upload Image...", lookupCard);
    uploadImgBtn->setStyleSheet(
        "QPushButton {"
        "  background-color: #FFFFFF;"
        "  border: 1px solid #1E3A5F;"
        "  color: #1E3A5F;"
        "  font-weight: 600;"
        "  padding: 7px 14px;"
        "  border-radius: 4px;"
        "}"
        "QPushButton:hover { background-color: #EFF6FF; }"
    );
    connect(uploadImgBtn, &QPushButton::clicked, this, &ProductDescriptionView::onUploadBarcodeImageClicked);

    auto* selectLabel = new QLabel("Or Select Product:", lookupCard);
    selectLabel->setStyleSheet("color: #4B5563; font-weight: 600; font-size: 13px;");

    m_productCombo = new QComboBox(lookupCard);
    m_productCombo->setStyleSheet(
        "background-color: #FFFFFF !important;"
        "color: #111827 !important;"
        "border: 1px solid #D1D5DB;"
        "border-radius: 4px;"
        "padding: 6px 12px;"
        "font-size: 13px;"
    );
    connect(m_productCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ProductDescriptionView::onProductDropdownChanged);

    lookupRow->addWidget(lookupTitle);
    lookupRow->addWidget(m_lookupInput, 2);
    lookupRow->addWidget(lookupBtn);
    lookupRow->addWidget(scanCameraBtn);
    lookupRow->addWidget(uploadImgBtn);
    lookupRow->addWidget(selectLabel);
    lookupRow->addWidget(m_productCombo, 3);
    lookupLayout->addLayout(lookupRow);

    m_lookupStatusLabel = new QLabel("Select a product from the list or enter a barcode above.", lookupCard);
    m_lookupStatusLabel->setStyleSheet("font-size: 12px; color: #4B5563;");
    lookupLayout->addWidget(m_lookupStatusLabel);

    mainLayout->addWidget(lookupCard);

    // Detail Panel
    auto* detailCard = new QFrame(this);
    detailCard->setStyleSheet(POSTheme::cardStyle("#FFFFFF", "#E2E8F0", 10));
    auto* detailLayout = new QVBoxLayout(detailCard);
    detailLayout->setContentsMargins(24, 20, 24, 20);
    detailLayout->setSpacing(16);

    auto* grid = new QGridLayout();
    grid->setHorizontalSpacing(24);
    grid->setVerticalSpacing(12);
    grid->setColumnStretch(1, 1);
    grid->setColumnStretch(3, 1);

    // Create labels with detailCard as their direct parent to prevent any z-order or clipping issues
    auto makeField = [detailCard, grid](const QString& title, QLabel*& valLabel, int row, int col) {
        auto* tLabel = new QLabel(title, detailCard);
        tLabel->setMinimumWidth(150);
        tLabel->setStyleSheet("font-weight: 600; color: #4B5563; font-size: 13px; background: transparent;");
        
        valLabel = new QLabel("-", detailCard);
        valLabel->setStyleSheet("font-size: 14px; color: #111827; font-weight: 600; background: transparent;");
        valLabel->setWordWrap(true);
        
        grid->addWidget(tLabel, row, col * 2);
        grid->addWidget(valLabel, row, col * 2 + 1);
    };

    makeField("Product Name:",          m_nameLabel,      0, 0);
    makeField("Product Barcode:",       m_barcodeLabel,   0, 1);
    makeField("Product Acronym:",       m_acronymLabel,   1, 0);
    makeField("Category:",              m_categoryLabel,  1, 1);
    makeField("Product ID:",            m_idLabel,        2, 0);
    makeField("Measurement Unit:",      m_unitLabel,      2, 1);
    makeField("Unit Price (Rs.):",      m_priceLabel,     3, 0);
    makeField("Discount / Unit (Rs.):", m_discountLabel,  3, 1);
    makeField("Tax Rate (%):",          m_taxLabel,       4, 0);
    makeField("Available Stock:",       m_stockLabel,     4, 1);

    detailLayout->addLayout(grid);

    // Barcode Verification Section
    auto* barcodeSectionTitle = new QLabel("Product Barcode Verification:", detailCard);
    barcodeSectionTitle->setStyleSheet("font-weight: bold; color: #1E3A5F; font-size: 13px; margin-top: 8px; background: transparent;");
    detailLayout->addWidget(barcodeSectionTitle);

    m_barcodeWidget = new BarcodeDisplayWidget(detailCard);
    detailLayout->addWidget(m_barcodeWidget);

    // Action button
    m_addToCartBtn = new QPushButton("+ Add this Product to Current Cart", detailCard);
    m_addToCartBtn->setCursor(Qt::PointingHandCursor);
    m_addToCartBtn->setStyleSheet(POSTheme::buttonStyle("#059669", "#FFFFFF", "", 10, 22, 6, 13));
    connect(m_addToCartBtn, &QPushButton::clicked, this, &ProductDescriptionView::onAddToCartClicked);
    detailLayout->addWidget(m_addToCartBtn, 0, Qt::AlignLeft);

    mainLayout->addWidget(detailCard);
    mainLayout->addStretch();
}

void ProductDescriptionView::refreshCatalog() {
    if (!m_productCombo) return;
    std::string prevBarcode = m_currentProduct.barcode;
    m_productCombo->blockSignals(true);
    populateDropdown();
    m_productCombo->blockSignals(false);
    if (!prevBarcode.empty()) {
        ProductInfo prod;
        if (m_productService && m_productService->findProductByBarcode(prevBarcode, prod)) {
            displayProduct(prevBarcode);
        }
    }
}

void ProductDescriptionView::setManagerMode(bool isManager) {
    m_managerMode = isManager;
    if (m_addToCartBtn) {
        m_addToCartBtn->setVisible(!isManager);
    }
    if (m_backBtn) {
        m_backBtn->setText(isManager ? "← Back to Product Catalog" : "← Back to Cashier");
    }
}

void ProductDescriptionView::populateDropdown() {
    m_productCombo->clear();
    m_productCombo->addItem("-- Select from Catalog --");
    if (!m_productService) return;

    for (const auto& prod : m_productService->getAllProducts()) {
        m_productCombo->addItem(
            QString::fromStdString(prod.barcode + " - " + prod.name),
            QVariant(QString::fromStdString(prod.barcode))
        );
    }
}

void ProductDescriptionView::onLookupClicked() {
    QString codeStr = m_lookupInput->text().trimmed();
    if (codeStr.isEmpty()) {
        m_lookupStatusLabel->setText("<font color='#DC2626'>Please enter a 6-digit barcode to lookup.</font>");
        return;
    }

    displayProduct(codeStr.toStdString());
}

void ProductDescriptionView::onScanCameraClicked() {
    if (!m_cameraService) {
        QMessageBox::warning(this, "Camera Service", "Camera scanning service is not available.");
        return;
    }

    m_lookupStatusLabel->setText("<font color='#166534'><b>[Camera Scanner Active]</b></font> Position barcode in front of camera...");
    BarcodeScanResult res = m_cameraService->captureAndScan();
    if (res.success) {
        m_lookupInput->setText(QString::fromStdString(res.barcode));
        displayProduct(res.barcode);
        m_lookupStatusLabel->setText(QString("<font color='#166534'>Camera successfully scanned barcode: <b>%1</b></font>")
                                     .arg(QString::fromStdString(res.barcode)));
    } else if (!res.errorMessage.empty()) {
        if (res.errorMessage.find("Scan Cancelled") != std::string::npos ||
            res.errorMessage.find("closed by user") != std::string::npos) {
            m_lookupStatusLabel->setText("<font color='#6B7280'>Camera scanner closed.</font>");
            return;
        }
        if (res.errorMessage.find("OpenCV was not found") != std::string::npos ||
            res.errorMessage.find("not available") != std::string::npos) {
            QMessageBox::information(
                this,
                "Camera Barcode Scanner",
                QString("<b>Live Camera Scanner Dependency Notice</b><br><br>"
                        "Live webcam scanning requires the OpenCV library (version 4.x), "
                        "which was not present on this machine during build.<br><br>"
                        "<b>To enable live camera scanning:</b><br>"
                        "• <b>macOS:</b> Install via Homebrew:<br>"
                        "&nbsp;&nbsp;<code>brew install opencv</code><br><br>"
                        "• <b>Windows:</b> Extract OpenCV and set the <code>OpenCV_DIR</code> environment variable:<br>"
                        "&nbsp;&nbsp;<code>set OpenCV_DIR=C:\\opencv\\build</code><br><br>"
                        "Then rebuild the project with CMake.<br><br>"
                        "<b>Alternative Scanning Methods:</b><br>"
                        "You can use the <b>'Upload Image...'</b> button to scan barcode files (PNG/BMP/JPG) "
                        "or select from the dropdown.")
            );
        }
        m_lookupStatusLabel->setText(QString("<font color='#DC2626'>%1</font>").arg(QString::fromStdString(res.errorMessage)));
    } else {
        m_lookupStatusLabel->setText("Scan cancelled.");
    }
}

void ProductDescriptionView::onUploadBarcodeImageClicked() {
    QString fileName = QFileDialog::getOpenFileName(
        this,
        "Select Barcode Image to Scan",
        QString(),
        "Barcode Images (*.png *.bmp *.jpg *.jpeg);;All Files (*.*)"
    );
    if (fileName.isEmpty()) return;

    DecodeResult dec = BarcodeDecoder::decodeImage(fileName.toStdString());
    if (dec.success) {
        m_lookupInput->setText(QString::fromStdString(dec.code));
        displayProduct(dec.code);
        m_lookupStatusLabel->setText(QString("<font color='#166534'><b>[Image Decoded]</b> Successfully scanned barcode: <b>%1</b> from image file.</font>")
                                     .arg(QString::fromStdString(dec.code)));
    } else {
        QMessageBox::warning(
            this,
            "Barcode Decoding Failed",
            QString("Could not decode Code 39 barcode from image:\n\n%1\n\nEnsure image is clear and contains a valid Code 39 barcode.")
                .arg(QString::fromStdString(dec.errorMessage))
        );
        m_lookupStatusLabel->setText(QString("<font color='#DC2626'>Failed to decode image: %1</font>").arg(QString::fromStdString(dec.errorMessage)));
    }
}

void ProductDescriptionView::onProductDropdownChanged(int index) {
    if (index <= 0) return;
    QString codeStr = m_productCombo->itemData(index).toString();
    if (!codeStr.isEmpty()) {
        displayProduct(codeStr.toStdString());
    }
}

void ProductDescriptionView::displayProduct(const std::string& barcode) {
    if (!m_productService) return;

    ValidationResult val = BarcodeGenerator::validate(barcode);
    if (!val.valid) {
        m_lookupStatusLabel->setText(QString("<font color='#DC2626'>Invalid barcode format: %1</font>")
                                     .arg(QString::fromStdString(val.message)));
        return;
    }

    ProductInfo prod;
    if (m_productService->findProductByBarcode(barcode, prod)) {
        m_currentProduct = prod;
        updateFields(prod);
        m_lookupStatusLabel->setText(QString("<font color='#166534'>Displaying product specifications for <b>%1</b></font>")
                                     .arg(QString::fromStdString(prod.name)));
    } else {
        m_lookupStatusLabel->setText(QString("<font color='#DC2626'>Barcode '%1' not found in store database.</font>")
                                     .arg(QString::fromStdString(barcode)));
    }
}

void ProductDescriptionView::updateFields(const ProductInfo& prod) {
    m_nameLabel->setText(QString::fromStdString(prod.name));
    m_barcodeLabel->setText(QString::fromStdString(prod.barcode));
    m_acronymLabel->setText(QString::fromStdString(prod.acronym));
    m_categoryLabel->setText(prod.category.empty() ? "General Retail" : QString::fromStdString(prod.category));
    m_idLabel->setText(QString::number(prod.id));
    m_unitLabel->setText(QString::fromStdString(prod.unit));
    m_priceLabel->setText(QString("Rs. %1").arg(prod.unitPrice, 0, 'f', 2));
    m_discountLabel->setText(QString("Rs. %1").arg(prod.discountPerUnit, 0, 'f', 2));
    m_taxLabel->setText(QString("%1%").arg(prod.taxRate * 100.0, 0, 'f', 1));
    m_stockLabel->setText(QString("%1 %2(s) available in store")
                          .arg(prod.availableQuantity)
                          .arg(QString::fromStdString(prod.unit)));

    m_barcodeWidget->setBarcode(prod.barcode);
}

void ProductDescriptionView::onAddToCartClicked() {
    if (m_currentProduct.id > 0) {
        emit addProductToCart(m_currentProduct);
        QMessageBox::information(this, "Added to Order",
                                 QString("Added 1x '%1' to the active cart.")
                                 .arg(QString::fromStdString(m_currentProduct.name)));
    }
}
