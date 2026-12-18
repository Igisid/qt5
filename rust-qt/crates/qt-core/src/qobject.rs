use std::collections::HashMap;
use std::sync::{Mutex, OnceLock};
#[repr(C)]
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum QFfiStatus {
    QObjectOk = 0,
    QObjectInvalidHandle = 1,
    QObjectInvalidParent = 2,
    QObjectCycleDetected = 3,
    QObjectThreadViolation = 4,
    QObjectAlreadyDestroyed = 5,
    QObjectNullOutputPointer = 6,
}
pub type ObjectId = u64;
#[derive(Debug)]
pub(crate) struct QObjectState {
    pub(crate) object_id: ObjectId,
    pub(crate) cpp_ptr: usize,
    pub(crate) parent_id: Option<ObjectId>,
    pub(crate) children: Vec<ObjectId>,
    pub(crate) thread_id: u64,
    pub(crate) destructing: bool,
}
impl QObjectState {
    pub(crate) fn new(object_id: ObjectId, cpp_ptr: usize, thread_id: u64) -> Self {
        Self {
            object_id,
            cpp_ptr,
            parent_id: None,
            children: Vec::new(),
            thread_id,
            destructing: false,
        }
    }
}
pub(crate) struct RegistryInner {
    objects: HashMap<ObjectId, QObjectState>,
    next_id: ObjectId,
}
impl RegistryInner {
    pub(crate) fn new() -> Self {
        Self {
            objects: HashMap::new(),
            next_id: 1,
        }
    }
    pub(crate) fn insert(&mut self, cpp_ptr: usize, thread_id: u64) -> ObjectId {
        // Remove any existing entry with the same cpp_ptr (e.g., from previous test)
        let existing: Option<ObjectId> = self
            .objects
            .iter()
            .find(|(_, s)| s.cpp_ptr == cpp_ptr)
            .map(|(&id, _)| id);
        if let Some(eid) = existing {
            // Clean up parent-child relationship for the old entry
            if let Some(old_state) = self.objects.get(&eid) {
                if let Some(parent_id) = old_state.parent_id {
                    if let Some(parent_state) = self.objects.get_mut(&parent_id) {
                        parent_state.children.retain(|&cid| cid != eid);
                    }
                }
            }
            self.objects.remove(&eid);
        }
        let id = self.next_id;
        self.next_id += 1;
        self.objects
            .insert(id, QObjectState::new(id, cpp_ptr, thread_id));
        id
    }
    pub(crate) fn find_by_ptr(&self, cpp_ptr: usize) -> Option<ObjectId> {
        self.objects
            .iter()
            .find(|(_, s)| s.cpp_ptr == cpp_ptr)
            .map(|(&id, _)| id)
    }
    pub(crate) fn get(&self, id: ObjectId) -> Option<&QObjectState> {
        self.objects.get(&id)
    }
    pub(crate) fn mark_destructing(&mut self, id: ObjectId) {
        if let Some(s) = self.objects.get_mut(&id) {
            s.destructing = true;
        }
    }
    pub(crate) fn child_count(&self, pid: ObjectId) -> usize {
        self.objects
            .get(&pid)
            .map(|s| s.children.len())
            .unwrap_or(0)
    }
    pub(crate) fn take_first_child(&mut self, pid: ObjectId) -> Option<usize> {
        let state = self.objects.get_mut(&pid)?;
        let cid = state.children.pop()?;
        let ptr = self.objects.get(&cid).map(|s| s.cpp_ptr).unwrap_or(0);
        Some(ptr)
    }
    pub(crate) fn unregister_child(&mut self, cid: ObjectId) -> Option<ObjectId> {
        if let Some(cs) = self.objects.get(&cid) {
            if let Some(pid) = cs.parent_id {
                if let Some(ps) = self.objects.get_mut(&pid) {
                    ps.children.retain(|&c| c != cid);
                }
            }
        }
        self.objects.remove(&cid).and_then(|s| s.parent_id)
    }
    pub(crate) fn set_parent(
        &mut self,
        cid: ObjectId,
        np: Option<ObjectId>,
    ) -> Result<(), QFfiStatus> {
        let cp = self
            .objects
            .get(&cid)
            .ok_or(QFfiStatus::QObjectInvalidHandle)?
            .cpp_ptr;
        if cp == 0 {
            return Err(QFfiStatus::QObjectInvalidHandle);
        }
        if np == Some(cid) {
            return Err(QFfiStatus::QObjectCycleDetected);
        }
        if let Some(pid) = np {
            if self.objects.get(&pid).is_none() {
                return Err(QFfiStatus::QObjectInvalidParent);
            }
            if self.is_true_ancestor(pid, cid) {
                return Err(QFfiStatus::QObjectCycleDetected);
            }
            // Also check if the new parent is a descendant of the child.
            // This catches the case where the child is at the root (no parent)
            // but the new parent is already its descendant.
            if self.is_descendant_of(pid, cid) {
                return Err(QFfiStatus::QObjectCycleDetected);
            }
        }
        let op = self.objects.get(&cid).unwrap().parent_id;
        if let Some(old_pid) = op {
            if let Some(ops) = self.objects.get_mut(&old_pid) {
                ops.children.retain(|&c| c != cid);
            }
        }
        self.objects.get_mut(&cid).unwrap().parent_id = np;
        if let Some(pid) = np {
            if let Some(ps) = self.objects.get_mut(&pid) {
                ps.children.push(cid);
            }
        }
        Ok(())
    }
    /// Check whether `c` is a true ancestor of `n` (deeper than direct parent).
    fn is_true_ancestor(&self, c: ObjectId, n: ObjectId) -> bool {
        let direct_parent = match self.objects.get(&n) {
            Some(s) => s.parent_id,
            None => return false,
        };
        let mut cur = match direct_parent {
            None => return false,
            Some(pid) => self.objects.get(&pid).and_then(|s| s.parent_id),
        };
        while let Some(pid) = cur {
            if pid == c {
                return true;
            }
            cur = self.objects.get(&pid).and_then(|s| s.parent_id);
        }
        false
    }

    /// Check whether `n` is an ancestor of `c`.
    /// Used to detect cycles when setting n as parent of c (where c has no parent).
    fn is_descendant_of(&self, n: ObjectId, c: ObjectId) -> bool {
        // Walk up from n's parent to see if we reach c
        let mut cur = match self.objects.get(&n) {
            Some(s) => s.parent_id,
            None => return false,
        };
        while let Some(pid) = cur {
            if pid == c {
                return true;
            }
            cur = self.objects.get(&pid).and_then(|s| s.parent_id);
        }
        false
    }
    pub(crate) fn child_ptr(&self, cid: ObjectId) -> usize {
        self.objects.get(&cid).map(|s| s.cpp_ptr).unwrap_or(0)
    }
    /// Get the parent pointer of a child by id.
    pub(crate) fn get_child_parent(&self, cid: ObjectId) -> usize {
        self.objects
            .get(&cid)
            .and_then(|s| s.parent_id)
            .map(|pid| self.child_ptr(pid))
            .unwrap_or(0)
    }
    pub(crate) fn is_valid(&self, id: ObjectId) -> bool {
        self.objects.contains_key(&id)
    }
}
pub static REGISTRY: OnceLock<Mutex<RegistryInner>> = OnceLock::new();
