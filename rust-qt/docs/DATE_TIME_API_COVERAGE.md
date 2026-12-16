# Date/Time API Coverage (QDate / QTime / QDateTime)

## QDate

### Supported (Rust + C ABI + C++ wrapper)
- `QDate()` (null)
- `QDate(int y, int m, int d)` (Gregorian)
- `bool isNull() const`
- `bool isValid() const`
- `int year() const`
- `int month() const`
- `int day() const`
- `int dayOfWeek() const`
- `int dayOfYear() const`
- `int daysInMonth() const`
- `int daysInYear() const`
- `static bool isLeapYear(int year)`
- `QDate addDays(qint64 days) const`
- `QDate addMonths(int months) const`
- `QDate addYears(int years) const`
- `qint64 daysTo(QDate d) const`
- `static bool isValid(int y, int m, int d)`
- `static QDate fromJulianDay(qint64 jd)` / `qint64 toJulianDay() const`
- equality/comparison operators (`== != < <= > >=`)

### Deferred / not implemented
- `QCalendar` overloads and non-Gregorian calendars
- week number / ISO week APIs
- `startOfDay/endOfDay` (Qt 6 returns `QDateTime`)
- string formatting/parsing (`toString/fromString`)
- `getDate()`, `setDate()`
- `currentDate()`
- `std::chrono` conversions

## QTime

### Supported
- `QTime()` (null)
- `QTime(int h, int m, int s = 0, int ms = 0)`
- `bool isNull() const`
- `bool isValid() const`
- `int hour() const`
- `int minute() const`
- `int second() const`
- `int msec() const`
- `int msecsSinceStartOfDay() const`
- `static QTime fromMSecsSinceStartOfDay(int msecs)`
- `int secsSinceStartOfDay() const` (Qt-compatible convenience)
- `QTime addMSecs(int ms) const`
- `QTime addSecs(int s) const`
- `int msecsTo(QTime t) const`
- `int secsTo(QTime t) const`
- `static bool isValid(int h, int m, int s, int ms = 0)`
- equality/comparison operators

### Deferred / not implemented
- `toString/fromString`
- `setHMS()`
- `currentTime()`
- `std::chrono` conversions

## QDateTime

### Supported
- `QDateTime()` (null)
- `QDateTime(QDate date, QTime time, Qt::TimeSpec spec = Qt::LocalTime, int offsetSeconds = 0)` (subset)
- `bool isNull() const`
- `bool isValid() const`
- `QDate date() const`
- `QTime time() const`
- `Qt::TimeSpec timeSpec() const`
- `int offsetFromUtc() const`
- `qint64 toMSecsSinceEpoch() const`
- `qint64 toSecsSinceEpoch() const`
- `static QDateTime fromMSecsSinceEpoch(qint64 msecs, Qt::TimeSpec spec = Qt::LocalTime, int offsetFromUtc = 0)`
- `static QDateTime fromSecsSinceEpoch(qint64 secs, Qt::TimeSpec spec = Qt::LocalTime, int offsetFromUtc = 0)`
- `QDateTime addDays(qint64 days) const`
- `QDateTime addMonths(int months) const`
- `QDateTime addYears(int years) const`
- `QDateTime addSecs(qint64 secs) const`
- `QDateTime addMSecs(qint64 msecs) const`
- `QDateTime toUTC() const`
- `QDateTime toOffsetFromUtc(int offsetSeconds) const`
- `QDateTime toLocalTime() const`
- equality operator (`==`, `!=`)

### TimeSpec support
- `Qt::UTC`: supported
- `Qt::OffsetFromUTC`: supported
- `Qt::LocalTime`: best-effort on Unix/Linux via system localtime (see limitations)
- `Qt::TimeZone` (named zones): **not supported**

### Deferred / not implemented
- `QTimeZone` / named timezone API
- `TransitionResolution` and DST ambiguity resolution controls
- `setDate/setTime/setTimeZone/setMSecsSinceEpoch/setSecsSinceEpoch`
- `currentDateTime*`
- `daysTo/secsTo/msecsTo` between datetimes
- string formatting/parsing
- `std::chrono` conversions
- `QDateTime(QDate,QTime,const QTimeZone&, ...)` overloads
- serialization/stream operators
- locale/calendar-aware formatting

## Test coverage

### Rust (unit tests)
- QDate: null/valid, invalid dates, leap years, day-of-week/day-of-year, addDays/addMonths/addYears clamping, daysTo, Julian day roundtrip.
- QTime: basic validity, invalid components, wraparound addMSecs/addSecs, msecsTo/secsTo.
- QDateTime: UTC epoch roundtrip, offset construction/epoch, invalid datetime, addDays keeping time.

### C++ smoke test (`rust-qt/tests/cpp/qdatetime_test.cpp`)
- QDate construction/accessors/arithmetic/comparison/Julian day.
- QTime construction/accessors/wraparound/arithmetic.
- QDateTime UTC/offset epoch conversions, arithmetic, invalid handling, pre-epoch date.

### Not yet covered (recommended next)
- DST spring-forward/fall-back local time transitions (ambiguous/nonexistent) against reference Qt.
- Full range boundary tests near min/max Julian day.
- Property/fuzz comparison with original Qt for random dates/times.
- Cross-platform LocalTime behavior (non-Linux).
