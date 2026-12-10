#pragma once
#include <string>

enum class Category {
    Dish, Drink, Dessert
};

class MenuItem {
public:
    MenuItem(const std::string& name, int price, Category category);

    const std::string& getName() const;
    void setPrice(int price);
    int getPrice() const;
    Category getCategory() const;

private:
    std::string name_;
    int price_;
    Category category_;
};
