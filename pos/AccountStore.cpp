#include "AccountStore.h"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <algorithm>
#include <set>

#if defined(QT_CORE_LIB) || defined(QT_WIDGETS_LIB)
#include <QCoreApplication>
#include <QDir>
#endif

namespace {

std::string trimAcc(const std::string& s) {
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

std::vector<UserAccount> defaultAccounts() {
    return {
        {"manager",  "admin123", "Manager", "Store Manager"},
        {"cashier",  "cash123",  "Cashier", "Ali (Counter 01)"},
        {"cashier2", "cash456",  "Cashier", "Sara (Counter 02)"}
    };
}

std::vector<std::string> getCandidateAccountPaths() {
    std::vector<std::string> candidates;
#if defined(QT_CORE_LIB) || defined(QT_WIDGETS_LIB)
    if (QCoreApplication::instance()) {
        QString appDir = QCoreApplication::applicationDirPath();
        candidates.push_back(QDir(appDir).filePath("../Accounts.txt").toStdString());
        candidates.push_back(QDir(appDir).filePath("../product_module/Accounts.txt").toStdString());
        candidates.push_back(QDir(appDir).filePath("../../Accounts.txt").toStdString());
        candidates.push_back(QDir(appDir).filePath("Accounts.txt").toStdString());
    }
#endif
    candidates.push_back("Accounts.txt");
    candidates.push_back("product_module/Accounts.txt");
    candidates.push_back("../Accounts.txt");
    candidates.push_back("../product_module/Accounts.txt");
    return candidates;
}

std::string resolveExistingAccountPath() {
    for (const auto& cand : getCandidateAccountPaths()) {
        std::error_code ec;
        if (std::filesystem::exists(cand, ec) && !std::filesystem::is_directory(cand, ec)) {
            auto can = std::filesystem::canonical(cand, ec);
            return (!ec) ? can.string() : cand;
        }
    }
    return "";
}

bool writeAccountFile(const std::string& path, const std::vector<UserAccount>& accounts) {
    std::error_code ec;
    auto parent = std::filesystem::path(path).parent_path();
    if (!parent.empty()) {
        std::filesystem::create_directories(parent, ec);
    }
    std::ofstream out(path, std::ios::trunc);
    if (!out.is_open()) return false;
    for (const auto& a : accounts) {
        out << a.username << "|" << a.password << "|" << a.role << "|" << a.displayName << "\n";
    }
    out.flush();
    return out.good();
}

} // namespace

std::vector<UserAccount> AccountStore::loadAccounts() {
    std::string path = resolveExistingAccountPath();
    std::vector<UserAccount> result;
    if (!path.empty()) {
        std::ifstream in(path);
        std::string line;
        while (std::getline(in, line)) {
            std::string t = trimAcc(line);
            if (t.empty() || t[0] == '#') continue;
            std::stringstream ss(t);
            std::string u, p, r, d;
            std::getline(ss, u, '|');
            std::getline(ss, p, '|');
            std::getline(ss, r, '|');
            std::getline(ss, d, '|');
            u = trimAcc(u);
            p = trimAcc(p);
            r = trimAcc(r);
            d = trimAcc(d);
            if (!u.empty() && !p.empty() && (r == "Manager" || r == "Cashier")) {
                if (d.empty()) d = u;
                result.push_back({u, p, r, d});
            }
        }
    }

    if (result.empty()) {
        result = defaultAccounts();
        saveAccounts(result);
    }
    return result;
}

bool AccountStore::saveAccounts(const std::vector<UserAccount>& accounts, std::string* errorMsg) {
    bool anyOk = false;
    std::set<std::string> written;
    std::vector<std::string> targets;

#if defined(QT_CORE_LIB) || defined(QT_WIDGETS_LIB)
    if (QCoreApplication::instance()) {
        QString appDir = QCoreApplication::applicationDirPath();
        targets.push_back(QDir(appDir).filePath("Accounts.txt").toStdString());
        QDir up1(appDir);
        if (up1.cdUp()) {
            if (up1.exists("CMakeLists.txt") || up1.exists("product_module")) {
                targets.push_back(up1.filePath("Accounts.txt").toStdString());
                if (up1.exists("product_module")) {
                    targets.push_back(up1.filePath("product_module/Accounts.txt").toStdString());
                }
            } else if (up1.cdUp() && (up1.exists("CMakeLists.txt") || up1.exists("product_module"))) {
                targets.push_back(up1.filePath("Accounts.txt").toStdString());
                if (up1.exists("product_module")) {
                    targets.push_back(up1.filePath("product_module/Accounts.txt").toStdString());
                }
            }
        }
    }
#endif

    std::error_code ec;
    if (std::filesystem::exists("CMakeLists.txt", ec) || std::filesystem::exists("Accounts.txt", ec)) {
        targets.push_back("Accounts.txt");
    }
    if (std::filesystem::exists("product_module", ec)) {
        targets.push_back("product_module/Accounts.txt");
    }
    if (std::filesystem::exists("build", ec)) {
        targets.push_back("build/Accounts.txt");
    }
    if (targets.empty()) targets.push_back("Accounts.txt");

    for (const auto& t : targets) {
        std::error_code ecAbs;
        auto absP = std::filesystem::weakly_canonical(t, ecAbs);
        std::string key = (!ecAbs) ? absP.string() : t;
        if (written.count(key)) continue;
        written.insert(key);
        if (writeAccountFile(t, accounts)) anyOk = true;
    }

    if (!anyOk && errorMsg) {
        *errorMsg = "Failed to save Accounts.txt.";
    }
    return anyOk;
}

bool AccountStore::authenticate(const std::string& username,
                                const std::string& password,
                                const std::string& requiredRole,
                                UserAccount& outAccount,
                                std::string* errorMsg) {
    std::string u = trimAcc(username);
    std::string p = trimAcc(password);
    if (u.empty() || p.empty()) {
        if (errorMsg) *errorMsg = "Please enter both username and password.";
        return false;
    }

    auto accounts = loadAccounts();
    for (const auto& acc : accounts) {
        if (acc.username == u) {
            if (acc.password != p) {
                if (errorMsg) *errorMsg = "Incorrect password for user '" + u + "'.";
                return false;
            }
            if (!requiredRole.empty() && acc.role != requiredRole) {
                if (errorMsg) {
                    *errorMsg = "Account '" + u + "' is registered as a " + acc.role +
                                ", not a " + requiredRole + ". Please switch role above.";
                }
                return false;
            }
            outAccount = acc;
            return true;
        }
    }

    if (errorMsg) *errorMsg = "Account '" + u + "' was not found.";
    return false;
}

bool AccountStore::addAccount(const UserAccount& account, std::string* errorMsg) {
    std::string u = trimAcc(account.username);
    std::string p = trimAcc(account.password);
    if (u.empty() || p.empty()) {
        if (errorMsg) *errorMsg = "Username and password are required.";
        return false;
    }
    if (u.find('|') != std::string::npos || p.find('|') != std::string::npos) {
        if (errorMsg) *errorMsg = "Fields cannot contain the '|' character.";
        return false;
    }
    if (account.role != "Manager" && account.role != "Cashier") {
        if (errorMsg) *errorMsg = "Role must be Manager or Cashier.";
        return false;
    }

    auto accounts = loadAccounts();
    for (const auto& existing : accounts) {
        if (existing.username == u) {
            if (errorMsg) *errorMsg = "Username '" + u + "' already exists.";
            return false;
        }
    }

    UserAccount clean = account;
    clean.username = u;
    clean.password = p;
    clean.displayName = trimAcc(account.displayName).empty() ? u : trimAcc(account.displayName);
    accounts.push_back(clean);
    return saveAccounts(accounts, errorMsg);
}

bool AccountStore::resetPassword(const std::string& username, const std::string& newPassword, std::string* errorMsg) {
    std::string p = trimAcc(newPassword);
    if (p.empty() || p.find('|') != std::string::npos) {
        if (errorMsg) *errorMsg = "Invalid password.";
        return false;
    }
    auto accounts = loadAccounts();
    for (auto& acc : accounts) {
        if (acc.username == username) {
            acc.password = p;
            return saveAccounts(accounts, errorMsg);
        }
    }
    if (errorMsg) *errorMsg = "User not found.";
    return false;
}

bool AccountStore::removeAccount(const std::string& username, std::string* errorMsg) {
    auto accounts = loadAccounts();
    int managerCount = 0;
    for (const auto& a : accounts) {
        if (a.role == "Manager") ++managerCount;
    }

    for (auto it = accounts.begin(); it != accounts.end(); ++it) {
        if (it->username == username) {
            if (it->role == "Manager" && managerCount <= 1) {
                if (errorMsg) *errorMsg = "Cannot delete the last remaining Manager account.";
                return false;
            }
            accounts.erase(it);
            return saveAccounts(accounts, errorMsg);
        }
    }
    if (errorMsg) *errorMsg = "Account not found.";
    return false;
}
