#pragma once

#include "Order.h"
#include <string>

class Receipt
{
public:
    bool saveToFile(const Order& order, const std::string& shiftId) const;
};