#pragma once
#include "MenuItem.h"
#include <vector>
#include <string>

class Menu {
public:
    void addItem(const MenuItem& Item);
    bool changePrice(const std::string& name, int newPrice);
    const std::vector<MenuItem>& getItems() const;
private:
    std::vector<MenuItem> items_;
};