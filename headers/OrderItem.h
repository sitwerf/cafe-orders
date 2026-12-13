#pragma once
#include "MenuItem.h"
#include <cstdint>
#include <limits>
#include <stdexcept>

class OrderItem{
public:
    OrderItem(const MenuItem& menuItem, int quantity) : menuItem_(menuItem), quantity_(quantity) {
        if (menuItem.getPrice() <= 0 || quantity <= 0 ||
            std::int64_t(menuItem.getPrice()) * quantity > std::numeric_limits<int>::max())
            throw std::invalid_argument("Invalid order item price or quantity");
    }

    const MenuItem& getMenuItem() const { return menuItem_; }
    int getQuantity() const { return quantity_; }
    int getTotalPrice() const { return menuItem_.getPrice() * quantity_; }
    bool changeQuantity(int amount) {
        const auto next = std::int64_t(quantity_) + amount;
        if (next <= 0 || next * menuItem_.getPrice() > std::numeric_limits<int>::max()) return false;
        quantity_ = static_cast<int>(next);
        return true;
    }
private:
    MenuItem menuItem_;
    int quantity_;
};
