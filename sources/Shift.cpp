#include "Shift.h"

#include "DateTime.h"

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <map>
#include <system_error>
#include <utility>

Shift::Shift()
    : nextOrderNumber_(1),
      startedAt_(getCurrentDateTime()),
      shiftId_(getCurrentDateTimeForFile()),
      closed_(false)
{
}

int Shift::createOrder()
{
    if (closed_)
    {
        return -1;
    }

    const int number = nextOrderNumber_;
    ++nextOrderNumber_;

    orders_.emplace_back(number);
    return number;
}

Order* Shift::findOrder(int number)
{
    for (Order& order : orders_)
    {
        if (order.getNumber() == number)
        {
            return &order;
        }
    }

    return nullptr;
}

const std::vector<Order>& Shift::getOrders() const
{
    return orders_;
}

int Shift::getIssuedOrdersCount() const
{
    int count = 0;

    for (const Order& order : orders_)
    {
        if (order.getStatus() == OrderStatus::Issued)
        {
            ++count;
        }
    }

    return count;
}

int Shift::getCancelledOrdersCount() const
{
    int count = 0;

    for (const Order& order : orders_)
    {
        if (order.getStatus() == OrderStatus::Cancelled)
        {
            ++count;
        }
    }

    return count;
}

int Shift::getRevenue() const
{
    int revenue = 0;

    for (const Order& order : orders_)
    {
        if (order.getStatus() == OrderStatus::Issued)
        {
            revenue += order.getTotal();
        }
    }

    return revenue;
}

std::vector<int> Shift::getUnfinishedOrderNumbers() const
{
    std::vector<int> numbers;

    for (const Order& order : orders_)
    {
        if (order.getStatus() != OrderStatus::Issued &&
            order.getStatus() != OrderStatus::Cancelled)
        {
            numbers.push_back(order.getNumber());
        }
    }

    return numbers;
}

bool Shift::closeAndSaveReport()
{
    if (closed_ || !getUnfinishedOrderNumbers().empty())
    {
        return false;
    }

    const std::string closingTime = getCurrentDateTime();

    const std::filesystem::path reportsFolder = "reports";
    std::error_code error;
    std::filesystem::create_directories(reportsFolder, error);

    if (error)
    {
        return false;
    }

    const std::string fileName = "shift_" + shiftId_ + ".txt";
    std::ofstream file(reportsFolder / fileName);

    if (!file.is_open())
    {
        return false;
    }

    int subtotal = 0;
    int discounts = 0;
    std::map<std::string, std::pair<int, int>> sales;

    for (const Order& order : orders_)
    {
        if (order.getStatus() == OrderStatus::Issued)
        {
            subtotal += order.getSubtotal();
            discounts += order.getDiscountAmount();

            for (const OrderItem& item : order.getItems())
            {
                const std::string& name = item.getMenuItem().getName();
                sales[name].first += item.getQuantity();
                sales[name].second += item.getTotalPrice();
            }
        }
    }

    file << "Сводка смены\n";
    file << "Начало: " << startedAt_ << '\n';
    file << "Окончание: " << closingTime << "\n\n";

    file << "Выдано заказов: " << getIssuedOrdersCount() << '\n';
    file << "Отменено заказов: " << getCancelledOrdersCount() << '\n';
    file << "Сумма до скидок: " << subtotal << " руб.\n";
    file << "Скидки: " << discounts << " руб.\n";
    file << "Выручка: " << getRevenue() << " руб.\n\n";

    file << "Продажи по позициям:\n";

    for (const auto& sale : sales)
    {
        file << sale.first
             << " — " << sale.second.first << " шт."
             << " — " << sale.second.second << " руб.\n";
    }

    file.close();

    if (!file)
    {
        return false;
    }

    const std::filesystem::path receiptsFolder = "receipts";
    std::vector<std::string> shiftIds;
    std::error_code cleanupError;

    for (std::filesystem::directory_iterator it(reportsFolder, cleanupError), end;
         it != end;
         it.increment(cleanupError))
    {
        if (cleanupError)
        {
            return false;
        }

        if (!it->is_regular_file(cleanupError))
        {
            if (cleanupError)
            {
                return false;
            }

            continue;
        }

        const std::string reportName = it->path().filename().string();

        if (reportName.compare(0, 6, "shift_") != 0 ||
            reportName.size() <= 10 ||
            reportName.substr(reportName.size() - 4) != ".txt")
        {
            continue;
        }

        const std::string shiftId =
            reportName.substr(6, reportName.size() - 10);

        shiftIds.push_back(shiftId);
    }

    if (cleanupError)
    {
        return false;
    }

    std::sort(shiftIds.begin(), shiftIds.end());

    if (shiftIds.size() > 14)
    {
        const std::size_t oldShiftCount = shiftIds.size() - 14;

        for (std::size_t i = 0; i < oldShiftCount; ++i)
        {
            const std::filesystem::path oldReceiptFolder =
                receiptsFolder / ("shift_" + shiftIds[i]);

            std::filesystem::remove_all(oldReceiptFolder, cleanupError);

            if (cleanupError)
            {
                return false;
            }
        }
    }

    closedAt_ = closingTime;
    orders_.clear();
    closed_ = true;

    return true;
}

bool Shift::isClosed() const
{
    return closed_;
}

const std::string& Shift::getShiftId() const
{
    return shiftId_;
}

const std::string& Shift::getStartedAt() const
{
    return startedAt_;
}
