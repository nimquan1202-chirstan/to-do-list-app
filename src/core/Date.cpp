#include "core/Date.h"

#include <QString>

using namespace std;

Date::Date() : date() {}

Date::Date(const QDate& d) : date(d) {}

Date Date::todayLocal() {
    return Date(QDate::currentDate());
}

optional<Date> Date::parseDDMMYYYY(const string& s) {
    QString qs = QString::fromUtf8(s.c_str()).trimmed();
    if (qs.isEmpty()) return nullopt;

    // Accept dd/MM/yyyy (or d/M/yyyy)
    QDate d = QDate::fromString(qs, "dd/MM/yyyy");
    if (!d.isValid())
        d = QDate::fromString(qs, "d/M/yyyy");

    if (!d.isValid()) return nullopt;
    return Date(d);
}

string Date::formatDDMMYYYY(const QDate& d) {
    if (!d.isValid()) return "";
    return d.toString("dd/MM/yyyy").toUtf8().toStdString();
}

bool Date::isValid() const {
    return date.isValid();
}

QDate Date::toQDate() const {
    return date;
}

string Date::toDDMMYYYY() const {
    return formatDDMMYYYY(date);
}

Date Date::addDays(int days) const {
    if (!date.isValid()) return Date();
    return Date(date.addDays(days));
}

bool Date::operator==(const Date& other) const { return date == other.date; }
bool Date::operator!=(const Date& other) const { return date != other.date; }
bool Date::operator<(const Date& other) const { return date < other.date; }
bool Date::operator<=(const Date& other) const { return date <= other.date; }
bool Date::operator>(const Date& other) const { return date > other.date; }
bool Date::operator>=(const Date& other) const { return date >= other.date; }
