#ifndef QTCORE_QDATE_H
#define QTCORE_QDATE_H

#include <cstdint>
#include <limits>
#include <utility>
#include <QtCore/QTRUST_EXPORT.h>

extern "C" {
    QTRUST_EXPORT void* qdate_new();
    QTRUST_EXPORT void* qdate_new_ymd(int y, int m, int d);
    QTRUST_EXPORT void* qdate_from_julian_day(std::int64_t jd);
    QTRUST_EXPORT void* qdate_clone(void* handle);
    QTRUST_EXPORT void  qdate_destroy(void* handle);
    QTRUST_EXPORT int   qdate_is_null(void* handle);
    QTRUST_EXPORT int   qdate_is_valid(void* handle);
    QTRUST_EXPORT int   qdate_year(void* handle);
    QTRUST_EXPORT int   qdate_month(void* handle);
    QTRUST_EXPORT int   qdate_day(void* handle);
    QTRUST_EXPORT int   qdate_day_of_week(void* handle);
    QTRUST_EXPORT int   qdate_day_of_year(void* handle);
    QTRUST_EXPORT int   qdate_days_in_month(void* handle);
    QTRUST_EXPORT int   qdate_days_in_year(void* handle);
    QTRUST_EXPORT std::int64_t qdate_to_julian_day(void* handle);
    QTRUST_EXPORT void* qdate_add_days(void* handle, std::int64_t days);
    QTRUST_EXPORT void* qdate_add_months(void* handle, int months);
    QTRUST_EXPORT void* qdate_add_years(void* handle, int years);
    QTRUST_EXPORT std::int64_t qdate_days_to(void* handle, void* other);
    QTRUST_EXPORT int   qdate_equal(void* a, void* b);
    QTRUST_EXPORT int   qdate_compare(void* a, void* b);
    QTRUST_EXPORT int   qdate_is_leap_year(int year);
    QTRUST_EXPORT int   qdate_is_valid_ymd(int y, int m, int d);
}

class QTRUST_EXPORT QDate {
public:
    QDate() noexcept : m_handle(qdate_new()) {}
    QDate(int y, int m, int d) noexcept : m_handle(qdate_new_ymd(y, m, d)) {}
    QDate(const QDate& other) noexcept : m_handle(other.m_handle ? qdate_clone(other.m_handle) : nullptr) {}
    QDate(QDate&& other) noexcept : m_handle(other.m_handle) { other.m_handle = nullptr; }
    ~QDate() { if (m_handle) { qdate_destroy(m_handle); m_handle = nullptr; } }

    QDate& operator=(const QDate& other) noexcept {
        if (this != &other) {
            if (m_handle) qdate_destroy(m_handle);
            m_handle = other.m_handle ? qdate_clone(other.m_handle) : nullptr;
        }
        return *this;
    }
    QDate& operator=(QDate&& other) noexcept {
        if (this != &other) {
            if (m_handle) qdate_destroy(m_handle);
            m_handle = other.m_handle;
            other.m_handle = nullptr;
        }
        return *this;
    }

    [[nodiscard]] bool isNull() const noexcept { return !m_handle || qdate_is_null(m_handle) != 0; }
    [[nodiscard]] bool isValid() const noexcept { return m_handle && qdate_is_valid(m_handle) != 0; }

    [[nodiscard]] int year() const noexcept { return m_handle ? qdate_year(m_handle) : 0; }
    [[nodiscard]] int month() const noexcept { return m_handle ? qdate_month(m_handle) : 0; }
    [[nodiscard]] int day() const noexcept { return m_handle ? qdate_day(m_handle) : 0; }
    [[nodiscard]] int dayOfWeek() const noexcept { return m_handle ? qdate_day_of_week(m_handle) : 0; }
    [[nodiscard]] int dayOfYear() const noexcept { return m_handle ? qdate_day_of_year(m_handle) : 0; }
    [[nodiscard]] int daysInMonth() const noexcept { return m_handle ? qdate_days_in_month(m_handle) : 0; }
    [[nodiscard]] int daysInYear() const noexcept { return m_handle ? qdate_days_in_year(m_handle) : 0; }

    [[nodiscard]] QDate addDays(std::int64_t days) const noexcept { return fromHandle(m_handle ? qdate_add_days(m_handle, days) : nullptr); }
    [[nodiscard]] QDate addMonths(int months) const noexcept { return fromHandle(m_handle ? qdate_add_months(m_handle, months) : nullptr); }
    [[nodiscard]] QDate addYears(int years) const noexcept { return fromHandle(m_handle ? qdate_add_years(m_handle, years) : nullptr); }
    [[nodiscard]] std::int64_t daysTo(const QDate& d) const noexcept { return (m_handle && d.m_handle) ? qdate_days_to(m_handle, d.m_handle) : 0; }

    [[nodiscard]] static bool isLeapYear(int year) noexcept { return qdate_is_leap_year(year) != 0; }
    [[nodiscard]] static bool isValid(int y, int m, int d) noexcept { return qdate_is_valid_ymd(y, m, d) != 0; }
    [[nodiscard]] static QDate fromJulianDay(std::int64_t jd) noexcept { return fromHandle(qdate_from_julian_day(jd)); }
    [[nodiscard]] std::int64_t toJulianDay() const noexcept { return m_handle ? qdate_to_julian_day(m_handle) : std::numeric_limits<std::int64_t>::min(); }

    friend bool operator==(const QDate& lhs, const QDate& rhs) noexcept { return qdate_equal(lhs.m_handle, rhs.m_handle) != 0; }
    friend bool operator!=(const QDate& lhs, const QDate& rhs) noexcept { return !(lhs == rhs); }
    friend bool operator<(const QDate& lhs, const QDate& rhs) noexcept { return qdate_compare(lhs.m_handle, rhs.m_handle) < 0; }
    friend bool operator<=(const QDate& lhs, const QDate& rhs) noexcept { return qdate_compare(lhs.m_handle, rhs.m_handle) <= 0; }
    friend bool operator>(const QDate& lhs, const QDate& rhs) noexcept { return qdate_compare(lhs.m_handle, rhs.m_handle) > 0; }
    friend bool operator>=(const QDate& lhs, const QDate& rhs) noexcept { return qdate_compare(lhs.m_handle, rhs.m_handle) >= 0; }

private:
    explicit QDate(void* handle) noexcept : m_handle(handle) {}
    static QDate fromHandle(void* handle) noexcept { return QDate(handle); }
    void* m_handle = nullptr;
};

#endif // QTCORE_QDATE_H
