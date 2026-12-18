#ifndef QTCORE_QDATETIME_H
#define QTCORE_QDATETIME_H

#include <cstdint>
#include <QtCore/QTRUST_EXPORT.h>
#include "QtCore/QDate.h"
#include "QtCore/QTime.h"

namespace Qt {
enum TimeSpec {
    LocalTime = 0,
    UTC = 1,
    OffsetFromUTC = 2,
    TimeZone = 3
};
}

extern "C" {
    QTRUST_EXPORT void* qdatetime_new();
    QTRUST_EXPORT void* qdatetime_new_date_time_spec(int year,int month,int day,int hour,int minute,int second,int msec,int spec,int offset_seconds);
    QTRUST_EXPORT void* qdatetime_from_msecs_since_epoch(std::int64_t msecs, int spec, int offset_seconds);
    QTRUST_EXPORT void* qdatetime_from_secs_since_epoch(std::int64_t secs, int spec, int offset_seconds);
    QTRUST_EXPORT void* qdatetime_clone(void* handle);
    QTRUST_EXPORT void  qdatetime_destroy(void* handle);
    QTRUST_EXPORT int   qdatetime_is_null(void* handle);
    QTRUST_EXPORT int   qdatetime_is_valid(void* handle);
    QTRUST_EXPORT std::int64_t qdatetime_to_msecs_since_epoch(void* handle);
    QTRUST_EXPORT std::int64_t qdatetime_to_secs_since_epoch(void* handle);
    QTRUST_EXPORT int   qdatetime_date_year(void* handle);
    QTRUST_EXPORT int   qdatetime_date_month(void* handle);
    QTRUST_EXPORT int   qdatetime_date_day(void* handle);
    QTRUST_EXPORT int   qdatetime_time_hour(void* handle);
    QTRUST_EXPORT int   qdatetime_time_minute(void* handle);
    QTRUST_EXPORT int   qdatetime_time_second(void* handle);
    QTRUST_EXPORT int   qdatetime_time_msec(void* handle);
    QTRUST_EXPORT int   qdatetime_time_spec(void* handle);
    QTRUST_EXPORT int   qdatetime_offset_from_utc(void* handle);
    QTRUST_EXPORT void* qdatetime_add_days(void* handle, std::int64_t days);
    QTRUST_EXPORT void* qdatetime_add_months(void* handle, int months);
    QTRUST_EXPORT void* qdatetime_add_years(void* handle, int years);
    QTRUST_EXPORT void* qdatetime_add_secs(void* handle, std::int64_t secs);
    QTRUST_EXPORT void* qdatetime_add_msecs(void* handle, std::int64_t msecs);
    QTRUST_EXPORT void* qdatetime_to_utc(void* handle);
    QTRUST_EXPORT void* qdatetime_to_offset_from_utc(void* handle, int offset_seconds);
    QTRUST_EXPORT void* qdatetime_to_local_time(void* handle);
    QTRUST_EXPORT int   qdatetime_equal(void* a, void* b);
}

class QTRUST_EXPORT QDateTime {
public:
    QDateTime() noexcept : m_handle(qdatetime_new()) {}

    QDateTime(const QDate& date, const QTime& time, Qt::TimeSpec spec = Qt::LocalTime, int offsetSeconds = 0) noexcept
        : m_handle(qdatetime_new_date_time_spec(
            date.year(), date.month(), date.day(),
            time.hour(), time.minute(), time.second(), time.msec(),
            static_cast<int>(spec), offsetSeconds)) {}

    QDateTime(const QDateTime& other) noexcept : m_handle(other.m_handle ? qdatetime_clone(other.m_handle) : nullptr) {}
    QDateTime(QDateTime&& other) noexcept : m_handle(other.m_handle) { other.m_handle = nullptr; }
    ~QDateTime() { if (m_handle) { qdatetime_destroy(m_handle); m_handle = nullptr; } }

    QDateTime& operator=(const QDateTime& other) noexcept {
        if (this != &other) {
            if (m_handle) qdatetime_destroy(m_handle);
            m_handle = other.m_handle ? qdatetime_clone(other.m_handle) : nullptr;
        }
        return *this;
    }
    QDateTime& operator=(QDateTime&& other) noexcept {
        if (this != &other) {
            if (m_handle) qdatetime_destroy(m_handle);
            m_handle = other.m_handle;
            other.m_handle = nullptr;
        }
        return *this;
    }

    [[nodiscard]] bool isNull() const noexcept { return !m_handle || qdatetime_is_null(m_handle) != 0; }
    [[nodiscard]] bool isValid() const noexcept { return m_handle && qdatetime_is_valid(m_handle) != 0; }

    [[nodiscard]] QDate date() const noexcept { return QDate(qdatetime_date_year(m_handle), qdatetime_date_month(m_handle), qdatetime_date_day(m_handle)); }
    [[nodiscard]] QTime time() const noexcept { return QTime(qdatetime_time_hour(m_handle), qdatetime_time_minute(m_handle), qdatetime_time_second(m_handle), qdatetime_time_msec(m_handle)); }

    [[nodiscard]] Qt::TimeSpec timeSpec() const noexcept { return static_cast<Qt::TimeSpec>(m_handle ? qdatetime_time_spec(m_handle) : Qt::LocalTime); }
    [[nodiscard]] int offsetFromUtc() const noexcept { return m_handle ? qdatetime_offset_from_utc(m_handle) : 0; }

    [[nodiscard]] std::int64_t toMSecsSinceEpoch() const noexcept { return m_handle ? qdatetime_to_msecs_since_epoch(m_handle) : 0; }
    [[nodiscard]] std::int64_t toSecsSinceEpoch() const noexcept { return m_handle ? qdatetime_to_secs_since_epoch(m_handle) : 0; }

    [[nodiscard]] QDateTime addDays(std::int64_t days) const noexcept { return fromHandle(m_handle ? qdatetime_add_days(m_handle, days) : nullptr); }
    [[nodiscard]] QDateTime addMonths(int months) const noexcept { return fromHandle(m_handle ? qdatetime_add_months(m_handle, months) : nullptr); }
    [[nodiscard]] QDateTime addYears(int years) const noexcept { return fromHandle(m_handle ? qdatetime_add_years(m_handle, years) : nullptr); }
    [[nodiscard]] QDateTime addSecs(std::int64_t secs) const noexcept { return fromHandle(m_handle ? qdatetime_add_secs(m_handle, secs) : nullptr); }
    [[nodiscard]] QDateTime addMSecs(std::int64_t msecs) const noexcept { return fromHandle(m_handle ? qdatetime_add_msecs(m_handle, msecs) : nullptr); }

    [[nodiscard]] QDateTime toUTC() const noexcept { return fromHandle(m_handle ? qdatetime_to_utc(m_handle) : nullptr); }
    [[nodiscard]] QDateTime toOffsetFromUtc(int offsetSeconds) const noexcept { return fromHandle(m_handle ? qdatetime_to_offset_from_utc(m_handle, offsetSeconds) : nullptr); }
    [[nodiscard]] QDateTime toLocalTime() const noexcept { return fromHandle(m_handle ? qdatetime_to_local_time(m_handle) : nullptr); }

    static QDateTime fromMSecsSinceEpoch(std::int64_t msecs, Qt::TimeSpec spec = Qt::LocalTime, int offsetFromUtc = 0) noexcept {
        return fromHandle(qdatetime_from_msecs_since_epoch(msecs, static_cast<int>(spec), offsetFromUtc));
    }
    static QDateTime fromSecsSinceEpoch(std::int64_t secs, Qt::TimeSpec spec = Qt::LocalTime, int offsetFromUtc = 0) noexcept {
        return fromHandle(qdatetime_from_secs_since_epoch(secs, static_cast<int>(spec), offsetFromUtc));
    }

    friend bool operator==(const QDateTime& lhs, const QDateTime& rhs) noexcept { return qdatetime_equal(lhs.m_handle, rhs.m_handle) != 0; }
    friend bool operator!=(const QDateTime& lhs, const QDateTime& rhs) noexcept { return !(lhs == rhs); }

private:
    explicit QDateTime(void* handle) noexcept : m_handle(handle) {}
    static QDateTime fromHandle(void* handle) noexcept { return QDateTime(handle); }
    void* m_handle = nullptr;
};

#endif // QTCORE_QDATETIME_H
