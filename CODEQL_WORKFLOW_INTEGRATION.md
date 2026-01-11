# CodeQL Workflow Integration

## Overview
This document describes the CodeQL Security Scan workflow that runs independently on pull requests.

## Problem Statement
The CodeQL workflow (`codeql_scan.yml`) existed but was not being executed as part of the PR workflow. The workflow needed to:
1. Run automatically on pull requests
2. Properly checkout the codebase (similar to evo_mw_release workflow approach)
3. Use build commands based on L4 Tataplay Leo build for comprehensive code analysis

## Solution

### 1. Independent Pull Request Workflow
The `codeql_scan.yml` workflow is configured to run independently:
- Triggers on pull_request events: opened, synchronize, ready_for_review, reopened
- Runs on branches: master, dev
- Skips draft PRs automatically
- No changes required to pull_request_workflow.yml
- Includes proper permissions: `contents: read`, `security-events: write`, `pull-requests: write`

### 2. Enhanced Code Checkout
The CodeQL workflow has proper checkout configuration:
- Uses `actions/checkout@v4` with `fetch-depth: 0` to get full repository history
- This ensures CodeQL can analyze the complete codebase
- Added explicit documentation and verification steps to confirm checkout success

### 3. Build Process
The build process uses L1Tests CMake build approach:
- **Why not use L4 Tataplay Leo build directly?**
  - L4 Tataplay Leo build (`./make_evo release tsppb2`) is hardware-specific
  - Requires special build environment with proprietary dependencies
  - Designed for actual hardware targets, not CI/CD analysis
  
- **L1Tests Approach**
  - Uses CMake which is CI-friendly and works on ubuntu-latest runners
  - Compiles the same middleware components that L4 builds test
  - Provides CodeQL with compilation information for security analysis
  - Builds multiple components: AppEngine, core_4_0, epgengine, data_provider, etc.

### 4. Enhancements Made
- Added build verification and logging to confirm codebase is present
- Added component counter and success tracking
- Improved error reporting with visual indicators (✓ and ⚠)
- Added build summary showing total components attempted and successful builds
- Added documentation explaining relationship between L4 and CodeQL builds

## Workflow Execution

### Trigger Conditions
The CodeQL workflow runs on pull requests when:
- PR is opened, synchronized, ready for review, or reopened
- PR is not a draft
- Target branch is master or dev

### Execution Flow
The workflow runs independently and in parallel with other PR workflows:
1. **Trigger**: Pull request event (opened, synchronized, ready_for_review, reopened)
2. **codeql_scan**: Runs CodeQL security analysis
   - Checks out codebase with full history
   - Initializes CodeQL with C++ language support
   - Builds multiple middleware components via L1Tests
   - Performs CodeQL security analysis
   - Generates and posts results as PR comment

## Build Approach Details

### L4 Tataplay Leo Build (Hardware Target)
```bash
./make_evo release tsppb2 \
  GIC_KEY_LANG_CHANGE=off \
  JEPG_FTST_4=on \
  MULTI_LANG=on \
  NDS_MEM_MAP=YES \
  MHSI=on \
  NDS_BLD_DEP=ON \
  MAKE=/usr/bin/make \
  SSL=on \
  SOFTWARE_VERSION=E.0.3.001_CR850 \
  EXT2=on \
  WARM_REBOOT=off \
  WEBKIT=on \
  NONTS=on \
  DISABLE_JAILING_ONOFF=OFF \
  PROCESS_LINK=ON \
  QT_EXTRACT=off \
  EPG_EPGE_OFF=off \
  OVERLAY=on
```

### CodeQL Build (CI/CD Analysis)
```bash
cd evo_tools/L1Tests
# For each component in evo_tools/components.md (accessed as ../components.md from L1Tests):
mkdir -p "build_$COMPONENT"
cd "build_$COMPONENT"
cmake .. -DCOMPONENT="$COMPONENT"
cmake --build .
```

Both approaches compile the same middleware source code, but the L1Tests approach is:
- Platform-independent (works on ubuntu-latest)
- Dependency-tolerant (continues even if some deps are missing)
- CodeQL-optimized (captures compilation database for analysis)

## Testing
To test the CodeQL workflow:
1. Create a pull request with C++ code changes targeting master or dev branch
2. Verify the CodeQL workflow appears in the PR checks (runs independently)
3. Check that the workflow executes the build steps
4. Confirm CodeQL analysis results are posted as a PR comment

## References
- CodeQL workflow: `.github/workflows/codeql_scan.yml` (runs independently)
- L4 Tataplay workflow: `.github/workflows/L4_tataplay_hw.yml`
- evo_mw_release workflow: `.github/workflows/agent_release_tag_report.yml`

## Related Issues
- GitHub Actions Run: https://github.com/synamedia-evo-sw/evo_middleware/actions/runs/20892875868/job/60026694906
- Issue: "codeQL workflow is not take code base"
