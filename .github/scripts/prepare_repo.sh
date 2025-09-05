#!/bin/bash
# prepare_repo.sh - Repo init/sync plus optional PR/commit checkout
# Usage:
#   bash prepare_repo.sh --manifest-url <url> --manifest-branch <branch> --cache-dir <dir> [--commit-sha <sha>] [--pr-number <n>]

set -euo pipefail

MANIFEST_URL=""
MANIFEST_BRANCH=""
CACHE_DIR=""
COMMIT_SHA=""
PR_NUMBER=""

usage() {
  cat <<'EOF'
Usage:
  prepare_repo.sh \
    --manifest-url <url> \
    --manifest-branch <branch> \
    --cache-dir <dir> \
    [--commit-sha <sha>] \
    [--pr-number <n>]
EOF
}

# Parse args
while [ $# -gt 0 ]; do
  case "$1" in
    --manifest-url)    MANIFEST_URL="$2"; shift 2;;
    --manifest-branch) MANIFEST_BRANCH="$2"; shift 2;;
    --cache-dir)       CACHE_DIR="$2"; shift 2;;
    --commit-sha)      COMMIT_SHA="${2:-}"; shift 2;;
    --pr-number)       PR_NUMBER="${2:-}"; shift 2;;
    -h|--help)         usage; exit 0;;
    *) echo "Unknown arg: $1"; usage; exit 1;;
  esac
done

# Validate required
[ -n "$MANIFEST_URL" ]    || { echo "ERROR: --manifest-url is required"; exit 1; }
[ -n "$MANIFEST_BRANCH" ] || { echo "ERROR: --manifest-branch is required"; exit 1; }
[ -n "$CACHE_DIR" ]       || { echo "ERROR: --cache-dir is required"; exit 1; }

echo "==> MANIFEST_URL     : $MANIFEST_URL"
echo "==> MANIFEST_BRANCH  : $MANIFEST_BRANCH"
echo "==> CACHE_DIR        : $CACHE_DIR"
echo "==> COMMIT_SHA       : ${COMMIT_SHA:-<none>}"
echo "==> PR_NUMBER        : ${PR_NUMBER:-<none>}"

mkdir -p "$CACHE_DIR"
cd "$CACHE_DIR"

# Init repo if missing
if [ ! -d .repo ]; then
  echo "==> repo init"
  repo init -u "$MANIFEST_URL" -b "$MANIFEST_BRANCH" -q
fi

# Always sync to manifest tips
echo "==> repo sync"
repo sync -d -c -j4 -q --force-sync

# --- Begin Jenkins-style fetch/checkout in evo_middleware only ---
# Make sure child shells spawned by `repo forall -c` can see these
export COMMIT_SHA PR_NUMBER

repo forall -c '
  # Operate only inside evo_middleware (same effect as Jenkins: cd .../code/evo_middleware)
  if [ "$REPO_PROJECT" = "evo_middleware" ] || echo "$REPO_PATH" | grep -q "/evo_middleware$"; then
    # Prefer a remote literally named "evo_middleware" if present; otherwise use the first remote.
    if git remote get-url evo_middleware >/dev/null 2>&1; then
      REMOTE="evo_middleware"
    else
      REMOTE="$(git remote | head -n1)"
    fi

    # Always fetch PR heads so PR-only SHAs are reachable (exact Jenkins refspec/destination)
    git fetch "$REMOTE" "+refs/pull/*/head:refs/remotes/origin/pr/*" || true

    if [ -n "$COMMIT_SHA" ]; then
      echo "==> Checking out evo_middleware EXACT commit: $COMMIT_SHA"
      # Ensure the object exists locally (covers detached PR commits)
      git fetch "$REMOTE" "$COMMIT_SHA" || true
      git checkout "$COMMIT_SHA" || { echo "ERROR: Commit not found in evo_middleware ($COMMIT_SHA)"; exit 1; }
      git --no-pager log -1 --oneline
    else
      echo "==> No COMMIT_SHA specified; staying on synced branch tip for evo_middleware"
      git --no-pager log -1 --oneline
    fi
  fi
'
# --- End Jenkins-style section ---

echo "==> Repository cache ready"
