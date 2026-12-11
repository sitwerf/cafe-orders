#include "MenuItem.h"

MenuItem::MenuItem(const std::string& name, int price,
                   const std::string& category)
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

const std::string& MenuItem::getCategory() const
{
    return category_;
}

void MenuItem::setPrice(int price) {
    price_ = price;
}
