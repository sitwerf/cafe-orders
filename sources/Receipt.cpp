#include "Receipt.h"

#include "DateTime.h"

#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

bool Receipt::saveToFile(
    const Order& order,
    const std::string& shiftId) const
{
    if (order.getStatus() != OrderStatus::Issued)
    {
        return false;
    }

    const std::filesystem::path shiftFolder =
        std::filesystem::path("receipts") / ("shift_" + shiftId);

    std::error_code error;
    std::filesystem::create_directories(shiftFolder, error);

    if (error)
    {
        return false;
    }

    const std::string fileName =
        "receipt_" + std::to_string(order.getNumber()) + ".txt";

    std::ofstream file(shiftFolder / fileName);

    if (!file.is_open())
    {
        return false;
    }

    file << "Итальянский ресторан\n";
    file << "Чек заказа №" << order.getNumber() << '\n';
    file << "Создан: " << order.getCreatedAt() << '\n';
    file << "Чек сохранён: " << getCurrentDateTime() << "\n\n";

    for (const OrderItem& item : order.getItems())
    {
        file << item.getMenuItem().getName()
             << " — " << item.getQuantity()
             << " × " << item.getMenuItem().getPrice()
             << " руб. = " << item.getTotalPrice()
             << " руб.\n";
    }

    file << "\nСумма до скидки: " << order.getSubtotal() << " руб.\n";
    file << "Скидка: " << order.getDiscountAmount() << " руб.\n";
    file << "Итого: " << order.getTotal() << " руб.\n";

    file.close();

    return !file.fail();
}