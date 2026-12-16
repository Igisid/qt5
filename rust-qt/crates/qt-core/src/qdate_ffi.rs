//! C ABI exports for QDate.

use crate::qdate::QDate;
use std::os::raw::{c_int, c_void};

#[repr(transparent)]
#[derive(Clone, Copy)]
pub struct QDateHandle(pub *mut c_void);

impl QDateHandle {
    #[inline]
    pub const fn null() -> Self {
        QDateHandle(std::ptr::null_mut())
    }
    #[inline]
    pub fn is_null(&self) -> bool {
        self.0.is_null()
    }
}

fn box_date(d: QDate) -> QDateHandle {
    QDateHandle(Box::into_raw(Box::new(d)) as *mut c_void)
}

unsafe fn deref(handle: QDateHandle) -> Option<&'static QDate> {
    if handle.is_null() {
        return None;
    }
    Some(unsafe { &*(handle.0 as *const QDate) })
}

#[unsafe(no_mangle)]
pub extern "C" fn qdate_new() -> QDateHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| box_date(QDate::null())))
        .unwrap_or_else(|_| QDateHandle::null())
}

#[unsafe(no_mangle)]
pub extern "C" fn qdate_new_ymd(y: c_int, m: c_int, d: c_int) -> QDateHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        box_date(QDate::new(y as i32, m as i32, d as i32))
    }))
    .unwrap_or_else(|_| QDateHandle::null())
}

#[unsafe(no_mangle)]
pub extern "C" fn qdate_from_julian_day(jd: i64) -> QDateHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        box_date(QDate::from_julian_day(jd))
    }))
    .unwrap_or_else(|_| QDateHandle::null())
}

#[unsafe(no_mangle)]
pub extern "C" fn qdate_clone(handle: QDateHandle) -> QDateHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        match unsafe { deref(handle) } {
            Some(d) => box_date(*d),
            None => QDateHandle::null(),
        }
    }))
    .unwrap_or_else(|_| QDateHandle::null())
}

#[unsafe(no_mangle)]
pub extern "C" fn qdate_destroy(handle: QDateHandle) {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if !handle.is_null() {
            let _ = unsafe { Box::from_raw(handle.0 as *mut QDate) };
        }
    }))
    .ok();
}

#[unsafe(no_mangle)]
pub extern "C" fn qdate_is_null(handle: QDateHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|d| d.is_null() as c_int)
            .unwrap_or(1)
    }))
    .unwrap_or(1)
}

#[unsafe(no_mangle)]
pub extern "C" fn qdate_is_valid(handle: QDateHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|d| d.is_valid() as c_int)
            .unwrap_or(0)
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qdate_year(handle: QDateHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|d| d.year() as c_int)
            .unwrap_or(0)
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qdate_month(handle: QDateHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|d| d.month() as c_int)
            .unwrap_or(0)
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qdate_day(handle: QDateHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|d| d.day() as c_int)
            .unwrap_or(0)
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qdate_day_of_week(handle: QDateHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|d| d.day_of_week() as c_int)
            .unwrap_or(0)
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qdate_day_of_year(handle: QDateHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|d| d.day_of_year() as c_int)
            .unwrap_or(0)
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qdate_days_in_month(handle: QDateHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|d| d.days_in_month() as c_int)
            .unwrap_or(0)
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qdate_days_in_year(handle: QDateHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|d| d.days_in_year() as c_int)
            .unwrap_or(0)
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qdate_to_julian_day(handle: QDateHandle) -> i64 {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|d| d.to_julian_day())
            .unwrap_or(i64::MIN)
    }))
    .unwrap_or(i64::MIN)
}

#[unsafe(no_mangle)]
pub extern "C" fn qdate_add_days(handle: QDateHandle, days: i64) -> QDateHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        match unsafe { deref(handle) } {
            Some(d) => box_date(d.add_days(days)),
            None => QDateHandle::null(),
        }
    }))
    .unwrap_or_else(|_| QDateHandle::null())
}

#[unsafe(no_mangle)]
pub extern "C" fn qdate_add_months(handle: QDateHandle, months: c_int) -> QDateHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        match unsafe { deref(handle) } {
            Some(d) => box_date(d.add_months(months as i32)),
            None => QDateHandle::null(),
        }
    }))
    .unwrap_or_else(|_| QDateHandle::null())
}

#[unsafe(no_mangle)]
pub extern "C" fn qdate_add_years(handle: QDateHandle, years: c_int) -> QDateHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        match unsafe { deref(handle) } {
            Some(d) => box_date(d.add_years(years as i32)),
            None => QDateHandle::null(),
        }
    }))
    .unwrap_or_else(|_| QDateHandle::null())
}

#[unsafe(no_mangle)]
pub extern "C" fn qdate_days_to(handle: QDateHandle, other: QDateHandle) -> i64 {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        match (unsafe { deref(handle) }, unsafe { deref(other) }) {
            (Some(a), Some(b)) => a.days_to(*b),
            _ => 0,
        }
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qdate_equal(a: QDateHandle, b: QDateHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        match (unsafe { deref(a) }, unsafe { deref(b) }) {
            (Some(x), Some(y)) => (*x == *y) as c_int,
            (None, None) => 1,
            _ => 0,
        }
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qdate_compare(a: QDateHandle, b: QDateHandle) -> c_int {
    // Returns -1,0,1; invalid/null compares as Qt would via jd ordering (null is min)
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        let aj = unsafe { deref(a) }
            .map(|d| d.to_julian_day())
            .unwrap_or(i64::MIN);
        let bj = unsafe { deref(b) }
            .map(|d| d.to_julian_day())
            .unwrap_or(i64::MIN);
        if aj < bj {
            -1
        } else if aj > bj {
            1
        } else {
            0
        }
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qdate_is_leap_year(year: c_int) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        QDate::is_leap_year(year as i32) as c_int
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qdate_is_valid_ymd(y: c_int, m: c_int, d: c_int) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        QDate::is_valid_date(y as i32, m as i32, d as i32) as c_int
    }))
    .unwrap_or(0)
}
