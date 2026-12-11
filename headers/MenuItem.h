#pragma once
#include <string>

class MenuItem {
public:
    MenuItem(const std::string& name, int price, const std::string& category);

    const std::string& getName() const;
    void setPrice(int price);
    int getPrice() const;
    const std::string& getCategory() const;

private:
    std::string name_;
    int price_;
    std::string category_;
};
