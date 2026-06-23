#include "ui/StatsWidget.h"

#include <algorithm>
#include <vector>

#include <QGridLayout>
#include <QLabel>
#include <QString>

using namespace std;

StatsWidget::StatsWidget(QWidget* parent) : QWidget(parent) {
    auto* grid = new QGridLayout(this);
    grid->setContentsMargins(10, 8, 10, 8);
    grid->setHorizontalSpacing(14);
    grid->setVerticalSpacing(4);

    auto makeTitle = [&](const QString& text, int row, int col) {
        auto* lbl = new QLabel(text, this);
        QFont f = lbl->font();
        f.setBold(true);
        lbl->setFont(f);
        grid->addWidget(lbl, row, col);
    };

    auto makeValue = [&](int row, int col) -> QLabel* {
        auto* lbl = new QLabel("-", this);
        grid->addWidget(lbl, row, col);
        return lbl;
    };

    int r = 0;
    makeTitle(QStringLiteral("Tổng"), r, 0); totalLabel = makeValue(r, 1);
    makeTitle(QStringLiteral("TODO"), r, 2); todoLabel = makeValue(r, 3);
    makeTitle(QStringLiteral("DOING"), r, 4); doingLabel = makeValue(r, 5);
    makeTitle(QStringLiteral("DONE"), r, 6); doneLabel = makeValue(r, 7);

    r++;
    makeTitle(QStringLiteral("Quá hạn"), r, 0); overdueLabel = makeValue(r, 1);
    makeTitle(QStringLiteral("Sắp đến hạn (7 ngày)"), r, 2); dueSoonLabel = makeValue(r, 3);

    r++;
    makeTitle(QStringLiteral("Theo category"), r, 0);
    byCategoryLabel = new QLabel("-", this);
    byCategoryLabel->setWordWrap(true);
    grid->addWidget(byCategoryLabel, r, 1, 1, 7);

    r++;
    makeTitle(QStringLiteral("Theo priority"), r, 0);
    byPriorityLabel = new QLabel("-", this);
    byPriorityLabel->setWordWrap(true);
    grid->addWidget(byPriorityLabel, r, 1, 1, 7);

    setLayout(grid);
}

void StatsWidget::setStats(const TaskStats& st) {
    totalLabel->setText(QString::number(st.total));
    todoLabel->setText(QString::number(st.todo));
    doingLabel->setText(QString::number(st.doing));
    doneLabel->setText(QString::number(st.done));
    overdueLabel->setText(QString::number(st.overdue));
    dueSoonLabel->setText(QString::number(st.dueSoon));

    // Summarize category: show top 4 categories by count
    vector<pair<string,int>> cats(st.byCategory.begin(), st.byCategory.end());
    sort(cats.begin(), cats.end(), [](auto& a, auto& b){ return a.second > b.second; });

    QString catText;
    int shown = 0;
    for (auto& kv : cats) {
        if (shown >= 4) break;
        if (!catText.isEmpty()) catText += QStringLiteral(" • ");
        catText += QString::fromUtf8(kv.first.c_str()) + QStringLiteral(": ") + QString::number(kv.second);
        shown++;
    }
    if (catText.isEmpty()) catText = QStringLiteral("-");
    byCategoryLabel->setText(catText);

    // Priority summary
    QString priText;
    for (int p = 5; p >= 1; p--) {
        auto it = st.byPriority.find(p);
        int count = (it == st.byPriority.end()) ? 0 : it->second;
        if (!priText.isEmpty()) priText += QStringLiteral(" • ");
        priText += QStringLiteral("P") + QString::number(p) + QStringLiteral(": ") + QString::number(count);
    }
    byPriorityLabel->setText(priText);
}
