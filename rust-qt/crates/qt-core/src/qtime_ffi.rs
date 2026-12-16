//! C ABI exports for QTime.

use crate::qtime::QTime;
use std::os::raw::{c_int, c_void};

#[repr(transparent)]
#[derive(Clone, Copy)]
pub struct QTimeHandle(pub *mut c_void);

impl QTimeHandle {
    #[inline]
    pub const fn null() -> Self {
        QTimeHandle(std::ptr::null_mut())
    }
    #[inline]
    pub fn is_null(&self) -> bool {
        self.0.is_null()
    }
}

fn box_time(t: QTime) -> QTimeHandle {
    QTimeHandle(Box::into_raw(Box::new(t)) as *mut c_void)
}

unsafe fn deref(handle: QTimeHandle) -> Option<&'static QTime> {
    if handle.is_null() {
        return None;
    }
    Some(unsafe { &*(handle.0 as *const QTime) })
}

#[unsafe(no_mangle)]
pub extern "C" fn qtime_new() -> QTimeHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| box_time(QTime::null())))
        .unwrap_or_else(|_| QTimeHandle::null())
}

#[unsafe(no_mangle)]
pub extern "C" fn qtime_new_hms(h: c_int, m: c_int, s: c_int, ms: c_int) -> QTimeHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        box_time(QTime::new(h as i32, m as i32, s as i32, ms as i32))
    }))
    .unwrap_or_else(|_| QTimeHandle::null())
}

#[unsafe(no_mangle)]
pub extern "C" fn qtime_from_msecs_since_start_of_day(msecs: c_int) -> QTimeHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        box_time(QTime::from_msecs_since_start_of_day(msecs as i32))
    }))
    .unwrap_or_else(|_| QTimeHandle::null())
}

#[unsafe(no_mangle)]
pub extern "C" fn qtime_clone(handle: QTimeHandle) -> QTimeHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        match unsafe { deref(handle) } {
            Some(t) => box_time(*t),
            None => QTimeHandle::null(),
        }
    }))
    .unwrap_or_else(|_| QTimeHandle::null())
}

#[unsafe(no_mangle)]
pub extern "C" fn qtime_destroy(handle: QTimeHandle) {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if !handle.is_null() {
            let _ = unsafe { Box::from_raw(handle.0 as *mut QTime) };
        }
    }))
    .ok();
}

#[unsafe(no_mangle)]
pub extern "C" fn qtime_is_null(handle: QTimeHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|t| t.is_null() as c_int)
            .unwrap_or(1)
    }))
    .unwrap_or(1)
}

#[unsafe(no_mangle)]
pub extern "C" fn qtime_is_valid(handle: QTimeHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|t| t.is_valid() as c_int)
            .unwrap_or(0)
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qtime_hour(handle: QTimeHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }.map(|t| t.hour()).unwrap_or(-1)
    }))
    .unwrap_or(-1)
}
#[unsafe(no_mangle)]
pub extern "C" fn qtime_minute(handle: QTimeHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }.map(|t| t.minute()).unwrap_or(-1)
    }))
    .unwrap_or(-1)
}
#[unsafe(no_mangle)]
pub extern "C" fn qtime_second(handle: QTimeHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }.map(|t| t.second()).unwrap_or(-1)
    }))
    .unwrap_or(-1)
}
#[unsafe(no_mangle)]
pub extern "C" fn qtime_msec(handle: QTimeHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }.map(|t| t.msec()).unwrap_or(-1)
    }))
    .unwrap_or(-1)
}

#[unsafe(no_mangle)]
pub extern "C" fn qtime_msecs_since_start_of_day(handle: QTimeHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|t| t.msecs_since_start_of_day())
            .unwrap_or(0)
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qtime_secs_since_start_of_day(handle: QTimeHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        unsafe { deref(handle) }
            .map(|t| t.secs_since_start_of_day())
            .unwrap_or(0)
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qtime_add_msecs(handle: QTimeHandle, ms: c_int) -> QTimeHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        match unsafe { deref(handle) } {
            Some(t) => box_time(t.add_msecs(ms as i32)),
            None => QTimeHandle::null(),
        }
    }))
    .unwrap_or_else(|_| QTimeHandle::null())
}

#[unsafe(no_mangle)]
pub extern "C" fn qtime_add_secs(handle: QTimeHandle, s: c_int) -> QTimeHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        match unsafe { deref(handle) } {
            Some(t) => box_time(t.add_secs(s as i32)),
            None => QTimeHandle::null(),
        }
    }))
    .unwrap_or_else(|_| QTimeHandle::null())
}

#[unsafe(no_mangle)]
pub extern "C" fn qtime_msecs_to(handle: QTimeHandle, other: QTimeHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        match (unsafe { deref(handle) }, unsafe { deref(other) }) {
            (Some(a), Some(b)) => a.msecs_to(*b),
            _ => 0,
        }
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qtime_secs_to(handle: QTimeHandle, other: QTimeHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        match (unsafe { deref(handle) }, unsafe { deref(other) }) {
            (Some(a), Some(b)) => a.secs_to(*b),
            _ => 0,
        }
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qtime_equal(a: QTimeHandle, b: QTimeHandle) -> c_int {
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
pub extern "C" fn qtime_compare(a: QTimeHandle, b: QTimeHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        let am = unsafe { deref(a) }
            .map(|t| t.msecs_since_start_of_day())
            .unwrap_or(0);
        let bm = unsafe { deref(b) }
            .map(|t| t.msecs_since_start_of_day())
            .unwrap_or(0);
        let an = unsafe { deref(a) }.map(|t| t.is_null()).unwrap_or(true);
        let bn = unsafe { deref(b) }.map(|t| t.is_null()).unwrap_or(true);
        // Null is -1 in Qt ordering; treat null as distinct from 00:00:00
        let ak = if an { -1 } else { am as i32 };
        let bk = if bn { -1 } else { bm as i32 };
        if ak < bk {
            -1
        } else if ak > bk {
            1
        } else {
            0
        }
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qtime_is_valid_hms(h: c_int, m: c_int, s: c_int, ms: c_int) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        QTime::is_valid_hms(h as i32, m as i32, s as i32, ms as i32) as c_int
    }))
    .unwrap_or(0)
}
