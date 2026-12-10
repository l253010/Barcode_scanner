#pragma once

#include <string>
#include <vector>

struct CategoryEntry {
    std::string id;          // 2-digit ID, e.g. "10"
    std::string name;        // e.g. "Dairy & Milk"
    std::string acronym;     // e.g. "DAIRY" (max 8 chars)
    std::string description; // Friendly description (derived or default)
};

class CategoryStore {
public:
    static std::vector<CategoryEntry> loadCategories(std::string* resolvedPathOut = nullptr);
    static bool saveCategories(const std::vector<CategoryEntry>& categories, std::string* errorMsg = nullptr);

    static int getPrefixForCategory(const std::string& categoryName);
    static std::string getCategoryForBarcode(const std::string& barcode, const std::string& measurementUnit = "");
    static std::string generateNextCategoryId(const std::vector<CategoryEntry>& existing);
    static std::string makeAcronymFromName(const std::string& name);
};
