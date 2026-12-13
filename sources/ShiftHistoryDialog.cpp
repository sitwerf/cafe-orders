#include "ShiftHistoryDialog.h"
#include <QDate>
#include <QDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QDir>
#include <QFile>
#include <set>

namespace {
QString displayShiftName(const QString& id) {
    const QDate date = QDate::fromString(id.left(8), "yyyyMMdd");
    if (!date.isValid()) return id;

    const QString time = id.mid(9, 2) + ":" + id.mid(11, 2);
    return date.toString("dd.MM.yyyy") + " " + time;
}

QString readTextFile(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return {};
    return QString::fromUtf8(file.readAll());
}

std::set<QString, std::greater<QString>> savedShifts(const QString& current) {
    std::set<QString, std::greater<QString>> ids{current};
    for (const QString& name : QDir("reports").entryList({"shift_?*.txt"}, QDir::Files | QDir::CaseSensitive))
        ids.insert(name.mid(6, name.size() - 10));
    for (const QString& name : QDir("receipts").entryList({"shift_*"}, QDir::Dirs | QDir::CaseSensitive))
        ids.insert(name.mid(6));
    return ids;
}
}

void showShiftHistoryDialog(const std::string& currentShiftId, QWidget* parent) {
    QDialog dialog(parent);
    dialog.setWindowTitle("История чеков и смен");
    dialog.resize(900, 600);
    QVBoxLayout* layout = new QVBoxLayout(&dialog);

    QLabel* note = new QLabel( "Сводки смен сохраняются. Чеки отдельных заказов хранятся за последние 14 смен.", &dialog);
    QHBoxLayout* content = new QHBoxLayout();
    QListWidget* shiftsList = new QListWidget(&dialog);
    QTextEdit* details = new QTextEdit(&dialog);
    details->setReadOnly(true);
    content->addWidget(shiftsList, 1);
    content->addWidget(details, 2);
    layout->addWidget(note);
    layout->addLayout(content, 1);

    for (const QString& shiftId : savedShifts(QString::fromStdString(currentShiftId))) {
        auto* item = new QListWidgetItem(displayShiftName(shiftId), shiftsList);
        item->setData(Qt::UserRole, shiftId);
    }

    const auto showShiftDetails = [shiftsList, details]() {
        QListWidgetItem* selected = shiftsList->currentItem();
        if (selected == nullptr) return;

        const QString shift = "shift_" + selected->data(Qt::UserRole).toString();
        QString text = readTextFile("reports/" + shift + ".txt");
        if (text.isEmpty()) text = "Смена ещё не закрыта.\n";

        const QDir folder("receipts/" + shift);
        const auto receiptFiles = folder.entryList({"*.txt"}, QDir::Files | QDir::Hidden | QDir::CaseSensitive, QDir::Name);
        for (const QString& name : receiptFiles) {
            text += "\n\n------------------------------\n";
            text += readTextFile(folder.filePath(name));
        }
        if (receiptFiles.empty()) {
            text += "\n\nДля этой смены нет сохранённых чеков заказов.";
        }
        details->setPlainText(text);
    };

    QObject::connect(shiftsList, &QListWidget::currentItemChanged, &dialog, showShiftDetails);

    shiftsList->setCurrentRow(0);
    dialog.exec();
}
