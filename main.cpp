#include <iostream>

#include "Menu.h"
#include "Order.h"

int main()
{
    Menu menu;

    menu.addItem(MenuItem("Маргарита", 550, Category::Dish));
    menu.addItem(MenuItem("Паста Карбонара", 620, Category::Dish));

    Order order(1);

    order.addItem(menu.getItems()[0], 2);
    order.addItem(menu.getItems()[1], 2);

    menu.changePrice("Маргарита", 700);

    std::cout << "Номер заказа: " << order.getNumber() << '\n';
    std::cout << "Сумма до скидки: " << order.getSubtotal() << " руб.\n";
    std::cout << "Скидка: " << order.getDiscountAmount() << " руб.\n";
    std::cout << "Итого: " << order.getTotal() << " руб.\n";
    std::cout << "Новая цена Маргариты в меню: "
              << menu.getItems()[0].getPrice() << " руб.\n";

    std::cout << std::boolalpha;
    std::cout << "Начали готовить: " << order.startPreparing() << '\n';
    std::cout << "Заказ готов: " << order.markReady() << '\n';
    std::cout << "Заказ выдан: " << order.issue() << '\n';
    std::cout << "Создан: " << order.getCreatedAt() << '\n';
}