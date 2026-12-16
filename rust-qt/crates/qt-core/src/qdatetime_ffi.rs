//! C ABI exports for QDateTime.

use crate::qdate::QDate;
use crate::qdatetime::{QDateTime, TIME_SPEC_LOCAL, TIME_SPEC_OFFSET, TIME_SPEC_UTC};
use crate::qtime::QTime;
use std::os::raw::{c_int, c_void};

#[repr(transparent)]
#[derive(Clone, Copy)]
pub struct QDateTimeHandle(pub *mut c_void);

impl QDateTimeHandle {
    #[inline]
    pub const fn null() -> Self {
        QDateTimeHandle(std::ptr::null_mut())
    }
    #[inline]
    pub fn is_null(&self) -> bool {
        self.0.is_null()
    }
}

fn box_dt(dt: QDateTime) -> QDateTimeHandle {
    QDateTimeHandle(Box::into_raw(Box::new(dt)) as *mut c_void)
}

unsafe fn deref(handle: QDateTimeHandle) -> Option<&'static QDateTime> {
    if handle.is_null() {
        return None;
    }
    Some(unsafe { &*(handle.0 as *const QDateTime) })
}

#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_new() -> QDateTimeHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| box_dt(QDateTime::null())))
        .unwrap_or_else(|_| QDateTimeHandle::null())
}

#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_new_date_time_spec(
    year: c_int,
    month: c_int,
    day: c_int,
    hour: c_int,
    minute: c_int,
    second: c_int,
    msec: c_int,
    spec: c_int,
    offset_seconds: c_int,
) -> QDateTimeHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        let d = QDate::new(year as i32, month as i32, day as i32);
        let t = QTime::new(hour as i32, minute as i32, second as i32, msec as i32);
        box_dt(QDateTime::new(d, t, spec as i32, offset_seconds as i32))
    }))
    .unwrap_or_else(|_| QDateTimeHandle::null())
}

#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_from_msecs_since_epoch(
    msecs: i64,
    spec: c_int,
    offset_seconds: c_int,
) -> QDateTimeHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        box_dt(QDateTime::from_msecs_since_epoch(
            msecs,
            spec as i32,
            offset_seconds as i32,
        ))
    }))
    .unwrap_or_else(|_| QDateTimeHandle::null())
}

#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_from_secs_since_epoch(
    secs: i64,
    spec: c_int,
    offset_seconds: c_int,
) -> QDateTimeHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        let ms = secs.saturating_mul(1000);
        box_dt(QDateTime::from_msecs_since_epoch(
            ms,
            spec as i32,
            offset_seconds as i32,
        ))
    }))
    .unwrap_or_else(|_| QDateTimeHandle::null())
}

#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_clone(handle: QDateTimeHandle) -> QDateTimeHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        match unsafe { deref(handle) } {
            Some(dt) => box_dt(dt.clone()),
            None => QDateTimeHandle::null(),
        }
    }))
    .unwrap_or_else(|_| QDateTimeHandle::null())
}

#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_destroy(handle: QDateTimeHandle) {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if !handle.is_null() {
            let _ = unsafe { Box::from_raw(handle.0 as *mut QDateTime) };
        }
    }))
    .ok();
}

#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_is_null(handle: QDateTimeHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|dt| dt.is_null() as c_int)
            .unwrap_or(1)
    }))
    .unwrap_or(1)
}

#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_is_valid(handle: QDateTimeHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|dt| dt.is_valid() as c_int)
            .unwrap_or(0)
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_to_msecs_since_epoch(handle: QDateTimeHandle) -> i64 {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|dt| dt.to_msecs_since_epoch())
            .unwrap_or(0)
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_to_secs_since_epoch(handle: QDateTimeHandle) -> i64 {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|dt| dt.to_secs_since_epoch())
            .unwrap_or(0)
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_date_year(handle: QDateTimeHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|dt| dt.date().year())
            .unwrap_or(0)
    }))
    .unwrap_or(0)
}
#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_date_month(handle: QDateTimeHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|dt| dt.date().month())
            .unwrap_or(0)
    }))
    .unwrap_or(0)
}
#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_date_day(handle: QDateTimeHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|dt| dt.date().day())
            .unwrap_or(0)
    }))
    .unwrap_or(0)
}
#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_time_hour(handle: QDateTimeHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|dt| dt.time().hour())
            .unwrap_or(-1)
    }))
    .unwrap_or(-1)
}
#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_time_minute(handle: QDateTimeHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|dt| dt.time().minute())
            .unwrap_or(-1)
    }))
    .unwrap_or(-1)
}
#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_time_second(handle: QDateTimeHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|dt| dt.time().second())
            .unwrap_or(-1)
    }))
    .unwrap_or(-1)
}
#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_time_msec(handle: QDateTimeHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|dt| dt.time().msec())
            .unwrap_or(-1)
    }))
    .unwrap_or(-1)
}

#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_time_spec(handle: QDateTimeHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|dt| dt.time_spec())
            .unwrap_or(TIME_SPEC_LOCAL)
    }))
    .unwrap_or(TIME_SPEC_LOCAL)
}
#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_offset_from_utc(handle: QDateTimeHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|dt| dt.offset_from_utc())
            .unwrap_or(0)
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_add_days(handle: QDateTimeHandle, days: i64) -> QDateTimeHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        match unsafe { deref(handle) } {
            Some(dt) => box_dt(dt.add_days(days)),
            None => QDateTimeHandle::null(),
        }
    }))
    .unwrap_or_else(|_| QDateTimeHandle::null())
}
#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_add_months(handle: QDateTimeHandle, months: c_int) -> QDateTimeHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        match unsafe { deref(handle) } {
            Some(dt) => box_dt(dt.add_months(months as i32)),
            None => QDateTimeHandle::null(),
        }
    }))
    .unwrap_or_else(|_| QDateTimeHandle::null())
}
#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_add_years(handle: QDateTimeHandle, years: c_int) -> QDateTimeHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        match unsafe { deref(handle) } {
            Some(dt) => box_dt(dt.add_years(years as i32)),
            None => QDateTimeHandle::null(),
        }
    }))
    .unwrap_or_else(|_| QDateTimeHandle::null())
}
#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_add_secs(handle: QDateTimeHandle, secs: i64) -> QDateTimeHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        match unsafe { deref(handle) } {
            Some(dt) => box_dt(dt.add_secs(secs)),
            None => QDateTimeHandle::null(),
        }
    }))
    .unwrap_or_else(|_| QDateTimeHandle::null())
}
#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_add_msecs(handle: QDateTimeHandle, msecs: i64) -> QDateTimeHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        match unsafe { deref(handle) } {
            Some(dt) => box_dt(dt.add_msecs(msecs)),
            None => QDateTimeHandle::null(),
        }
    }))
    .unwrap_or_else(|_| QDateTimeHandle::null())
}

#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_to_utc(handle: QDateTimeHandle) -> QDateTimeHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        match unsafe { deref(handle) } {
            Some(dt) => box_dt(dt.to_utc()),
            None => QDateTimeHandle::null(),
        }
    }))
    .unwrap_or_else(|_| QDateTimeHandle::null())
}
#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_to_offset_from_utc(
    handle: QDateTimeHandle,
    offset_seconds: c_int,
) -> QDateTimeHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        match unsafe { deref(handle) } {
            Some(dt) => box_dt(dt.to_offset_from_utc(offset_seconds as i32)),
            None => QDateTimeHandle::null(),
        }
    }))
    .unwrap_or_else(|_| QDateTimeHandle::null())
}
#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_to_local_time(handle: QDateTimeHandle) -> QDateTimeHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        match unsafe { deref(handle) } {
            Some(dt) => box_dt(dt.to_local_time()),
            None => QDateTimeHandle::null(),
        }
    }))
    .unwrap_or_else(|_| QDateTimeHandle::null())
}

#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_equal(a: QDateTimeHandle, b: QDateTimeHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        match (unsafe { deref(a) }, unsafe { deref(b) }) {
            (Some(x), Some(y)) => (x == y) as c_int,
            (None, None) => 1,
            _ => 0,
        }
    }))
    .unwrap_or(0)
}

// Expose spec constants for C++ convenience? Not necessary; C++ can use Qt enums.
#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_spec_utc() -> c_int {
    TIME_SPEC_UTC
}
#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_spec_local() -> c_int {
    TIME_SPEC_LOCAL
}
#[unsafe(no_mangle)]
pub extern "C" fn qdatetime_spec_offset() -> c_int {
    TIME_SPEC_OFFSET
}
