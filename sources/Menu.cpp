#include "Menu.h"

#include <fstream>
#include <sstream>
#include <utility>

bool Menu::addCategory(const std::string& name, const std::string& parentName)
{
    if (name.empty() || name.find_first_of("\t\r\n") != std::string::npos ||
        hasCategory(name) || (!parentName.empty() && !hasCategory(parentName)))
    {
        return false;
    }

    categories_.push_back({name, parentName});
    return true;
}

bool Menu::removeCategory(const std::string& name)
{
    for (const MenuItem& item : items_)
    {
        if (item.getCategory() == name) return false;
    }

    for (const MenuCategory& category : categories_)
    {
        if (category.parentName == name) return false;
    }

    for (auto it = categories_.begin(); it != categories_.end(); ++it)
    {
        if (it->name == name)
        {
            categories_.erase(it);
            return true;
        }
    }

    return false;
}

bool Menu::hasCategory(const std::string& name) const
{
    for (const MenuCategory& category : categories_)
    {
        if (category.name == name) return true;
    }
    return false;
}

const std::vector<MenuCategory>& Menu::getCategories() const
{
    return categories_;
}

bool Menu::addItem(const MenuItem& item)
{
    if (item.getName().empty() || item.getName().find_first_of("\t\r\n") != std::string::npos ||
        item.getPrice() <= 0 || !hasCategory(item.getCategory()))
    {
        return false;
    }

    for (const MenuItem& existing : items_)
    {
        if (existing.getName() == item.getName()) return false;
    }

    items_.push_back(item);
    return true;
}

bool Menu::removeItem(const std::string& name)
{
    for (auto it = items_.begin(); it != items_.end(); ++it)
    {
        if (it->getName() == name)
        {
            items_.erase(it);
            return true;
        }
    }
    return false;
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

std::vector<MenuItem> Menu::getItemsByCategory(const std::string& categoryName) const
{
    std::vector<MenuItem> result;

    for (const MenuItem& item : items_)
    {
        std::string currentCategory = item.getCategory();
        while (!currentCategory.empty())
        {
            if (currentCategory == categoryName)
            {
                result.push_back(item);
                break;
            }

            std::string parentName;
            for (const MenuCategory& category : categories_)
            {
                if (category.name == currentCategory)
                {
                    parentName = category.parentName;
                    break;
                }
            }
            currentCategory = parentName;
        }
    }

    return result;
}

bool Menu::saveToFile(const std::string& fileName) const
{
    std::ofstream file(fileName);
    if (!file.is_open()) return false;

    for (const MenuCategory& category : categories_)
    {
        file << "C\t" << category.name << '\t' << category.parentName << '\n';
    }

    for (const MenuItem& item : items_)
    {
        file << "I\t" << item.getName() << '\t' << item.getPrice()
             << '\t' << item.getCategory() << '\n';
    }

    file.close();
    return !file.fail();
}

bool Menu::loadFromFile(const std::string& fileName)
{
    std::ifstream file(fileName);
    if (!file.is_open()) return false;

    Menu loadedMenu;
    std::string line;
    while (std::getline(file, line))
    {
        std::stringstream row(line);
        std::string recordType;
        std::getline(row, recordType, '\t');

        if (recordType == "C")
        {
            std::string name;
            std::string parentName;
            std::getline(row, name, '\t');
            std::getline(row, parentName, '\t');
            if (!loadedMenu.addCategory(name, parentName)) return false;
        }
        else if (recordType == "I")
        {
            std::string name;
            std::string priceText;
            std::string categoryName;
            std::getline(row, name, '\t');
            std::getline(row, priceText, '\t');
            std::getline(row, categoryName, '\t');

            int price = 0;
            try
            {
                std::size_t parsedLength = 0;
                price = std::stoi(priceText, &parsedLength);
                if (parsedLength != priceText.size()) return false;
            }
            catch (...)
            {
                return false;
            }

            if (!loadedMenu.addItem(MenuItem(name, price, categoryName)))
                return false;
        }
        else if (!line.empty())
        {
            return false;
        }
    }

    if (loadedMenu.categories_.empty() || !file.eof()) return false;
    *this = std::move(loadedMenu);
    return true;
}
