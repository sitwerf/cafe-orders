#include "MenuSettingsDialog.h"
#include <QAbstractItemView>
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <string>
#include <utility>

MenuSettingsDialog::MenuSettingsDialog(Menu& menu, const std::string& fileName, QWidget* parent)
    : QDialog(parent), menu_(menu), fileName_(fileName),
      itemList_(nullptr), itemName_(nullptr), itemPrice_(nullptr),
      itemCategory_(nullptr)
{
    setWindowTitle("Настройки меню");
    resize(780, 420);

    QHBoxLayout* layout = new QHBoxLayout(this);
    QVBoxLayout* itemsColumn = new QVBoxLayout();
    itemsColumn->addWidget(new QLabel("Позиции меню", this));

    itemList_ = new QListWidget(this);
    const auto button = [this](const QString& label, void (MenuSettingsDialog::*action)()) {
        auto* result = new QPushButton(label, this);
        connect(result, &QPushButton::clicked, this, action);
        return result;
    };
    itemsColumn->addWidget(itemList_, 1);
    itemsColumn->addWidget(button("Удалить позицию", &MenuSettingsDialog::removeItem));

    QGroupBox* addItemGroup = new QGroupBox("Добавить позицию", this);
    QFormLayout* itemForm = new QFormLayout(addItemGroup);
    itemName_ = new QLineEdit(addItemGroup);
    itemPrice_ = new QSpinBox(addItemGroup);
    itemPrice_->setRange(1, 1000000);
    itemPrice_->setSuffix(" руб.");
    itemCategory_ = new QComboBox(addItemGroup);
    itemCategory_->view()->setMinimumWidth(250);
    itemForm->addRow("Название:", itemName_);
    itemForm->addRow("Цена:", itemPrice_);
    itemForm->addRow("Категория:", itemCategory_);

    itemForm->addRow(button("Добавить позицию", &MenuSettingsDialog::addItem));

    for (const auto& category : Menu::getCategories()) {
        itemCategory_->addItem(QString::fromStdString(category));
    }
    layout->addLayout(itemsColumn, 1);
    layout->addWidget(addItemGroup, 1, Qt::AlignTop);
    refreshLists();
}

void MenuSettingsDialog::refreshLists() {
    itemList_->clear();
    for (const MenuItem& item : menu_.getItems()) {
        const QString label = QString::fromStdString(item.getName()) + " — " + QString::number(item.getPrice()) + " руб. (" + QString::fromStdString(item.getCategory()) + ")";
        QListWidgetItem* row = new QListWidgetItem(label, itemList_);
        row->setData(Qt::UserRole, QString::fromStdString(item.getName()));
    }
}

bool MenuSettingsDialog::saveChanges(Menu& edited) {
    if (!edited.saveToFile(fileName_)) {
        QMessageBox::warning(this, "Ошибка сохранения", "Не удалось записать изменения в menu.txt.");
        return false;
    }
    menu_ = std::move(edited);
    refreshLists();
    return true;
}

void MenuSettingsDialog::addItem() {
    if (itemName_->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Позиция не добавлена", "Введите название блюда или напитка.");
        return;
    }

    Menu edited = menu_;
    const MenuItem item(itemName_->text().trimmed().toStdString(), itemPrice_->value(), itemCategory_->currentText().toStdString());
    if (!edited.addItem(item)) {
        QMessageBox::warning(this, "Позиция не добавлена", "Проверьте название и категорию: позиция с таким именем уже есть.");
        return;
    }
    if (saveChanges(edited)) itemName_->clear();
}

void MenuSettingsDialog::removeItem() {
    QListWidgetItem* selectedItem = itemList_->currentItem();
    if (selectedItem == nullptr) return;

    const QString selectedName = selectedItem->data(Qt::UserRole).toString();
    if (QMessageBox::question( this, "Удалить позицию?", QString("Удалить «%1» из меню?").arg(selectedName), QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }

    Menu edited = menu_;
    if (!edited.removeItem(selectedName.toStdString())) {
        QMessageBox::warning(this, "Ошибка", "Не удалось удалить позицию.");
        return;
    }
    saveChanges(edited);
}
