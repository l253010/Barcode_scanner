#include "ProductBillingService.h"
#include "CategoryStore.h"
#include "BarcodeGenerator.h"
#include <fstream>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <filesystem>
#include <cmath>
#include <set>

#if defined(QT_CORE_LIB) || defined(QT_WIDGETS_LIB)
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#endif

#if defined(QT_GUI_LIB) || defined(QT_WIDGETS_LIB)
#include <QImage>
#include <QPainter>
#include <QFont>
#include <QColor>
#endif

ProductBillingService::ProductBillingService() {
    loadCatalog();
}

ProductBillingService::ProductBillingService(const std::string& catalogFilePath) {
    loadCatalog(catalogFilePath);
}

std::string ProductBillingService::resolveProductFilePath(const std::string& explicitPath) {
    std::vector<std::string> candidates;

    if (!explicitPath.empty()) {
        candidates.push_back(explicitPath);
    }

#if defined(QT_CORE_LIB) || defined(QT_WIDGETS_LIB)
    if (QCoreApplication::instance()) {
        QString appDir = QCoreApplication::applicationDirPath();
        candidates.push_back(QDir(appDir).filePath("../Product.txt").toStdString());
        candidates.push_back(QDir(appDir).filePath("../product_module/Product.txt").toStdString());
        candidates.push_back(QDir(appDir).filePath("../../Product.txt").toStdString());
        candidates.push_back(QDir(appDir).filePath("../../product_module/Product.txt").toStdString());
        candidates.push_back(QDir(appDir).filePath("product_module/Product.txt").toStdString());
        candidates.push_back(QDir(appDir).filePath("Product.txt").toStdString());
    }
#endif

    candidates.push_back("Product.txt");
    candidates.push_back("product_module/Product.txt");
    candidates.push_back("../Product.txt");
    candidates.push_back("../product_module/Product.txt");
    candidates.push_back("../../Product.txt");
    candidates.push_back("../../product_module/Product.txt");

    for (const auto& cand : candidates) {
        std::error_code ec;
        if (std::filesystem::exists(cand, ec) && !std::filesystem::is_directory(cand, ec)) {
            auto can = std::filesystem::canonical(cand, ec);
            if (!ec) return can.string();
            auto abs = std::filesystem::absolute(cand, ec);
            if (!ec) return abs.string();
            return cand;
        }
    }

#if defined(QT_CORE_LIB) || defined(QT_WIDGETS_LIB)
    if (QCoreApplication::instance()) {
        QString appDir = QCoreApplication::applicationDirPath();
        QDir parentDir(appDir);
        parentDir.cdUp();
        if (parentDir.exists("product_module")) {
            return parentDir.filePath("product_module/Product.txt").toStdString();
        }
    }
#endif

    return "Product.txt";
}

bool ProductBillingService::loadCatalog(const std::string& filePath) {
    std::string canonicalPath = resolveProductFilePath(filePath);
    std::string status;
    bool loaded = m_productManager.loadFromFile(canonicalPath, &status);

    if (!loaded || m_productManager.getProductCount() == 0) {
        initFallbackCatalog();
        return false;
    }

    return true;
}

void ProductBillingService::initFallbackCatalog() {
    m_productManager.clear();
    m_productManager.addOrUpdateProduct(ProductBilling::Product(
        "PRD-101", "100001", "MILK-1L", "Organic Whole Milk 1L", "count", 3.49, 0.175, 0.00, 50, "barcodes/barcode_100001.png"));
    m_productManager.addOrUpdateProduct(ProductBilling::Product(
        "PRD-102", "100002", "BREAD-W", "Whole Grain Wheat Bread", "count", 2.89, 0.00, 0.00, 40, "barcodes/barcode_100002.png"));
    m_productManager.addOrUpdateProduct(ProductBilling::Product(
        "PRD-103", "100003", "EGGS-12", "Farm Fresh Large Eggs 12pk", "count", 4.25, 0.2125, 0.00, 30, "barcodes/barcode_100003.png"));
    m_productManager.addOrUpdateProduct(ProductBilling::Product(
        "PRD-104", "123456", "COF-250", "Arabica Dark Roast Coffee 250g", "weight", 7.99, 0.6392, 0.00, 25, "barcodes/barcode_123456.png"));
    m_productManager.addOrUpdateProduct(ProductBilling::Product(
        "PRD-105", "200001", "WAT-500", "Natural Spring Water 500ml", "count", 1.20, 0.00, 0.00, 100, "barcodes/barcode_200001.png"));
    m_productManager.addOrUpdateProduct(ProductBilling::Product(
        "PRD-106", "200002", "PB-500G", "Crunchy Peanut Butter 500g", "count", 4.50, 0.225, 0.00, 20, "barcodes/barcode_200002.png"));
    m_productManager.addOrUpdateProduct(ProductBilling::Product(
        "PRD-107", "300001", "CHOC-100", "Dark Chocolate Bar 100g", "count", 2.50, 0.20, 0.00, 60, "barcodes/barcode_300001.png"));
    m_productManager.addOrUpdateProduct(ProductBilling::Product(
        "PRD-108", "300002", "OIL-750", "Extra Virgin Olive Oil 750ml", "count", 11.99, 0.5995, 0.00, 15, "barcodes/barcode_300002.png"));
    m_productManager.addOrUpdateProduct(ProductBilling::Product(
        "PRD-109", "400001", "RICE-2K", "Basmati Long Grain Rice 2kg", "weight", 8.75, 0.00, 0.00, 35, "barcodes/barcode_400001.png"));
    m_productManager.addOrUpdateProduct(ProductBilling::Product(
        "PRD-110", "500001", "LEMON-33", "Sparkling Lemonade 330ml", "count", 1.75, 0.14, 0.00, 8, "barcodes/barcode_500001.png"));
}

int ProductBillingService::extractNumericId(const std::string& productIdStr) {
    int id = 0;
    for (char c : productIdStr) {
        if (c >= '0' && c <= '9') {
            id = id * 10 + (c - '0');
        }
    }
    return (id > 0) ? id : 100;
}

ProductInfo ProductBillingService::toProductInfo(const ProductBilling::Product& product) {
    ProductInfo info;
    info.id = extractNumericId(product.getProductId());
    info.barcode = product.getBarcode();
    info.acronym = product.getAcronym();
    info.name = product.getName();
    if (!product.getCategory().empty()) {
        info.category = product.getCategory();
    } else {
        info.category = CategoryStore::getCategoryForBarcode(product.getBarcode(), product.getMeasurementUnit());
    }
    info.unit = product.getMeasurementUnit();
    info.unitPrice = product.getPrice();
    info.taxRate = product.getTaxRateFraction();
    info.discountPerUnit = product.getDiscountPerUnit();
    info.availableQuantity = product.getAvailableStock();
    return info;
}

ProductBilling::Product ProductBillingService::toProduct(const ProductInfo& info) {
    std::string pid = "PRD-" + std::to_string(info.id > 0 ? info.id : 100);
    std::string path = "barcodes/barcode_" + info.barcode + ".png";
    return ProductBilling::Product(
        pid,
        info.barcode,
        info.acronym,
        info.name,
        info.unit.empty() ? "count" : info.unit,
        info.unitPrice,
        info.unitPrice * info.taxRate,
        info.discountPerUnit,
        info.availableQuantity,
        path,
        info.category,
        info.name
    );
}

bool ProductBillingService::findProductByBarcode(const std::string& barcode, ProductInfo& outProduct) {
    const ProductBilling::Product* p = m_productManager.findProductByBarcode(barcode);
    if (p) {
        outProduct = toProductInfo(*p);
        return true;
    }
    return false;
}

bool ProductBillingService::findProductById(int id, ProductInfo& outProduct) {
    ProductBilling::DynamicArray<ProductBilling::Product> all = m_productManager.getAllProducts();
    for (int i = 0; i < static_cast<int>(all.size()); ++i) {
        if (extractNumericId(all[i].getProductId()) == id) {
            outProduct = toProductInfo(all[i]);
            return true;
        }
    }
    return false;
}

std::vector<ProductInfo> ProductBillingService::getAllProducts() {
    std::vector<ProductInfo> result;
    ProductBilling::DynamicArray<ProductBilling::Product> all = m_productManager.getAllProducts();
    result.reserve(all.size());
    for (int i = 0; i < static_cast<int>(all.size()); ++i) {
        result.push_back(toProductInfo(all[i]));
    }
    return result;
}

void ProductBillingService::setSeasonalDiscount(double percent, const std::string& seasonName) {
    m_seasonalDiscountPercent = std::clamp(percent, 0.0, 100.0);
    m_activeSeasonName = (m_seasonalDiscountPercent > 0.0) ? seasonName : "";
}

void ProductBillingService::setSpecialDiscount(double percent) {
    m_specialDiscountPercent = std::clamp(percent, 0.0, 100.0);
}

double ProductBillingService::getTotalBillDiscountPercent() const {
    return std::min(100.0, std::max(0.0, m_seasonalDiscountPercent) + std::max(0.0, m_specialDiscountPercent));
}

BillInfo ProductBillingService::generateBill(const std::string& customerName,
                                             const std::string& customerContact,
                                             const std::vector<OrderItem>& items) {
    BillInfo billInfo;
    std::ostringstream billStream;
    billStream << "BILL-2026-" << std::setw(4) << std::setfill('0') << m_billCounter++;
    billInfo.billId = billStream.str();

    std::ostringstream orderStream;
    orderStream << "ORD-" << m_orderCounter++;
    billInfo.orderId = orderStream.str();

    billInfo.customerName = customerName.empty() ? "Walk-in Customer" : customerName;
    billInfo.customerContact = customerContact.empty() ? "N/A" : customerContact;

    auto now = std::chrono::system_clock::now();
    std::time_t now_c = std::chrono::system_clock::to_time_t(now);
    std::tm tm_buf;
#if defined(_WIN32)
    localtime_s(&tm_buf, &now_c);
#else
    localtime_r(&now_c, &tm_buf);
#endif
    std::ostringstream timeStream;
    timeStream << std::put_time(&tm_buf, "%Y-%m-%d %H:%M:%S");
    billInfo.timestamp = timeStream.str();

    billInfo.items = items;

    ProductBilling::Bill bill(billInfo.billId);
    for (const auto& item : items) {
        const ProductBilling::Product* catalogProduct = m_productManager.findProductByBarcode(item.product.barcode);
        ProductBilling::Product itemProduct = catalogProduct ? *catalogProduct : toProduct(item.product);
        double itemDiscount = item.getTotalDiscount();
        bill.addItem(itemProduct, item.quantity, itemDiscount);
    }

    double combinedDiscountPct = getTotalBillDiscountPercent();
    if (combinedDiscountPct > 0.0) {
        bill.setBillDiscount(ProductBilling::DiscountType::PERCENTAGE, combinedDiscountPct);
    }

    billInfo.totalWithoutTax = bill.calculateSubtotal();
    double billLevelDisc = bill.calculateBillDiscount();
    double sumPct = m_seasonalDiscountPercent + m_specialDiscountPercent;
    if (billLevelDisc > 0.0 && sumPct > 0.0) {
        double seasonalShare = m_seasonalDiscountPercent / sumPct;
        billInfo.seasonalDiscount = std::round((billLevelDisc * seasonalShare) * 100.0) / 100.0;
        billInfo.specialDiscount  = std::round((billLevelDisc - billInfo.seasonalDiscount) * 100.0) / 100.0;
    } else {
        billInfo.seasonalDiscount = 0.0;
        billInfo.specialDiscount  = 0.0;
    }

    billInfo.totalDiscount   = bill.calculateTotalDiscount();
    billInfo.totalTax        = bill.calculateTotalTax();
    billInfo.totalPayable    = bill.calculateFinalPayable();
    if (billInfo.totalPayable < 0.0) {
        billInfo.totalPayable = 0.0;
    }

    billInfo.paymentStatus = "Pending";
    billInfo.paymentMode = "Cash";
    billInfo.paymentMerchant = "Cash Register Drawer #01";

    return billInfo;
}

bool ProductBillingService::saveCatalog(std::string* errorMsg) {
    std::string primaryPath = m_productManager.getLastLoadedFilePath();
    if (primaryPath.empty()) {
        primaryPath = resolveProductFilePath();
    }

    std::string status;
    if (!m_productManager.saveToFile(primaryPath, &status)) {
        if (errorMsg) *errorMsg = status;
        return false;
    }

    std::vector<std::string> secondaryCandidates;
#if defined(QT_CORE_LIB) || defined(QT_WIDGETS_LIB)
    if (QCoreApplication::instance()) {
        QString appDir = QCoreApplication::applicationDirPath();
        secondaryCandidates.push_back(QDir(appDir).filePath("Product.txt").toStdString());
        secondaryCandidates.push_back(QDir(appDir).filePath("../Product.txt").toStdString());
        secondaryCandidates.push_back(QDir(appDir).filePath("../product_module/Product.txt").toStdString());
        secondaryCandidates.push_back(QDir(appDir).filePath("../../Product.txt").toStdString());
        secondaryCandidates.push_back(QDir(appDir).filePath("../../product_module/Product.txt").toStdString());
    }
#endif
    secondaryCandidates.push_back("Product.txt");
    secondaryCandidates.push_back("product_module/Product.txt");
    secondaryCandidates.push_back("build/Product.txt");
    secondaryCandidates.push_back("../Product.txt");
    secondaryCandidates.push_back("../product_module/Product.txt");

    std::set<std::string> syncedPaths;
    std::error_code ecPrim;
    auto primCan = std::filesystem::weakly_canonical(primaryPath, ecPrim);
    if (!ecPrim) syncedPaths.insert(primCan.string());

    for (const auto& secPath : secondaryCandidates) {
        std::error_code ecSec;
        if (std::filesystem::exists(secPath, ecSec) && !std::filesystem::is_directory(secPath, ecSec)) {
            auto secCan = std::filesystem::weakly_canonical(secPath, ecSec);
            std::string key = (!ecSec) ? secCan.string() : secPath;
            if (!syncedPaths.count(key)) {
                syncedPaths.insert(key);
                m_productManager.saveToFile(secPath, nullptr);
            }
        }
    }

    if (errorMsg) *errorMsg = status;
    return true;
}

bool ProductBillingService::generateBarcodePng(const std::string& barcode, std::string* errorMsg) {
#if defined(QT_GUI_LIB) || defined(QT_WIDGETS_LIB)
    ValidationResult val = BarcodeGenerator::validate(barcode);
    if (!val.valid) {
        if (errorMsg) *errorMsg = val.message;
        return false;
    }

    std::vector<BarElement> elements = BarcodeGenerator::encode(barcode);
    int totalUnits = 0;
    for (const auto& el : elements) {
        totalUnits += el.width;
    }
    if (totalUnits <= 0) return false;

    const int unitPx = 3;
    const int marginX = 28;
    const int barTop = 14;
    const int barHeight = 96;
    const int imgWidth = totalUnits * unitPx + 2 * marginX;
    const int imgHeight = barTop + barHeight + 30;

    QImage image(imgWidth, imgHeight, QImage::Format_RGB32);
    image.fill(Qt::white);

    QPainter painter(&image);
    int x = marginX;
    for (const auto& el : elements) {
        int w = el.width * unitPx;
        if (el.isBar) {
            painter.fillRect(x, barTop, w, barHeight, Qt::black);
        }
        x += w;
    }

    painter.setPen(Qt::black);
    QFont font("Arial", 11, QFont::Bold);
    font.setLetterSpacing(QFont::AbsoluteSpacing, 3);
    painter.setFont(font);
    painter.drawText(QRect(0, barTop + barHeight + 4, imgWidth, 22),
                     Qt::AlignCenter,
                     QString("*%1*").arg(QString::fromStdString(barcode)));
    painter.end();

    std::vector<std::string> dirs;
#if defined(QT_CORE_LIB) || defined(QT_WIDGETS_LIB)
    if (QCoreApplication::instance()) {
        QString appDir = QCoreApplication::applicationDirPath();
        dirs.push_back(QDir(appDir).filePath("barcodes").toStdString());
        QDir up1(appDir);
        if (up1.cdUp()) {
            if (up1.exists("CMakeLists.txt") || up1.exists("product_module")) {
                dirs.push_back(up1.filePath("barcodes").toStdString());
                if (up1.exists("product_module")) {
                    dirs.push_back(up1.filePath("product_module/barcodes").toStdString());
                }
            } else if (up1.cdUp() && (up1.exists("CMakeLists.txt") || up1.exists("product_module"))) {
                dirs.push_back(up1.filePath("barcodes").toStdString());
                if (up1.exists("product_module")) {
                    dirs.push_back(up1.filePath("product_module/barcodes").toStdString());
                }
            }
        }
    }
#endif
    std::error_code ec;
    if (std::filesystem::exists("barcodes", ec) || std::filesystem::exists("CMakeLists.txt", ec)) {
        dirs.push_back("barcodes");
    }
    if (std::filesystem::exists("product_module", ec)) {
        dirs.push_back("product_module/barcodes");
    }
    if (dirs.empty()) dirs.push_back("barcodes");

    bool anySaved = false;
    std::set<std::string> written;
    std::string filename = "barcode_" + barcode + ".png";
    for (const auto& d : dirs) {
        std::filesystem::create_directories(d, ec);
        std::string fullPath = (std::filesystem::path(d) / filename).string();
        auto can = std::filesystem::weakly_canonical(fullPath, ec);
        std::string key = (!ec) ? can.string() : fullPath;
        if (written.count(key)) continue;
        written.insert(key);
        if (image.save(QString::fromStdString(fullPath), "PNG")) {
            anySaved = true;
        }
    }
    if (!anySaved && errorMsg) {
        *errorMsg = "Could not save barcode PNG file.";
    }
    return anySaved;
#else
    (void)barcode;
    (void)errorMsg;
    return true;
#endif
}

bool ProductBillingService::updateProductStock(const std::string& barcode, int newStock, std::string* errorMsg) {
    if (newStock < 0) {
        if (errorMsg) *errorMsg = "Stock quantity cannot be negative.";
        return false;
    }

    const ProductBilling::Product* prod = m_productManager.findProductByBarcode(barcode);
    if (!prod) {
        if (errorMsg) *errorMsg = "Product with barcode '" + barcode + "' not found in catalog.";
        return false;
    }

    int oldStock = prod->getAvailableStock();
    if (oldStock == newStock) {
        return true;
    }

    if (!m_productManager.setStock(barcode, newStock, errorMsg)) {
        return false;
    }

    std::string saveErr;
    if (!saveCatalog(&saveErr)) {
        m_productManager.setStock(barcode, oldStock);
        if (errorMsg) {
            *errorMsg = "Failed to persist stock update to disk: " + saveErr + " (In-memory update rolled back).";
        }
        return false;
    }

    return true;
}

bool ProductBillingService::addProduct(const ProductInfo& product, std::string* errorMsg) {
    if (product.barcode.empty() || product.name.empty()) {
        if (errorMsg) *errorMsg = "Barcode and product name cannot be empty.";
        return false;
    }
    ProductBilling::Product p = toProduct(product);
    if (!m_productManager.addOrUpdateProduct(p)) {
        if (errorMsg) *errorMsg = "Failed to add product to catalog.";
        return false;
    }
    std::string pngErr;
    generateBarcodePng(product.barcode, &pngErr);
    return saveCatalog(errorMsg);
}

bool ProductBillingService::commitOrderStock(const BillInfo& bill, std::string* errorMsg) {
    if (bill.items.empty()) {
        return true;
    }

    if (bill.paymentStatus == "Paid") {
        return true;
    }

    for (const auto& item : bill.items) {
        const ProductBilling::Product* prod = m_productManager.findProductByBarcode(item.product.barcode);
        if (!prod) {
            if (errorMsg) *errorMsg = "Product with barcode '" + item.product.barcode + "' not found in catalog.";
            return false;
        }
        if (!prod->hasSufficientStock(item.quantity)) {
            if (errorMsg) {
                *errorMsg = "Insufficient stock for '" + prod->getName() +
                            "'. Requested: " + std::to_string(item.quantity) +
                            ", Available: " + std::to_string(prod->getAvailableStock()) + ".";
            }
            return false;
        }
    }

    struct RollbackItem {
        std::string barcode;
        int previousStock;
    };
    std::vector<RollbackItem> history;
    history.reserve(bill.items.size());

    for (const auto& item : bill.items) {
        const ProductBilling::Product* prod = m_productManager.findProductByBarcode(item.product.barcode);
        if (prod) {
            history.push_back({item.product.barcode, prod->getAvailableStock()});
        }
    }

    for (const auto& item : bill.items) {
        if (!m_productManager.reduceStock(item.product.barcode, item.quantity, errorMsg)) {
            for (const auto& entry : history) {
                m_productManager.setStock(entry.barcode, entry.previousStock);
            }
            return false;
        }
    }

    std::string saveErr;
    if (!saveCatalog(&saveErr)) {
        for (const auto& entry : history) {
            m_productManager.setStock(entry.barcode, entry.previousStock);
        }
        if (errorMsg) {
            *errorMsg = "Persistence failed: " + saveErr + " (In-memory stock was rolled back).";
        }
        return false;
    }

    return true;
}
