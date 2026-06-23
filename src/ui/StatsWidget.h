#pragma once

#include <QWidget>

#include "service/TaskService.h"

class QLabel;

class StatsWidget : public QWidget {
    Q_OBJECT
public:
    explicit StatsWidget(QWidget* parent = nullptr);

    void setStats(const TaskStats& st);

private:
    QLabel* totalLabel = nullptr;
    QLabel* todoLabel = nullptr;
    QLabel* doingLabel = nullptr;
    QLabel* doneLabel = nullptr;
    QLabel* overdueLabel = nullptr;
    QLabel* dueSoonLabel = nullptr;

    QLabel* byCategoryLabel = nullptr;
    QLabel* byPriorityLabel = nullptr;
};
