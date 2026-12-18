use crate::qobject::QFfiStatus;
use std::os::raw::c_int;
use std::panic::AssertUnwindSafe;

// ---------------------------------------------------------------------------
// Global mutex-backed registry, initialized via OnceLock
// ---------------------------------------------------------------------------

fn get_registry<'a>() -> &'a std::sync::Mutex<crate::qobject::RegistryInner> {
    static REG: std::sync::OnceLock<std::sync::Mutex<crate::qobject::RegistryInner>> =
        std::sync::OnceLock::new();
    REG.get_or_init(|| std::sync::Mutex::new(crate::qobject::RegistryInner::new()))
}

// ---------------------------------------------------------------------------
// 1. Registration (called from C++ constructor)
// ---------------------------------------------------------------------------

#[unsafe(no_mangle)]
extern "C" fn qobject_register(obj: usize, parent: usize) {
    let reg = get_registry();
    let _ = std::panic::catch_unwind(AssertUnwindSafe(|| {
        let tid = std::thread::current().id().as_u64().into();
        let mut g = reg.lock().unwrap_or_else(|e| e.into_inner());
        let cid = g.insert(obj, tid);
        if parent != 0 {
            if let Some(pid) = g.find_by_ptr(parent) {
                let _ = g.set_parent(cid, Some(pid));
            }
        }
    }));
}

// ---------------------------------------------------------------------------
// 2. Destruction — returns the initial child count
// ---------------------------------------------------------------------------

#[unsafe(no_mangle)]
extern "C" fn qobject_begin_destroy(op: usize) -> c_int {
    let reg = get_registry();
    std::panic::catch_unwind(AssertUnwindSafe(|| {
        let mut g = reg.lock().unwrap_or_else(|e| e.into_inner());
        if let Some(id) = g.find_by_ptr(op) {
            g.mark_destructing(id);
            let count = g.child_count(id);
            count as c_int
        } else {
            0
        }
    }))
    .unwrap_or(0)
}

// ---------------------------------------------------------------------------
// 3. Child iteration during parent destruction
// ---------------------------------------------------------------------------

#[unsafe(no_mangle)]
extern "C" fn qobject_take_next_child(op: usize) -> usize {
    let reg = get_registry();
    std::panic::catch_unwind(AssertUnwindSafe(|| {
        let mut g = reg.lock().unwrap_or_else(|e| e.into_inner());
        if let Some(pid) = g.find_by_ptr(op) {
            g.take_first_child(pid).unwrap_or(0)
        } else {
            0
        }
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
extern "C" fn qobject_unregister_child(cp: usize) {
    let reg = get_registry();
    let _ = std::panic::catch_unwind(AssertUnwindSafe(|| {
        let mut g = reg.lock().unwrap_or_else(|e| e.into_inner());
        if let Some(oid) = g.find_by_ptr(cp) {
            g.unregister_child(oid);
        }
    }));
}

// ---------------------------------------------------------------------------
// 4. Runtime parent / child operations
// ---------------------------------------------------------------------------

#[unsafe(no_mangle)]
extern "C" fn qobject_set_parent(op: usize, pp: usize) -> c_int {
    let reg = get_registry();
    std::panic::catch_unwind(AssertUnwindSafe(|| {
        let mut g = reg.lock().unwrap_or_else(|e| e.into_inner());
        let oid = match g.find_by_ptr(op) {
            Some(id) => id,
            None => return QFfiStatus::QObjectInvalidHandle as c_int,
        };
        let np = if pp == 0 { None } else { g.find_by_ptr(pp) };
        match g.set_parent(oid, np) {
            Ok(()) => 0,
            Err(e) => e as c_int,
        }
    }))
    .unwrap_or(QFfiStatus::QObjectThreadViolation as c_int)
}

#[unsafe(no_mangle)]
extern "C" fn qobject_get_parent(op: usize) -> usize {
    let reg = get_registry();
    std::panic::catch_unwind(AssertUnwindSafe(|| {
        let g = reg.lock().unwrap_or_else(|e| e.into_inner());
        match g.find_by_ptr(op) {
            Some(id) => g.get_child_parent(id),
            None => 0,
        }
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
extern "C" fn qobject_is_valid(op: usize) -> c_int {
    let reg = get_registry();
    std::panic::catch_unwind(AssertUnwindSafe(|| {
        let g = reg.lock().unwrap_or_else(|e| e.into_inner());
        match g.find_by_ptr(op) {
            Some(id) => g.is_valid(id) as c_int,
            None => 0,
        }
    }))
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
extern "C" fn qobject_child_count(op: usize) -> c_int {
    let reg = get_registry();
    std::panic::catch_unwind(AssertUnwindSafe(|| {
        let g = reg.lock().unwrap_or_else(|e| e.into_inner());
        match g.find_by_ptr(op) {
            Some(id) => g.child_count(id) as c_int,
            None => 0,
        }
    }))
    .unwrap_or(0)
}
