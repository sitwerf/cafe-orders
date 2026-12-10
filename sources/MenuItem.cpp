#include "MenuItem.h"

MenuItem::MenuItem(const std::string& name, int price, Category category)
    : name_(name), price_(price), category_(category)
{
}

const std::string& MenuItem::getName() const
{
    return name_;
}

int MenuItem::getPrice() const
{
    return price_;
}

Category MenuItem::getCategory() const
{
    return category_;
}

void MenuItem::setPrice(int price) {
    price_ = price;
} 