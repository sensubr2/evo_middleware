#!/bin/bash
# target_build.sh - Generic build script for any target

set -euo pipefail

TARGET=""
WORKSPACE=""
BUILD_COMMAND=""
BUILD_SYSTEM_DIR="code/build_system"
BUILD_LOG=""
BUILD_TIMEOUT="3600"  # 1 hour default

while [ $# -gt 0 ]; do
  case "$1" in
    --target) TARGET="$2"; shift 2;;
    --workspace) WORKSPACE="$2"; shift 2;;
    --build-command) BUILD_COMMAND="$2"; shift 2;;
    --build-system-dir) BUILD_SYSTEM_DIR="$2"; shift 2;;
    --build-log) BUILD_LOG="$2"; shift 2;;
    --build-timeout) BUILD_TIMEOUT="$2"; shift 2;;
    *) echo "Warning: ignoring unknown arg $1"; shift 1;;
  esac
done

# Validate required parameters
[ -n "$TARGET" ] || { echo "::error::--target is required"; exit 1; }
[ -n "$WORKSPACE" ] || { echo "::error::--workspace is required"; exit 1; }
[ -n "$BUILD_COMMAND" ] || { echo "::error::--build-command is required"; exit 1; }

# Set default build log if not provided
[ -n "$BUILD_LOG" ] || BUILD_LOG="$WORKSPACE/build_${TARGET}.log"

# Validate workspace structure
if [ ! -d "$WORKSPACE" ]; then
  echo "::error::Workspace directory not found: $WORKSPACE"
  exit 1
fi

BUILD_SYSTEM_PATH="$WORKSPACE/$BUILD_SYSTEM_DIR"
if [ ! -d "$BUILD_SYSTEM_PATH" ]; then
  echo "::error::Build system directory not found: $BUILD_SYSTEM_PATH"
  echo "Available directories in workspace:"
  find "$WORKSPACE" -maxdepth 3 -type d | head -20
  exit 1
fi

echo "==> Starting build for target: $TARGET"
echo "==> Workspace: $WORKSPACE"
echo "==> Build system: $BUILD_SYSTEM_PATH"
echo "==> Build command: $BUILD_COMMAND"
echo "==> Build log: $BUILD_LOG"

# Change to build system directory
cd "$BUILD_SYSTEM_PATH"

# Show build environment
echo "==> Build environment:"
echo "    PWD: $(pwd)"
echo "    PATH: $PATH"
echo "    Available make files:"
ls -la make* 2>/dev/null | head -10 || echo "    No make files found"

# Start build with timeout
echo "==> Starting compilation (timeout: ${BUILD_TIMEOUT}s)"
BUILD_START=$(date +%s)

# Execute build command with timeout and logging
set +e
timeout "$BUILD_TIMEOUT" bash -c "$BUILD_COMMAND" 2>&1 | tee "$BUILD_LOG"
BUILD_EXIT_CODE=${PIPESTATUS[0]}
set -e

BUILD_END=$(date +%s)
BUILD_DURATION=$((BUILD_END - BUILD_START))
BUILD_DURATION_MINS=$((BUILD_DURATION / 60))
BUILD_DURATION_SECS=$((BUILD_DURATION % 60))

echo "==> Build completed in ${BUILD_DURATION_MINS}m ${BUILD_DURATION_SECS}s"

# Check build result
if [ $BUILD_EXIT_CODE -eq 124 ]; then
  echo "::error::Build timed out after ${BUILD_TIMEOUT} seconds"
  exit 124
elif [ $BUILD_EXIT_CODE -ne 0 ]; then
  echo "::error::Build failed with exit code $BUILD_EXIT_CODE"
  
  # Show last part of build log for immediate feedback
  echo "==> Last 50 lines of build log:"
  tail -50 "$BUILD_LOG" | sed 's/^/    /'
  
  exit $BUILD_EXIT_CODE
fi

echo "==> Build successful!"

# Find and validate build output
cd "$WORKSPACE"
BUILD_OUTPUT_DIR=""
EXPECTED_BUILD_DIR="build/$TARGET"

if [ -d "$EXPECTED_BUILD_DIR" ]; then
  echo "==> Build output directory: $EXPECTED_BUILD_DIR"
  BUILD_OUTPUT_SIZE=$(du -sh "$EXPECTED_BUILD_DIR" 2>/dev/null | cut -f1 || echo "unknown")
  echo "==> Build output size: $BUILD_OUTPUT_SIZE"
  
  # Look for common output patterns
  NDS_DIRS=$(find "$EXPECTED_BUILD_DIR" -type d -path '*/multiprocess/release/*/fs/NDS' 2>/dev/null || true)
  if [ -n "$NDS_DIRS" ]; then
    echo "==> Found NDS directories:"
    echo "$NDS_DIRS" | sed 's/^/    /'
    BUILD_OUTPUT_DIR=$(echo "$NDS_DIRS" | head -n 1)
  else
    # Look for other common output directories
    COMMON_OUTPUTS=$(find "$EXPECTED_BUILD_DIR" -type d \( -name "bin" -o -name "out" -o -name "dist" -o -name "release" \) 2>/dev/null | head -5 || true)
    if [ -n "$COMMON_OUTPUTS" ]; then
      echo "==> Found build output directories:"
      echo "$COMMON_OUTPUTS" | sed 's/^/    /'
      BUILD_OUTPUT_DIR=$(echo "$COMMON_OUTPUTS" | head -n 1)
    fi
  fi
else
  echo "::warning::Expected build directory not found: $EXPECTED_BUILD_DIR"
  echo "==> Available directories:"
  find . -maxdepth 3 -type d -name "*$TARGET*" | head -10 | sed 's/^/    /' || true
fi

# Set outputs for GitHub Actions
if [ -n "${GITHUB_OUTPUT:-}" ]; then
  echo "build-successful=true" >> "$GITHUB_OUTPUT"
  echo "build-duration=$BUILD_DURATION" >> "$GITHUB_OUTPUT"
  echo "build-log=$BUILD_LOG" >> "$GITHUB_OUTPUT"
  [ -n "$BUILD_OUTPUT_DIR" ] && echo "build-output-dir=$BUILD_OUTPUT_DIR" >> "$GITHUB_OUTPUT"
  echo "build-workspace=$WORKSPACE" >> "$GITHUB_OUTPUT"
fi

# Set environment variables for subsequent steps
echo "BUILD_SUCCESSFUL=true" >> $GITHUB_ENV
echo "BUILD_DURATION=$BUILD_DURATION" >> $GITHUB_ENV
echo "BUILD_LOG=$BUILD_LOG" >> $GITHUB_ENV
[ -n "$BUILD_OUTPUT_DIR" ] && echo "BUILD_OUTPUT_DIR=$BUILD_OUTPUT_DIR" >> $GITHUB_ENV

echo "==> Generic build script completed successfully"
