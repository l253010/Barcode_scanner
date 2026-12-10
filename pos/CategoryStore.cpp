#include "CategoryStore.h"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <algorithm>
#include <cctype>
#include <set>

#if defined(QT_CORE_LIB) || defined(QT_WIDGETS_LIB)
#include <QCoreApplication>
#include <QDir>
#endif

namespace {

std::string trimStr(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n')) {
        ++start;
    }
    if (start == s.size()) return "";
    size_t end = s.size() - 1;
    while (end > start && (s[end] == ' ' || s[end] == '\t' || s[end] == '\r' || s[end] == '\n')) {
        --end;
    }
    return s.substr(start, end - start + 1);
}

std::string toLowerCopy(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::string defaultDescFor(const std::string& id, const std::string& name, const std::string& acronym) {
    if (id == "10") return "Fresh dairy products & chilled essentials";
    if (id == "20") return "Baked goods & fresh breads";
    if (id == "30") return "Grain staples, rice & flour";
    if (id == "40") return "Drinks, water, coffee & juices";
    if (id == "50") return "Canned and packaged retail items";
    if (id == "60") return "Bulk purchased pantry staples";
    return name + " (" + acronym + ")";
}

std::vector<CategoryEntry> defaultCategories() {
    return {
        {"10", "Dairy & Milk",   "DAIRY", defaultDescFor("10", "Dairy & Milk",   "DAIRY")},
        {"20", "Bakery & Bread", "BREAD", defaultDescFor("20", "Bakery & Bread", "BREAD")},
        {"30", "Grains & Rice",  "GRAIN", defaultDescFor("30", "Grains & Rice",  "GRAIN")},
        {"40", "Beverages",      "BEV",   defaultDescFor("40", "Beverages",      "BEV")},
        {"50", "Packaged Goods", "PACK",  defaultDescFor("50", "Packaged Goods", "PACK")},
        {"60", "Bulk & Staples", "BULK",  defaultDescFor("60", "Bulk & Staples", "BULK")}
    };
}

std::vector<std::string> getCandidateCategoryPaths() {
    std::vector<std::string> candidates;
#if defined(QT_CORE_LIB) || defined(QT_WIDGETS_LIB)
    if (QCoreApplication::instance()) {
        QString appDir = QCoreApplication::applicationDirPath();
        candidates.push_back(QDir(appDir).filePath("../PCategory.txt").toStdString());
        candidates.push_back(QDir(appDir).filePath("../product_module/PCategory.txt").toStdString());
        candidates.push_back(QDir(appDir).filePath("../../PCategory.txt").toStdString());
        candidates.push_back(QDir(appDir).filePath("../../product_module/PCategory.txt").toStdString());
        candidates.push_back(QDir(appDir).filePath("PCategory.txt").toStdString());
    }
#endif
    candidates.push_back("PCategory.txt");
    candidates.push_back("product_module/PCategory.txt");
    candidates.push_back("../PCategory.txt");
    candidates.push_back("../product_module/PCategory.txt");
    return candidates;
}

std::string resolveExistingCategoryPath() {
    for (const auto& cand : getCandidateCategoryPaths()) {
        std::error_code ec;
        if (std::filesystem::exists(cand, ec) && !std::filesystem::is_directory(cand, ec)) {
            auto can = std::filesystem::canonical(cand, ec);
            return (!ec) ? can.string() : cand;
        }
    }
    return "";
}

bool writeCategoryFile(const std::string& path, const std::vector<CategoryEntry>& categories) {
    std::error_code ec;
    auto parent = std::filesystem::path(path).parent_path();
    if (!parent.empty()) {
        std::filesystem::create_directories(parent, ec);
    }
    std::ofstream out(path, std::ios::trunc);
    if (!out.is_open()) return false;

    for (const auto& c : categories) {
        std::string acr = c.acronym.empty() ? CategoryStore::makeAcronymFromName(c.name) : c.acronym;
        out << c.id << " " << c.name << " " << acr << " #\n";
    }
    out.flush();
    return out.good();
}

} // namespace

std::string CategoryStore::makeAcronymFromName(const std::string& name) {
    std::string acr;
    for (char ch : name) {
        if (std::isalnum(static_cast<unsigned char>(ch))) {
            acr.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
            if (acr.size() >= 6) break;
        }
    }
    if (acr.empty()) acr = "CAT";
    return acr;
}

std::vector<CategoryEntry> CategoryStore::loadCategories(std::string* resolvedPathOut) {
    std::string path = resolveExistingCategoryPath();
    if (resolvedPathOut) *resolvedPathOut = path;

    std::vector<CategoryEntry> loaded;
    if (!path.empty()) {
        std::ifstream in(path);
        std::string line;
        while (std::getline(in, line)) {
            std::string t = trimStr(line);
            if (t.empty()) continue;
            if (t[0] == '#' && t.back() != '#') continue;
            if (t.back() == '#') {
                t = trimStr(t.substr(0, t.size() - 1));
            }
            std::istringstream iss(t);
            std::vector<std::string> tokens;
            std::string tok;
            while (iss >> tok) tokens.push_back(tok);
            if (tokens.size() >= 3) {
                CategoryEntry entry;
                entry.id = tokens[0];
                entry.acronym = tokens.back();
                std::string name;
                for (size_t i = 1; i + 1 < tokens.size(); ++i) {
                    if (!name.empty()) name += " ";
                    name += tokens[i];
                }
                entry.name = name;
                entry.description = defaultDescFor(entry.id, entry.name, entry.acronym);
                loaded.push_back(entry);
            }
        }
    }

    if (loaded.empty()) {
        loaded = defaultCategories();
        saveCategories(loaded);
    }
    return loaded;
}

bool CategoryStore::saveCategories(const std::vector<CategoryEntry>& categories, std::string* errorMsg) {
    bool anyOk = false;
    std::set<std::string> writtenCanonical;

    std::vector<std::string> targets;
#if defined(QT_CORE_LIB) || defined(QT_WIDGETS_LIB)
    if (QCoreApplication::instance()) {
        QString appDir = QCoreApplication::applicationDirPath();
        targets.push_back(QDir(appDir).filePath("PCategory.txt").toStdString());
        QDir up1(appDir);
        if (up1.cdUp()) {
            if (up1.exists("CMakeLists.txt") || up1.exists("product_module")) {
                targets.push_back(up1.filePath("PCategory.txt").toStdString());
                if (up1.exists("product_module")) {
                    targets.push_back(up1.filePath("product_module/PCategory.txt").toStdString());
                }
            } else if (up1.cdUp() && (up1.exists("CMakeLists.txt") || up1.exists("product_module"))) {
                targets.push_back(up1.filePath("PCategory.txt").toStdString());
                if (up1.exists("product_module")) {
                    targets.push_back(up1.filePath("product_module/PCategory.txt").toStdString());
                }
            }
        }
    }
#endif

    // Also include CWD-relative targets if repository files live there
    std::error_code ec;
    if (std::filesystem::exists("CMakeLists.txt", ec) || std::filesystem::exists("PCategory.txt", ec)) {
        targets.push_back("PCategory.txt");
    }
    if (std::filesystem::exists("product_module", ec)) {
        targets.push_back("product_module/PCategory.txt");
    }
    if (std::filesystem::exists("build", ec)) {
        targets.push_back("build/PCategory.txt");
    }
    if (targets.empty()) {
        targets.push_back("PCategory.txt");
    }

    for (const auto& t : targets) {
        std::error_code ecAbs;
        auto absPath = std::filesystem::weakly_canonical(t, ecAbs);
        std::string key = (!ecAbs) ? absPath.string() : t;
        if (writtenCanonical.count(key)) continue;
        writtenCanonical.insert(key);
        if (writeCategoryFile(t, categories)) {
            anyOk = true;
        }
    }

    if (!anyOk && errorMsg) {
        *errorMsg = "Could not write PCategory.txt to disk.";
    }
    return anyOk;
}

int CategoryStore::getPrefixForCategory(const std::string& categoryName) {
    auto cats = loadCategories();
    std::string targetLower = toLowerCopy(trimStr(categoryName));

    for (const auto& c : cats) {
        if (toLowerCopy(c.name) == targetLower) {
            int val = std::atoi(c.id.c_str());
            if (val >= 10 && val <= 99) return val;
        }
    }
    for (const auto& c : cats) {
        std::string cLower = toLowerCopy(c.name);
        if (!targetLower.empty() && (cLower.find(targetLower) != std::string::npos || targetLower.find(cLower) != std::string::npos)) {
            int val = std::atoi(c.id.c_str());
            if (val >= 10 && val <= 99) return val;
        }
    }
    return 70;
}

std::string CategoryStore::getCategoryForBarcode(const std::string& barcode, const std::string& measurementUnit) {
    if (barcode.size() >= 2) {
        std::string prefix = barcode.substr(0, 2);
        auto cats = loadCategories();
        for (const auto& c : cats) {
            if (c.id == prefix) {
                return c.name;
            }
        }
    }
    return (measurementUnit == "weight") ? "Bulk & Staples" : "Packaged Goods";
}

std::string CategoryStore::generateNextCategoryId(const std::vector<CategoryEntry>& existing) {
    int maxId = 0;
    for (const auto& c : existing) {
        int val = std::atoi(c.id.c_str());
        if (val > maxId) maxId = val;
    }
    int next = (maxId == 0) ? 10 : ((maxId / 10) + 1) * 10;
    if (next > 99) {
        // Fallback to any unused 2-digit number >= 10
        for (int candidate = 11; candidate <= 99; ++candidate) {
            bool used = false;
            std::string cs = std::to_string(candidate);
            for (const auto& c : existing) {
                if (c.id == cs) { used = true; break; }
            }
            if (!used) return cs;
        }
        next = 99;
    }
    return std::to_string(next);
}
