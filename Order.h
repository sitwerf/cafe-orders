#pragma once
#include "MenuItem.h"
#include "OrderItem.h"
#include <vector>

enum class OrderStatus {
    New, Preparing, Ready, Issued, Cancelled
};

class Order {
public:
    explicit Order(int number);

    int getNumber() const;
    const std::vector<OrderItem>& getItems() const;

    bool addItem(const MenuItem& menuItem, int quantity);

    int getSubtotal() const;
    int getDiscountAmount() const;
    int getTotal() const;

    OrderStatus getStatus() const;

    bool startPreparing();
    bool markReady();
    bool issue();
    bool cancel();

private:
    int number_;
    std::vector<OrderItem> items_;
    OrderStatus status_;
};