#pragma once

#include <string>
#include <vector>

struct UserAccount {
    std::string username;
    std::string password;
    std::string role;        // "Manager" or "Cashier"
    std::string displayName; // Friendly display name
};

class AccountStore {
public:
    static std::vector<UserAccount> loadAccounts();
    static bool saveAccounts(const std::vector<UserAccount>& accounts, std::string* errorMsg = nullptr);

    static bool authenticate(const std::string& username,
                             const std::string& password,
                             const std::string& requiredRole,
                             UserAccount& outAccount,
                             std::string* errorMsg = nullptr);

    static bool addAccount(const UserAccount& account, std::string* errorMsg = nullptr);
    static bool resetPassword(const std::string& username, const std::string& newPassword, std::string* errorMsg = nullptr);
    static bool removeAccount(const std::string& username, std::string* errorMsg = nullptr);
};
