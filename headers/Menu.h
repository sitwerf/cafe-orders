#pragma once
#include "MenuItem.h"
#include <vector>
#include <string>
#include <cstddef>

struct MenuCategory
{
    std::string name;
    std::string parentName;
};

class Menu {
public:
    bool addCategory(const std::string& name,
                     const std::string& parentName = "");
    bool removeCategory(const std::string& name);
    bool hasCategory(const std::string& name) const;
    const std::vector<MenuCategory>& getCategories() const;

    bool addItem(const MenuItem& item);
    bool removeItem(const std::string& name);
    bool changePrice(const std::string& name, int newPrice);
    const std::vector<MenuItem>& getItems() const;
    std::vector<MenuItem> getItemsByCategory(const std::string& categoryName) const;
    bool saveToFile(const std::string& fileName) const;
    bool loadFromFile(const std::string& fileName);
private:
    std::vector<MenuCategory> categories_;
    std::vector<MenuItem> items_;
};
