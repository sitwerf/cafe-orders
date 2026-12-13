#pragma once
#include "MenuItem.h"
#include "OrderItem.h"
#include <vector>
#include <string>
#include <cstddef>

class ReceiptWriter;

enum class OrderStatus {
    New, Preparing, Ready, Issued, Cancelled, WrittenOff
};

struct OrderTotals {
    int subtotal = 0;
    int discount() const { return subtotal >= 2000 ? subtotal / 10 : 0; }
    int total() const { return subtotal - discount(); }
};

class Order {
public:
    explicit Order(int number);

    int getNumber() const { return number_; }
    const std::vector<OrderItem>& getItems() const { return items_; }

    bool addItem(const MenuItem& menuItem, int quantity);
    bool changeItemQuantity(std::size_t index, int amount);

    OrderTotals totals() const;

    OrderStatus getStatus() const { return status_; }

    bool startPreparing();
    bool markReady();
    bool issue(ReceiptWriter& writer, const std::string& shiftId);
    bool cancel();
    bool isFinished() const;
    bool isWriteOff() const;

    const std::string& getCreatedAt() const { return createdAt_; }

private:
    int number_;
    std::vector<OrderItem> items_;
    OrderStatus status_;
    std::string createdAt_;
};
