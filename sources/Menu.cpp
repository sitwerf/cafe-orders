#include "Menu.h"
#include "SaveText.h"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <utility>

Menu Menu::createDefault() {
    Menu menu;

    menu.addItem(MenuItem("Маргарита", 700, "Горячие блюда"));
    menu.addItem(MenuItem("Паста Карбонара", 850, "Горячие блюда"));
    menu.addItem(MenuItem("Лазанья", 900, "Горячие блюда"));
    menu.addItem(MenuItem("Брускетта", 450, "Закуски"));
    menu.addItem(MenuItem("Салат Капрезе", 520, "Салаты"));
    menu.addItem(MenuItem("Тирамису", 420, "Десерты"));
    menu.addItem(MenuItem("Лимонад", 250, "Безалкогольные напитки"));
    menu.addItem(MenuItem("Эспрессо", 180, "Безалкогольные напитки"));
    menu.addItem(MenuItem("Бокал вина", 650, "Алкогольные напитки"));
    menu.addItem(MenuItem("Ризотто с грибами", 780, "Горячие блюда"));
    menu.addItem(MenuItem("Салат с рукколой и грушей", 540, "Салаты"));
    menu.addItem(MenuItem("Фокачча с розмарином", 290, "Закуски"));
    menu.addItem(MenuItem("Панна-котта с вишней", 390, "Десерты"));
    menu.addItem(MenuItem("Апероль шприц", 620, "Алкогольные напитки"));
    menu.addItem(MenuItem("Капучино", 240, "Безалкогольные напитки"));

    return menu;
}

const std::vector<std::string>& Menu::getCategories() {
    static const std::vector<std::string> categories{
        "Горячие блюда", "Салаты", "Закуски", "Десерты", "Алкогольные напитки", "Безалкогольные напитки"
    };
    return categories;
}

std::vector<MenuItem>::iterator Menu::findItem(const std::string& name) {
    return std::find_if(items_.begin(), items_.end(), [&name](const MenuItem& item) {
        return item.getName() == name;
    });
}

bool Menu::addItem(const MenuItem& item) {
    const auto& categories = getCategories();
    const bool known = std::find(categories.begin(), categories.end(), item.getCategory()) != categories.end();
    if (item.getName().empty() || item.getName().find_first_of("\t\r\n") != std::string::npos ||
        item.getPrice() <= 0 || !known) {
        return false;
    }

    if (findItem(item.getName()) != items_.end()) return false;

    items_.push_back(item);
    return true;
}

bool Menu::removeItem(const std::string& name) {
    const auto item = findItem(name);
    if (item == items_.end()) return false;
    items_.erase(item);
    return true;
}

std::vector<MenuItem> Menu::getItemsByCategory(const std::string& categoryName) const {
    std::vector<MenuItem> result;
    for (const auto& item : items_) {
        if (item.getCategory() == categoryName)
            result.push_back(item);
    }
    return result;
}

bool Menu::saveToFile(const std::string& fileName) const {
    return saveText(fileName, [&](std::ostream& file) {
        for (const MenuItem& item : items_) {
            file << "I\t" << item.getName() << '\t' << item.getPrice()
                 << '\t' << item.getCategory() << '\n';
        }
    });
}

bool Menu::loadFromFile(const std::string& fileName,
    const std::function<std::string(const std::string&, const std::string&)>& chooseCategory) {
    std::ifstream file(fileName);
    if (!file.is_open()) return false;

    Menu loadedMenu;
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::stringstream row(line);
        std::string recordType;
        std::getline(row, recordType, '\t');

        //старые файлы меню содержат отдельные строки категорий
        if (recordType == "C") continue;
        if (recordType == "I") {
            std::string name;
            std::string priceText;
            std::string categoryName;
            std::getline(row, name, '\t');
            std::getline(row, priceText, '\t');
            std::getline(row, categoryName, '\t');

            int price = 0;
            try {
                std::size_t parsedLength = 0;
                price = std::stoi(priceText, &parsedLength);
                if (parsedLength != priceText.size()) return false;
            } catch (...) {
                return false;
            }

            if (categoryName == "Алкогольные" || categoryName == "Безалкогольные") categoryName += " напитки";
            const auto& categories = getCategories();
            if (chooseCategory && std::find(categories.begin(), categories.end(), categoryName) == categories.end())
                categoryName = chooseCategory(name, categoryName);

            if (!loadedMenu.addItem(MenuItem(name, price, categoryName)))
                return false;
        } else if (!line.empty()) {
            return false;
        }
    }
    if (file.bad() || !file.eof()) return false;
    *this = std::move(loadedMenu);
    return true;
}
