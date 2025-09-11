#!/bin/bash
# sync_workspace.sh - Create workspace on NFS with hard links

set -euo pipefail

TARGET=""
CACHE_DIR=""
WORKSPACE_BASE=""

while [ $# -gt 0 ]; do
  case "$1" in
    --target) TARGET="$2"; shift 2;;
    --cache-dir) CACHE_DIR="$2"; shift 2;;
    --workspace-base) WORKSPACE_BASE="$2"; shift 2;;
    *) echo "Warning: ignoring unknown arg $1"; shift 1;;
  esac
done

[ -n "$TARGET" ] || { echo "::error::--target is required"; exit 1; }
[ -n "$CACHE_DIR" ] || { echo "::error::--cache-dir is required"; exit 1; }
[ -n "$WORKSPACE_BASE" ] || { echo "::error::--workspace-base is required"; exit 1; }

# Create unique workspace per job to avoid concurrency conflicts
PROJECT_DIR="${WORKSPACE_BASE}/${TARGET}-${GITHUB_RUN_ID:-manual}-${GITHUB_RUN_ATTEMPT:-0}"

echo "==> Syncing workspace for target: $TARGET"
echo "==> NFS cache: $CACHE_DIR"
echo "==> NFS workspace: $PROJECT_DIR"

# Verify cache exists
if [ ! -d "$CACHE_DIR" ]; then
  echo "::error::Cache directory not found: $CACHE_DIR"
  exit 1
fi

# Create workspace base directory
mkdir -p "$WORKSPACE_BASE"

# Remove existing target workspace
rm -rf "$PROJECT_DIR"

# Try hard links first (both on NFS, should work), fall back to copy
echo "==> Attempting hard link creation on NFS..."
SYNC_START=$(date +%s)
if rsync -a --delete --link-dest="$CACHE_DIR/" "$CACHE_DIR/" "$PROJECT_DIR/" 2>/dev/null; then
  SYNC_END=$(date +%s)
  SYNC_DURATION=$((SYNC_END - SYNC_START))
  echo "==> Hard links successful in ${SYNC_DURATION} seconds"
  COPY_METHOD="hard-links"
else
  echo "==> Hard links failed, using regular copy..."
  COPY_START=$(date +%s)
  rsync -a --delete "$CACHE_DIR/" "$PROJECT_DIR/"
  COPY_END=$(date +%s)
  SYNC_DURATION=$((COPY_END - COPY_START))
  echo "==> Regular copy completed in ${SYNC_DURATION} seconds"
  COPY_METHOD="full-copy"
  
  # WARNING: Since we're using full copy, builds are safe to run in parallel
  echo "==> Using independent copies - builds can run safely in parallel"
fi

# Set build ID and environment
BUILD_ID="${TARGET}-PR-${GITHUB_EVENT_PULL_REQUEST_NUMBER:-manual}-Build-${GITHUB_RUN_NUMBER}"
echo "BUILD_ID=$BUILD_ID" >> $GITHUB_ENV
echo "WORKSPACE_PATH=$PROJECT_DIR" >> $GITHUB_ENV

# Show results
WORKSPACE_SIZE=$(du -sh "$PROJECT_DIR" 2>/dev/null | cut -f1 || echo "unknown")
echo "==> Workspace ready: $PROJECT_DIR ($WORKSPACE_SIZE)"
echo "==> Method: $COPY_METHOD"
echo "==> Build ID: $BUILD_ID"
echo "==> Job isolation: Each job has independent workspace"

# Set output for potential cleanup
if [ -n "${GITHUB_OUTPUT:-}" ]; then
  echo "workspace-path=$PROJECT_DIR" >> "$GITHUB_OUTPUT"
  echo "copy-method=$COPY_METHOD" >> "$GITHUB_OUTPUT"
fi
