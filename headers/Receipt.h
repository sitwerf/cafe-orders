#pragma once
#include <string>

class Order;

class ReceiptWriter {
public:
    virtual ~ReceiptWriter() = default;
    virtual bool save(const Order& order, const std::string& shiftId) = 0;
};

class FileReceiptWriter : public ReceiptWriter {
public:
    bool save(const Order& order, const std::string& shiftId) override;
};
