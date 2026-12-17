# AGENTS.md — Mandatory Workflow for AI Coding Agents

This file is the authoritative repository-wide instruction source for all AI coding agents (OpenCode, Claude Code, Codex, and others) working in this repository.

The project is a Rust reimplementation of Qt 6 with a compatible C++ API.

## Scope and precedence

- Follow this file for every task in this repository.
- Preserve existing project-specific instructions in subdirectories; when they apply to a narrower scope, follow both.
- Do not invent or follow undocumented workflow shortcuts.
- Do not implement product features directly in `dev`.

## Main branches / integration

- Main development/integration branch: `dev`
- The main `dev` workspace is the authoritative integration environment.
- Every completed task must be integrated into `dev` (see Completion and Integration).

## A. Branching policy (mandatory)

- Every new implementation task must use a dedicated Git worktree.
- Every task must use its own dedicated branch.
- Branch naming convention:
  - `agent/<task-name>`
- Worktree location (preferred):
  - `../qt5-worktrees/<task-name>` (outside the main repository directory)
- Never implement features directly in `dev`.
- Never share one worktree between independent agents.
- Parallel agents must use different branches and different worktrees.

## B. Starting a new task

Before creating a worktree:

1. Inspect `git status`.
2. Inspect the latest `dev` commit.
3. Inspect `git worktree list`.
4. Inspect existing task branches.
5. Verify the intended base revision.

Base rules:

- Use the latest verified `dev` revision as the task base.
- When an `origin` remote exists, inspect `origin/dev` and determine whether local `dev` is synchronized.
- If local `dev` and `origin/dev` have diverged, do not arbitrarily choose a base; report and reconcile first.
- Do not include uncommitted changes from another agent.
- The development baseline must be committed.
- Never silently copy untracked files into another worktree.
- If required implementation exists only as uncommitted/untracked files, report this as a baseline preparation requirement before starting implementation.

Example:

```bash
git worktree add \
  ../qt5-worktrees/<task-name> \
  -b agent/<task-name> \
  dev
```

All subsequent implementation, test, and commit operations for that task must be performed inside the new worktree.

## C. Implementation rules

- Do not modify files outside the assigned worktree.
- Do not modify another agent's branch.
- Do not commit unrelated changes.
- Do not overwrite another agent's implementation.
- Inspect existing code before changing shared interfaces.
- Keep commits focused and descriptive.
- Run relevant tests before declaring completion.
- Document all unsupported functionality and known limitations.
- Never claim tests passed if they were skipped or not executed.

## D. Completion and integration into `dev` (required)

Merging completed work into `dev` is a required part of every task.

Before integration:

1. Ensure the task branch has no uncommitted changes.
2. Ensure the task is committed.
3. Run all relevant Rust tests.
4. Run relevant C++ tests.
5. Run formatting and static checks required by the touched code.
6. Verify the branch is based on the latest `dev`.
7. Fetch latest `origin/dev` where available.
8. Integrate newer `dev` changes into the task branch if necessary.
9. Resolve conflicts without losing changes.
10. Repeat relevant tests after conflict resolution/rebase/merge.

Then integrate the completed branch into `dev`.

Preferred merge strategy:

```bash
git merge --no-ff agent/<task-name>
```

Use an existing repository merge convention only if it is explicitly established and documented.

Never:

- Force-push `dev`.
- Reset `dev`.
- Clean the main workspace.
- Drop unrelated commits.
- Overwrite uncommitted user changes.

The main `dev` worktree must be clean before integration.

- If it is not clean, do not modify or commit its contents.
- Stop integration and report the blocker.

## E. Parallel agent integration (serialized)

Multiple agents may finish around the same time. They must not race to modify `dev`.

Rules:

1. Each implementation agent prepares a committed, tested branch.
2. Only one integration operation modifies `dev` at a time.
3. If another integration is in progress, wait for the integration coordinator or leave the branch ready for integration.
4. Before each merge, fetch and inspect the latest `dev`.
5. Update the task branch against the latest `dev`.
6. Re-run affected tests.
7. Merge one task at a time.

An agent must never assume `dev` is unchanged because its own branch passed tests earlier.

## F. Push policy

When `origin` is configured and remote synchronization is used:

- Push the successfully integrated `dev` branch.
- Never force-push.
- Verify the remote update succeeded.

If pushing fails because `origin/dev` advanced:

- Fetch the new state.
- Reconcile changes.
- Re-run necessary tests.
- Retry integration/push safely.

Do not delete the task branch before a successful required remote integration.

## G. Cleanup after successful integration

Only after merge is verified:

1. Verify the task commit is reachable from `dev`.
2. Verify required tests pass after merge.
3. Push `dev` if remote synchronization is configured.
4. Remove the task worktree.
5. Delete the local task branch using safe deletion.
6. Delete the remote task branch if it was published and is confirmed merged.

Example:

```bash
git worktree remove ../qt5-worktrees/<task-name>
git branch -d agent/<task-name>
git push origin --delete agent/<task-name>
```

Do not use:

- `git branch -D`
- `git worktree remove --force`
- `git push --force`
- `git reset --hard`
- `git clean -fd`

If cleanup is blocked by uncommitted files, untracked files, or an active process, do not force it. Report what remains.

## H. Failure handling

If implementation tests fail:

- Do not merge.
- Preserve the task branch.
- Preserve the worktree.
- Report exact failures.

If merge conflicts cannot be resolved safely:

- Do not force the merge.
- Preserve the task branch.
- Report conflicting files and required decisions.

If the `dev` workspace has uncommitted user changes:

- Do not touch them.
- Do not stash them automatically.
- Do not commit them.
- Stop integration and report the blocker.

If remote push fails:

- Do not delete the task branch.
- Preserve all commits.

A task branch may be deleted only after successful integration and verification.

## Required report at task completion

When reporting completion, include:

- branch and worktree used
- base revision
- commits created
- tests/checks run (and exact skipped/not-run items)
- integration result into `dev` (or blocker)
- resulting `dev` commit SHA (if integrated)
- cleanup status
