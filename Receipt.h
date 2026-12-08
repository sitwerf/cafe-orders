#pragma once

#include "Order.h"

class Receipt {
public:
    bool saveToFile(const Order& order) const;
};