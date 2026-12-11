#pragma once
#include "MenuItem.h"
#include "OrderItem.h"
#include "DateTime.h"
#include <vector>
#include <string>
#include <cstddef>

enum class OrderStatus {
    New, Preparing, Ready, Issued, Cancelled
};

class Order {
public:
    explicit Order(int number);

    int getNumber() const;
    const std::vector<OrderItem>& getItems() const;

    bool addItem(const MenuItem& menuItem, int quantity);
    bool removeItem(std::size_t index);
    bool changeItemQuantity(std::size_t index, int amount);

    int getSubtotal() const;
    int getDiscountAmount() const;
    int getTotal() const;

    OrderStatus getStatus() const;

    bool startPreparing();
    bool markReady();
    bool issue();
    bool cancel();

    const std::string& getCreatedAt() const;

private:
    int number_;
    std::vector<OrderItem> items_;
    OrderStatus status_;
    std::string createdAt_;
};
