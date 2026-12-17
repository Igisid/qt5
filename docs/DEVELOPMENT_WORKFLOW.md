# Development Workflow for AI Coding Agents

This document describes the mandatory lifecycle for agent-driven changes in this repository.
The authoritative policy is [`AGENTS.md`](../AGENTS.md). This document provides operational detail.

## 1. Principles

- `dev` is the only integration branch for completed agent work.
- The main `dev` workspace is the authoritative integration environment.
- Every task is isolated: one task = one branch = one worktree.
- No direct implementation in `dev`.
- No destructive Git operations.

## 2. Workflow diagram

```mermaid
flowchart TD
    A[Inspect dev, status, worktrees, remotes] --> B{dev workspace clean and base verified?}
    B -- No --> C[Stop and report blocker / reconcile baseline]
    B -- Yes --> D[Create worktree + branch agent/<task-name> from dev]
    D --> E[Implement only assigned task in worktree]
    E --> F[Run relevant tests/checks]
    F --> G{Tests pass?}
    G -- No --> H[Preserve worktree/branch, report failures]
    G -- Yes --> I[Commit focused changes]
    I --> J[Fetch/inspect origin/dev if configured]
    J --> K[Update task branch against latest dev]
    K --> L[Re-run affected tests]
    L --> M{dev clean and integration slot free?}
    M -- No --> N[Wait/report; do not race on dev]
    M -- Yes --> O[Merge --no-ff into dev]
    O --> P[Verify tests on dev]
    P --> Q{Push required?}
    Q -- Yes --> R[Push dev and verify]
    Q -- No --> S[Skip push]
    R --> T[Remove worktree and safely delete branch]
    S --> T
    T --> U[Report dev SHA and cleanup status]
```

## 3. Start a task

Run in the main repository (read-only inspection):

```bash
git status
git log --oneline -5 dev
git worktree list
git branch --list 'agent/*'
git remote -v
git fetch origin   # if origin is configured
git log --oneline --max-count=1 dev
git log --oneline --max-count=1 origin/dev  # if configured
```

Checks:

- Confirm the base revision.
- Confirm local `dev` and `origin/dev` are not unexpectedly diverged.
- Confirm no other agent is using the same task name/worktree.
- Do not copy untracked/uncommitted work from another workspace.

Create the worktree:

```bash
mkdir -p ../qt5-worktrees
git worktree add \
  ../qt5-worktrees/<task-name> \
  -b agent/<task-name> \
  dev
cd ../qt5-worktrees/<task-name>
```

## 4. Implement

- Work only inside the assigned worktree.
- Keep scope limited to the assigned task.
- Inspect existing code before changing shared interfaces.
- Do not modify other agents' branches/worktrees.
- Do not commit unrelated files.

Suggested checks during work:

```bash
git status
git diff
```

## 5. Test before commit

Run checks relevant to the change. Examples (adjust to actual touched components):

```bash
cargo fmt --check
cargo check --workspace
cargo test --workspace
cargo build --release
```

For C++/integration changes, also run relevant CMake/CTest or project test scripts.

Rules:

- Never claim a test passed if it was not run.
- Report skipped checks explicitly.
- If tests fail, do not merge; preserve branch/worktree and report failures.

## 6. Commit

```bash
git status
git add <task-related-files>
git commit -m "<focused message>"
```

Commit rules:

- Focused, descriptive messages.
- No unrelated changes.
- No generated junk (`target/`, local temp files) unless intentionally required.

## 7. Update against latest `dev`

Before integration, make sure the task branch includes latest `dev`:

```bash
git fetch origin            # if configured
git checkout agent/<task-name>
git merge dev               # or rebase only if explicitly allowed by project convention
```

If conflicts occur:

- Resolve carefully without losing either side's required changes.
- Re-run affected tests after resolution.
- If conflict cannot be resolved safely, stop and report.

## 8. Integrate into `dev` (serialized)

Only one agent/integration operation may modify `dev` at a time.

In the main `dev` workspace:

```bash
git status                  # must be clean
git checkout dev
git fetch origin            # if configured
git merge --no-ff agent/<task-name>
```

If `git status` is not clean:

- Do not stash/commit/reset/clean user changes.
- Stop and report blocker.

After merge:

```bash
# run relevant post-merge verification
cargo test --workspace      # example; use relevant checks
```

## 9. Push (when remote is configured)

```bash
git push origin dev
```

If push fails because remote advanced:

```bash
git fetch origin
# reconcile (merge/rebase according to established safe practice)
# re-run necessary tests
git push origin dev
```

Never force-push.

## 10. Cleanup

Only after successful merge + verification (+ push when required):

```bash
git worktree remove ../qt5-worktrees/<task-name>
git branch -d agent/<task-name>
git push origin --delete agent/<task-name>   # only if remote task branch was published
```

Safety rules:

- Do not use `git branch -D`.
- Do not use `git worktree remove --force`.
- Do not delete branch before merge is verified.
- If cleanup is blocked, report what remains.

## 11. Failure recovery

### Tests fail
- Do not merge.
- Keep branch/worktree.
- Report exact failing command and error.

### Merge conflict
- Do not force merge.
- Preserve both sides' intent.
- Report conflicting files and decision needed if unsafe.

### Dirty `dev` workspace
- Do not touch user changes.
- Stop integration.
- Report blocker.

### Push fails
- Do not delete task branch.
- Preserve commits.
- Fetch/reconcile/retest.

## 12. Common commands

```bash
# Inspect
git status
git worktree list
git branch -avv
git log --oneline --graph --decorate -10

# Create task worktree
git worktree add ../qt5-worktrees/my-task -b agent/my-task dev

# Verify
cargo fmt --check
cargo check --workspace
cargo test --workspace

# Integrate
git checkout dev
git merge --no-ff agent/my-task

# Cleanup
git worktree remove ../qt5-worktrees/my-task
git branch -d agent/my-task
```
