#include "Order.h"
#include "DateTime.h"

Order::Order(int number)
    : number_(number), status_(OrderStatus::New), createdAt_(getCurrentDateTime())
{
}

int Order::getNumber() const {
    return number_;
}

const std::vector<OrderItem>& Order::getItems() const {
    return items_;
}

bool Order::addItem(const MenuItem& menuItem, int quantity) {
    if (status_ != OrderStatus::New || quantity <= 0) {
        return false;
    }
    items_.push_back(OrderItem(menuItem, quantity));
    return true;
}

int Order::getSubtotal() const {
    int subtotal = 0;
    for (const OrderItem& item : items_){
        subtotal += item.getTotalPrice();
    }
    return subtotal;
}

int Order::getDiscountAmount() const {
    if (getSubtotal() >= 2000) {
        return getSubtotal() * 10 / 100;
    }
    return 0;
}

int Order::getTotal() const {
    return getSubtotal() - getDiscountAmount();
}

OrderStatus Order::getStatus() const {
    return status_;
}

bool Order::startPreparing() {
    if (status_ != OrderStatus::New || items_.empty()) {
        return false;
    }

    status_ = OrderStatus::Preparing;
    return true;
}

bool Order::markReady() {
    if (status_ != OrderStatus::Preparing){
        return false;
    }

    status_ = OrderStatus::Ready;
    return true;
}

bool Order::issue() {
    if (status_ != OrderStatus::Ready){
        return false;
    }

    status_ = OrderStatus::Issued;
    return true;
}

bool Order::cancel() {
    if (status_ == OrderStatus::Issued || status_ == OrderStatus::Cancelled){
        return false;
    }

    status_ = OrderStatus::Cancelled;
    return true;
}

const std::string& Order::getCreatedAt() const
{
    return createdAt_;
}