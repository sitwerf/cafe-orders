#include "Order.h"
#include "DateTime.h"
#include "Receipt.h"
#include <cstdint>
#include <limits>

Order::Order(int number)
    : number_(number), status_(OrderStatus::New), createdAt_(getCurrentDateTime())
{
}

bool Order::addItem(const MenuItem& menuItem, int quantity) {
    if (status_ != OrderStatus::New || quantity <= 0 || menuItem.getPrice() <= 0) {
        return false;
    }
    if (std::int64_t(menuItem.getPrice()) * quantity + totals().subtotal > std::numeric_limits<int>::max())
        return false;

    for (OrderItem& item : items_) {
        if (item.getMenuItem().getName() == menuItem.getName() &&
            item.getMenuItem().getPrice() == menuItem.getPrice() &&
            item.getMenuItem().getCategory() == menuItem.getCategory()) {
            return item.changeQuantity(quantity);
        }
    }

    items_.push_back(OrderItem(menuItem, quantity));
    return true;
}

bool Order::changeItemQuantity(std::size_t index, int amount) {
    if (status_ != OrderStatus::New || index >= items_.size() || amount == 0) {
        return false;
    }

    if (std::int64_t(items_[index].getQuantity()) + amount <= 0) {
        items_.erase(items_.begin() + static_cast<std::ptrdiff_t>(index));
        return true;
    }

    if (amount > 0 && std::int64_t(items_[index].getMenuItem().getPrice()) * amount +
        totals().subtotal > std::numeric_limits<int>::max()) return false;

    return items_[index].changeQuantity(amount);
}

OrderTotals Order::totals() const {
    OrderTotals result;
    for (const auto& item : items_) result.subtotal += item.getTotalPrice();
    return result;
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

bool Order::issue(ReceiptWriter& writer, const std::string& shiftId) {
    //при ошибке записи заказ остаётся готовым
    if (status_ != OrderStatus::Ready || !writer.save(*this, shiftId)) {
        return false;
    }

    status_ = OrderStatus::Issued;
    return true;
}

bool Order::cancel() {
    if (isFinished()){
        return false;
    }

    //после начала готовки отмена считается списанием
    status_ = status_ == OrderStatus::New ? OrderStatus::Cancelled : OrderStatus::WrittenOff;
    return true;
}

bool Order::isFinished() const {
    return status_ == OrderStatus::Issued || status_ == OrderStatus::Cancelled || isWriteOff();
}

bool Order::isWriteOff() const {
    return status_ == OrderStatus::WrittenOff;
}
