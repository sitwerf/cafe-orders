#pragma once
#include "MenuItem.h"

class OrderItem{
public:
    OrderItem(const MenuItem& menuItem, int quantity);

    const MenuItem& getMenuItem() const;
    int getQuantity() const;
    int getTotalPrice() const;
private:
    MenuItem menuItem_;
    int quantity_;
};