#pragma once
#include "Order.h"
#include <map>
#include <string>
#include <vector>
#include <cstdint>

struct ItemTotals {
    std::int64_t quantity = 0;
    std::int64_t amount = 0;
};

struct ShiftSummary {
    int issued = 0, cancelled = 0, writeOffCount = 0;
    std::int64_t subtotal = 0, discounts = 0, writeOffAmount = 0;
    std::int64_t revenue() const { return subtotal - discounts; }

    std::map<std::string, ItemTotals> sales, writeOffs;
};

class Shift {
public:
    Shift();

    int createOrder();
    Order* findOrder(int number);

    const std::vector<Order>& getOrders() const { return orders_; }
    const std::string& getStartedAt() const { return startedAt_; }
    const std::string& getShiftId() const { return shiftId_; }
    std::vector<int> getUnfinishedOrderNumbers() const;

    ShiftSummary summary() const;

    bool closeAndSaveReport();

private:
    std::vector<Order> orders_;
    std::string startedAt_;
    std::string shiftId_;
    bool closed_;
};
