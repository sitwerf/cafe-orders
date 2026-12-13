#include "CafeWindow.h"
#include "Menu.h"
#include "Receipt.h"
#include "Shift.h"
#include "MenuSettingsDialog.h"
#include "ShiftHistoryDialog.h"
#include <QApplication>
#include <QComboBox>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QTextEdit>
#include <QTimer>
#include <QScopeGuard>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>
#include <fstream>
#include <limits>
#include <set>
#include <stdexcept>

class RetryWriter : public ReceiptWriter {
public:
    int attempts = 0;
    bool save(const Order&, const std::string&) override {
        ++attempts;
        return attempts == 2;
    }
};

class RecordingWriter : public ReceiptWriter {
public:
    int attempts = 0;
    bool save(const Order&, const std::string&) override {
        ++attempts;
        return true;
    }
};

class CafeTests : public QObject {
    Q_OBJECT
    QTemporaryDir files_;
    QString originalDir_ = QDir::currentPath();

private slots:
    void initTestCase() {
        QVERIFY(files_.isValid());
        QVERIFY(QDir::setCurrent(files_.path()));
    }

    void cleanupTestCase() {
        QVERIFY(QDir::setCurrent(originalDir_));
    }

    void retryIssue() {
        Order order(1);
        RetryWriter writer;
        QVERIFY(!order.issue(writer, "test"));
        QCOMPARE(writer.attempts, 0);
        QVERIFY(order.addItem(MenuItem("Паста", 800, "Горячие блюда"), 1));
        QVERIFY(order.startPreparing());
        QVERIFY(order.markReady());

        QVERIFY(!order.issue(writer, "test"));
        QCOMPARE(order.getStatus(), OrderStatus::Ready);
        QVERIFY(!order.isFinished());
        QCOMPARE(order.totals().total(), 800);

        QVERIFY(order.issue(writer, "test"));
        QCOMPARE(order.getStatus(), OrderStatus::Issued);
        QVERIFY(order.isFinished());
        QVERIFY(!order.issue(writer, "test"));
        QCOMPARE(writer.attempts, 2);
    }

    void lastPortionRemoved() {
        Order order(1);
        const MenuItem soup("Суп", 450, "Горячие блюда");
        QVERIFY(order.addItem(soup, 1));
        QVERIFY(order.addItem(soup, 1));
        QCOMPARE(order.getItems().size(), 1u);
        QCOMPARE(order.getItems().front().getQuantity(), 2);
        QCOMPARE(order.totals().total(), 900);

        QVERIFY(order.changeItemQuantity(0, -1));
        QCOMPARE(order.totals().total(), 450);
        QVERIFY(order.changeItemQuantity(0, -1));
        QVERIFY(order.getItems().empty());
        QCOMPARE(order.totals().total(), 0);
        QVERIFY(!order.startPreparing());
    }

    void retryFileReceipt() {
        Order order(3);
        QVERIFY(order.addItem(MenuItem("Чай", 150, "Безалкогольные напитки"), 2));
        QVERIFY(order.startPreparing());
        QVERIFY(order.markReady());

        QVERIFY(QDir().mkpath("receipts"));
        QFile blocker("receipts/shift_retry");
        QVERIFY(blocker.open(QIODevice::WriteOnly));
        blocker.close();
        FileReceiptWriter writer;
        QVERIFY(!order.issue(writer, "retry"));
        QCOMPARE(order.getStatus(), OrderStatus::Ready);

        QVERIFY(blocker.remove());
        QVERIFY(order.issue(writer, "retry"));
        QCOMPARE(order.getStatus(), OrderStatus::Issued);
        QFile receipt("receipts/shift_retry/receipt_3.txt");
        QVERIFY(receipt.open(QIODevice::ReadOnly));
        QVERIFY(QString::fromUtf8(receipt.readAll()).contains("Итого: 300 руб."));
    }

    void invalidMenuKeepsCurrentItems() {
        Menu menu;
        QVERIFY(menu.addItem(MenuItem("Салат", 500, "Салаты")));
        std::ofstream file("invalid-menu.txt");
        file << "I\tСок\t150\tБезалкогольные напитки\n"
             << "I\tКофе\t200abc\tБезалкогольные напитки\n";
        file.close();
        QVERIFY(file.good());

        QVERIFY(!menu.loadFromFile("invalid-menu.txt"));
        QCOMPARE(menu.getItems().size(), 1u);
        const auto& item = menu.getItems().front();
        QVERIFY(item.getName() == "Салат" && item.getCategory() == "Салаты");
        QCOMPARE(item.getPrice(), 500);
    }

    void separateOrdersAndCancellation() {
        Shift shift;
        int first = shift.createOrder();
        int second = shift.createOrder();
        auto* preparing = shift.findOrder(first);
        auto* fresh = shift.findOrder(second);
        QVERIFY(preparing && fresh);
        QVERIFY(!preparing->startPreparing());
        QVERIFY(preparing->addItem(MenuItem("Салат", 500, "Салаты"), 2));
        QVERIFY(preparing->changeItemQuantity(0, -1));
        QVERIFY(preparing->startPreparing());
        QVERIFY(!preparing->changeItemQuantity(0, 1));
        QVERIFY(!shift.closeAndSaveReport());
        QVERIFY(fresh->getItems().empty());
        QVERIFY(fresh->cancel());
        QVERIFY(!fresh->isWriteOff());
        QVERIFY(preparing->cancel());
        QVERIFY(preparing->isWriteOff());
        FileReceiptWriter writer;
        QVERIFY(writer.save(*preparing, shift.getShiftId()));
        const auto totals = shift.summary();
        QCOMPARE(totals.cancelled, 2);
        QCOMPARE(totals.writeOffCount, 1);
        QCOMPARE(totals.writeOffAmount, 500);
        QVERIFY(shift.getUnfinishedOrderNumbers().empty());
        QVERIFY(shift.closeAndSaveReport());
    }

    void cancelReadyOrder() {
        Shift shift;
        Order* order = shift.findOrder(shift.createOrder());
        QVERIFY(order);
        QVERIFY(order->addItem(MenuItem("Паста", 1200, "Горячие блюда"), 2));
        QVERIFY(order->startPreparing());
        QVERIFY(order->markReady());
        QVERIFY(order->cancel());
        QCOMPARE(order->getStatus(), OrderStatus::WrittenOff);
        QVERIFY(!order->cancel());
        QVERIFY(shift.getUnfinishedOrderNumbers().empty());

        const auto totals = shift.summary();
        QCOMPARE(totals.cancelled, 1);
        QCOMPARE(totals.writeOffCount, 1);
        QCOMPARE(totals.writeOffAmount, 2400);
        QCOMPARE(totals.revenue(), 0);
    }

    void discountAndFileReceipt() {
        Order order(7);
        QVERIFY(order.addItem(MenuItem("Паста", 1999, "Горячие блюда"), 1));
        QCOMPARE(order.totals().discount(), 0);
        QVERIFY(order.addItem(MenuItem("Вода", 1, "Безалкогольные напитки"), 1));
        QCOMPARE(order.totals().discount(), 200);
        QVERIFY(order.startPreparing());
        QVERIFY(order.markReady());
        FileReceiptWriter writer;
        QVERIFY(order.issue(writer, "sample"));
        QFile receipt("receipts/shift_sample/receipt_7.txt");
        QVERIFY(receipt.open(QIODevice::ReadOnly));
        const auto text = QString::fromUtf8(receipt.readAll());
        QVERIFY(text.contains("Статус: Выдан"));
        QVERIFY(text.contains("Итого: 1800 руб."));
        QVERIFY(text.contains("Паста") && text.contains("Вода"));
    }

    void invalidOrderPrices() {
        Order order(1);
        for (int price : {-100, 0}) {
            const MenuItem item("Паста", price, "Горячие блюда");
            QVERIFY(!order.addItem(item, 1));
            QVERIFY_THROWS_EXCEPTION(std::invalid_argument, OrderItem(item, 1));
        }
        QVERIFY(order.getItems().empty());
        QCOMPARE(order.totals().total(), 0);
        QCOMPARE(order.getStatus(), OrderStatus::New);
    }

    void orderAmountLimits() {
        const int limit = std::numeric_limits<int>::max();
        const MenuItem ruble("Вода", 1, "Безалкогольные напитки");
        const MenuItem expensive("Паста", limit, "Горячие блюда");
        Order order(1);
        QVERIFY(!order.addItem(expensive, 2));
        QVERIFY(order.getItems().empty());
        QVERIFY(order.addItem(expensive, 1));
        QVERIFY(!order.addItem(ruble, 1));
        QVERIFY(!order.changeItemQuantity(0, 1));
        QCOMPARE(order.getItems().front().getQuantity(), 1);
        QCOMPARE(order.totals().subtotal, limit);
        QCOMPARE(order.totals().total(), limit - limit / 10);

        Order combined(2);
        QVERIFY(combined.addItem(ruble, limit - 1));
        QVERIFY(combined.addItem(MenuItem("Чай", 1, "Безалкогольные напитки"), 1));
        QVERIFY(!combined.addItem(ruble, 1));
        QVERIFY(!combined.changeItemQuantity(0, 1));
        QCOMPARE(combined.totals().subtotal, limit);
        QVERIFY(combined.changeItemQuantity(0, -limit));
        QCOMPARE(combined.totals().subtotal, 1);

        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, OrderItem(expensive, 2));
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, OrderItem(ruble, 0));
        OrderItem item(ruble, limit);
        QVERIFY(!item.changeQuantity(1));
        QVERIFY(!item.changeQuantity(std::numeric_limits<int>::min()));
        QCOMPARE(item.getQuantity(), limit);
        QVERIFY(item.changeQuantity(-1));
        QCOMPARE(item.getTotalPrice(), limit - 1);
    }

    void largeShiftTotals() {
        Shift shift;
        RecordingWriter writer;
        const int limit = std::numeric_limits<int>::max();
        for (int i = 0; i < 2; ++i) {
            Order* order = shift.findOrder(shift.createOrder());
            QVERIFY(order);
            QVERIFY(order->addItem(MenuItem("Вода", 1, "Безалкогольные напитки"), limit));
            QVERIFY(order->startPreparing() && order->markReady());
            QVERIFY(order->issue(writer, shift.getShiftId()));
        }
        const auto totals = shift.summary();
        QCOMPARE(totals.subtotal, std::int64_t(limit) * 2);
        QCOMPARE(totals.discounts, std::int64_t(limit / 10) * 2);
        QCOMPARE(totals.revenue(), std::int64_t(limit - limit / 10) * 2);
        QCOMPARE(totals.sales.at("Вода").quantity, std::int64_t(limit) * 2);
        QCOMPARE(totals.sales.at("Вода").amount, std::int64_t(limit) * 2);
    }

    void uniqueShiftFiles() {
        QTemporaryDir isolated;
        QVERIFY(isolated.isValid() && QDir::setCurrent(isolated.path()));
        const auto restoreDir = qScopeGuard([this] { QDir::setCurrent(files_.path()); });
        FileReceiptWriter writer;
        std::set<std::string> ids;
        std::vector<QString> reports, receipts;
        for (int i = 0; i < 20; ++i) {
            Shift shift;
            QVERIFY(ids.insert(shift.getShiftId()).second);
            Order* order = shift.findOrder(shift.createOrder());
            QVERIFY(order);
            QVERIFY(order->addItem(MenuItem("Чай", 150, "Безалкогольные напитки"), 1));
            QVERIFY(order->startPreparing() && order->markReady());
            QVERIFY(order->issue(writer, shift.getShiftId()));
            receipts.push_back(QString::fromStdString("receipts/shift_" + shift.getShiftId() + "/receipt_1.txt"));
            QVERIFY(shift.closeAndSaveReport());
            reports.push_back(QString::fromStdString("reports/shift_" + shift.getShiftId() + ".txt"));
        }
        for (const auto& path : reports) QVERIFY(QFile::exists(path));
        // Retention intentionally removes receipts older than fourteen closed shifts.
        QCOMPARE(std::count_if(receipts.begin(), receipts.end(), [](const auto& path) {
            return QFile::exists(path);
        }), 14);
    }

    void discountRounding() {
        struct Example { int subtotal, discount, total; };
        const Example examples[] = {
            {1999, 0, 1999},
            {2000, 200, 1800},
            {2005, 200, 1805},
            {2009, 200, 1809},
            {2010, 201, 1809}
        };
        for (const auto& example : examples) {
            Order order(1);
            QVERIFY(order.addItem(MenuItem("Паста", example.subtotal, "Горячие блюда"), 1));
            QCOMPARE(order.totals().subtotal, example.subtotal);
            QCOMPARE(order.totals().discount(), example.discount);
            QCOMPARE(order.totals().total(), example.total);
        }
    }

    void shiftRevenue() {
        Shift shift;
        RecordingWriter writer;
        QCOMPARE(shift.summary().revenue(), 0);

        for (int price : {2350, 800}) {
            Order* order = shift.findOrder(shift.createOrder());
            QVERIFY(order);
            QVERIFY(order->addItem(MenuItem("Паста", price, "Горячие блюда"), 1));
            QVERIFY(order->startPreparing());
            QVERIFY(order->markReady());
            // Готовый, но ещё не выданный заказ не увеличивает выручку.
            QCOMPARE(shift.summary().revenue(), price == 2350 ? 0 : 2115);
            QVERIFY(order->issue(writer, shift.getShiftId()));
        }
        QCOMPARE(writer.attempts, 2);

        Order* cancelled = shift.findOrder(shift.createOrder());
        QVERIFY(cancelled);
        QVERIFY(cancelled->addItem(MenuItem("Салат", 500, "Салаты"), 1));
        QVERIFY(cancelled->cancel());

        Order* writtenOff = shift.findOrder(shift.createOrder());
        QVERIFY(writtenOff);
        QVERIFY(writtenOff->addItem(MenuItem("Паста", 900, "Горячие блюда"), 1));
        QVERIFY(writtenOff->startPreparing());
        QVERIFY(writtenOff->cancel());

        Order* unfinished = shift.findOrder(shift.createOrder());
        QVERIFY(unfinished);
        QVERIFY(unfinished->addItem(MenuItem("Чай", 700, "Безалкогольные напитки"), 1));

        const auto totals = shift.summary();
        QCOMPARE(totals.issued, 2);
        QCOMPARE(totals.cancelled, 2);
        QCOMPARE(totals.writeOffCount, 1);
        QCOMPARE(totals.writeOffAmount, 900);
        QCOMPARE(totals.subtotal, 3150);
        QCOMPARE(totals.discounts, 235);
        QCOMPARE(totals.revenue(), 2915);

        QVERIFY(unfinished->cancel());
        QVERIFY(shift.closeAndSaveReport());
        QFile file(QString::fromStdString("reports/shift_" + shift.getShiftId() + ".txt"));
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QString report = QString::fromUtf8(file.readAll());
        const auto lines = report.split('\n');
        QVERIFY(lines.contains("Сумма до скидок: 3150 руб."));
        QVERIFY(lines.contains("Скидки: 235 руб."));
        QVERIFY(lines.contains("Выручка: 2915 руб."));
    }

    void forbiddenOrderActions() {
        enum class Action { AddItem, ChangeQuantity, StartPreparing, MarkReady, Issue, Cancel };
        struct Example { OrderStatus status; std::vector<Action> forbidden; };
        const Example examples[] = {
            {OrderStatus::New, {Action::MarkReady, Action::Issue}},
            {OrderStatus::Preparing, {Action::AddItem, Action::ChangeQuantity,
                Action::StartPreparing, Action::Issue}},
            {OrderStatus::Ready, {Action::AddItem, Action::ChangeQuantity,
                Action::StartPreparing, Action::MarkReady}},
            {OrderStatus::Issued, {Action::AddItem, Action::ChangeQuantity,
                Action::StartPreparing, Action::MarkReady, Action::Issue, Action::Cancel}},
            {OrderStatus::Cancelled, {Action::AddItem, Action::ChangeQuantity,
                Action::StartPreparing, Action::MarkReady, Action::Issue, Action::Cancel}},
            {OrderStatus::WrittenOff, {Action::AddItem, Action::ChangeQuantity,
                Action::StartPreparing, Action::MarkReady, Action::Issue, Action::Cancel}}
        };
        const MenuItem pasta("Паста", 800, "Горячие блюда");
        for (const auto& example : examples) {
            for (const auto action : example.forbidden) {
                // Каждое действие проверяется на заново подготовленном заказе.
                Order order(1);
                RecordingWriter writer;
                QVERIFY(order.addItem(pasta, 2));
                if (example.status != OrderStatus::New && example.status != OrderStatus::Cancelled)
                    QVERIFY(order.startPreparing());
                if (example.status == OrderStatus::Ready || example.status == OrderStatus::Issued)
                    QVERIFY(order.markReady());
                if (example.status == OrderStatus::Issued)
                    QVERIFY(order.issue(writer, "forbidden"));
                if (example.status == OrderStatus::Cancelled || example.status == OrderStatus::WrittenOff)
                    QVERIFY(order.cancel());
                QCOMPARE(order.getStatus(), example.status);
                const int attempts = writer.attempts;

                bool accepted = false;
                switch (action) {
                case Action::AddItem: accepted = order.addItem(pasta, 1); break;
                case Action::ChangeQuantity: accepted = order.changeItemQuantity(0, -1); break;
                case Action::StartPreparing: accepted = order.startPreparing(); break;
                case Action::MarkReady: accepted = order.markReady(); break;
                case Action::Issue: accepted = order.issue(writer, "forbidden"); break;
                case Action::Cancel: accepted = order.cancel(); break;
                }
                const QByteArray context = QByteArray("status=") + QByteArray::number(static_cast<int>(example.status))
                    + ", action=" + QByteArray::number(static_cast<int>(action));
                QVERIFY2(!accepted, context.constData());
                QCOMPARE(order.getStatus(), example.status);
                QCOMPARE(order.getItems().size(), 1u);
                QCOMPARE(order.getItems().front().getMenuItem().getName(), pasta.getName());
                QCOMPARE(order.getItems().front().getQuantity(), 2);
                QCOMPARE(order.totals().subtotal, 1600);
                QCOMPARE(order.totals().discount(), 0);
                QCOMPARE(order.totals().total(), 1600);
                QCOMPARE(writer.attempts, attempts);
            }
        }
    }

    void itemBreakdown() {
        Shift shift;
        FileReceiptWriter writer;
        const MenuItem pasta("Паста", 800, "Горячие блюда");
        const MenuItem tea("Чай", 150, "Безалкогольные напитки");
        for (int i = 0; i < 3; ++i) {
            Order* order = shift.findOrder(shift.createOrder());
            QVERIFY(order);
            QVERIFY(order->addItem(pasta, i == 2 ? 4 : i + 1));
            if (i == 0) QVERIFY(order->addItem(tea, 2));
            QVERIFY(order->startPreparing());
            QVERIFY(order->markReady());
            if (i < 2) QVERIFY(order->issue(writer, shift.getShiftId()));
            else QVERIFY(order->cancel());
        }
        QVERIFY(shift.closeAndSaveReport());
        QFile file(QString::fromStdString("reports/shift_" + shift.getShiftId() + ".txt"));
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QString report = QString::fromUtf8(file.readAll());
        QVERIFY(report.contains("Продажи по позициям:\nПаста — 3 шт. — 2400 руб.\nЧай — 2 шт. — 300 руб.\n\n"));
        QVERIFY(report.contains("Списания по позициям (оценка по ценам меню):\nПаста — 4 шт. — 3200 руб.\nИтого"));
    }

    void orderStatusColor() {
        CafeWindow window;
        window.show();
        auto* selector = window.findChild<QComboBox*>("orderSelector");
        auto* dish = window.findChild<QPushButton*>("productButton");
        QVERIFY(selector && dish);
        const auto color = [&] {
            auto image = selector->grab().toImage();
            return image.pixelColor(image.width() / 2, 4);
        };
        const auto click = [&](const QString& label) {
            for (auto* button : window.findChildren<QPushButton*>()) {
                if (button->text() == label && button->isEnabled()) {
                    button->click();
                    return true;
                }
            }
            return false;
        };

        const QColor neutral = color();
        dish->click();
        QVERIFY(click("Начать готовить"));
        QCOMPARE(selector->currentText(), "Заказ №1 — Готовится");
        QCOMPARE(color(), QColor("#fff0cd"));
        QVERIFY(click("Новый заказ"));
        QCOMPARE(color(), neutral);
        selector->setCurrentIndex(0);
        QCOMPARE(color(), QColor("#fff0cd"));
        QVERIFY(click("Заказ готов"));
        QCOMPARE(selector->currentText(), "Заказ №1 — Готов");
        QCOMPARE(color(), QColor("#e2f2e5"));
    }

    void emptyOrderList() {
        CafeWindow window;
        window.show();
        auto* selector = window.findChild<QComboBox*>();
        QPushButton* cancel = nullptr;
        QPushButton* create = nullptr;
        for (auto* button : window.findChildren<QPushButton*>()) {
            if (button->text() == "Отменить заказ") cancel = button;
            if (button->text() == "Новый заказ") create = button;
        }
        QVERIFY(selector && cancel && create);
        create->click();
        for (int remaining : {1, 0}) {
            QTimer::singleShot(0, [] {
                auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
                if (box) box->button(QMessageBox::Yes)->click();
            });
            cancel->click();
            QCOMPARE(selector->count(), remaining);
            if (remaining) QCOMPARE(selector->currentText(), "Заказ №1 — Новый");
        }
        QCOMPARE(selector->currentIndex(), -1);
        QCOMPARE(selector->placeholderText(), "Нет текущих заказов — создайте новый");
        QVERIFY(selector->isVisible());
        const auto withHint = selector->grab().toImage();
        selector->setPlaceholderText({});
        QVERIFY(withHint != selector->grab().toImage());
        create->click();
        QCOMPARE(selector->currentText(), "Заказ №3 — Новый");
    }

    void menuWriteFailure() {
        const std::string fileName(255, 'm');
        const QByteArray original = "I\tСалат\t500\tСалаты\n";
        QFile file(QString::fromStdString(fileName));
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(original), original.size());
        file.close();

        Menu menu;
        QVERIFY(menu.loadFromFile(fileName));
        MenuSettingsDialog dialog(menu, fileName);
        auto* list = dialog.findChild<QListWidget*>();
        auto* name = dialog.findChild<QLineEdit*>();
        QVERIFY(list && name);
        const QString firstRow = list->item(0)->text();
        int warnings = 0;
        int confirmations = 0;
        QTimer answer;
        connect(&answer, &QTimer::timeout, &dialog, [&] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box) return;
            if (box->standardButtons().testFlag(QMessageBox::Yes)) {
                ++confirmations;
                box->button(QMessageBox::Yes)->click();
            } else {
                if (box->text().contains("Не удалось записать изменения")) ++warnings;
                box->accept();
            }
        });
        answer.start(10);

        name->setText("Сок");
        for (const QString& action : {QString("Добавить позицию"), QString("Удалить позицию")}) {
            list->setCurrentRow(0);
            for (auto* button : dialog.findChildren<QPushButton*>())
                if (button->text() == action) button->click();
            QCOMPARE(menu.getItems().size(), 1u);
            QVERIFY(menu.getItems().front().getName() == "Салат");
            QCOMPARE(menu.getItems().front().getPrice(), 500);
            QCOMPARE(list->count(), 1);
            QCOMPARE(list->item(0)->text(), firstRow);
            QVERIFY(file.open(QIODevice::ReadOnly));
            QCOMPARE(file.readAll(), original);
            file.close();
        }
        QCOMPARE(confirmations, 1);
        QCOMPARE(warnings, 2);
    }

    void historyOrder() {
        QTemporaryDir history;
        QVERIFY(history.isValid() && QDir::setCurrent(history.path()));
        const auto restoreDir = qScopeGuard([this] { QDir::setCurrent(files_.path()); });
        QVERIFY(QDir().mkpath("reports"));
        QVERIFY(QDir().mkpath("receipts/shift_20000101_120000"));
        std::ofstream("reports/shift_20000101_120000.txt") << "Сводка старой смены";
        std::ofstream("receipts/shift_20000101_120000/receipt_1.txt") << "Чек старой смены";
        QStringList ids;
        QString details;
        QTimer::singleShot(0, [&] {
            auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
            if (!dialog) return;
            auto* list = dialog->findChild<QListWidget*>();
            auto* text = dialog->findChild<QTextEdit*>();
            if (list && text) {
                for (int i = 0; i < list->count(); ++i) {
                    ids << list->item(i)->data(Qt::UserRole).toString();
                    if (ids.last() == "20000101_120000") list->setCurrentRow(i);
                }
                details = text->toPlainText();
            }
            dialog->accept();
        });
        showShiftHistoryDialog("20990101_120000", nullptr);
        QVERIFY(!ids.isEmpty());
        QCOMPARE(ids.first(), "20990101_120000");
        QVERIFY(std::is_sorted(ids.begin(), ids.end(), std::greater<QString>()));
        QCOMPARE(ids.count("20000101_120000"), 1);
        QVERIFY(details.contains("Сводка старой смены") && details.contains("Чек старой смены"));
    }

    void legacyMenu() {
        std::ofstream("legacy.txt") << "C\tНапитки\t\nI\tСок\t150\tНапитки\n"
                                    << "I\tВино\t650\tАлкогольные\n";
        Menu menu;
        QVERIFY(menu.loadFromFile("legacy.txt", [](const auto&, const auto&) {
            return "Безалкогольные напитки";
        }));
        QVERIFY(menu.saveToFile("converted.txt"));
        Menu restored;
        QVERIFY(restored.loadFromFile("converted.txt"));
        QCOMPARE(restored.getItems().size(), 2u);
        const auto juice = restored.getItemsByCategory("Безалкогольные напитки");
        QCOMPARE(juice.size(), 1u);
        QVERIFY(juice.front().getName() == "Сок");
        QCOMPARE(juice.front().getPrice(), 150);
        QCOMPARE(restored.getItemsByCategory("Алкогольные напитки").size(), 1u);
    }
};

QTEST_MAIN(CafeTests)
#include "CafeTests.moc"
