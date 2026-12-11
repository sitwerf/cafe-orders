#pragma once

#include "Menu.h"
#include "Shift.h"

#include <QMainWindow>

#include <QString>

class QLabel;
class QListWidget;
class QGridLayout;
class QComboBox;
class QTimer;
class QTreeWidget;
class QWidget;

class CafeWindow : public QMainWindow
{
public:
    explicit CafeWindow(QWidget* parent = nullptr);

private:
    void buildInterface();
    void showCategory(const QString& categoryName);
    void rebuildCategories();
    void rebuildProducts();
    void addToOrder(const MenuItem& item);
    void refreshOrderSelector();
    void refreshOrder();
    void createNewOrder();
    void openSettings();
    void openMenuSettings();
    void openShiftSettings();
    void openHistory();
    bool closeShift();
    bool saveMenu();
    void updateClock();
    Order* currentOrder();

    Menu menu_;
    Shift shift_;
    int activeOrderNumber_;
    QString selectedCategoryName_;

    QTreeWidget* categoryTree_;
    QWidget* productsWidget_;
    QGridLayout* productsLayout_;
    QLabel* categoryTitle_;
    QComboBox* orderSelector_;
    QListWidget* orderList_;
    QLabel* orderTitle_;
    QLabel* orderStatus_;
    QLabel* subtotalLabel_;
    QLabel* discountLabel_;
    QLabel* totalLabel_;
    QLabel* clockLabel_;
    QTimer* clockTimer_;
};
