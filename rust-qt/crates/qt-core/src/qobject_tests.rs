//! Unit tests for QObjectRegistry.

use std::os::raw::c_void;

use super::qobject::RegistryInner;
use super::qobject_ffi;

/// Helper: create a fake C++ pointer for testing.
fn fake_ptr(id: u64) -> usize {
    (id * 0x1000) as usize
}

#[test]
fn test_insert_and_find() {
    let mut reg = RegistryInner::new();
    let p1 = fake_ptr(1);
    let id1 = reg.insert(p1, 42);
    assert_eq!(id1, 1);
    assert!(reg.is_valid(id1));
    assert!(reg.find_by_ptr(p1).is_some());

    let p2 = fake_ptr(2);
    let id2 = reg.insert(p2, 43);
    assert_eq!(id2, 2);
    assert!(reg.find_by_ptr(fake_ptr(999)).is_none());
}

#[test]
fn test_set_parent() {
    let mut reg = RegistryInner::new();
    let parent = reg.insert(fake_ptr(10), 1);
    let child = reg.insert(fake_ptr(20), 2);

    assert_eq!(reg.get(child).unwrap().parent_id, None);
    assert_eq!(reg.child_count(parent), 0);

    reg.set_parent(child, Some(parent)).unwrap();

    assert_eq!(reg.get(child).unwrap().parent_id, Some(parent));
    assert_eq!(reg.get(parent).unwrap().children, vec![child]);
}

#[test]
fn test_set_parent_self_rejected() {
    let mut reg = RegistryInner::new();
    let id = reg.insert(fake_ptr(10), 1);

    let result = reg.set_parent(id, Some(id));
    assert_eq!(
        result,
        Err(super::qobject::QFfiStatus::QObjectCycleDetected)
    );
}

#[test]
fn test_set_parent_invalid_parent() {
    let mut reg = RegistryInner::new();
    let child = reg.insert(fake_ptr(10), 1);

    let result = reg.set_parent(child, Some(9999));
    assert_eq!(
        result,
        Err(super::qobject::QFfiStatus::QObjectInvalidParent)
    );
}

#[test]
fn test_cycle_detection() {
    let mut reg = RegistryInner::new();
    let a = reg.insert(fake_ptr(1), 1);
    let b = reg.insert(fake_ptr(2), 1);
    let c = reg.insert(fake_ptr(3), 1);

    reg.set_parent(b, Some(a)).unwrap();
    reg.set_parent(c, Some(b)).unwrap();

    // A is an ancestor of C, so cycle.
    let result = reg.set_parent(c, Some(a));
    assert_eq!(
        result,
        Err(super::qobject::QFfiStatus::QObjectCycleDetected)
    );
}

#[test]
fn test_reparenting() {
    let mut reg = RegistryInner::new();
    let a = reg.insert(fake_ptr(1), 1);
    let b = reg.insert(fake_ptr(2), 1);
    let child = reg.insert(fake_ptr(3), 1);

    reg.set_parent(child, Some(a)).unwrap();
    assert_eq!(reg.get(child).unwrap().parent_id, Some(a));

    reg.set_parent(child, Some(b)).unwrap();
    assert_eq!(reg.get(child).unwrap().parent_id, Some(b));
    assert_eq!(reg.get(a).unwrap().children.len(), 0);
    assert_eq!(reg.get(b).unwrap().children, vec![child]);
}

#[test]
fn test_unregister_child() {
    let mut reg = RegistryInner::new();
    let parent = reg.insert(fake_ptr(1), 1);
    let child = reg.insert(fake_ptr(2), 1);

    reg.set_parent(child, Some(parent)).unwrap();

    let removed_parent = reg.unregister_child(child);
    assert_eq!(removed_parent, Some(parent));
    assert!(!reg.is_valid(child));
    assert_eq!(reg.get(parent).unwrap().children.len(), 0);
}

#[test]
fn test_take_first_child_lifo() {
    let mut reg = RegistryInner::new();
    let parent = reg.insert(fake_ptr(1), 1);
    let c1 = reg.insert(fake_ptr(2), 1);
    let c2 = reg.insert(fake_ptr(3), 1);
    let c3 = reg.insert(fake_ptr(4), 1);

    reg.set_parent(c1, Some(parent)).unwrap();
    reg.set_parent(c2, Some(parent)).unwrap();
    reg.set_parent(c3, Some(parent)).unwrap();

    assert_eq!(reg.child_count(parent), 3);

    let ptr = reg.take_first_child(parent).unwrap();
    assert_eq!(ptr, fake_ptr(4)); // c3, LIFO
    assert_eq!(reg.child_count(parent), 2);

    let ptr = reg.take_first_child(parent).unwrap();
    assert_eq!(ptr, fake_ptr(3)); // c2
    assert_eq!(reg.child_count(parent), 1);
}

#[test]
fn test_mark_destructing_preserves_access() {
    let mut reg = RegistryInner::new();
    let parent = reg.insert(fake_ptr(1), 1);
    let child = reg.insert(fake_ptr(2), 1);

    reg.set_parent(child, Some(parent)).unwrap();
    reg.mark_destructing(parent);

    assert_eq!(reg.child_count(parent), 1);
    let _ = reg.take_first_child(parent);
    assert!(reg.take_first_child(parent).is_none());
}

#[test]
fn test_multi_level_tree() {
    let mut reg = RegistryInner::new();
    let a = reg.insert(fake_ptr(1), 1);
    let b = reg.insert(fake_ptr(2), 1);
    let c = reg.insert(fake_ptr(3), 1);
    let d = reg.insert(fake_ptr(4), 1);

    reg.set_parent(b, Some(a)).unwrap();
    reg.set_parent(c, Some(b)).unwrap();
    reg.set_parent(d, Some(c)).unwrap();

    assert_eq!(reg.get(a).unwrap().children, vec![b]);
    assert_eq!(reg.get(b).unwrap().children, vec![c]);
    assert_eq!(reg.get(c).unwrap().children, vec![d]);
}
