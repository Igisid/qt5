#ifndef QTCORE_QTIME_H
#define QTCORE_QTIME_H

#include <cstdint>
#include <QtCore/QTRUST_EXPORT.h>

extern "C" {
    QTRUST_EXPORT void* qtime_new();
    QTRUST_EXPORT void* qtime_new_hms(int h, int m, int s, int ms);
    QTRUST_EXPORT void* qtime_from_msecs_since_start_of_day(int msecs);
    QTRUST_EXPORT void* qtime_clone(void* handle);
    QTRUST_EXPORT void  qtime_destroy(void* handle);
    QTRUST_EXPORT int   qtime_is_null(void* handle);
    QTRUST_EXPORT int   qtime_is_valid(void* handle);
    QTRUST_EXPORT int   qtime_hour(void* handle);
    QTRUST_EXPORT int   qtime_minute(void* handle);
    QTRUST_EXPORT int   qtime_second(void* handle);
    QTRUST_EXPORT int   qtime_msec(void* handle);
    QTRUST_EXPORT int   qtime_msecs_since_start_of_day(void* handle);
    QTRUST_EXPORT int   qtime_secs_since_start_of_day(void* handle);
    QTRUST_EXPORT void* qtime_add_msecs(void* handle, int ms);
    QTRUST_EXPORT void* qtime_add_secs(void* handle, int s);
    QTRUST_EXPORT int   qtime_msecs_to(void* handle, void* other);
    QTRUST_EXPORT int   qtime_secs_to(void* handle, void* other);
    QTRUST_EXPORT int   qtime_equal(void* a, void* b);
    QTRUST_EXPORT int   qtime_compare(void* a, void* b);
    QTRUST_EXPORT int   qtime_is_valid_hms(int h, int m, int s, int ms);
}

class QTRUST_EXPORT QTime {
public:
    QTime() noexcept : m_handle(qtime_new()) {}
    QTime(int h, int m, int s = 0, int ms = 0) noexcept : m_handle(qtime_new_hms(h, m, s, ms)) {}
    QTime(const QTime& other) noexcept : m_handle(other.m_handle ? qtime_clone(other.m_handle) : nullptr) {}
    QTime(QTime&& other) noexcept : m_handle(other.m_handle) { other.m_handle = nullptr; }
    ~QTime() { if (m_handle) { qtime_destroy(m_handle); m_handle = nullptr; } }

    QTime& operator=(const QTime& other) noexcept {
        if (this != &other) {
            if (m_handle) qtime_destroy(m_handle);
            m_handle = other.m_handle ? qtime_clone(other.m_handle) : nullptr;
        }
        return *this;
    }
    QTime& operator=(QTime&& other) noexcept {
        if (this != &other) {
            if (m_handle) qtime_destroy(m_handle);
            m_handle = other.m_handle;
            other.m_handle = nullptr;
        }
        return *this;
    }

    [[nodiscard]] bool isNull() const noexcept { return !m_handle || qtime_is_null(m_handle) != 0; }
    [[nodiscard]] bool isValid() const noexcept { return m_handle && qtime_is_valid(m_handle) != 0; }

    [[nodiscard]] int hour() const noexcept { return m_handle ? qtime_hour(m_handle) : -1; }
    [[nodiscard]] int minute() const noexcept { return m_handle ? qtime_minute(m_handle) : -1; }
    [[nodiscard]] int second() const noexcept { return m_handle ? qtime_second(m_handle) : -1; }
    [[nodiscard]] int msec() const noexcept { return m_handle ? qtime_msec(m_handle) : -1; }

    [[nodiscard]] int msecsSinceStartOfDay() const noexcept { return m_handle ? qtime_msecs_since_start_of_day(m_handle) : 0; }
    [[nodiscard]] int secsSinceStartOfDay() const noexcept { return m_handle ? qtime_secs_since_start_of_day(m_handle) : 0; }
    [[nodiscard]] static QTime fromMSecsSinceStartOfDay(int msecs) noexcept { return fromHandle(qtime_from_msecs_since_start_of_day(msecs)); }

    [[nodiscard]] QTime addMSecs(int ms) const noexcept { return fromHandle(m_handle ? qtime_add_msecs(m_handle, ms) : nullptr); }
    [[nodiscard]] QTime addSecs(int s) const noexcept { return fromHandle(m_handle ? qtime_add_secs(m_handle, s) : nullptr); }
    [[nodiscard]] int msecsTo(const QTime& t) const noexcept { return (m_handle && t.m_handle) ? qtime_msecs_to(m_handle, t.m_handle) : 0; }
    [[nodiscard]] int secsTo(const QTime& t) const noexcept { return (m_handle && t.m_handle) ? qtime_secs_to(m_handle, t.m_handle) : 0; }

    [[nodiscard]] static bool isValid(int h, int m, int s, int ms = 0) noexcept { return qtime_is_valid_hms(h, m, s, ms) != 0; }

    friend bool operator==(const QTime& lhs, const QTime& rhs) noexcept { return qtime_equal(lhs.m_handle, rhs.m_handle) != 0; }
    friend bool operator!=(const QTime& lhs, const QTime& rhs) noexcept { return !(lhs == rhs); }
    friend bool operator<(const QTime& lhs, const QTime& rhs) noexcept { return qtime_compare(lhs.m_handle, rhs.m_handle) < 0; }
    friend bool operator<=(const QTime& lhs, const QTime& rhs) noexcept { return qtime_compare(lhs.m_handle, rhs.m_handle) <= 0; }
    friend bool operator>(const QTime& lhs, const QTime& rhs) noexcept { return qtime_compare(lhs.m_handle, rhs.m_handle) > 0; }
    friend bool operator>=(const QTime& lhs, const QTime& rhs) noexcept { return qtime_compare(lhs.m_handle, rhs.m_handle) >= 0; }

private:
    explicit QTime(void* handle) noexcept : m_handle(handle) {}
    static QTime fromHandle(void* handle) noexcept { return QTime(handle); }
    void* m_handle = nullptr;
};

#endif // QTCORE_QTIME_H
