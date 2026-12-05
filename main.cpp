#include <iostream>
#include "MenuItem.h"

int main(){
    MenuItem pizza("Маргарита", 550, Category::Dish);

    std::cout<< pizza.getName() << '\n';
    std::cout << pizza.getPrice() << " руб.\n";
}