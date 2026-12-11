#include <iostream>
#include <vector>

#include "Menu.h"
#include "Receipt.h"
#include "Shift.h"

int main()
{
    Menu menu;

    menu.addCategory("Горячие блюда");
    menu.addCategory("Закуски");
    menu.addCategory("Салаты");
    menu.addCategory("Десерты");
    menu.addCategory("Напитки");
    menu.addCategory("Безалкогольные", "Напитки");
    menu.addCategory("Алкогольные", "Напитки");
    menu.addItem(MenuItem("Маргарита", 700, "Горячие блюда"));
    menu.addItem(MenuItem("Паста Карбонара", 850, "Горячие блюда"));
    menu.addItem(MenuItem("Брускетта", 450, "Закуски"));
    menu.addItem(MenuItem("Салат Капрезе", 520, "Салаты"));
    menu.addItem(MenuItem("Тирамису", 420, "Десерты"));
    menu.addItem(MenuItem("Лимонад", 250, "Безалкогольные"));
    menu.addItem(MenuItem("Бокал вина", 650, "Алкогольные"));

    Shift shift;

    const int firstNumber = shift.createOrder();
    const int secondNumber = shift.createOrder();

    Order* firstOrder = shift.findOrder(firstNumber);
    Order* secondOrder = shift.findOrder(secondNumber);

    if (firstOrder == nullptr || secondOrder == nullptr)
    {
        std::cout << "Не удалось создать заказы.\n";
        return 1;
    }

    firstOrder->addItem(menu.getItems()[0], 2);
    firstOrder->addItem(menu.getItems()[1], 2);

    secondOrder->addItem(menu.getItems()[0], 1);

    menu.changePrice("Маргарита", 750);

    std::cout << "Заказ №" << firstNumber << '\n';
    std::cout << "Создан: " << firstOrder->getCreatedAt() << '\n';
    std::cout << "Сумма до скидки: " << firstOrder->getSubtotal() << " руб.\n";
    std::cout << "Скидка: " << firstOrder->getDiscountAmount() << " руб.\n";
    std::cout << "Итого: " << firstOrder->getTotal() << " руб.\n";

    firstOrder->startPreparing();
    firstOrder->markReady();
    firstOrder->issue();

    Receipt receipt;

    if (receipt.saveToFile(*firstOrder, shift.getShiftId()))
    {
        std::cout << "Чек заказа сохранён.\n";
    }
    else
    {
        std::cout << "Не удалось сохранить чек заказа.\n";
    }

    const std::vector<int> unfinished = shift.getUnfinishedOrderNumbers();

    if (!unfinished.empty())
    {
        std::cout << "Перед закрытием смены завершите или отмените заказы: ";

        bool first = true;

        for (int number : unfinished)
        {
            if (!first)
            {
                std::cout << ", ";
            }

            std::cout << "№" << number;
            first = false;
        }

        std::cout << '\n';
    }

    secondOrder->cancel();

    if (shift.closeAndSaveReport())
    {
        std::cout << "Смена закрыта, сводка сохранена.\n";
    }
    else
    {
        std::cout << "Не удалось закрыть смену. Проверьте файлы отчёта и чеков.\n";
    }

    return 0;
}
