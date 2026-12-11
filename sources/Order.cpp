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

    for (OrderItem& item : items_)
    {
        if (item.getMenuItem().getName() == menuItem.getName() &&
            item.getMenuItem().getPrice() == menuItem.getPrice() &&
            item.getMenuItem().getCategory() == menuItem.getCategory())
        {
            return item.changeQuantity(quantity);
        }
    }

    items_.push_back(OrderItem(menuItem, quantity));
    return true;
}

bool Order::removeItem(std::size_t index)
{
    if (status_ != OrderStatus::New || index >= items_.size())
    {
        return false;
    }

    items_.erase(items_.begin() + static_cast<std::ptrdiff_t>(index));
    return true;
}

bool Order::changeItemQuantity(std::size_t index, int amount)
{
    if (status_ != OrderStatus::New || index >= items_.size() || amount == 0)
    {
        return false;
    }

    if (items_[index].getQuantity() + amount <= 0)
    {
        items_.erase(items_.begin() + static_cast<std::ptrdiff_t>(index));
        return true;
    }

    return items_[index].changeQuantity(amount);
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
