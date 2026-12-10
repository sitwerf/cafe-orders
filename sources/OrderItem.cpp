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
