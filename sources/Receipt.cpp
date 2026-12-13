#include "Receipt.h"

#include "Order.h"
#include "DateTime.h"

#include <filesystem>
#include "SaveText.h"
#include <string>
#include <system_error>

bool FileReceiptWriter::save(
    const Order& order,
    const std::string& shiftId) {
    const bool ready = order.getStatus() == OrderStatus::Ready;
    const bool isCancelledWriteOff = order.isWriteOff();
    if (!ready && !isCancelledWriteOff) {
        return false;
    }

    const std::filesystem::path shiftFolder = std::filesystem::path("receipts") / ("shift_" + shiftId);
    std::error_code error;
    std::filesystem::create_directories(shiftFolder, error);

    if (error) {
        return false;
    }

    const std::string fileName = "receipt_" + std::to_string(order.getNumber()) + ".txt";

    return saveText(shiftFolder / fileName, [&](std::ostream& file) {
        file << "Ресторан Lume\n";
        file << "Чек заказа №" << order.getNumber() << '\n';
        file << "Создан: " << order.getCreatedAt() << '\n';
        if (isCancelledWriteOff) {
            file << "Статус: ОТМЕНЁН после начала готовки\n";
            file << "Отменён и зафиксирован: " << getCurrentDateTime() << '\n';
            file << "Позиции учтены как списание.\n\n";
        } else {
            file << "Статус: Выдан\n";
            file << "Чек сохранён: " << getCurrentDateTime() << "\n\n";
        }

        for (const OrderItem& item : order.getItems()) {
            file << item.getMenuItem().getName() << " — " << item.getQuantity() << " × " << item.getMenuItem().getPrice() << " руб. = " << item.getTotalPrice() << " руб.\n";
        }

        const auto amounts = order.totals();
        if (isCancelledWriteOff) {
            file << "\nСумма списанных позиций по ценам меню: " << amounts.subtotal << " руб.\n";
        } else {
            file << "\nСумма до скидки: " << amounts.subtotal << " руб.\n";
            file << "Скидка: " << amounts.discount() << " руб.\n";
            file << "Итого: " << amounts.total() << " руб.\n";
        }
    });
}
