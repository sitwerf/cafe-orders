#include "Menu.h"
#include "Receipt.h"
#include "Shift.h"
#include <iostream>

int main() {
    const Menu menu = Menu::createDefault();
    Shift shift;
    Order* order = shift.findOrder(shift.createOrder());
    if (!order) return 1;

    order->addItem(menu.getItemsByCategory("Горячие блюда").front(), 3);
    order->addItem(menu.getItemsByCategory("Безалкогольные напитки").front(), 1);
    const auto amounts = order->totals();
    std::cout << "Заказ №" << order->getNumber() << '\n'
              << "Сумма до скидки: " << amounts.subtotal << " руб.\n"
              << "Скидка: " << amounts.discount() << " руб.\n"
              << "Итого: " << amounts.total() << " руб.\n";

    FileReceiptWriter writer;
    order->startPreparing();
    order->markReady();
    if (!order->issue(writer, shift.getShiftId())) {
        std::cerr << "Не удалось сохранить чек заказа.\n";
        return 1;
    }
    std::cout << "Чек заказа сохранён.\n";
    if (!shift.closeAndSaveReport()) return 1;
    std::cout << "Смена закрыта, сводка сохранена.\n";
    return 0;
}
