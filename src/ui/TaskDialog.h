#pragma once

#include <optional>

#include <QDialog>

#include "core/Task.h"
#include "service/TaskService.h"

class QLineEdit;
class QPlainTextEdit;
class QComboBox;
class QSpinBox;
class QCheckBox;
class QDateEdit;
class QSlider;
class QLabel;

class TaskDialog : public QDialog {
    Q_OBJECT
public:
    explicit TaskDialog(QWidget* parent = nullptr);            // Create
    explicit TaskDialog(const Task& existing, QWidget* parent = nullptr); // Edit

    bool isEdit() const;
    int editingId() const;

    CreateTaskRequest buildCreateRequest() const;
    UpdateTaskRequest buildUpdateRequest() const;

    TaskStatus selectedStatus() const;
    TaskStatus originalStatus() const;

private slots:
    void onStatusChanged();

private:
    void buildUi();
    void fillFromTask(const Task& t);

    std::optional<Task> initialTask;

    QLineEdit* titleEdit = nullptr;
    QPlainTextEdit* descEdit = nullptr;
    QLineEdit* categoryEdit = nullptr;
    QLineEdit* tagsEdit = nullptr;

    QComboBox* statusCombo = nullptr;
    QSpinBox* prioritySpin = nullptr;

    QCheckBox* hasDueCheck = nullptr;
    QDateEdit* dueDateEdit = nullptr;

    QSpinBox* estimateSpin = nullptr;
    QSlider* progressSlider = nullptr;
    QLabel* progressValueLabel = nullptr;

    QLineEdit* parentIdEdit = nullptr;
};
