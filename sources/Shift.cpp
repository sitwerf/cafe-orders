#include "Shift.h"
#include "DateTime.h"
#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <map>
#include <system_error>
#include <utility>
#include <iomanip>
#include <limits>
#include <random>
#include <sstream>
#include <chrono>

Shift::Shift() : closed_(false) {
    const auto moment = std::chrono::system_clock::now();
    const auto now = std::chrono::system_clock::to_time_t(moment);
    startedAt_ = getCurrentDateTime(now);
    std::random_device random;
    std::ostringstream id;
    const auto nanos = std::chrono::duration_cast<std::chrono::nanoseconds>(moment.time_since_epoch()).count();
    id << formatShiftId(now) << '_' << std::setfill('0') << std::setw(9) << nanos % 1000000000
       << '_' << std::hex;
    for (int i = 0; i < 4; ++i) id << std::setw(8) << random();
    shiftId_ = id.str();
}

int Shift::createOrder() {
    if (closed_ || orders_.size() >= static_cast<std::size_t>(std::numeric_limits<int>::max())) return -1;
    const int number = static_cast<int>(orders_.size()) + 1;
    orders_.emplace_back(number);
    return number;
}

Order* Shift::findOrder(int number) {
    if (number <= 0 || static_cast<std::size_t>(number) > orders_.size()) return nullptr;
    return &orders_[number - 1];
}

ShiftSummary Shift::summary() const {
    ShiftSummary result;
    for (const Order& order : orders_) {
        if (!order.isFinished()) continue;
        const auto amounts = order.totals();
        const bool issued = order.getStatus() == OrderStatus::Issued;
        if (issued) {
            ++result.issued;
            result.subtotal += amounts.subtotal;
            result.discounts += amounts.discount();
        } else {
            ++result.cancelled;
            if (!order.isWriteOff()) continue;
            ++result.writeOffCount;
            result.writeOffAmount += amounts.subtotal;
        }
        //продажи и списания считаем отдельно по каждому блюду
        auto& items = issued ? result.sales : result.writeOffs;
        for (const auto& item : order.getItems()) {
            auto& totals = items[item.getMenuItem().getName()];
            totals.quantity += item.getQuantity();
            totals.amount += item.getTotalPrice();
        }
    }
    return result;
}

std::vector<int> Shift::getUnfinishedOrderNumbers() const {
    std::vector<int> numbers;

    for (const Order& order : orders_) {
        if (!order.isFinished()) {
            numbers.push_back(order.getNumber());
        }
    }
    return numbers;
}

bool Shift::closeAndSaveReport() {
    if (closed_ || !getUnfinishedOrderNumbers().empty()) {
        return false;
    }

    const std::string closingTime = getCurrentDateTime();

    const std::filesystem::path reportsFolder = "reports";
    std::error_code error;
    std::filesystem::create_directories(reportsFolder, error);

    if (error) {
        return false;
    }

    const std::string fileName = "shift_" + shiftId_ + ".txt";
    std::ofstream file(reportsFolder / fileName);

    if (!file.is_open()) {
        return false;
    }

    const auto totals = summary();
    file << "Сводка смены\n";
    file << "Начало: " << startedAt_ << '\n';
    file << "Окончание: " << closingTime << "\n\n";

    file << "Выдано заказов: " << totals.issued << '\n';
    file << "Отменено заказов: " << totals.cancelled << '\n';
    file << "Отменено после начала готовки: " << totals.writeOffCount << '\n';
    file << "Сумма до скидок: " << totals.subtotal << " руб.\n";
    file << "Скидки: " << totals.discounts << " руб.\n";
    file << "Выручка: " << totals.revenue() << " руб.\n\n";

    const auto writeItems = [&file](const auto& items) {
        for (const auto& [name, totals] : items)
            file << name << " — " << totals.quantity << " шт. — " << totals.amount << " руб.\n";
    };
    file << "Продажи по позициям:\n";
    writeItems(totals.sales);
    file << "\nСписания по позициям (оценка по ценам меню):\n";
    if (totals.writeOffs.empty()) file << "Нет\n";
    writeItems(totals.writeOffs);
    file << "Итого списаний (оценка по ценам меню): " << totals.writeOffAmount << " руб.\n";

    file.close();

    if (!file) {
        return false;
    }

    std::vector<std::string> shiftFolders;
    for (std::filesystem::directory_iterator it(reportsFolder, error), end; it != end; it.increment(error)) {
        const bool regular = it->is_regular_file(error);
        if (error) return false;
        const auto& path = it->path();
        const auto stem = path.stem().string();
        if (regular && path.extension() == ".txt" && stem.size() > 6 && stem.compare(0, 6, "shift_") == 0)
            shiftFolders.push_back(stem);
    }
    if (error) return false;

    std::sort(shiftFolders.rbegin(), shiftFolders.rend());
    for (std::size_t i = 14; i < shiftFolders.size(); ++i) {
        std::filesystem::remove_all(std::filesystem::path("receipts") / shiftFolders[i], error);
        if (error) return false;
    }

    orders_.clear();
    closed_ = true;

    return true;
}
