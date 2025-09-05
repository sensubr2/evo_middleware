#!/bin/bash
# package_artifacts.sh - Artifact packaging script (no content listing)

set -euo pipefail

WORKSPACE=""
TARGET=""
BUILD_ID=""
ARTIFACT_NAME=""
OUTPUT_PATTERNS=""
COMPRESSION="gz"

while [ $# -gt 0 ]; do
  case "$1" in
    --workspace) WORKSPACE="$2"; shift 2;;
    --target) TARGET="$2"; shift 2;;
    --build-id) BUILD_ID="$2"; shift 2;;
    --artifact-name) ARTIFACT_NAME="$2"; shift 2;;
    --output-patterns) OUTPUT_PATTERNS="$2"; shift 2;;
    --compression) COMPRESSION="$2"; shift 2;;
    *) echo "Warning: ignoring unknown arg $1"; shift 1;;
  esac
done

# Validate required parameters
[ -n "$WORKSPACE" ] || { echo "::error::--workspace is required"; exit 1; }
[ -n "$TARGET" ] || { echo "::error::--target is required"; exit 1; }
[ -n "$BUILD_ID" ] || { echo "::error::--build-id is required"; exit 1; }
[ -n "$ARTIFACT_NAME" ] || { echo "::error::--artifact-name is required"; exit 1; }

# Set default output patterns if not provided
[ -n "$OUTPUT_PATTERNS" ] || OUTPUT_PATTERNS="*/multiprocess/release/*/fs/NDS:bin:out:dist:release"

echo "==> Starting artifact packaging"
echo "==> Workspace: $WORKSPACE"
echo "==> Target: $TARGET"
echo "==> Build ID: $BUILD_ID"
echo "==> Artifact name: $ARTIFACT_NAME"

cd "$WORKSPACE"

# Create artifact directory
ARTIFACT_DIR="${BUILD_ID}"
mkdir -p "$ARTIFACT_DIR"

# Find build output directory
BUILD_OUTPUT_DIR=""
EXPECTED_BUILD_DIR="build/$TARGET"

if [ ! -d "$EXPECTED_BUILD_DIR" ]; then
  echo "::error::Expected build directory not found: $EXPECTED_BUILD_DIR"
  echo "Available directories:"
  find . -maxdepth 3 -type d | head -20
  exit 1
fi

echo "==> Searching for build outputs in: $EXPECTED_BUILD_DIR"

# Search for output directories based on patterns
IFS=':' read -ra PATTERNS <<< "$OUTPUT_PATTERNS"
for pattern in "${PATTERNS[@]}"; do
  echo "==> Checking pattern: $pattern"
  
  if [[ "$pattern" == *"/"* ]]; then
    # Path-based pattern (e.g., */multiprocess/release/*/fs/NDS)
    FOUND_DIRS=$(find "$EXPECTED_BUILD_DIR" -type d -path "*/$pattern" 2>/dev/null || true)
  else
    # Name-based pattern (e.g., bin, out, dist)
    FOUND_DIRS=$(find "$EXPECTED_BUILD_DIR" -type d -name "$pattern" 2>/dev/null || true)
  fi
  
  if [ -n "$FOUND_DIRS" ]; then
    BUILD_OUTPUT_DIR=$(echo "$FOUND_DIRS" | head -n 1)
    echo "==> Found build output: $BUILD_OUTPUT_DIR (pattern: $pattern)"
    break
  fi
done

if [ -z "$BUILD_OUTPUT_DIR" ] || [ ! -d "$BUILD_OUTPUT_DIR" ]; then
  echo "::error::No build output directory found matching patterns: $OUTPUT_PATTERNS"
  echo "==> Available directories in build/$TARGET:"
  find "$EXPECTED_BUILD_DIR" -type d -maxdepth 6 | head -30
  exit 1
fi

# Verify output directory has content
OUTPUT_FILE_COUNT=$(find "$BUILD_OUTPUT_DIR" -type f | wc -l)
if [ "$OUTPUT_FILE_COUNT" -eq 0 ]; then
  echo "::error::Build output directory is empty: $BUILD_OUTPUT_DIR"
  exit 1
fi

OUTPUT_SIZE=$(du -sh "$BUILD_OUTPUT_DIR" | cut -f1)
echo "==> Build output directory: $BUILD_OUTPUT_DIR ($OUTPUT_SIZE, $OUTPUT_FILE_COUNT files)"

# Set compression options
case "$COMPRESSION" in
  gz) TAR_OPTS="-czf" ;;
  bz2) TAR_OPTS="-cjf" ;;
  xz) TAR_OPTS="-cJf" ;;
  none) TAR_OPTS="-cf" ;;
  *) echo "::warning::Unknown compression: $COMPRESSION, using gz"; TAR_OPTS="-czf" ;;
esac

# Create the artifact (like Jenkins does)
ARTIFACT_PATH="$WORKSPACE/$ARTIFACT_DIR/$ARTIFACT_NAME"
echo "==> Creating artifact: $ARTIFACT_PATH"

cd "$BUILD_OUTPUT_DIR"
tar $TAR_OPTS "$ARTIFACT_PATH" .

cd "$WORKSPACE"

# Verify artifact was created
if [ ! -f "$ARTIFACT_PATH" ]; then
  echo "::error::Failed to create artifact: $ARTIFACT_PATH"
  exit 1
fi

ARTIFACT_SIZE=$(du -sh "$ARTIFACT_PATH" | cut -f1)
echo "==> Artifact created successfully: $ARTIFACT_SIZE"

# Set outputs for GitHub Actions
if [ -n "${GITHUB_OUTPUT:-}" ]; then
  echo "artifact-path=$ARTIFACT_PATH" >> "$GITHUB_OUTPUT"
  echo "artifact-name=$ARTIFACT_NAME" >> "$GITHUB_OUTPUT"
  echo "artifact-size=$ARTIFACT_SIZE" >> "$GITHUB_OUTPUT"
  echo "build-output-dir=$BUILD_OUTPUT_DIR" >> "$GITHUB_OUTPUT"
fi

# Set environment variables for subsequent steps
echo "ARTIFACT_PATH=$ARTIFACT_PATH" >> $GITHUB_ENV
echo "ARTIFACT_NAME=$ARTIFACT_NAME" >> $GITHUB_ENV
echo "ARTIFACT_SIZE=$ARTIFACT_SIZE" >> $GITHUB_ENV

echo "==> Artifact packaging completed successfully"
