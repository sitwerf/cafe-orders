#pragma once
#include "Menu.h"
#include <QDialog>
#include <string>

class QComboBox;
class QListWidget;
class QLineEdit;
class QSpinBox;

class MenuSettingsDialog : public QDialog {
public:
    MenuSettingsDialog(Menu& menu, const std::string& fileName, QWidget* parent = nullptr);

private:
    void refreshLists();
    bool saveChanges(Menu& edited);
    void addItem();
    void removeItem();

    Menu& menu_;
    std::string fileName_;

    QListWidget* itemList_;
    QLineEdit* itemName_;
    QSpinBox* itemPrice_;
    QComboBox* itemCategory_;
};
