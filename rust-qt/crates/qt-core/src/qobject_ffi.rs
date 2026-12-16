use crate::qobject;
use crate::qobject::{ObjectId, QFfiStatus, RegistryInner};
use std::os::raw::c_int;
use std::panic::AssertUnwindSafe;

fn get_reg_r() -> std::sync::MutexGuard<'static, RegistryInner> {
    let m = qobject::REGISTRY.get_or_init(|| std::sync::Mutex::new(RegistryInner::new()));
    m.lock().unwrap_or_else(|e| e.into_inner())
}
fn get_reg_w() -> std::sync::MutexGuard<'static, RegistryInner> {
    let m = qobject::REGISTRY.get_or_init(|| std::sync::Mutex::new(RegistryInner::new()));
    m.lock().unwrap_or_else(|e| e.into_inner())
}
#[unsafe(no_mangle)]
extern "C" fn qobject_new(parent_ptr: usize) -> usize {
    std::panic::catch_unwind(AssertUnwindSafe(|| {
        let tid = std::thread::current().id().as_u64().into();
        let cpp_ptr = unsafe { qobject_cpp_new(parent_ptr) };
        if cpp_ptr == 0 {
            return 0;
        }
        let cid = get_reg_w().insert(cpp_ptr, tid);
        if parent_ptr != 0 {
            if let Some(pid) = get_reg_r().find_by_ptr(parent_ptr) {
                let _ = get_reg_w().set_parent(cid, Some(pid));
            }
        }
        cpp_ptr
    }))
    .unwrap_or(0)
}
extern "C" {
    fn qobject_cpp_new(parent: usize) -> usize;
}
#[unsafe(no_mangle)]
extern "C" fn qobject_begin_destroy(op: usize) -> c_int {
    std::panic::catch_unwind(AssertUnwindSafe(|| match get_reg_r().find_by_ptr(op) {
        Some(id) => {
            get_reg_w().mark_destructing(id);
            get_reg_r().child_count(id) as c_int
        }
        None => 0,
    }))
    .unwrap_or(0)
}
#[unsafe(no_mangle)]
extern "C" fn qobject_take_next_child(op: usize) -> usize {
    std::panic::catch_unwind(AssertUnwindSafe(|| match get_reg_r().find_by_ptr(op) {
        Some(pid) => get_reg_w().take_first_child(pid).unwrap_or(0),
        None => 0,
    }))
    .unwrap_or(0)
}
#[unsafe(no_mangle)]
extern "C" fn qobject_unregister_child(cp: usize) {
    let _ = std::panic::catch_unwind(AssertUnwindSafe(|| {
        if let Some(oid) = get_reg_r().find_by_ptr(cp) {
            get_reg_w().unregister_child(oid);
        }
    }));
}
#[unsafe(no_mangle)]
extern "C" fn qobject_set_parent(op: usize, pp: usize) -> c_int {
    std::panic::catch_unwind(AssertUnwindSafe(|| {
        let oid = match get_reg_r().find_by_ptr(op) {
            Some(id) => id,
            None => return QFfiStatus::QObjectInvalidHandle as c_int,
        };
        let np = if pp == 0 {
            None
        } else {
            get_reg_r().find_by_ptr(pp)
        };
        match get_reg_w().set_parent(oid, np) {
            Ok(()) => 0,
            Err(e) => e as c_int,
        }
    }))
    .unwrap_or(QFfiStatus::QObjectThreadViolation as c_int)
}
#[unsafe(no_mangle)]
extern "C" fn qobject_get_parent(op: usize) -> usize {
    std::panic::catch_unwind(AssertUnwindSafe(|| match get_reg_r().find_by_ptr(op) {
        Some(id) => get_reg_r()
            .get(id)
            .and_then(|s| s.parent_id)
            .map(|pid| get_reg_r().child_ptr(pid))
            .unwrap_or(0),
        None => 0,
    }))
    .unwrap_or(0)
}
#[unsafe(no_mangle)]
extern "C" fn qobject_is_valid(op: usize) -> c_int {
    std::panic::catch_unwind(AssertUnwindSafe(|| match get_reg_r().find_by_ptr(op) {
        Some(id) => get_reg_r().is_valid(id) as c_int,
        None => 0,
    }))
    .unwrap_or(0)
}
#[unsafe(no_mangle)]
extern "C" fn qobject_child_count(op: usize) -> c_int {
    std::panic::catch_unwind(AssertUnwindSafe(|| match get_reg_r().find_by_ptr(op) {
        Some(id) => get_reg_r().child_count(id) as c_int,
        None => 0,
    }))
    .unwrap_or(0)
}
