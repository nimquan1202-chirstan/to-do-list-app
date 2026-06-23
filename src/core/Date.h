#pragma once

#include <optional>
#include <string>

#include <QDate>

class Date {
public:
    Date();
    explicit Date(const QDate& d);

    static Date todayLocal();
    static std::optional<Date> parseDDMMYYYY(const std::string& s); // dd/MM/yyyy
    static std::string formatDDMMYYYY(const QDate& d);

    bool isValid() const;
    QDate toQDate() const;

    std::string toDDMMYYYY() const;
    Date addDays(int days) const;

    // Comparisons
    bool operator==(const Date& other) const;
    bool operator!=(const Date& other) const;
    bool operator<(const Date& other) const;
    bool operator<=(const Date& other) const;
    bool operator>(const Date& other) const;
    bool operator>=(const Date& other) const;

private:
    QDate date;
};
