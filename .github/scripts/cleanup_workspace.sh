#!/bin/bash
# cleanup_workspace.sh - Simple workspace cleanup

set -euo pipefail

WORKSPACE=""
TARGET=""
PRESERVE_ARTIFACTS="true"
PRESERVE_LOGS="false"

while [ $# -gt 0 ]; do
  case "$1" in
    --workspace) WORKSPACE="$2"; shift 2;;
    --target) TARGET="$2"; shift 2;;
    --preserve-artifacts) PRESERVE_ARTIFACTS="$2"; shift 2;;
    --preserve-logs) PRESERVE_LOGS="$2"; shift 2;;
    *) echo "Warning: ignoring unknown arg $1"; shift 1;;
  esac
done

[ -n "$WORKSPACE" ] || { echo "::error::--workspace is required"; exit 1; }
[ -n "$TARGET" ] || { echo "::error::--target is required"; exit 1; }

if [ ! -d "$WORKSPACE" ]; then
  echo "==> Workspace doesn't exist: $WORKSPACE"
  exit 0
fi

echo "==> Starting cleanup for target: $TARGET"
echo "==> Workspace: $WORKSPACE"

# Show initial size
INITIAL_SIZE=$(du -sh "$WORKSPACE" 2>/dev/null | cut -f1 || echo "unknown")
echo "==> Initial workspace size: $INITIAL_SIZE"

cd "$WORKSPACE"

# Remove build directory (largest space consumer)
if [ -d "build" ]; then
  BUILD_SIZE=$(du -sh "build" 2>/dev/null | cut -f1 || echo "unknown")
  echo "==> Removing build directory ($BUILD_SIZE)"
  rm -rf "build"
fi

# Remove .repo directory (no longer needed locally)
if [ -d ".repo" ]; then
  REPO_SIZE=$(du -sh ".repo" 2>/dev/null | cut -f1 || echo "unknown")
  echo "==> Removing .repo directory ($REPO_SIZE)"
  rm -rf ".repo"
fi

# Remove temporary files
echo "==> Removing temporary files"
find . -type f \( -name "*.o" -o -name "*.tmp" -o -name "core.*" \) -delete 2>/dev/null || true

# Conditional cleanup
if [ "$PRESERVE_ARTIFACTS" = "false" ]; then
  echo "==> Removing artifacts (preserve_artifacts=false)"
  find . -name "*.tar.gz" -delete 2>/dev/null || true
fi

if [ "$PRESERVE_LOGS" = "false" ]; then
  echo "==> Removing logs (preserve_logs=false)"
  find . -name "*.log" -delete 2>/dev/null || true
fi

# Show final size
FINAL_SIZE=$(du -sh "$WORKSPACE" 2>/dev/null | cut -f1 || echo "unknown")
echo "==> Final workspace size: $FINAL_SIZE"
echo "==> Cleanup completed for target: $TARGET"

# If workspace is very small now, remove it entirely
FINAL_SIZE_KB=$(du -sk "$WORKSPACE" 2>/dev/null | cut -f1 || echo "999999")
if [ "$FINAL_SIZE_KB" -lt 1024 ]; then  # Less than 1MB
  echo "==> Workspace very small ($FINAL_SIZE), removing entirely"
  cd ..
  rm -rf "$WORKSPACE"
fi
