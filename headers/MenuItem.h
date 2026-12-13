#pragma once
#include <string>

class MenuItem {
public:
    MenuItem(const std::string& name, int price, const std::string& category)
        : name_(name), price_(price), category_(category) {}

    const std::string& getName() const { return name_; }
    int getPrice() const { return price_; }
    const std::string& getCategory() const { return category_; }

private:
    std::string name_;
    int price_;
    std::string category_;
};
