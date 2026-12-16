//! QTime — Rust implementation (Qt-compatible semantics).
//!
//! Internal representation matches Qt 6: milliseconds since start of day (0..=86_399_999),
//! or -1 for null/invalid.

pub const MSECS_PER_DAY: i32 = 86_400_000;
pub const SECS_PER_DAY: i32 = 86_400;

#[derive(Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct QTime {
    mds: i32, // milliseconds since start of day, or -1 for null
}

impl Default for QTime {
    fn default() -> Self {
        Self::null()
    }
}

impl QTime {
    #[inline]
    pub const fn null() -> Self {
        Self { mds: -1 }
    }

    #[inline]
    pub const fn from_msecs_since_start_of_day(msecs: i32) -> Self {
        if msecs >= 0 && msecs < MSECS_PER_DAY {
            Self { mds: msecs }
        } else {
            Self { mds: -1 }
        }
    }

    pub fn new(h: i32, m: i32, s: i32, ms: i32) -> Self {
        if !Self::is_valid_hms(h, m, s, ms) {
            return Self::null();
        }
        Self {
            mds: ((h * 3600 + m * 60 + s) * 1000) + ms,
        }
    }

    #[inline]
    pub const fn is_null(self) -> bool {
        self.mds == -1
    }

    #[inline]
    pub const fn is_valid(self) -> bool {
        self.mds >= 0 && self.mds < MSECS_PER_DAY
    }

    pub fn is_valid_hms(h: i32, m: i32, s: i32, ms: i32) -> bool {
        // Qt accepts hour 24 only as 24:00:00.000? Let's be conservative: 0-23.
        // Actually Qt::isValid(h,m,s,ms) returns true for 0<=h<=23,0<=m<=59,0<=s<=59,0<=ms<=999.
        (0..=23).contains(&h)
            && (0..=59).contains(&m)
            && (0..=59).contains(&s)
            && (0..=999).contains(&ms)
    }

    pub fn hour(self) -> i32 {
        if !self.is_valid() {
            return -1;
        }
        self.mds / 3_600_000
    }

    pub fn minute(self) -> i32 {
        if !self.is_valid() {
            return -1;
        }
        (self.mds % 3_600_000) / 60_000
    }

    pub fn second(self) -> i32 {
        if !self.is_valid() {
            return -1;
        }
        (self.mds % 60_000) / 1000
    }

    pub fn msec(self) -> i32 {
        if !self.is_valid() {
            return -1;
        }
        self.mds % 1000
    }

    #[inline]
    pub const fn msecs_since_start_of_day(self) -> i32 {
        if self.mds == -1 {
            0
        } else {
            self.mds
        }
    }

    #[inline]
    pub const fn secs_since_start_of_day(self) -> i32 {
        if self.mds == -1 {
            0
        } else {
            self.mds / 1000
        }
    }

    pub fn add_msecs(self, ms: i32) -> Self {
        if !self.is_valid() {
            return Self::null();
        }
        // Wrap around midnight, preserving sign properly.
        let r = ((self.mds as i64) + (ms as i64)).rem_euclid(MSECS_PER_DAY as i64) as i32;
        Self { mds: r }
    }

    pub fn add_secs(self, secs: i32) -> Self {
        if !self.is_valid() {
            return Self::null();
        }
        self.add_msecs(secs.saturating_mul(1000))
    }

    pub fn msecs_to(self, t: Self) -> i32 {
        if !self.is_valid() || !t.is_valid() {
            return 0;
        }
        t.mds - self.mds
    }

    pub fn secs_to(self, t: Self) -> i32 {
        if !self.is_valid() || !t.is_valid() {
            return 0;
        }
        (t.mds / 1000) - (self.mds / 1000)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn basic() {
        let t = QTime::new(12, 34, 56, 789);
        assert!(t.is_valid());
        assert_eq!(t.hour(), 12);
        assert_eq!(t.minute(), 34);
        assert_eq!(t.second(), 56);
        assert_eq!(t.msec(), 789);
        assert_eq!(QTime::null().is_null(), true);
        assert_eq!(QTime::null().msecs_since_start_of_day(), 0);
    }

    #[test]
    fn invalid() {
        assert!(!QTime::new(24, 0, 0, 0).is_valid());
        assert!(!QTime::new(-1, 0, 0, 0).is_valid());
        assert!(!QTime::new(0, 60, 0, 0).is_valid());
        assert!(!QTime::new(0, 0, 60, 0).is_valid());
        assert!(!QTime::new(0, 0, 0, 1000).is_valid());
    }

    #[test]
    fn add_wrap() {
        let t = QTime::new(23, 59, 59, 900);
        let t2 = t.add_msecs(200);
        assert_eq!(t2.hour(), 0);
        assert_eq!(t2.minute(), 0);
        assert_eq!(t2.second(), 0);
        assert_eq!(t2.msec(), 100);
        let t3 = QTime::new(0, 0, 0, 100).add_msecs(-200);
        assert_eq!(t3.hour(), 23);
        assert_eq!(t3.minute(), 59);
        assert_eq!(t3.second(), 59);
        assert_eq!(t3.msec(), 900);
    }

    #[test]
    fn msecs_to() {
        let a = QTime::new(10, 0, 0, 0);
        let b = QTime::new(11, 0, 0, 0);
        assert_eq!(a.msecs_to(b), 3_600_000);
        assert_eq!(b.msecs_to(a), -3_600_000);
        assert_eq!(a.secs_to(b), 3600);
    }
}
