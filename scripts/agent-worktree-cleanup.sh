#!/usr/bin/env bash
set -euo pipefail

usage() {
  echo "Usage: $0 <task-name> [--delete-remote]" >&2
  echo "Safely removes ../qt5-worktrees/<task-name> and deletes local branch agent/<task-name> after verifying merge into dev." >&2
  echo "Does NOT merge, does NOT force-delete, does NOT clean." >&2
}

if [[ $# -lt 1 || $# -gt 2 ]]; then
  usage
  exit 2
fi

task="$1"
delete_remote="no"
if [[ "${2:-}" == "--delete-remote" ]]; then
  delete_remote="yes"
elif [[ $# -eq 2 ]]; then
  usage; exit 2
fi

branch="agent/${task}"
wt_path="../qt5-worktrees/${task}"
repo_root="$(git rev-parse --show-toplevel 2>/dev/null || true)"

if [[ -z "$repo_root" ]]; then
  echo "Error: not inside a git repository." >&2
  exit 1
fi

if [[ ! "$task" =~ ^[A-Za-z0-9._-]+$ ]]; then
  echo "Error: task name must match [A-Za-z0-9._-]+." >&2
  exit 1
fi

cd "$repo_root"

echo "== Preflight =="
echo "repo: $repo_root"
echo "branch: $branch"
echo "worktree: $wt_path"
git worktree list

if ! git show-ref --verify --quiet "refs/heads/$branch"; then
  echo "Error: local branch not found: $branch" >&2
  exit 1
fi

if ! git rev-parse --verify dev >/dev/null 2>&1; then
  echo "Error: dev branch not found." >&2
  exit 1
fi

echo
echo "== Verifying merge into dev =="
if ! git merge-base --is-ancestor "$branch" dev; then
  echo "Error: $branch is NOT merged into dev. Refusing cleanup." >&2
  exit 1
fi
echo "OK: $branch is reachable from dev."

echo
echo "== Verifying worktree state =="
if [[ -d "$wt_path" ]]; then
  if [[ -n "$(git -C "$wt_path" status --porcelain)" ]]; then
    echo "Error: worktree has uncommitted/untracked changes. Refusing removal." >&2
    git -C "$wt_path" status --short
    exit 1
  fi
  echo "Worktree clean: $wt_path"
else
  echo "Worktree path not present: $wt_path (will skip worktree remove)."
fi

echo
echo "== Removing worktree (safe) =="
if [[ -d "$wt_path" ]]; then
  echo "git worktree remove $wt_path"
  git worktree remove "$wt_path"
else
  echo "Skipped (not present)."
fi

echo
echo "== Deleting local branch (safe) =="
echo "git branch -d $branch"
git branch -d "$branch"

if [[ "$delete_remote" == "yes" ]]; then
  echo
  echo "== Deleting remote branch (only if exists) =="
  if git remote get-url origin >/dev/null 2>&1; then
    if git ls-remote --exit-code --heads origin "$branch" >/dev/null 2>&1; then
      echo "git push origin --delete $branch"
      git push origin --delete "$branch"
    else
      echo "Remote branch not found on origin: $branch (skipped)."
    fi
  else
    echo "No origin remote configured (skipped)."
  fi
fi

echo
echo "Cleanup complete."
