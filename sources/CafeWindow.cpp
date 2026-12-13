#include "CafeWindow.h"
#include "MenuSettingsDialog.h"
#include "ShiftHistoryDialog.h"

#include <QComboBox>
#include <filesystem>
#include <QFrame>
#include <QGridLayout>
#include <QAbstractItemView>
#include <QCursor>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QStringList>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <QWidget>
#include <string>
#include <vector>

namespace {
const std::string menuFileName = "menu.txt";

QString getOrderStatusText(OrderStatus status) {
    switch (status) {
    case OrderStatus::New: return "Новый";
    case OrderStatus::Preparing: return "Готовится";
    case OrderStatus::Ready: return "Готов";
    case OrderStatus::Issued: return "Выдан";
    case OrderStatus::Cancelled: return "Отменён";
    case OrderStatus::WrittenOff: return "Списан";
    }
    return {};
}
}

CafeWindow::CafeWindow(QWidget* parent)
    : QMainWindow(parent), categoryList_(nullptr), productsWidget_(nullptr),
      productsLayout_(nullptr), categoryTitle_(nullptr), orderSelector_(nullptr),
      orderList_(nullptr), subtotalLabel_(nullptr), discountLabel_(nullptr),
      totalLabel_(nullptr)
{
    bool migrated = false;
    const auto chooseCategory = [&](const std::string& name, const std::string& oldCategory) {
        QStringList choices;
        for (const auto& category : Menu::getCategories())
            choices << QString::fromStdString(category);
        const QString prompt = QString("Выберите новую категорию для «%1» (раньше «%2»).")
            .arg(QString::fromStdString(name), QString::fromStdString(oldCategory));
        const auto choice = QInputDialog::getItem(this, "Перенос меню", prompt, choices,
            oldCategory == "Напитки" ? choices.indexOf("Безалкогольные напитки") : 0, false);
        migrated = !choice.isEmpty();
        return choice.toStdString();
    };
    if (!menu_.loadFromFile(menuFileName, chooseCategory)) {
        menu_ = Menu::createDefault();
        std::error_code error;
        if (std::filesystem::exists(menuFileName, error) || error) {
            menuReadOnly_ = true;
            QMessageBox::warning(this, "Меню не загружено",
                "Не удалось прочитать menu.txt. Открыто стандартное меню. Исходный файл сохранён без изменений. Проверьте его или повторите перенос при следующем запуске.");
        } else if (!menu_.saveToFile(menuFileName)) {
            QMessageBox::warning(this, "Меню не сохранено", "Не удалось создать menu.txt.");
        }
    } else if (migrated && !menu_.saveToFile(menuFileName)) {
        QMessageBox::warning(this, "Перенос меню", "Не удалось записать новые категории. Исходный файл сохранён без изменений.");
    }

    buildInterface();
    createNewOrder();
}

void CafeWindow::buildInterface() {
    setWindowTitle("Ресторан Lume — заказы");
    resize(1280, 780);

    setStyleSheet(R"(
        QMainWindow, QDialog { background: #f5f2ed; }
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
        QListWidget, QTextEdit { background: #faf9f7; border: 1px solid #ebe6df; border-radius: 8px; padding: 6px; }
        QListWidget::item { color: #302d2a; border: none; }
        QListWidget::item:selected, QListWidget::item:selected:!active, QMenu::item:selected { background: #b94d32; color: #ffffff; }
        QListWidget#categories::item { padding: 7px 4px; border-radius: 6px; }
        QMenu { background: #ffffff; color: #302d2a; border: 1px solid #ded7ce; padding: 5px; }
        QMenu::item { background: transparent; color: #302d2a; padding: 8px 18px; }
        QLineEdit, QSpinBox, QComboBox { background: #ffffff; color: #302d2a; border: 1px solid #ded7ce; border-radius: 6px; padding: 7px; }
        QComboBox { combobox-popup: 0; }
        QComboBox::drop-down { border: none; width: 28px; }
        QComboBox QAbstractItemView { background: #ffffff; color: #302d2a; border: 1px solid #ded7ce; border-radius: 6px; padding: 4px; selection-background-color: #b94d32; selection-color: #ffffff; outline: 0; }
        QComboBox QAbstractItemView::item { padding: 6px 10px; }
        QFrame#orderLine { background: #ffffff; border: 1px solid #ebe6df; border-radius: 9px; }
        QGroupBox { background: #ffffff; color: #302d2a; font-weight: 600; border: 1px solid #ded7ce; border-radius: 8px; margin-top: 10px; padding: 12px; }
        QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 4px; }
    )");

    QWidget* central = new QWidget(this);
    QVBoxLayout* pageLayout = new QVBoxLayout(central);
    pageLayout->setContentsMargins(24, 20, 24, 20);
    pageLayout->setSpacing(18);

    QHBoxLayout* header = new QHBoxLayout();
    QLabel* title = new QLabel("Ресторан Lume", central);
    title->setObjectName("pageTitle");
    QPushButton* settingsButton = new QPushButton("Настройки", central);
    header->addWidget(title);
    header->addStretch();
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
    categoryList_ = new QListWidget(menuPanel);
    categoryList_->setObjectName("categories");
    for (const auto& category : Menu::getCategories())
        categoryList_->addItem(QString::fromStdString(category));
    categoryList_->setMinimumWidth(190);
    categoryList_->setMaximumWidth(250);
    productsWidget_ = new QWidget(menuPanel);
    productsLayout_ = new QGridLayout(productsWidget_);
    productsLayout_->setContentsMargins(0, 0, 0, 0);
    productsLayout_->setSpacing(12);
    productsLayout_->setAlignment(Qt::AlignTop);
    menuContent->addWidget(categoryList_);
    menuContent->addWidget(productsWidget_, 1);
    menuLayout->addLayout(menuContent, 1);

    connect(categoryList_, &QListWidget::currentTextChanged, this, &CafeWindow::rebuildProducts);
    categoryList_->setCurrentRow(0);
    connect(settingsButton, &QPushButton::clicked, this, &CafeWindow::openSettings);

    QFrame* orderPanel = new QFrame(central);
    orderPanel->setObjectName("orderPanel");
    orderPanel->setMinimumWidth(340);
    orderPanel->setMaximumWidth(390);
    QVBoxLayout* orderLayout = new QVBoxLayout(orderPanel);
    orderLayout->setContentsMargins(18, 18, 18, 18);
    orderLayout->setSpacing(12);

    orderSelector_ = new QComboBox(orderPanel);
    orderSelector_->setObjectName("orderSelector");
    orderSelector_->setPlaceholderText("Нет текущих заказов — создайте новый");
    orderList_ = new QListWidget(orderPanel);
    orderList_->setObjectName("orderList");
    orderList_->setSelectionMode(QAbstractItemView::NoSelection);
    orderList_->setSpacing(7);
    subtotalLabel_ = new QLabel(orderPanel);
    discountLabel_ = new QLabel(orderPanel);
    totalLabel_ = new QLabel(orderPanel);
    totalLabel_->setStyleSheet("font-size: 20px; font-weight: 700;");

    orderLayout->addWidget(new QLabel("Заказы смены", orderPanel));
    orderLayout->addWidget(orderSelector_);
    orderLayout->addWidget(orderList_, 1);
    for (auto* widget : {subtotalLabel_, discountLabel_, totalLabel_})
        orderLayout->addWidget(widget);

    const auto actionButton = [&](const QString& text, auto action) {
        auto* button = new QPushButton(text, orderPanel);
        orderLayout->addWidget(button);
        connect(button, &QPushButton::clicked, this, action);
        return button;
    };
    actionButton("Новый заказ", &CafeWindow::createNewOrder);
    connect(orderSelector_, &QComboBox::currentIndexChanged, this, &CafeWindow::refreshOrder);
    prepareButton_ = actionButton("Начать готовить", [this]() {
        Order* order = currentOrder();
        if (order == nullptr) return;
        if (order->getItems().empty()) {
            QMessageBox::information(this, "Пустой заказ", "Добавьте хотя бы одну позицию в заказ.");
            return;
        }
        order->startPreparing();
        refreshOrderSelector();
    });
    readyButton_ = actionButton("Заказ готов", [this]() {
        Order* order = currentOrder();
        if (order != nullptr) order->markReady();
        refreshOrderSelector();
    });
    issueButton_ = actionButton("Выдать и сохранить чек", [this]() {
        Order* order = currentOrder();
        if (!order || order->getStatus() != OrderStatus::Ready) return;

        if (order->issue(receiptWriter_, shift_.getShiftId())) {
            QMessageBox::information(this, "Чек сохранён", "Чек заказа сохранён в папку receipts.");
        } else {
            QMessageBox::warning(this, "Ошибка", "Не удалось сохранить чек заказа.");
        }
        refreshOrderSelector();
    });
    cancelButton_ = actionButton("Отменить заказ", [this]() {
        Order* order = currentOrder();
        if (order == nullptr || order->isFinished()) {
            return;
        }

        const QMessageBox::StandardButton answer = QMessageBox::question(
            this, "Отмена заказа", "Отменить текущий заказ?");
        if (answer == QMessageBox::Yes && order->cancel() &&
            order->isWriteOff()) {
            if (receiptWriter_.save(*order, shift_.getShiftId())) {
                QMessageBox::information(
                    this, "Списание сохранено", "Заказ отменён после начала готовки. Чек со списанием добавлен в историю смены.");
            } else {
                QMessageBox::warning(
                    this, "Чек списания не сохранён", "Заказ отменён. Сводка смены учтёт сумму и позиции списания, но чек заказа не удалось сохранить.");
            }
        }
        refreshOrderSelector();
    });

    issueButton_->setObjectName("primaryButton");

    content->addWidget(menuPanel, 1);
    content->addWidget(orderPanel);
    pageLayout->addLayout(content, 1);
    setCentralWidget(central);
}

void CafeWindow::rebuildProducts() {
    while (QLayoutItem* item = productsLayout_->takeAt(0)) {
        if (QWidget* widget = item->widget()) widget->deleteLater();
        delete item;
    }

    const QString category = categoryList_->currentItem()->text();
    categoryTitle_->setText(category);
    const std::vector<MenuItem> items = menu_.getItemsByCategory(category.toStdString());

    int index = 0;
    for (const MenuItem& item : items) {
        QPushButton* productButton = new QPushButton( QString::fromStdString(item.getName()) + "\n" + QString::number(item.getPrice()) + " руб.", productsWidget_);
        productButton->setObjectName("productButton");
        productButton->setMinimumHeight(92);
        productsLayout_->addWidget(productButton, index / 2, index % 2);

        connect(productButton, &QPushButton::clicked, this, [this, item] { addToOrder(item); });

        ++index;
    }
}

void CafeWindow::addToOrder(const MenuItem& item) {
    Order* order = currentOrder();
    if (order != nullptr && order->addItem(item, 1)) refreshOrder();
}

void CafeWindow::refreshOrder() {
    Order* order = currentOrder();
    const bool editable = order && order->getStatus() == OrderStatus::New;
    const QString background = !order ? "#ffffff" :
        order->getStatus() == OrderStatus::Preparing ? "#fff0cd" :
        order->getStatus() == OrderStatus::Ready ? "#e2f2e5" : "#ffffff";
    orderSelector_->setStyleSheet("QComboBox { background: " + background + "; }");
    productsWidget_->setEnabled(editable);
    prepareButton_->setEnabled(editable);
    readyButton_->setEnabled(order && order->getStatus() == OrderStatus::Preparing);
    issueButton_->setEnabled(order && order->getStatus() == OrderStatus::Ready);
    cancelButton_->setEnabled(order && !order->isFinished());

    const auto amounts = order ? order->totals() : OrderTotals{};
    subtotalLabel_->setText(QString("Сумма до скидки: %1 руб.").arg(amounts.subtotal));
    discountLabel_->setText(QString("Скидка: %1 руб.").arg(amounts.discount()));
    totalLabel_->setText(QString("Итого: %1 руб.").arg(amounts.total()));

    orderList_->clear();
    if (!order) return;
    const auto& items = order->getItems();
    for (std::size_t i = 0; i < items.size(); ++i)
        addOrderRow(items[i], i, editable);
}

void CafeWindow::addOrderRow(const OrderItem& item, std::size_t index, bool editable) {
    QListWidgetItem* listItem = new QListWidgetItem(orderList_);
    listItem->setSizeHint(QSize(0, 68));

    QFrame* row = new QFrame(orderList_);
    row->setObjectName("orderLine");
    QHBoxLayout* rowLayout = new QHBoxLayout(row);
    rowLayout->setContentsMargins(10, 7, 8, 7);
    rowLayout->setSpacing(7);

    const auto& dish = item.getMenuItem();
    auto* details = new QLabel(row);
    details->setTextFormat(Qt::PlainText);
    details->setText(QString::fromStdString(dish.getName()) + "\n" +
        QString("%1 ₽ × %2 = %3 ₽").arg(dish.getPrice()).arg(item.getQuantity()).arg(item.getTotalPrice()));
    rowLayout->addWidget(details, 1);

    const auto quantityButton = [&](const QString& label, int delta) {
        auto* button = new QPushButton(label, row);
        button->setObjectName("quantityButton");
        button->setEnabled(editable);
        connect(button, &QPushButton::clicked, this, [this, index, delta]() {
            Order* order = currentOrder();
            if (order && order->changeItemQuantity(index, delta)) refreshOrder();
        });
        return button;
    };
    auto* quantity = new QLabel(QString("%1 шт.").arg(item.getQuantity()), row);
    quantity->setMinimumWidth(46);
    quantity->setAlignment(Qt::AlignCenter);
    rowLayout->addWidget(quantityButton("−", -1));
    rowLayout->addWidget(quantity);
    rowLayout->addWidget(quantityButton("+", 1));
    orderList_->setItemWidget(listItem, row);
}

void CafeWindow::refreshOrderSelector(int preferredNumber) {
    if (!preferredNumber) preferredNumber = orderSelector_->currentData().toInt();
    const QSignalBlocker blocker(orderSelector_);
    orderSelector_->clear();

    for (const Order& order : shift_.getOrders()) {     //В списке остаются только текущие заказы
        if (order.isFinished()) continue;

        const QString label = "Заказ №" + QString::number(order.getNumber()) + " — " + getOrderStatusText(order.getStatus());
        orderSelector_->addItem(label, order.getNumber());
    }

    const int index = orderSelector_->findData(preferredNumber);
    orderSelector_->setCurrentIndex(index >= 0 ? index : 0);
    refreshOrder();
}

void CafeWindow::createNewOrder() {
    refreshOrderSelector(shift_.createOrder());
}

void CafeWindow::openSettings() {
    QMenu menu(this);
    menu.addAction("Настройки меню", this, &CafeWindow::openMenuSettings)->setEnabled(!menuReadOnly_);
    menu.addAction("Настройки смены", this, &CafeWindow::openShiftSettings);
    menu.addAction("История чеков", this, &CafeWindow::openHistory);
    menu.exec(QCursor::pos());
}

void CafeWindow::openMenuSettings() {
    MenuSettingsDialog dialog(menu_, menuFileName, this);
    dialog.exec();
    rebuildProducts();
}

void CafeWindow::openShiftSettings() {
    QMessageBox dialog(this);
    dialog.setWindowTitle("Настройки смены");
    const auto totals = shift_.summary();
    dialog.setText("Начало смены: " + QString::fromStdString(shift_.getStartedAt()) + "\n" +
        "Выдано заказов: " + QString::number(totals.issued) + "\n" +
        "Отменено заказов: " + QString::number(totals.cancelled) + "\n" +
        "Отменено после начала готовки: " + QString::number(totals.writeOffCount) + "\n" +
        "Списания (оценка по ценам меню): " + QString::number(totals.writeOffAmount) + " руб.\n" +
        "Выручка: " + QString::number(totals.revenue()) + " руб.");
    auto* closeButton = dialog.addButton("Закрыть смену и сохранить сводку", QMessageBox::ActionRole);
    dialog.setDefaultButton(dialog.addButton("Готово", QMessageBox::RejectRole));
    dialog.exec();
    if (dialog.clickedButton() == closeButton) closeShift();
}

void CafeWindow::closeShift() {
    const std::vector<int> unfinished = shift_.getUnfinishedOrderNumbers();
    if (!unfinished.empty()) {
        QStringList numbers;
        for (int number : unfinished) numbers << "№" + QString::number(number);
        QMessageBox::warning(this, "Смена не закрыта", "Перед закрытием завершите или отмените заказы: " + numbers.join(", "));
        return;
    }

    const std::string closedShiftId = shift_.getShiftId();
    if (!shift_.closeAndSaveReport()) {
        QMessageBox::warning(this, "Смена не закрыта", "Не удалось сохранить сводку смены.");
        return;
    }

    shift_ = Shift();
    createNewOrder();
    QMessageBox::information(this, "Смена закрыта", "Сводка сохранена в reports/shift_" + QString::fromStdString(closedShiftId) + ".txt. Началась новая смена.");
}

void CafeWindow::openHistory() {
    showShiftHistoryDialog(shift_.getShiftId(), this);
}

Order* CafeWindow::currentOrder() {
    return shift_.findOrder(orderSelector_->currentData().toInt());
}
