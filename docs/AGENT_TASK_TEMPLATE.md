# Agent Task Template (copy into future prompts)

Use this block in every future coding-agent task prompt. Keep task-specific requirements below it.

---

## Mandatory workflow (must follow)

- Read and follow [`AGENTS.md`](../AGENTS.md) (authoritative Git/process policy).
- Work in an isolated Git worktree on a dedicated branch (`agent/<task-name>`), based on the latest verified `dev`.
- Do not implement in the main `dev` workspace.
- Do not touch unrelated files, other agents' worktrees/branches, or uncommitted user changes.
- Implement only the assigned task.
- Run relevant tests/checks before completion; never claim skipped tests passed.
- Commit focused changes in the task branch.
- Integrate the completed branch into `dev` using the policy in `AGENTS.md` (serialized integration, `--no-ff` merge by default, verify after merge).
- If remote sync is configured, push updated `dev` and verify success.
- After successful verified integration, remove the temporary worktree and safely delete the task branch (local/remote only when safe and confirmed merged).
- Report: branch/worktree, base commit, tests run, integration result/blocker, resulting `dev` commit SHA, cleanup status.

---
