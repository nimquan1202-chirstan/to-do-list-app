#include "ui/TaskDialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QVBoxLayout>

#include <QString>

using namespace std;

static vector<string> parseTagsFromLineEdit(const QString& text) {
    return Task::splitTags(text.toUtf8().toStdString());
}

TaskDialog::TaskDialog(QWidget* parent) : QDialog(parent) {
    buildUi();
    setWindowTitle(QStringLiteral("Thêm công việc"));
    onStatusChanged();
}

TaskDialog::TaskDialog(const Task& existing, QWidget* parent)
    : QDialog(parent), initialTask(existing) {
    buildUi();
    setWindowTitle(QStringLiteral("Sửa công việc"));
    fillFromTask(existing);
    onStatusChanged();
}

bool TaskDialog::isEdit() const {
    return initialTask.has_value();
}

int TaskDialog::editingId() const {
    return initialTask.has_value() ? initialTask->id : 0;
}

TaskStatus TaskDialog::originalStatus() const {
    return initialTask.has_value() ? initialTask->status : TaskStatus::TODO;
}

void TaskDialog::buildUi() {
    setMinimumWidth(520);

    auto* root = new QVBoxLayout(this);

    auto* form = new QFormLayout();
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setFormAlignment(Qt::AlignTop);

    titleEdit = new QLineEdit(this);
    titleEdit->setPlaceholderText(QStringLiteral("Ví dụ: Làm bài OOP, chuẩn bị báo cáo..."));
    form->addRow(QStringLiteral("Title *"), titleEdit);

    descEdit = new QPlainTextEdit(this);
    descEdit->setPlaceholderText(QStringLiteral("Mô tả chi tiết (tuỳ chọn)"));
    descEdit->setMinimumHeight(90);
    form->addRow(QStringLiteral("Description"), descEdit);

    categoryEdit = new QLineEdit(this);
    categoryEdit->setPlaceholderText(QStringLiteral("Ví dụ: Học tập, Công việc, Cá nhân..."));
    form->addRow(QStringLiteral("Category"), categoryEdit);

    tagsEdit = new QLineEdit(this);
    tagsEdit->setPlaceholderText(QStringLiteral("tag1;tag2;tag3 (không phân biệt dấu/hoa thường khi search)"));
    form->addRow(QStringLiteral("Tags"), tagsEdit);

    statusCombo = new QComboBox(this);
    statusCombo->addItem(QStringLiteral("TODO"), (int)TaskStatus::TODO);
    statusCombo->addItem(QStringLiteral("DOING"), (int)TaskStatus::DOING);
    statusCombo->addItem(QStringLiteral("DONE"), (int)TaskStatus::DONE);
    form->addRow(QStringLiteral("Status"), statusCombo);
    connect(statusCombo, &QComboBox::currentIndexChanged, this, &TaskDialog::onStatusChanged);

    prioritySpin = new QSpinBox(this);
    prioritySpin->setRange(1, 5);
    prioritySpin->setValue(3);
    prioritySpin->setToolTip(QStringLiteral("1 thấp ... 5 cao"));
    form->addRow(QStringLiteral("Priority"), prioritySpin);

    auto* dueRow = new QHBoxLayout();
    hasDueCheck = new QCheckBox(QStringLiteral("Có hạn"), this);
    dueDateEdit = new QDateEdit(QDate::currentDate(), this);
    dueDateEdit->setDisplayFormat("dd/MM/yyyy");
    dueDateEdit->setCalendarPopup(true);
    dueDateEdit->setEnabled(false);
    dueRow->addWidget(hasDueCheck);
    dueRow->addWidget(dueDateEdit);
    dueRow->addStretch();
    connect(hasDueCheck, &QCheckBox::toggled, dueDateEdit, &QWidget::setEnabled);
    form->addRow(QStringLiteral("Due date"), dueRow);

    estimateSpin = new QSpinBox(this);
    estimateSpin->setRange(0, 100000);
    estimateSpin->setSuffix(QStringLiteral(" phút"));
    form->addRow(QStringLiteral("Estimate"), estimateSpin);

    auto* progressRow = new QHBoxLayout();
    progressSlider = new QSlider(Qt::Horizontal, this);
    progressSlider->setRange(0, 100);
    progressSlider->setValue(0);
    progressValueLabel = new QLabel("0%", this);
    progressValueLabel->setMinimumWidth(50);
    progressRow->addWidget(progressSlider, 1);
    progressRow->addWidget(progressValueLabel);
    connect(progressSlider, &QSlider::valueChanged, this, [=](int v){
        progressValueLabel->setText(QString::number(v) + "%");
    });
    form->addRow(QStringLiteral("Progress"), progressRow);

    parentIdEdit = new QLineEdit(this);
    parentIdEdit->setPlaceholderText(QStringLiteral("ID task cha (để trống nếu không có)"));
    form->addRow(QStringLiteral("Parent ID"), parentIdEdit);

    root->addLayout(form);

    auto* hint = new QLabel(QStringLiteral("Gợi ý: Status DONE sẽ tự set completed_at để làm thống kê."), this);
    hint->setStyleSheet("color: #666;");
    root->addWidget(hint);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("Lưu"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("Huỷ"));
    connect(buttons, &QDialogButtonBox::accepted, this, [=](){
        QString title = titleEdit->text().trimmed();
        if (title.isEmpty()) {
            QMessageBox::warning(this, QStringLiteral("Thiếu thông tin"), QStringLiteral("Title không được để trống."));
            return;
        }
        accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    root->addWidget(buttons);

    setLayout(root);
}

void TaskDialog::fillFromTask(const Task& t) {
    titleEdit->setText(QString::fromUtf8(t.title.c_str()));
    descEdit->setPlainText(QString::fromUtf8(t.description.c_str()));
    categoryEdit->setText(QString::fromUtf8(t.category.c_str()));
    tagsEdit->setText(QString::fromUtf8(t.tagsText(";").c_str()));

    // status combo
    int idx = statusCombo->findData((int)t.status);
    if (idx >= 0) statusCombo->setCurrentIndex(idx);

    prioritySpin->setValue(t.priority);

    if (t.hasDueDate()) {
        hasDueCheck->setChecked(true);
        dueDateEdit->setEnabled(true);
        dueDateEdit->setDate(t.due_date->toQDate());
    } else {
        hasDueCheck->setChecked(false);
        dueDateEdit->setEnabled(false);
    }

    estimateSpin->setValue(t.estimate_minutes);

    progressSlider->setValue(t.progress);

    if (t.parent_id.has_value()) parentIdEdit->setText(QString::number(t.parent_id.value()));
    else parentIdEdit->clear();
}

TaskStatus TaskDialog::selectedStatus() const {
    return (TaskStatus)statusCombo->currentData().toInt();
}

CreateTaskRequest TaskDialog::buildCreateRequest() const {
    CreateTaskRequest req;
    req.title = titleEdit->text().toUtf8().toStdString();
    req.description = descEdit->toPlainText().toUtf8().toStdString();
    req.category = categoryEdit->text().toUtf8().toStdString();
    req.tags = parseTagsFromLineEdit(tagsEdit->text());

    req.status = selectedStatus();
    req.priority = prioritySpin->value();

    if (hasDueCheck->isChecked()) {
        req.due_date = Date(dueDateEdit->date());
    } else {
        req.due_date.reset();
    }

    req.estimate_minutes = estimateSpin->value();
    req.progress = progressSlider->value();

    QString parent = parentIdEdit->text().trimmed();
    if (!parent.isEmpty()) {
        bool ok = false;
        int id = parent.toInt(&ok);
        if (ok) req.parent_id = id;
    }
    return req;
}

UpdateTaskRequest TaskDialog::buildUpdateRequest() const {
    UpdateTaskRequest req;

    req.hasTitle = true;
    req.title = titleEdit->text().toUtf8().toStdString();

    req.hasDescription = true;
    req.description = descEdit->toPlainText().toUtf8().toStdString();

    req.hasCategory = true;
    req.category = categoryEdit->text().toUtf8().toStdString();

    req.hasTags = true;
    req.tags = parseTagsFromLineEdit(tagsEdit->text());

    req.hasPriority = true;
    req.priority = prioritySpin->value();

    req.hasDueDate = true;
    if (hasDueCheck->isChecked()) req.due_date = Date(dueDateEdit->date());
    else req.due_date.reset();

    req.hasEstimateMinutes = true;
    req.estimate_minutes = estimateSpin->value();

    req.hasProgress = true;
    req.progress = progressSlider->value();

    req.hasParentId = true;
    QString parent = parentIdEdit->text().trimmed();
    if (!parent.isEmpty()) {
        bool ok = false;
        int id = parent.toInt(&ok);
        if (ok) req.parent_id = id;
    } else req.parent_id.reset();

    return req;
}

void TaskDialog::onStatusChanged() {
    TaskStatus s = selectedStatus();

    if (s == TaskStatus::TODO) {
        progressSlider->setEnabled(false);
        progressSlider->setValue(0);
    } else if (s == TaskStatus::DONE) {
        progressSlider->setEnabled(false);
        progressSlider->setValue(100);
    } else { // DOING
        progressSlider->setEnabled(true);
        if (progressSlider->value() == 0) progressSlider->setValue(1);
        if (progressSlider->value() == 100) progressSlider->setValue(99);
    }
}
