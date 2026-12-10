#include "Menu.h"

void Menu::addItem(const MenuItem& item)
{
    items_.push_back(item);
}

bool Menu::changePrice(const std::string& name, int newPrice)
{
    if (newPrice <= 0) return false;

    for (MenuItem& item : items_) 
    {
        if (item.getName() == name) 
        {
            item.setPrice(newPrice);
            return true;
        }
    }

    return false;

}

const std::vector<MenuItem>& Menu::getItems() const 
{
    return items_;
}
