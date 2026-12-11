#include "OrderItem.h"

OrderItem::OrderItem(const MenuItem& menuItem, int quantity)
    : menuItem_(menuItem), quantity_(quantity)
{
}

const MenuItem& OrderItem::getMenuItem() const
{
    return menuItem_;
}

int OrderItem::getQuantity() const
{
    return quantity_;
}

int OrderItem::getTotalPrice() const
{
    return menuItem_.getPrice() * quantity_;
}

bool OrderItem::changeQuantity(int amount)
{
    if (quantity_ + amount <= 0)
    {
        return false;
    }

    quantity_ += amount;
    return true;
}
