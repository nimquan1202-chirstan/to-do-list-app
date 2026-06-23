#pragma once

#include <QMainWindow>

#include "service/TaskService.h"

class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;

class StatsWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(TaskService* service, QWidget* parent = nullptr);

private slots:
    void refresh();

    void onAdd();
    void onEdit();
    void onDelete();
    void onNextStatus();

    void onDueModeChanged();
    void onQuickSearchChanged();

private:
    TaskService* service = nullptr;

    // Filters
    QLineEdit* searchEdit = nullptr;
    QComboBox* statusCombo = nullptr;
    QComboBox* categoryCombo = nullptr;
    QComboBox* priorityCombo = nullptr;
    QLineEdit* tagEdit = nullptr;

    QComboBox* dueModeCombo = nullptr;
    QComboBox* dueInPresetCombo = nullptr;
    QSpinBox* dueInSpin = nullptr;

    QDateEdit* dueFromEdit = nullptr;
    QDateEdit* dueToEdit = nullptr;

    QComboBox* sortFieldCombo = nullptr;
    QComboBox* sortOrderCombo = nullptr;

    QLabel* hintLabel = nullptr;

    // Actions
    QPushButton* addBtn = nullptr;
    QPushButton* editBtn = nullptr;
    QPushButton* deleteBtn = nullptr;
    QPushButton* nextStatusBtn = nullptr;
    QPushButton* refreshBtn = nullptr;

    // Table
    QTableWidget* table = nullptr;
    StatsWidget* stats = nullptr;

    // Current view
    std::vector<Task> currentTasks;

    void buildUi();
    void applyNiceStyle();

    int selectedTaskId() const;
    void setHint(const QString& text, bool isError = false);

    TaskQuery buildQueryFromUi() const;
    void fillTable(const std::vector<Task>& tasks);
    void rebuildCategoryOptionsPreservingSelection();

    void showResultError(const std::string& title, const std::string& message);
};
