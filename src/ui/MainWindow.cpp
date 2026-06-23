#include "ui/MainWindow.h"

#include <QAbstractItemView>
#include <QBrush>
#include <QColor>
#include <QDateEdit>
#include <QGroupBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSplitter>
#include <QSpinBox>
#include <QTableWidget>
#include <QToolButton>
#include <QVBoxLayout>
#include <QComboBox>

#include <QDateTime>
#include <QString>

#include "ui/StatsWidget.h"
#include "ui/TaskDialog.h"

using namespace std;

static QString statusToVi(TaskStatus s) {
    switch (s) {
        case TaskStatus::TODO:  return QStringLiteral("TODO");
        case TaskStatus::DOING: return QStringLiteral("DOING");
        case TaskStatus::DONE:  return QStringLiteral("DONE");
    }
    return QStringLiteral("TODO");
}

static QString dueModeToText(DueFilterMode m) {
    switch (m) {
        case DueFilterMode::All: return QStringLiteral("Tất cả");
        case DueFilterMode::Overdue: return QStringLiteral("Quá hạn");
        case DueFilterMode::DueToday: return QStringLiteral("Đến hạn hôm nay");
        case DueFilterMode::DueRange: return QStringLiteral("Trong khoảng ngày");
        case DueFilterMode::DueInDays: return QStringLiteral("Sắp đến hạn trong N ngày");
    }
    return QStringLiteral("Tất cả");
}

MainWindow::MainWindow(TaskService* service, QWidget* parent)
    : QMainWindow(parent), service(service) {
    buildUi();
    applyNiceStyle();
    refresh();
}

void MainWindow::buildUi() {
    setWindowTitle(QStringLiteral("Quản Lý Công Việc (Qt 6 • CSV • UTF-8)"));
    setMinimumSize(1100, 720);

    auto* central = new QWidget(this);
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(10);

    // Top bar: actions + quick search
    auto* topBar = new QHBoxLayout();
    topBar->setSpacing(8);

    addBtn = new QPushButton(QStringLiteral("➕ Thêm"), this);
    editBtn = new QPushButton(QStringLiteral("✏️ Sửa"), this);
    deleteBtn = new QPushButton(QStringLiteral("🗑️ Xoá"), this);
    nextStatusBtn = new QPushButton(QStringLiteral("➡️ Tiến trạng thái"), this);
    refreshBtn = new QPushButton(QStringLiteral("🔄 Refresh"), this);

    topBar->addWidget(addBtn);
    topBar->addWidget(editBtn);
    topBar->addWidget(deleteBtn);
    topBar->addWidget(nextStatusBtn);
    topBar->addWidget(refreshBtn);
    topBar->addSpacing(10);

    searchEdit = new QLineEdit(this);
    searchEdit->setPlaceholderText(QStringLiteral("Search (không dấu, không phân biệt hoa thường): title / description / category / tags..."));
    topBar->addWidget(searchEdit, 1);

    root->addLayout(topBar);

    connect(addBtn, &QPushButton::clicked, this, &MainWindow::onAdd);
    connect(editBtn, &QPushButton::clicked, this, &MainWindow::onEdit);
    connect(deleteBtn, &QPushButton::clicked, this, &MainWindow::onDelete);
    connect(nextStatusBtn, &QPushButton::clicked, this, &MainWindow::onNextStatus);
    connect(refreshBtn, &QPushButton::clicked, this, &MainWindow::refresh);
    connect(searchEdit, &QLineEdit::textChanged, this, &MainWindow::onQuickSearchChanged);

    // Split: left filter panel, right table
    auto* splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setChildrenCollapsible(false);

    // Left panel (filters)
    auto* filterPanel = new QWidget(this);
    auto* filterLayout = new QVBoxLayout(filterPanel);
    filterLayout->setContentsMargins(0, 0, 0, 0);
    filterLayout->setSpacing(10);

    auto* filterBox = new QGroupBox(QStringLiteral("Bộ lọc"), this);
    auto* filterBoxLayout = new QVBoxLayout(filterBox);
    filterBoxLayout->setSpacing(8);

    // Row: status/category/priority
    auto* row1 = new QVBoxLayout();

    statusCombo = new QComboBox(this);
    statusCombo->addItem(QStringLiteral("Tất cả"), QVariant());
    statusCombo->addItem(QStringLiteral("TODO"), (int)TaskStatus::TODO);
    statusCombo->addItem(QStringLiteral("DOING"), (int)TaskStatus::DOING);
    statusCombo->addItem(QStringLiteral("DONE"), (int)TaskStatus::DONE);

    categoryCombo = new QComboBox(this);
    categoryCombo->setEditable(true);
    categoryCombo->addItem(QStringLiteral("Tất cả"), QVariant());

    priorityCombo = new QComboBox(this);
    priorityCombo->addItem(QStringLiteral("Tất cả"), QVariant());
    for (int p = 1; p <= 5; p++) priorityCombo->addItem(QStringLiteral("P%1").arg(p), p);

    tagEdit = new QLineEdit(this);
    tagEdit->setPlaceholderText(QStringLiteral("Tag (ví dụ: oop)"));

    auto addLabeled = [&](const QString& label, QWidget* w) {
        auto* box = new QVBoxLayout();
        auto* lbl = new QLabel(label, this);
        lbl->setStyleSheet("color:#444; font-weight:600;");
        box->addWidget(lbl);
        box->addWidget(w);
        row1->addLayout(box);
    };

    addLabeled(QStringLiteral("Status"), statusCombo);
    addLabeled(QStringLiteral("Category"), categoryCombo);
    addLabeled(QStringLiteral("Priority"), priorityCombo);
    addLabeled(QStringLiteral("Tag"), tagEdit);

    filterBoxLayout->addLayout(row1);

    // Due filters
    auto* dueBox = new QGroupBox(QStringLiteral("Hạn"), this);
    auto* dueLayout = new QVBoxLayout(dueBox);
    dueLayout->setSpacing(8);

    dueModeCombo = new QComboBox(this);
    dueModeCombo->addItem(dueModeToText(DueFilterMode::All), (int)DueFilterMode::All);
    dueModeCombo->addItem(dueModeToText(DueFilterMode::Overdue), (int)DueFilterMode::Overdue);
    dueModeCombo->addItem(dueModeToText(DueFilterMode::DueToday), (int)DueFilterMode::DueToday);
    dueModeCombo->addItem(dueModeToText(DueFilterMode::DueRange), (int)DueFilterMode::DueRange);
    dueModeCombo->addItem(dueModeToText(DueFilterMode::DueInDays), (int)DueFilterMode::DueInDays);

    auto* dueModeLbl = new QLabel(QStringLiteral("Chế độ"), this);
    dueModeLbl->setStyleSheet("color:#444; font-weight:600;");
    dueLayout->addWidget(dueModeLbl);
    dueLayout->addWidget(dueModeCombo);

    // Due in N days preset + spin
    auto* dueInRow = new QHBoxLayout();
    dueInPresetCombo = new QComboBox(this);
    dueInPresetCombo->addItem(QStringLiteral("1 ngày"), 1);
    dueInPresetCombo->addItem(QStringLiteral("3 ngày"), 3);
    dueInPresetCombo->addItem(QStringLiteral("7 ngày"), 7);
    dueInPresetCombo->addItem(QStringLiteral("Tuỳ chỉnh"), -1);

    dueInSpin = new QSpinBox(this);
    dueInSpin->setRange(0, 365);
    dueInSpin->setValue(7);
    dueInSpin->setSuffix(QStringLiteral(" ngày"));
    dueInSpin->setEnabled(false);

    dueInRow->addWidget(dueInPresetCombo, 1);
    dueInRow->addWidget(dueInSpin, 1);
    dueLayout->addLayout(dueInRow);

    connect(dueInPresetCombo, &QComboBox::currentIndexChanged, this, [=](){
        int v = dueInPresetCombo->currentData().toInt();
        bool custom = (v < 0);
        dueInSpin->setEnabled(custom);
        if (!custom) dueInSpin->setValue(v);
        refresh();
    });
    connect(dueInSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [=](int){
        if ((int)dueModeCombo->currentData().toInt() == (int)DueFilterMode::DueInDays) refresh();
    });

    // Range from-to
    auto* rangeRow = new QHBoxLayout();
    dueFromEdit = new QDateEdit(QDate::currentDate(), this);
    dueToEdit = new QDateEdit(QDate::currentDate(), this);
    dueFromEdit->setDisplayFormat("dd/MM/yyyy");
    dueToEdit->setDisplayFormat("dd/MM/yyyy");
    dueFromEdit->setCalendarPopup(true);
    dueToEdit->setCalendarPopup(true);

    rangeRow->addWidget(new QLabel(QStringLiteral("Từ"), this));
    rangeRow->addWidget(dueFromEdit, 1);
    rangeRow->addWidget(new QLabel(QStringLiteral("Đến"), this));
    rangeRow->addWidget(dueToEdit, 1);

    dueLayout->addLayout(rangeRow);

    connect(dueFromEdit, &QDateEdit::dateChanged, this, [=](const QDate& d){
        if (d > dueToEdit->date()) dueToEdit->setDate(d); // validate A <= B
        if ((int)dueModeCombo->currentData().toInt() == (int)DueFilterMode::DueRange) refresh();
    });
    connect(dueToEdit, &QDateEdit::dateChanged, this, [=](const QDate&){
        if ((int)dueModeCombo->currentData().toInt() == (int)DueFilterMode::DueRange) refresh();
    });

    filterBoxLayout->addWidget(dueBox);

    // Sort
    auto* sortBox = new QGroupBox(QStringLiteral("Sắp xếp"), this);
    auto* sortLayout = new QVBoxLayout(sortBox);
    sortLayout->setSpacing(8);

    sortFieldCombo = new QComboBox(this);
    sortFieldCombo->addItem(QStringLiteral("Due date"), (int)SortField::DueDate);
    sortFieldCombo->addItem(QStringLiteral("Priority"), (int)SortField::Priority);
    sortFieldCombo->addItem(QStringLiteral("Created at"), (int)SortField::CreatedAt);
    sortFieldCombo->addItem(QStringLiteral("Updated at"), (int)SortField::UpdatedAt);
    sortFieldCombo->addItem(QStringLiteral("Title"), (int)SortField::Title);

    sortOrderCombo = new QComboBox(this);
    sortOrderCombo->addItem(QStringLiteral("Tăng dần (Asc)"), (int)SortOrder::Asc);
    sortOrderCombo->addItem(QStringLiteral("Giảm dần (Desc)"), (int)SortOrder::Desc);

    sortLayout->addWidget(new QLabel(QStringLiteral("Field"), this));
    sortLayout->addWidget(sortFieldCombo);
    sortLayout->addWidget(new QLabel(QStringLiteral("Order"), this));
    sortLayout->addWidget(sortOrderCombo);

    filterBoxLayout->addWidget(sortBox);

    // Hint label
    hintLabel = new QLabel(QStringLiteral(""), this);
    hintLabel->setWordWrap(true);
    filterBoxLayout->addWidget(hintLabel);

    filterBoxLayout->addStretch();
    filterLayout->addWidget(filterBox, 1);

    // Connect filter changes -> refresh
    connect(statusCombo, &QComboBox::currentIndexChanged, this, &MainWindow::refresh);
    connect(categoryCombo, &QComboBox::currentTextChanged, this, &MainWindow::refresh);
    connect(priorityCombo, &QComboBox::currentIndexChanged, this, &MainWindow::refresh);
    connect(tagEdit, &QLineEdit::textChanged, this, &MainWindow::refresh);
    connect(dueModeCombo, &QComboBox::currentIndexChanged, this, &MainWindow::onDueModeChanged);
    connect(sortFieldCombo, &QComboBox::currentIndexChanged, this, &MainWindow::refresh);
    connect(sortOrderCombo, &QComboBox::currentIndexChanged, this, &MainWindow::refresh);

    splitter->addWidget(filterPanel);

    // Right panel (table + stats)
    auto* rightPanel = new QWidget(this);
    auto* rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(10);

    table = new QTableWidget(this);
    table->setColumnCount(11);
    QStringList headers;
    headers << "ID" << "Title" << "Status" << "Pri" << "Due" << "Left" << "Category" << "Tags" << "Est" << "Prog" << "Updated";
    table->setHorizontalHeaderLabels(headers);
    table->verticalHeader()->setVisible(false);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->setSortingEnabled(false);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->setColumnHidden(0, true); // hide ID

    connect(table, &QTableWidget::cellDoubleClicked, this, [=](int, int){ onEdit(); });

    rightLayout->addWidget(table, 1);

    stats = new StatsWidget(this);
    auto* statsBox = new QGroupBox(QStringLiteral("Thống kê nhanh"), this);
    auto* statsLayout = new QVBoxLayout(statsBox);
    statsLayout->addWidget(stats);
    rightLayout->addWidget(statsBox);

    splitter->addWidget(rightPanel);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({320, 780});

    root->addWidget(splitter, 1);

    setCentralWidget(central);

    onDueModeChanged();
}

void MainWindow::applyNiceStyle() {
    // Keep it light: a bit more spacing and a calm tone.
    setStyleSheet(R"(
        QGroupBox {
            font-weight: 600;
            border: 1px solid #ddd;
            border-radius: 8px;
            margin-top: 10px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 10px;
            padding: 0 4px 0 4px;
        }
        QPushButton {
            padding: 6px 10px;
            border-radius: 6px;
        }
        QLineEdit, QComboBox, QDateEdit, QSpinBox {
            padding: 5px;
        }
        QTableWidget {
            border: 1px solid #ddd;
            border-radius: 8px;
        }
    )");
}

void MainWindow::setHint(const QString& text, bool isError) {
    if (text.isEmpty()) {
        hintLabel->setText(QString());
        return;
    }
    hintLabel->setText(text);
    if (isError) hintLabel->setStyleSheet("color:#b00020; font-weight:600;");
    else hintLabel->setStyleSheet("color:#666;");
}

void MainWindow::showResultError(const string& title, const string& message) {
    QMessageBox::warning(this, QString::fromUtf8(title.c_str()), QString::fromUtf8(message.c_str()));
}

void MainWindow::onQuickSearchChanged() {
    // Make it feel "web-app": instant search, but not too aggressive.
    refresh();
}

void MainWindow::onDueModeChanged() {
    int mode = dueModeCombo->currentData().toInt();
    bool range = (mode == (int)DueFilterMode::DueRange);
    bool dueIn = (mode == (int)DueFilterMode::DueInDays);

    dueFromEdit->setEnabled(range);
    dueToEdit->setEnabled(range);

    dueInPresetCombo->setEnabled(dueIn);
    bool custom = (dueInPresetCombo->currentData().toInt() < 0);
    dueInSpin->setEnabled(dueIn && custom);

    refresh();
}

TaskQuery MainWindow::buildQueryFromUi() const {
    TaskQuery q;
    q.searchText = searchEdit->text().toUtf8().toStdString();

    // status
    if (statusCombo->currentIndex() > 0) {
        q.status = (TaskStatus)statusCombo->currentData().toInt();
    }

    // category
    QString cat = categoryCombo->currentText().trimmed();
    if (!cat.isEmpty() && categoryCombo->currentIndex() != 0) {
        q.category = cat.toUtf8().toStdString();
    } else if (!cat.isEmpty() && categoryCombo->isEditable() && categoryCombo->currentIndex() == 0) {
        // user typed custom category while 'All' item selected
        // treat as filter if it's not exactly "Tất cả"
        if (cat != QStringLiteral("Tất cả")) q.category = cat.toUtf8().toStdString();
    }

    // priority
    if (priorityCombo->currentIndex() > 0) q.priority = priorityCombo->currentData().toInt();

    // tag
    QString tag = tagEdit->text().trimmed();
    if (!tag.isEmpty()) q.tag = tag.toUtf8().toStdString();

    // due
    q.dueMode = (DueFilterMode)dueModeCombo->currentData().toInt();
    if (q.dueMode == DueFilterMode::DueRange) {
        q.dueFrom = Date(dueFromEdit->date());
        q.dueTo = Date(dueToEdit->date());
    } else if (q.dueMode == DueFilterMode::DueInDays) {
        q.dueInDays = dueInSpin->value();
    }

    // sort
    q.sortField = (SortField)sortFieldCombo->currentData().toInt();
    q.sortOrder = (SortOrder)sortOrderCombo->currentData().toInt();

    return q;
}

void MainWindow::rebuildCategoryOptionsPreservingSelection() {
    QString currentText = categoryCombo->currentText();
    int currentIndex = categoryCombo->currentIndex();

    categoryCombo->blockSignals(true);
    categoryCombo->clear();
    categoryCombo->addItem(QStringLiteral("Tất cả"), QVariant());
    if (service) {
        auto cats = service->getAllCategories();
        for (auto& c : cats) categoryCombo->addItem(QString::fromUtf8(c.c_str()), QString::fromUtf8(c.c_str()));
    }

    // Restore selection or preserve typed value (editable)
    int idx = categoryCombo->findText(currentText);
    if (idx >= 0) {
        categoryCombo->setCurrentIndex(idx);
    } else {
        categoryCombo->setCurrentIndex(0);
        if (categoryCombo->isEditable() && currentIndex == 0) {
            QString typed = currentText.trimmed();
            if (!typed.isEmpty() && typed != QStringLiteral("Tất cả")) {
                categoryCombo->setEditText(typed);
            }
        }
    }
    categoryCombo->blockSignals(false);
}

void MainWindow::fillTable(const vector<Task>& tasks) {
    table->setRowCount((int)tasks.size());

    Date today = Date::todayLocal();

    for (int r = 0; r < (int)tasks.size(); r++) {
        const auto& t = tasks[r];

        auto makeItem = [&](int col, const QString& text) {
            auto* item = new QTableWidgetItem(text);
            if (col == 1) item->setToolTip(text);
            table->setItem(r, col, item);
            return item;
        };

        // ID hidden but stored
        auto* idItem = makeItem(0, QString::number(t.id));
        idItem->setData(Qt::UserRole, t.id);

        makeItem(1, QString::fromUtf8(t.title.c_str()));
        makeItem(2, statusToVi(t.status));
        makeItem(3, QString::number(t.priority));
        makeItem(4, QString::fromUtf8(t.dueDateText().c_str()));

        // days left
        QString leftText;
        if (auto left = t.daysLeft(today); left.has_value()) {
            leftText = QString::number(left.value());
        }
        auto* leftItem = makeItem(5, leftText);

        makeItem(6, QString::fromUtf8(t.category.c_str()));
        makeItem(7, QString::fromUtf8(t.tagsText(";").c_str()));
        makeItem(8, QString::number(t.estimate_minutes));
        makeItem(9, QString("%1%").arg(t.progress));

        QString updated = QDateTime::fromSecsSinceEpoch(t.updated_at).toLocalTime().toString("dd/MM/yyyy HH:mm");
        makeItem(10, updated);

        // Color hints
        if (t.status == TaskStatus::DONE) {
            for (int c = 1; c < table->columnCount(); c++) {
                table->item(r, c)->setForeground(QBrush(QColor("#2e7d32")));
            }
        } else if (t.isOverdue(today)) {
            for (int c = 1; c < table->columnCount(); c++) {
                table->item(r, c)->setForeground(QBrush(QColor("#b00020")));
            }
            leftItem->setText(leftText + QStringLiteral(" (quá hạn)"));
        } else if (t.isDueToday(today)) {
            for (int c = 1; c < table->columnCount(); c++) {
                table->item(r, c)->setForeground(QBrush(QColor("#e65100")));
            }
            leftItem->setText(QStringLiteral("0 (hôm nay)"));
        }
    }
}

int MainWindow::selectedTaskId() const {
    auto ranges = table->selectedRanges();
    if (ranges.isEmpty()) return 0;
    int row = ranges.first().topRow();
    QTableWidgetItem* item = table->item(row, 0);
    if (!item) return 0;
    return item->data(Qt::UserRole).toInt();
}

void MainWindow::refresh() {
    if (!service) return;

    rebuildCategoryOptionsPreservingSelection();

    TaskQuery q = buildQueryFromUi();

    // Validate due range A <= B (already auto-fixed in UI, but keep hint)
    if (q.dueMode == DueFilterMode::DueRange && q.dueFrom.has_value() && q.dueTo.has_value() && q.dueFrom.value() > q.dueTo.value()) {
        setHint(QStringLiteral("Khoảng ngày không hợp lệ: Từ phải <= Đến."), true);
        currentTasks.clear();
        fillTable(currentTasks);
        return;
    }

    currentTasks = service->queryTasks(q);
    fillTable(currentTasks);

    auto st = service->getStats(7);
    stats->setStats(st);

    setHint(QStringLiteral("Hiển thị %1 task. File lưu: tasks.csv (cùng thư mục với executable)").arg(currentTasks.size()), false);
}

void MainWindow::onAdd() {
    TaskDialog dlg(this);
    if (dlg.exec() != QDialog::Accepted) return;

    auto req = dlg.buildCreateRequest();
    auto res = service->addTask(req);
    if (!res.ok) {
        showResultError("Lỗi thêm task", res.message);
        return;
    }
    refresh();
}

void MainWindow::onEdit() {
    int id = selectedTaskId();
    if (id == 0) {
        QMessageBox::information(this, QStringLiteral("Chọn task"), QStringLiteral("Bạn hãy chọn 1 task trong bảng."));
        return;
    }

    auto taskOpt = service->getTaskById(id);
    if (!taskOpt.has_value()) {
        QMessageBox::warning(this, QStringLiteral("Không tìm thấy"), QStringLiteral("Task không tồn tại nữa."));
        refresh();
        return;
    }

    Task existing = taskOpt.value();
    TaskDialog dlg(existing, this);
    if (dlg.exec() != QDialog::Accepted) return;

    auto updateReq = dlg.buildUpdateRequest();

    auto u = service->updateTask(id, updateReq);
    if (!u.ok) {
        showResultError("Lỗi cập nhật", u.message);
        return;
    }

    // If user changed status, attempt transition
    TaskStatus newStatus = dlg.selectedStatus();
    if (newStatus != existing.status) {
        auto cs = service->changeStatus(id, newStatus);
        if (!cs.ok) {
            showResultError("Không đổi được status", cs.message);
        }
    }

    refresh();
}

void MainWindow::onDelete() {
    int id = selectedTaskId();
    if (id == 0) {
        QMessageBox::information(this, QStringLiteral("Chọn task"), QStringLiteral("Bạn hãy chọn 1 task trong bảng."));
        return;
    }

    auto reply = QMessageBox::question(
        this,
        QStringLiteral("Xoá task"),
        QStringLiteral("Bạn chắc chắn muốn xoá task ID %1?").arg(id),
        QMessageBox::Yes | QMessageBox::No);

    if (reply != QMessageBox::Yes) return;

    auto d = service->deleteTask(id);
    if (!d.ok) {
        showResultError("Lỗi xoá", d.message);
        return;
    }
    refresh();
}

void MainWindow::onNextStatus() {
    int id = selectedTaskId();
    if (id == 0) {
        QMessageBox::information(this, QStringLiteral("Chọn task"), QStringLiteral("Bạn hãy chọn 1 task trong bảng."));
        return;
    }

    auto taskOpt = service->getTaskById(id);
    if (!taskOpt.has_value()) return;

    TaskStatus cur = taskOpt->status;
    TaskStatus next = TaskStatus::TODO;

    if (cur == TaskStatus::TODO) next = TaskStatus::DOING;
    else if (cur == TaskStatus::DOING) next = TaskStatus::DONE;
    else next = TaskStatus::TODO; // reopen

    auto r = service->changeStatus(id, next);
    if (!r.ok) {
        showResultError("Lỗi đổi status", r.message);
        return;
    }
    refresh();
}
