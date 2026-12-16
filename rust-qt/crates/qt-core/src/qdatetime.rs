//! QDateTime — Rust implementation (Qt-compatible subset).
//!
//! Supported specs: UTC, OffsetFromUTC, LocalTime (best-effort via system libc on Unix).
//! Named QTimeZone is deferred.

use crate::qdate::QDate;
use crate::qtime::QTime;

pub const TIME_SPEC_LOCAL: i32 = 0; // Qt::LocalTime
pub const TIME_SPEC_UTC: i32 = 1; // Qt::UTC
pub const TIME_SPEC_OFFSET: i32 = 2; // Qt::OffsetFromUTC
pub const TIME_SPEC_TIMEZONE: i32 = 3; // Qt::TimeZone (not fully supported)

const MSECS_PER_DAY: i64 = 86_400_000;

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct QDateTime {
    date: QDate,
    time: QTime,
    spec: i32,
    offset_seconds: i32,
    // For LocalTime we cache offset when known (e.g. from epoch conversion).
    // i32::MIN means unknown.
    cached_offset: i32,
}

impl Default for QDateTime {
    fn default() -> Self {
        Self::null()
    }
}

impl QDateTime {
    pub fn null() -> Self {
        Self {
            date: QDate::null(),
            time: QTime::null(),
            spec: TIME_SPEC_LOCAL,
            offset_seconds: 0,
            cached_offset: i32::MIN,
        }
    }

    pub fn new(date: QDate, time: QTime, spec: i32, offset_seconds: i32) -> Self {
        let (spec, off) = normalize_spec(spec, offset_seconds);
        let dt = Self {
            date,
            time,
            spec,
            offset_seconds: off,
            cached_offset: if spec == TIME_SPEC_UTC {
                0
            } else if spec == TIME_SPEC_OFFSET {
                off
            } else {
                i32::MIN
            },
        };
        // Validate
        if !date.is_valid() || !time.is_valid() {
            return Self {
                date,
                time,
                spec,
                offset_seconds: off,
                cached_offset: dt.cached_offset,
            };
        }
        // For OffsetFromUTC, Qt accepts any offset; keep as-is.
        // For LocalTime, we don't eagerly resolve DST ambiguity; mark valid if components valid.
        dt
    }

    pub fn from_msecs_since_epoch(msecs: i64, spec: i32, offset_seconds: i32) -> Self {
        let (spec, off) = normalize_spec(spec, offset_seconds);
        match spec {
            TIME_SPEC_UTC => Self::from_msecs_utc(msecs, TIME_SPEC_UTC, 0),
            TIME_SPEC_OFFSET => Self::from_msecs_utc(msecs, TIME_SPEC_OFFSET, off),
            TIME_SPEC_LOCAL => Self::from_msecs_local(msecs),
            _ => {
                // TimeZone unsupported: return invalid/null per "do not silently substitute"
                let _ = msecs;
                Self::null()
            }
        }
    }

    fn from_msecs_utc(msecs: i64, spec: i32, offset_seconds: i32) -> Self {
        // Compute local msecs = utc msecs + offset
        let local_ms = match msecs.checked_add((offset_seconds as i64) * 1000) {
            Some(v) => v,
            None => return Self::null(),
        };
        let days = floor_div_i64(local_ms, MSECS_PER_DAY);
        let tod = floor_mod_i64(local_ms, MSECS_PER_DAY) as i32;
        let jd = days.checked_add(2_440_588); // UNIX_EPOCH_JD
        let date = match jd {
            Some(j) => QDate::from_julian_day(j),
            None => QDate::null(),
        };
        let time = QTime::from_msecs_since_start_of_day(tod);
        if !date.is_valid() || !time.is_valid() {
            return Self::null();
        }
        Self {
            date,
            time,
            spec,
            offset_seconds,
            cached_offset: if spec == TIME_SPEC_UTC {
                0
            } else {
                offset_seconds
            },
        }
    }

    #[cfg(unix)]
    fn from_msecs_local(msecs: i64) -> Self {
        // Use localtime_r to get local components and offset.
        use std::mem::MaybeUninit;
        let secs = floor_div_i64(msecs, 1000);
        let ms = floor_mod_i64(msecs, 1000) as i32;
        let mut tm: MaybeUninit<libc_tm> = MaybeUninit::uninit();
        let t = secs as libc_time_t;
        let res = unsafe { localtime_r(&t as *const libc_time_t, tm.as_mut_ptr()) };
        if res.is_null() {
            return Self::null();
        }
        let tm = unsafe { tm.assume_init() };
        let year = tm.tm_year + 1900;
        let month = tm.tm_mon + 1;
        let day = tm.tm_mday;
        let hour = tm.tm_hour;
        let min = tm.tm_min;
        let sec = tm.tm_sec;
        let date = QDate::new(year, month, day);
        let time = QTime::new(hour, min, sec, ms);
        if !date.is_valid() || !time.is_valid() {
            return Self::null();
        }
        let off = tm.tm_gmtoff as i32;
        Self {
            date,
            time,
            spec: TIME_SPEC_LOCAL,
            offset_seconds: 0,
            cached_offset: off,
        }
    }

    #[cfg(not(unix))]
    fn from_msecs_local(_msecs: i64) -> Self {
        // Local time conversion not supported on this platform in this subset.
        Self::null()
    }

    pub fn date(&self) -> QDate {
        self.date
    }
    pub fn time(&self) -> QTime {
        self.time
    }
    pub fn is_null(&self) -> bool {
        self.date.is_null() && self.time.is_null()
    }
    pub fn is_valid(&self) -> bool {
        self.date.is_valid() && self.time.is_valid() && self.spec_is_supported()
    }

    fn spec_is_supported(&self) -> bool {
        matches!(
            self.spec,
            TIME_SPEC_LOCAL | TIME_SPEC_UTC | TIME_SPEC_OFFSET
        )
    }

    pub fn time_spec(&self) -> i32 {
        self.spec
    }
    pub fn offset_from_utc(&self) -> i32 {
        match self.spec {
            TIME_SPEC_UTC => 0,
            TIME_SPEC_OFFSET => self.offset_seconds,
            TIME_SPEC_LOCAL => {
                if self.cached_offset != i32::MIN {
                    self.cached_offset
                } else {
                    0
                }
            }
            _ => 0,
        }
    }

    pub fn to_msecs_since_epoch(&self) -> i64 {
        if !self.is_valid() {
            return 0;
        }
        let local_days = match self.date.to_julian_day().checked_sub(2_440_588) {
            Some(d) => d,
            None => return 0,
        };
        let local_ms = local_days * MSECS_PER_DAY + (self.time.msecs_since_start_of_day() as i64);
        match self.spec {
            TIME_SPEC_UTC => local_ms,
            TIME_SPEC_OFFSET => local_ms - (self.offset_seconds as i64) * 1000,
            TIME_SPEC_LOCAL => self.local_to_utc_msecs(local_ms),
            _ => 0,
        }
    }

    pub fn to_secs_since_epoch(&self) -> i64 {
        // Qt divides toMSecsSinceEpoch() by 1000 (trunc toward zero)
        self.to_msecs_since_epoch() / 1000
    }

    #[cfg(unix)]
    fn local_to_utc_msecs(&self, _local_ms: i64) -> i64 {
        // Convert local components to epoch using mktime (system local tz).
        unsafe {
            let mut tm: libc_tm = std::mem::zeroed();
            tm.tm_year = self.date.year() - 1900;
            tm.tm_mon = self.date.month() - 1;
            tm.tm_mday = self.date.day();
            tm.tm_hour = self.time.hour();
            tm.tm_min = self.time.minute();
            tm.tm_sec = self.time.second();
            tm.tm_isdst = -1; // let system determine DST
            let secs = mktime(&mut tm as *mut libc_tm);
            if secs == (-1 as libc_time_t) {
                // mktime can return -1 for error or a real time; best-effort check
                // If components are clearly valid modern date, treat as -1 sec epoch is unlikely;
                // but to be safe return 0 only when clearly invalid.
                // We'll still use the value; Qt treats some cases specially but this is subset.
            }
            (secs as i64) * 1000 + (self.time.msec() as i64)
        }
    }

    #[cfg(not(unix))]
    fn local_to_utc_msecs(&self, _local_ms: i64) -> i64 {
        0
    }

    pub fn add_days(&self, days: i64) -> Self {
        if !self.is_valid() {
            return Self::null();
        }
        let nd = self.date.add_days(days);
        if !nd.is_valid() {
            return Self::null();
        }
        Self {
            date: nd,
            time: self.time,
            spec: self.spec,
            offset_seconds: self.offset_seconds,
            cached_offset: self.cached_offset,
        }
    }

    pub fn add_months(&self, months: i32) -> Self {
        if !self.is_valid() {
            return Self::null();
        }
        let nd = self.date.add_months(months);
        if !nd.is_valid() {
            return Self::null();
        }
        Self {
            date: nd,
            time: self.time,
            spec: self.spec,
            offset_seconds: self.offset_seconds,
            cached_offset: self.cached_offset,
        }
    }

    pub fn add_years(&self, years: i32) -> Self {
        if !self.is_valid() {
            return Self::null();
        }
        let nd = self.date.add_years(years);
        if !nd.is_valid() {
            return Self::null();
        }
        Self {
            date: nd,
            time: self.time,
            spec: self.spec,
            offset_seconds: self.offset_seconds,
            cached_offset: self.cached_offset,
        }
    }

    pub fn add_msecs(&self, msecs: i64) -> Self {
        if !self.is_valid() {
            return Self::null();
        }
        let base = self.to_msecs_since_epoch();
        match base.checked_add(msecs) {
            Some(ms) => {
                Self::from_msecs_since_epoch(ms, self.spec, self.offset_seconds_for_recreate())
            }
            None => Self::null(),
        }
    }

    pub fn add_secs(&self, secs: i64) -> Self {
        match secs.checked_mul(1000) {
            Some(ms) => self.add_msecs(ms),
            None => Self::null(),
        }
    }

    fn offset_seconds_for_recreate(&self) -> i32 {
        match self.spec {
            TIME_SPEC_OFFSET => self.offset_seconds,
            _ => 0,
        }
    }

    pub fn to_utc(&self) -> Self {
        if !self.is_valid() {
            return Self::null();
        }
        Self::from_msecs_since_epoch(self.to_msecs_since_epoch(), TIME_SPEC_UTC, 0)
    }

    pub fn to_offset_from_utc(&self, offset_seconds: i32) -> Self {
        if !self.is_valid() {
            return Self::null();
        }
        Self::from_msecs_since_epoch(
            self.to_msecs_since_epoch(),
            TIME_SPEC_OFFSET,
            offset_seconds,
        )
    }

    pub fn to_local_time(&self) -> Self {
        if !self.is_valid() {
            return Self::null();
        }
        Self::from_msecs_since_epoch(self.to_msecs_since_epoch(), TIME_SPEC_LOCAL, 0)
    }
}

fn normalize_spec(spec: i32, offset_seconds: i32) -> (i32, i32) {
    match spec {
        TIME_SPEC_UTC => (TIME_SPEC_UTC, 0),
        TIME_SPEC_OFFSET => {
            if offset_seconds == 0 {
                (TIME_SPEC_UTC, 0)
            } else {
                (TIME_SPEC_OFFSET, offset_seconds)
            }
        }
        TIME_SPEC_LOCAL => (TIME_SPEC_LOCAL, 0),
        TIME_SPEC_TIMEZONE => (TIME_SPEC_TIMEZONE, 0), // unsupported
        _ => (TIME_SPEC_LOCAL, 0),
    }
}

fn floor_div_i64(a: i64, b: i64) -> i64 {
    if a >= 0 {
        a / b
    } else {
        -(((-a) + b - 1) / b)
    }
}
fn floor_mod_i64(a: i64, b: i64) -> i64 {
    let r = a % b;
    if r < 0 {
        r + b
    } else {
        r
    }
}

// Minimal libc bindings to avoid external crate dependency.
#[cfg(unix)]
#[repr(C)]
#[derive(Clone, Copy)]
struct libc_tm {
    tm_sec: i32,
    tm_min: i32,
    tm_hour: i32,
    tm_mday: i32,
    tm_mon: i32,
    tm_year: i32,
    tm_wday: i32,
    tm_yday: i32,
    tm_isdst: i32,
    tm_gmtoff: i64,
    tm_zone: *const i8,
}
#[cfg(unix)]
#[allow(non_camel_case_types)]
type libc_time_t = i64;
#[cfg(unix)]
unsafe extern "C" {
    fn localtime_r(timep: *const libc_time_t, result: *mut libc_tm) -> *mut libc_tm;
    fn mktime(tm: *mut libc_tm) -> libc_time_t;
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn utc_epoch_roundtrip() {
        let dt = QDateTime::from_msecs_since_epoch(0, TIME_SPEC_UTC, 0);
        assert!(dt.is_valid());
        assert_eq!(dt.date(), QDate::new(1970, 1, 1));
        assert_eq!(dt.time(), QTime::new(0, 0, 0, 0));
        assert_eq!(dt.to_msecs_since_epoch(), 0);
    }

    #[test]
    fn offset_epoch() {
        let dt = QDateTime::from_msecs_since_epoch(0, TIME_SPEC_OFFSET, 3 * 3600);
        assert_eq!(dt.date(), QDate::new(1970, 1, 1));
        assert_eq!(dt.time(), QTime::new(3, 0, 0, 0));
        assert_eq!(dt.to_msecs_since_epoch(), 0);
        assert_eq!(dt.offset_from_utc(), 10800);
    }

    #[test]
    fn add_days_keeps_time() {
        let dt = QDateTime::new(
            QDate::new(2024, 3, 1),
            QTime::new(12, 0, 0, 0),
            TIME_SPEC_UTC,
            0,
        );
        let dt2 = dt.add_days(-1);
        assert_eq!(dt2.date(), QDate::new(2024, 2, 29));
        assert_eq!(dt2.time(), QTime::new(12, 0, 0, 0));
    }

    #[test]
    fn invalid() {
        let dt = QDateTime::new(
            QDate::new(2023, 2, 29),
            QTime::new(0, 0, 0, 0),
            TIME_SPEC_UTC,
            0,
        );
        assert!(!dt.is_valid());
        assert_eq!(dt.to_msecs_since_epoch(), 0);
    }
}
