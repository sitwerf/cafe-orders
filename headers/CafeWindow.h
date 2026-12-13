#pragma once

#include "Menu.h"
#include "Shift.h"
#include "Receipt.h"
#include <QMainWindow>

class QLabel;
class QListWidget;
class QGridLayout;
class QComboBox;
class QPushButton;
class QWidget;

class CafeWindow : public QMainWindow {
public:
    explicit CafeWindow(QWidget* parent = nullptr);

private:
    void buildInterface();
    void rebuildProducts();
    void addToOrder(const MenuItem& item);
    void refreshOrderSelector(int preferredNumber = 0);
    void refreshOrder();
    void addOrderRow(const OrderItem& item, std::size_t index, bool editable);
    void createNewOrder();
    void openSettings();
    void openMenuSettings();
    void openShiftSettings();
    void openHistory();
    void closeShift();
    Order* currentOrder();

    Menu menu_;
    bool menuReadOnly_ = false;
    Shift shift_;
    FileReceiptWriter receiptWriter_;

    QListWidget* categoryList_;
    QWidget* productsWidget_;
    QGridLayout* productsLayout_;
    QLabel* categoryTitle_;
    QComboBox* orderSelector_;
    QPushButton* prepareButton_ = nullptr;
    QPushButton* readyButton_ = nullptr;
    QPushButton* issueButton_ = nullptr;
    QPushButton* cancelButton_ = nullptr;
    QListWidget* orderList_;
    QLabel* subtotalLabel_;
    QLabel* discountLabel_;
    QLabel* totalLabel_;

};
