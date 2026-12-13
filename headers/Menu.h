#pragma once
#include "MenuItem.h"
#include <vector>
#include <string>
#include <functional>

class Menu {
public:
    static Menu createDefault();

    static const std::vector<std::string>& getCategories();

    bool addItem(const MenuItem& item);
    bool removeItem(const std::string& name);
    const std::vector<MenuItem>& getItems() const { return items_; }
    std::vector<MenuItem> getItemsByCategory(const std::string& categoryName) const;
    bool saveToFile(const std::string& fileName) const;
    bool loadFromFile(const std::string& fileName,
        const std::function<std::string(const std::string&, const std::string&)>& chooseCategory = {});
private:
    std::vector<MenuItem>::iterator findItem(const std::string& name);
    std::vector<MenuItem> items_;
};
