#!/usr/bin/env bash
set -euo pipefail

usage() {
  echo "Usage: $0 <task-name> [base-ref]" >&2
  echo "Creates ../qt5-worktrees/<task-name> on branch agent/<task-name> from dev (or given base)." >&2
}

if [[ $# -lt 1 || $# -gt 2 ]]; then
  usage
  exit 2
fi

task="$1"
base="${2:-dev}"
branch="agent/${task}"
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

echo "== Repository =="
echo "repo: $repo_root"
echo "current branch: $(git branch --show-current)"
echo
echo "== Status =="
git status --short
echo
echo "== Existing worktrees =="
git worktree list
echo
echo "== Base check =="
git rev-parse --verify "$base" >/dev/null
echo "base: $base -> $(git rev-parse --short "$base")"
if git remote get-url origin >/dev/null 2>&1; then
  echo "origin/dev (if fetched): $(git rev-parse --short origin/dev 2>/dev/null || echo 'not available locally')"
  echo "NOTE: ensure local dev/origin/dev divergence is understood before proceeding."
fi

if git show-ref --verify --quiet "refs/heads/$branch"; then
  echo "Error: branch already exists: $branch" >&2
  exit 1
fi

wt_path="../qt5-worktrees/${task}"
if [[ -e "$wt_path" ]]; then
  echo "Error: worktree path already exists: $wt_path" >&2
  exit 1
fi

mkdir -p ../qt5-worktrees
echo
echo "== Creating worktree =="
echo "git worktree add $wt_path -b $branch $base"
git worktree add "$wt_path" -b "$branch" "$base"
echo
echo "Worktree created."
echo "Next: cd $wt_path"
