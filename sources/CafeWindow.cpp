#include "CafeWindow.h"

#include "DateTime.h"
#include "Receipt.h"

#include <QComboBox>
#include <QDate>
#include <QDateTime>
#include <QDialog>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QAction>
#include <QAbstractItemView>
#include <QCursor>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QStringList>
#include <QSpinBox>
#include <QSignalBlocker>
#include <QTimer>
#include <QTextEdit>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <vector>

namespace
{
const std::string menuFileName = "menu.txt";

QString displayShiftName(const std::string& shiftId)
{
    const QString id = QString::fromStdString(shiftId);
    const QDate date = QDate::fromString(id.left(8), "yyyyMMdd");
    if (date.isValid())
    {
        const QString time = id.mid(9, 2) + ":" + id.mid(11, 2);
        return date.toString("dd.MM.yyyy") + " " + time;
    }
    return QString::fromStdString(shiftId);
}

QString readTextFile(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) return {};

    const std::string content((std::istreambuf_iterator<char>(file)),
                              std::istreambuf_iterator<char>());
    return QString::fromUtf8(content.data(), static_cast<int>(content.size()));
}

QString getOrderStatusText(OrderStatus status)
{
    switch (status)
    {
    case OrderStatus::New: return "Новый";
    case OrderStatus::Preparing: return "Готовится";
    case OrderStatus::Ready: return "Готов";
    case OrderStatus::Issued: return "Выдан";
    case OrderStatus::Cancelled: return "Отменён";
    }
    return {};
}

std::set<std::string, std::greater<std::string>> getSavedShiftIds()
{
    std::set<std::string, std::greater<std::string>> shiftIds;
    std::error_code error;

    const std::filesystem::path reportsFolder = "reports";
    if (std::filesystem::exists(reportsFolder, error) && !error)
    {
        for (const auto& entry : std::filesystem::directory_iterator(reportsFolder, error))
        {
            if (error) break;
            if (!entry.is_regular_file(error) || error) continue;

            const std::string name = entry.path().filename().string();
            if (name.compare(0, 6, "shift_") == 0 &&
                name.size() > 10 && name.substr(name.size() - 4) == ".txt")
            {
                shiftIds.insert(name.substr(6, name.size() - 10));
            }
        }
    }

    error.clear();
    const std::filesystem::path receiptsFolder = "receipts";
    if (std::filesystem::exists(receiptsFolder, error) && !error)
    {
        for (const auto& entry : std::filesystem::directory_iterator(receiptsFolder, error))
        {
            if (error) break;
            if (!entry.is_directory(error) || error) continue;

            const std::string name = entry.path().filename().string();
            if (name.compare(0, 6, "shift_") == 0)
            {
                shiftIds.insert(name.substr(6));
            }
        }
    }

    return shiftIds;
}
}

CafeWindow::CafeWindow(QWidget* parent)
    : QMainWindow(parent),
      activeOrderNumber_(0),
      selectedCategoryName_("Горячие блюда"),
      categoryTree_(nullptr),
      productsWidget_(nullptr),
      productsLayout_(nullptr),
      categoryTitle_(nullptr),
      orderSelector_(nullptr),
      orderList_(nullptr),
      orderTitle_(nullptr),
      orderStatus_(nullptr),
      subtotalLabel_(nullptr),
      discountLabel_(nullptr),
      totalLabel_(nullptr),
      clockLabel_(nullptr),
      clockTimer_(nullptr)
{
    if (!menu_.loadFromFile(menuFileName))
    {
        menu_.addCategory("Горячие блюда");
        menu_.addCategory("Закуски");
        menu_.addCategory("Салаты");
        menu_.addCategory("Десерты");
        menu_.addCategory("Напитки");
        menu_.addCategory("Безалкогольные", "Напитки");
        menu_.addCategory("Алкогольные", "Напитки");

        menu_.addItem(MenuItem("Маргарита", 700, "Горячие блюда"));
        menu_.addItem(MenuItem("Паста Карбонара", 850, "Горячие блюда"));
        menu_.addItem(MenuItem("Лазанья", 900, "Горячие блюда"));
        menu_.addItem(MenuItem("Брускетта", 450, "Закуски"));
        menu_.addItem(MenuItem("Салат Капрезе", 520, "Салаты"));
        menu_.addItem(MenuItem("Тирамису", 420, "Десерты"));
        menu_.addItem(MenuItem("Лимонад", 250, "Безалкогольные"));
        menu_.addItem(MenuItem("Эспрессо", 180, "Безалкогольные"));
        menu_.addItem(MenuItem("Бокал вина", 650, "Алкогольные"));
    }

    buildInterface();
    rebuildCategories();
    showCategory(selectedCategoryName_);
    createNewOrder();
    updateClock();

    clockTimer_ = new QTimer(this);
    connect(clockTimer_, &QTimer::timeout, this, [this]() { updateClock(); });
    clockTimer_->start(1000);

    if (!saveMenu())
    {
        QMessageBox::warning(this, "Меню не сохранено",
                             "Не удалось сохранить menu.txt в папке запуска программы.");
    }
}

void CafeWindow::buildInterface()
{
    setWindowTitle("Итальянский ресторан — заказы");
    resize(1280, 780);

    setStyleSheet(R"(
        QMainWindow { background: #f5f2ed; }
        QDialog { background: #f5f2ed; color: #302d2a; }
        QWidget { color: #302d2a; font-size: 15px; }
        QLabel { background: transparent; color: #302d2a; }
        QLabel#pageTitle { font-size: 26px; font-weight: 700; }
        QLabel#muted { color: #77716a; }
        QFrame#orderPanel { background: #ffffff; border: 1px solid #e5dfd6; border-radius: 12px; }
        QPushButton { background: #ffffff; border: 1px solid #ded7ce; border-radius: 8px; padding: 10px 14px; }
        QPushButton:hover { border-color: #b94d32; background: #fffaf6; }
        QPushButton#productButton { text-align: left; font-size: 16px; font-weight: 600; padding: 18px; }
        QPushButton#primaryButton { background: #b94d32; color: #ffffff; border: none; font-weight: 600; }
        QPushButton#primaryButton:disabled { background: #c9c1b8; color: #f8f6f3; }
        QPushButton#quantityButton { background: #f5eee8; border: none; padding: 0; min-width: 32px; min-height: 32px; font-size: 18px; font-weight: 700; }
        QPushButton#quantityButton:hover { background: #ead9cf; }
        QListWidget, QTreeWidget, QTextEdit { background: #faf9f7; border: 1px solid #ebe6df; border-radius: 8px; padding: 6px; }
        QListWidget::item { border: none; }
        QTreeWidget::item { padding: 7px 4px; border-radius: 6px; }
        QTreeWidget::item:selected { background: #b94d32; color: #ffffff; }
        QMenu { background: #ffffff; color: #302d2a; border: 1px solid #ded7ce; padding: 5px; }
        QMenu::item { background: transparent; color: #302d2a; padding: 8px 18px; }
        QMenu::item:selected { background: #b94d32; color: #ffffff; }
        QLineEdit, QSpinBox, QComboBox { background: #ffffff; color: #302d2a; border: 1px solid #ded7ce; border-radius: 6px; padding: 7px; }
        QComboBox QAbstractItemView { background: #ffffff; color: #302d2a; selection-background-color: #b94d32; selection-color: #ffffff; }
        QFrame#orderLine { background: #ffffff; border: 1px solid #ebe6df; border-radius: 9px; }
        QLabel#itemName { font-weight: 600; }
        QLabel#itemPrice { color: #77716a; font-size: 13px; }
        QGroupBox { background: #ffffff; color: #302d2a; font-weight: 600; border: 1px solid #ded7ce; border-radius: 8px; margin-top: 10px; padding: 12px; }
        QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 4px; }
    )");

    QWidget* central = new QWidget(this);
    QVBoxLayout* pageLayout = new QVBoxLayout(central);
    pageLayout->setContentsMargins(24, 20, 24, 20);
    pageLayout->setSpacing(18);

    QHBoxLayout* header = new QHBoxLayout();
    QLabel* title = new QLabel("Итальянский ресторан", central);
    title->setObjectName("pageTitle");
    clockLabel_ = new QLabel(central);
    clockLabel_->setObjectName("muted");
    QPushButton* settingsButton = new QPushButton("Настройки", central);
    header->addWidget(title);
    header->addStretch();
    header->addWidget(clockLabel_);
    header->addWidget(settingsButton);
    pageLayout->addLayout(header);

    QHBoxLayout* content = new QHBoxLayout();
    content->setSpacing(18);

    QWidget* menuPanel = new QWidget(central);
    QVBoxLayout* menuLayout = new QVBoxLayout(menuPanel);
    menuLayout->setContentsMargins(0, 0, 0, 0);
    categoryTitle_ = new QLabel(menuPanel);
    categoryTitle_->setObjectName("pageTitle");
    menuLayout->addWidget(categoryTitle_);

    QHBoxLayout* menuContent = new QHBoxLayout();
    menuContent->setSpacing(16);
    categoryTree_ = new QTreeWidget(menuPanel);
    categoryTree_->setHeaderHidden(true);
    categoryTree_->setMinimumWidth(190);
    categoryTree_->setMaximumWidth(250);
    productsWidget_ = new QWidget(menuPanel);
    productsLayout_ = new QGridLayout(productsWidget_);
    productsLayout_->setContentsMargins(0, 0, 0, 0);
    productsLayout_->setSpacing(12);
    menuContent->addWidget(categoryTree_);
    menuContent->addWidget(productsWidget_, 1);
    menuLayout->addLayout(menuContent, 1);

    connect(categoryTree_, &QTreeWidget::itemClicked, this,
            [this](QTreeWidgetItem* item, int) {
                showCategory(item->data(0, Qt::UserRole).toString());
            });
    connect(settingsButton, &QPushButton::clicked,
            this, [this]() { openSettings(); });

    QFrame* orderPanel = new QFrame(central);
    orderPanel->setObjectName("orderPanel");
    orderPanel->setMinimumWidth(340);
    orderPanel->setMaximumWidth(390);
    QVBoxLayout* orderLayout = new QVBoxLayout(orderPanel);
    orderLayout->setContentsMargins(18, 18, 18, 18);
    orderLayout->setSpacing(12);

    orderTitle_ = new QLabel(orderPanel);
    orderTitle_->setObjectName("pageTitle");
    orderSelector_ = new QComboBox(orderPanel);
    orderStatus_ = new QLabel(orderPanel);
    orderStatus_->setObjectName("muted");
    orderList_ = new QListWidget(orderPanel);
    orderList_->setObjectName("orderList");
    orderList_->setSelectionMode(QAbstractItemView::NoSelection);
    orderList_->setSpacing(7);
    subtotalLabel_ = new QLabel(orderPanel);
    discountLabel_ = new QLabel(orderPanel);
    totalLabel_ = new QLabel(orderPanel);
    totalLabel_->setStyleSheet("font-size: 20px; font-weight: 700;");

    QPushButton* newOrderButton = new QPushButton("Новый заказ", orderPanel);
    QPushButton* prepareButton = new QPushButton("Начать готовить", orderPanel);
    QPushButton* readyButton = new QPushButton("Заказ готов", orderPanel);
    QPushButton* issueButton = new QPushButton("Выдать и сохранить чек", orderPanel);
    issueButton->setObjectName("primaryButton");
    QPushButton* cancelButton = new QPushButton("Отменить заказ", orderPanel);

    orderLayout->addWidget(new QLabel("Заказы смены", orderPanel));
    orderLayout->addWidget(orderSelector_);
    orderLayout->addWidget(orderTitle_);
    orderLayout->addWidget(orderStatus_);
    orderLayout->addWidget(orderList_, 1);
    orderLayout->addWidget(subtotalLabel_);
    orderLayout->addWidget(discountLabel_);
    orderLayout->addWidget(totalLabel_);
    orderLayout->addWidget(newOrderButton);
    orderLayout->addWidget(prepareButton);
    orderLayout->addWidget(readyButton);
    orderLayout->addWidget(issueButton);
    orderLayout->addWidget(cancelButton);

    connect(newOrderButton, &QPushButton::clicked,
            this, [this]() { createNewOrder(); });
    connect(orderSelector_, &QComboBox::currentIndexChanged, this,
            [this](int index) {
        if (index < 0) return;
        activeOrderNumber_ = orderSelector_->currentData().toInt();
        refreshOrder();
    });
    connect(prepareButton, &QPushButton::clicked, this, [this]() {
        Order* order = currentOrder();
        if (order == nullptr) return;
        if (order->getItems().empty())
        {
            QMessageBox::information(this, "Пустой заказ",
                                     "Добавьте хотя бы одну позицию в заказ.");
            return;
        }
        order->startPreparing();
        refreshOrder();
    });
    connect(readyButton, &QPushButton::clicked, this, [this]() {
        Order* order = currentOrder();
        if (order != nullptr) order->markReady();
        refreshOrder();
    });
    connect(issueButton, &QPushButton::clicked, this, [this]() {
        Order* order = currentOrder();
        if (order == nullptr || !order->issue()) return;

        Receipt receipt;
        if (receipt.saveToFile(*order, shift_.getShiftId()))
        {
            QMessageBox::information(this, "Чек сохранён",
                                     "Чек заказа сохранён в папку receipts.");
        }
        else
        {
            QMessageBox::warning(this, "Ошибка",
                                 "Не удалось сохранить чек заказа.");
        }
        refreshOrder();
    });
    connect(cancelButton, &QPushButton::clicked, this, [this]() {
        Order* order = currentOrder();
        if (order == nullptr || order->getStatus() == OrderStatus::Issued ||
            order->getStatus() == OrderStatus::Cancelled)
        {
            return;
        }

        const QMessageBox::StandardButton answer = QMessageBox::question(
            this, "Отмена заказа", "Отменить текущий заказ?");
        if (answer == QMessageBox::Yes) order->cancel();
        refreshOrder();
    });

    content->addWidget(menuPanel, 1);
    content->addWidget(orderPanel);
    pageLayout->addLayout(content, 1);
    setCentralWidget(central);

    rebuildProducts();
}

void CafeWindow::rebuildCategories()
{
    categoryTree_->clear();
    std::vector<std::pair<std::string, QTreeWidgetItem*>> items;

    for (const MenuCategory& category : menu_.getCategories())
    {
        QTreeWidgetItem* parentItem = nullptr;
        for (const auto& known : items)
        {
            if (known.first == category.parentName)
            {
                parentItem = known.second;
                break;
            }
        }

        QTreeWidgetItem* item = parentItem != nullptr
            ? new QTreeWidgetItem(parentItem)
            : new QTreeWidgetItem(categoryTree_);
        item->setText(0, QString::fromStdString(category.name));
        item->setData(0, Qt::UserRole, QString::fromStdString(category.name));
        items.push_back({category.name, item});
    }

    categoryTree_->expandAll();
    if (categoryTree_->topLevelItemCount() > 0)
    {
        QTreeWidgetItem* selected = nullptr;
        for (const auto& entry : items)
        {
            if (entry.first == selectedCategoryName_.toStdString())
            {
                selected = entry.second;
                break;
            }
        }
        if (selected == nullptr) selected = categoryTree_->topLevelItem(0);
        categoryTree_->setCurrentItem(selected);
        selectedCategoryName_ = selected->data(0, Qt::UserRole).toString();
    }
}

void CafeWindow::showCategory(const QString& categoryName)
{
    selectedCategoryName_ = categoryName;
    categoryTitle_->setText(categoryName);
    rebuildProducts();
}

void CafeWindow::rebuildProducts()
{
    while (QLayoutItem* item = productsLayout_->takeAt(0))
    {
        if (QWidget* widget = item->widget()) widget->deleteLater();
        delete item;
    }

    const std::vector<MenuItem> items =
        menu_.getItemsByCategory(selectedCategoryName_.toStdString());

    int row = 0;
    int column = 0;
    for (const MenuItem& item : items)
    {
        QPushButton* productButton = new QPushButton(
            QString::fromStdString(item.getName()) + "\n" +
            QString::number(item.getPrice()) + " руб.", productsWidget_);
        productButton->setObjectName("productButton");
        productButton->setMinimumHeight(92);
        productsLayout_->addWidget(productButton, row, column);

        connect(productButton, &QPushButton::clicked, this, [this, item]() {
            addToOrder(item);
        });

        ++column;
        if (column == 2)
        {
            column = 0;
            ++row;
        }
    }
    productsLayout_->setRowStretch(row + 1, 1);
    refreshOrder();
}

void CafeWindow::addToOrder(const MenuItem& item)
{
    Order* order = currentOrder();
    if (order != nullptr && order->addItem(item, 1)) refreshOrder();
}

void CafeWindow::refreshOrder()
{
    refreshOrderSelector();
    Order* order = currentOrder();
    if (order == nullptr)
    {
        orderTitle_->setText("Нет текущих заказов");
        orderStatus_->setText("Создайте новый заказ, чтобы продолжить.");
        orderList_->clear();
        subtotalLabel_->setText("Сумма до скидки: 0 руб.");
        discountLabel_->setText("Скидка: 0 руб.");
        totalLabel_->setText("Итого: 0 руб.");

        for (QPushButton* button : findChildren<QPushButton*>())
        {
            if (button->objectName() == "productButton" ||
                button->objectName() == "quantityButton" ||
                button->text() == "Начать готовить" ||
                button->text() == "Заказ готов" ||
                button->text() == "Выдать и сохранить чек" ||
                button->text() == "Отменить заказ")
            {
                button->setEnabled(false);
            }
        }
        return;
    }

    orderTitle_->setText("Заказ №" + QString::number(order->getNumber()));
    orderStatus_->setText(getOrderStatusText(order->getStatus()));

    orderList_->clear();
    std::size_t rowIndex = 0;
    for (const OrderItem& item : order->getItems())
    {
        QListWidgetItem* listItem = new QListWidgetItem(orderList_);
        listItem->setSizeHint(QSize(0, 68));

        QFrame* row = new QFrame(orderList_);
        row->setObjectName("orderLine");
        QHBoxLayout* rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(10, 7, 8, 7);
        rowLayout->setSpacing(7);

        QVBoxLayout* itemDetails = new QVBoxLayout();
        itemDetails->setSpacing(2);
        QLabel* name = new QLabel(QString::fromStdString(item.getMenuItem().getName()), row);
        name->setObjectName("itemName");
        QLabel* price = new QLabel(
            QString::number(item.getMenuItem().getPrice()) + " ₽ × " +
            QString::number(item.getQuantity()) + " = " +
            QString::number(item.getTotalPrice()) + " ₽", row);
        price->setObjectName("itemPrice");
        itemDetails->addWidget(name);
        itemDetails->addWidget(price);

        QPushButton* minusButton = new QPushButton("−", row);
        minusButton->setObjectName("quantityButton");
        QLabel* quantity = new QLabel(QString::number(item.getQuantity()) + " шт.", row);
        quantity->setMinimumWidth(46);
        quantity->setAlignment(Qt::AlignCenter);
        QPushButton* plusButton = new QPushButton("+", row);
        plusButton->setObjectName("quantityButton");
        rowLayout->addLayout(itemDetails, 1);
        rowLayout->addWidget(minusButton);
        rowLayout->addWidget(quantity);
        rowLayout->addWidget(plusButton);
        orderList_->setItemWidget(listItem, row);

        connect(minusButton, &QPushButton::clicked, this, [this, rowIndex]() {
            Order* current = currentOrder();
            if (current != nullptr && current->changeItemQuantity(rowIndex, -1))
                refreshOrder();
        });
        connect(plusButton, &QPushButton::clicked, this, [this, rowIndex]() {
            Order* current = currentOrder();
            if (current != nullptr && current->changeItemQuantity(rowIndex, 1))
                refreshOrder();
        });
        ++rowIndex;
    }

    subtotalLabel_->setText("Сумма до скидки: " +
                            QString::number(order->getSubtotal()) + " руб.");
    discountLabel_->setText("Скидка: " +
                            QString::number(order->getDiscountAmount()) + " руб.");
    totalLabel_->setText("Итого: " + QString::number(order->getTotal()) + " руб.");

    const bool isNew = order->getStatus() == OrderStatus::New;
    const bool isPreparing = order->getStatus() == OrderStatus::Preparing;
    const bool isReady = order->getStatus() == OrderStatus::Ready;
    const bool isFinal = order->getStatus() == OrderStatus::Issued ||
                         order->getStatus() == OrderStatus::Cancelled;

    for (QPushButton* button : findChildren<QPushButton*>())
    {
        if (button->objectName() == "productButton") button->setEnabled(isNew);
        if (button->objectName() == "quantityButton") button->setEnabled(isNew);
        if (button->text() == "Начать готовить") button->setEnabled(isNew);
        if (button->text() == "Заказ готов") button->setEnabled(isPreparing);
        if (button->text() == "Выдать и сохранить чек") button->setEnabled(isReady);
        if (button->text() == "Отменить заказ") button->setEnabled(!isFinal);
    }

}

void CafeWindow::refreshOrderSelector()
{
    const QSignalBlocker blocker(orderSelector_);
    orderSelector_->clear();

    for (const Order& order : shift_.getOrders())
    {
        if (order.getStatus() == OrderStatus::Issued ||
            order.getStatus() == OrderStatus::Cancelled)
        {
            continue;
        }

        const QString label = "Заказ №" + QString::number(order.getNumber()) +
                              " — " + getOrderStatusText(order.getStatus());
        orderSelector_->addItem(label, order.getNumber());
    }

    int selectedIndex = orderSelector_->findData(activeOrderNumber_);
    if (selectedIndex < 0 && orderSelector_->count() > 0)
    {
        selectedIndex = 0;
        activeOrderNumber_ = orderSelector_->currentData().toInt();
    }
    else if (selectedIndex < 0)
    {
        activeOrderNumber_ = 0;
    }

    orderSelector_->setCurrentIndex(selectedIndex);
}

void CafeWindow::createNewOrder()
{
    activeOrderNumber_ = shift_.createOrder();
    refreshOrder();
}

void CafeWindow::openSettings()
{
    QMenu menu(this);
    QAction* menuAction = menu.addAction("Меню и категории");
    QAction* shiftAction = menu.addAction("Настройки смены");
    QAction* historyAction = menu.addAction("История чеков");

    QAction* selected = menu.exec(QCursor::pos());
    if (selected == menuAction) openMenuSettings();
    else if (selected == shiftAction) openShiftSettings();
    else if (selected == historyAction) openHistory();
}

void CafeWindow::openMenuSettings()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Меню и категории");
    dialog.resize(780, 560);
    QHBoxLayout* layout = new QHBoxLayout(&dialog);

    QVBoxLayout* itemsColumn = new QVBoxLayout();
    itemsColumn->addWidget(new QLabel("Позиции меню", &dialog));
    QListWidget* itemList = new QListWidget(&dialog);
    QPushButton* removeItemButton = new QPushButton("Удалить позицию", &dialog);
    itemsColumn->addWidget(itemList, 1);
    itemsColumn->addWidget(removeItemButton);

    QVBoxLayout* editColumn = new QVBoxLayout();
    QGroupBox* addItemGroup = new QGroupBox("Добавить позицию", &dialog);
    QFormLayout* itemForm = new QFormLayout(addItemGroup);
    QLineEdit* itemName = new QLineEdit(addItemGroup);
    QSpinBox* itemPrice = new QSpinBox(addItemGroup);
    itemPrice->setRange(1, 1000000);
    itemPrice->setSuffix(" руб.");
    QComboBox* itemCategory = new QComboBox(addItemGroup);
    for (const MenuCategory& category : menu_.getCategories())
    {
        const QString indent = category.parentName.empty() ? "" : "   └ ";
        itemCategory->addItem(indent + QString::fromStdString(category.name),
                               QString::fromStdString(category.name));
    }
    itemForm->addRow("Название:", itemName);
    itemForm->addRow("Цена:", itemPrice);
    itemForm->addRow("Категория:", itemCategory);
    QPushButton* addItemButton = new QPushButton("Добавить позицию", addItemGroup);
    itemForm->addRow(addItemButton);

    QGroupBox* categoriesGroup = new QGroupBox("Категории", &dialog);
    QVBoxLayout* categoryForm = new QVBoxLayout(categoriesGroup);
    QListWidget* categoryList = new QListWidget(categoriesGroup);
    QLineEdit* categoryName = new QLineEdit(categoriesGroup);
    categoryName->setPlaceholderText("Название новой категории");
    QComboBox* parentCategory = new QComboBox(categoriesGroup);
    parentCategory->addItem("Без родительской категории", QString());
    for (const MenuCategory& category : menu_.getCategories())
    {
        parentCategory->addItem(QString::fromStdString(category.name),
                                QString::fromStdString(category.name));
    }
    QPushButton* addCategoryButton = new QPushButton("Добавить категорию", categoriesGroup);
    QPushButton* removeCategoryButton = new QPushButton("Удалить выбранную категорию", categoriesGroup);
    categoryForm->addWidget(categoryList, 1);
    categoryForm->addWidget(categoryName);
    categoryForm->addWidget(parentCategory);
    categoryForm->addWidget(addCategoryButton);
    categoryForm->addWidget(removeCategoryButton);

    editColumn->addWidget(addItemGroup);
    editColumn->addWidget(categoriesGroup, 1);

    layout->addLayout(itemsColumn, 1);
    layout->addLayout(editColumn, 1);

    const auto refreshLists = [this, itemList, categoryList, itemCategory,
                               parentCategory]() {
        itemList->clear();
        for (const MenuItem& item : menu_.getItems())
        {
            QListWidgetItem* row = new QListWidgetItem(
                QString::fromStdString(item.getName()) + " — " +
                QString::number(item.getPrice()) + " руб. (" +
                QString::fromStdString(item.getCategory()) + ")", itemList);
            row->setData(Qt::UserRole, QString::fromStdString(item.getName()));
        }

        categoryList->clear();
        itemCategory->clear();
        parentCategory->clear();
        parentCategory->addItem("Без родительской категории", QString());
        for (const MenuCategory& category : menu_.getCategories())
        {
            const QString name = QString::fromStdString(category.name);
            const QString prefix = category.parentName.empty() ? "" : "   └ ";
            QListWidgetItem* row = new QListWidgetItem(prefix + name, categoryList);
            row->setData(Qt::UserRole, name);
            itemCategory->addItem(prefix + name, name);
            parentCategory->addItem(name, name);
        }
    };
    refreshLists();

    connect(addItemButton, &QPushButton::clicked, &dialog,
            [this, &dialog, itemName, itemPrice, itemCategory,
             refreshLists]() {
        if (itemName->text().trimmed().isEmpty())
        {
            QMessageBox::warning(&dialog, "Позиция не добавлена",
                                 "Введите название блюда или напитка.");
            return;
        }

        const Menu previousMenu = menu_;
        const MenuItem item(itemName->text().trimmed().toStdString(),
                            itemPrice->value(), itemCategory->currentData().toString().toStdString());
        if (!menu_.addItem(item))
        {
            QMessageBox::warning(&dialog, "Позиция не добавлена",
                                 "Проверьте название и категорию: позиция с таким именем уже есть.");
            return;
        }
        if (!saveMenu())
        {
            menu_ = previousMenu;
            QMessageBox::warning(&dialog, "Ошибка сохранения",
                                 "Не удалось записать изменения в menu.txt.");
            return;
        }
        itemName->clear();
        refreshLists();
        rebuildProducts();
    });

    connect(removeItemButton, &QPushButton::clicked, &dialog,
            [this, &dialog, itemList, refreshLists]() {
        QListWidgetItem* selectedItem = itemList->currentItem();
        if (selectedItem == nullptr) return;
        const std::string name = selectedItem->data(Qt::UserRole).toString().toStdString();
        const Menu previousMenu = menu_;
        if (menu_.removeItem(name) && saveMenu())
        {
            refreshLists();
            rebuildCategories();
            rebuildProducts();
        }
        else
        {
            menu_ = previousMenu;
            QMessageBox::warning(&dialog, "Ошибка", "Не удалось удалить позицию.");
        }
    });

    connect(addCategoryButton, &QPushButton::clicked, &dialog,
            [this, &dialog, categoryName, parentCategory, refreshLists]() {
        const QString name = categoryName->text().trimmed();
        const Menu previousMenu = menu_;
        if (name.isEmpty() || !menu_.addCategory(
                name.toStdString(), parentCategory->currentData().toString().toStdString()))
        {
            QMessageBox::warning(&dialog, "Категория не добавлена",
                                 "Введите уникальное название и выберите существующую родительскую категорию.");
            return;
        }
        if (!saveMenu())
        {
            menu_ = previousMenu;
            QMessageBox::warning(&dialog, "Ошибка сохранения",
                                 "Не удалось записать изменения в menu.txt.");
            return;
        }
        categoryName->clear();
        refreshLists();
        rebuildCategories();
    });

    connect(removeCategoryButton, &QPushButton::clicked, &dialog,
            [this, &dialog, categoryList, refreshLists]() {
        QListWidgetItem* selectedItem = categoryList->currentItem();
        if (selectedItem == nullptr) return;
        const std::string name = selectedItem->data(Qt::UserRole).toString().toStdString();
        const Menu previousMenu = menu_;
        if (!menu_.removeCategory(name))
        {
            QMessageBox::warning(&dialog, "Категория не удалена",
                                 "Сначала удалите из неё позиции и вложенные категории.");
            return;
        }
        if (!saveMenu())
        {
            menu_ = previousMenu;
            QMessageBox::warning(&dialog, "Ошибка сохранения",
                                 "Не удалось записать изменения в menu.txt.");
            return;
        }
        refreshLists();
        rebuildCategories();
        if (!menu_.hasCategory(selectedCategoryName_.toStdString()))
        {
            selectedCategoryName_ = menu_.getCategories().empty()
                ? QString() : QString::fromStdString(menu_.getCategories().front().name);
        }
        showCategory(selectedCategoryName_);
    });

    dialog.exec();
}

void CafeWindow::openShiftSettings()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Настройки смены");
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    QLabel* information = new QLabel(&dialog);
    information->setText(
        "Начало смены: " + QString::fromStdString(shift_.getStartedAt()) + "\n" +
        "Выдано заказов: " + QString::number(shift_.getIssuedOrdersCount()) + "\n" +
        "Отменено заказов: " + QString::number(shift_.getCancelledOrdersCount()) + "\n" +
        "Выручка: " + QString::number(shift_.getRevenue()) + " руб.");
    QPushButton* closeButton = new QPushButton("Закрыть смену и сохранить сводку", &dialog);
    QPushButton* doneButton = new QPushButton("Готово", &dialog);
    layout->addWidget(information);
    layout->addWidget(closeButton);
    layout->addWidget(doneButton);
    connect(closeButton, &QPushButton::clicked, &dialog,
            [this, &dialog]() { if (closeShift()) dialog.accept(); });
    connect(doneButton, &QPushButton::clicked, &dialog, &QDialog::accept);
    dialog.exec();
}

bool CafeWindow::closeShift()
{
    const std::vector<int> unfinished = shift_.getUnfinishedOrderNumbers();
    if (!unfinished.empty())
    {
        QStringList numbers;
        for (int number : unfinished) numbers << "№" + QString::number(number);
        QMessageBox::warning(this, "Смена не закрыта",
                             "Перед закрытием завершите или отмените заказы: " +
                             numbers.join(", "));
        return false;
    }

    const std::string closedShiftId = shift_.getShiftId();
    if (!shift_.closeAndSaveReport())
    {
        QMessageBox::warning(this, "Смена не закрыта",
                             "Не удалось сохранить сводку смены.");
        return false;
    }

    shift_ = Shift();
    activeOrderNumber_ = shift_.createOrder();
    refreshOrder();
    QMessageBox::information(
        this, "Смена закрыта",
        "Сводка сохранена в reports/shift_" +
        QString::fromStdString(closedShiftId) + ".txt. Началась новая смена.");
    return true;
}

void CafeWindow::openHistory()
{
    QDialog dialog(this);
    dialog.setWindowTitle("История чеков и смен");
    dialog.resize(900, 600);
    QVBoxLayout* layout = new QVBoxLayout(&dialog);

    QLabel* note = new QLabel(
        "Сводки смен сохраняются. Чеки отдельных заказов хранятся за последние 14 смен.",
        &dialog);
    QComboBox* period = new QComboBox(&dialog);
    period->addItem("Сегодня");
    period->addItem("Прошлые смены");
    QHBoxLayout* content = new QHBoxLayout();
    QListWidget* shiftsList = new QListWidget(&dialog);
    QTextEdit* details = new QTextEdit(&dialog);
    details->setReadOnly(true);
    content->addWidget(shiftsList, 1);
    content->addWidget(details, 2);
    layout->addWidget(note);
    layout->addWidget(period);
    layout->addLayout(content, 1);

    const std::string today = QDate::currentDate().toString("yyyyMMdd").toStdString();
    const auto refreshShiftList = [this, period, shiftsList, details, today]() {
        shiftsList->clear();
        details->clear();
        std::set<std::string, std::greater<std::string>> shiftIds = getSavedShiftIds();
        shiftIds.insert(shift_.getShiftId());

        for (const std::string& shiftId : shiftIds)
        {
            const bool isToday = shiftId.compare(0, today.size(), today) == 0;
            if ((period->currentIndex() == 0) != isToday) continue;

            QListWidgetItem* item = new QListWidgetItem(displayShiftName(shiftId), shiftsList);
            item->setData(Qt::UserRole, QString::fromStdString(shiftId));
        }
    };
    const auto showShiftDetails = [shiftsList, details]() {
        QListWidgetItem* selected = shiftsList->currentItem();
        if (selected == nullptr) return;

        const std::string shiftId = selected->data(Qt::UserRole).toString().toStdString();
        const std::filesystem::path reportPath =
            std::filesystem::path("reports") / ("shift_" + shiftId + ".txt");
        QString text = readTextFile(reportPath);
        if (text.isEmpty())
        {
            text = "Смена ещё не закрыта.\n";
        }

        const std::filesystem::path receiptFolder =
            std::filesystem::path("receipts") / ("shift_" + shiftId);
        std::vector<std::filesystem::path> receiptFiles;
        std::error_code error;
        if (std::filesystem::exists(receiptFolder, error) && !error)
        {
            for (const auto& entry : std::filesystem::directory_iterator(receiptFolder, error))
            {
                if (error) break;
                if (entry.is_regular_file(error) && !error &&
                    entry.path().extension() == ".txt")
                {
                    receiptFiles.push_back(entry.path());
                }
            }
        }
        std::sort(receiptFiles.begin(), receiptFiles.end());
        for (const auto& receiptPath : receiptFiles)
        {
            text += "\n\n------------------------------\n";
            text += readTextFile(receiptPath);
        }
        if (receiptFiles.empty())
        {
            text += "\n\nДля этой смены нет сохранённых чеков заказов.";
        }
        details->setPlainText(text);
    };

    connect(period, &QComboBox::currentIndexChanged, &dialog,
            [refreshShiftList](int) { refreshShiftList(); });
    connect(shiftsList, &QListWidget::currentItemChanged, &dialog,
            [showShiftDetails](QListWidgetItem*, QListWidgetItem*) {
                showShiftDetails();
            });
    refreshShiftList();
    dialog.exec();
}

bool CafeWindow::saveMenu()
{
    return menu_.saveToFile(menuFileName);
}

void CafeWindow::updateClock()
{
    clockLabel_->setText(QString::fromStdString(getCurrentDateTime()));
}

Order* CafeWindow::currentOrder()
{
    if (activeOrderNumber_ == 0) return nullptr;
    return shift_.findOrder(activeOrderNumber_);
}
