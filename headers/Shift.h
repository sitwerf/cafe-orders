#pragma once

#include "Order.h"

#include <string>
#include <vector>

class Shift
{
public:
    Shift();

    int createOrder();
    Order* findOrder(int number);

    const std::vector<Order>& getOrders() const;
    const std::string& getStartedAt() const;
    const std::string& getShiftId() const;
    std::vector<int> getUnfinishedOrderNumbers() const;

    int getIssuedOrdersCount() const;
    int getCancelledOrdersCount() const;
    int getRevenue() const;

    bool closeAndSaveReport();
    bool isClosed() const;

private:
    std::vector<Order> orders_;
    int nextOrderNumber_;
    std::string startedAt_;
    std::string shiftId_;
    std::string closedAt_;
    bool closed_;
};
