# PR Workflow Implementation Guide

## Overview
This document consolidates all improvements and implementation details for the PR (Pull Request) workflow in the evo_middleware repository. It serves as the single source of truth for understanding how the PR workflow determines which test jobs to run based on file changes.

---

## Latest Update: Component Source Code Detection Fix (2026-02-20)

### Problem Statement
In PR #1507, there were evo_mw source code changes but the pull request workflow only triggered L1 jobs. The workflow should trigger all jobs (L1, L2, L3, L4) when component source code is changed.

### Root Cause
The workflow's `determine_mode` step was checking for specific test directory changes (L1Tests, L2Tests, droid) to decide which tests to run. When component source code changed without any test directory changes, the logic would fall through various conditions and sometimes only trigger L1.

The workflow correctly calculated `test_doc_yml_only` flag but **did not use it in the run mode decision logic**.

### The Fix

#### Code Change
Added a check for `test_doc_yml_only` flag BEFORE checking individual test directory changes:

```yaml
- name: Determine run mode
  id: determine_mode
  run: |
    # Determine what to run based on file changes
    if [ "${{ steps.filter.outputs.yaml_only }}" = "true" ]; then
      echo "run_mode=skeleton" >> $GITHUB_OUTPUT
    elif [ "${{ steps.filter.outputs.docs_only }}" = "true" ]; then
      echo "run_mode=skeleton" >> $GITHUB_OUTPUT
    # NEW CHECK - ADDED THIS SECTION
    elif [ "${{ steps.filter.outputs.test_doc_yml_only }}" = "false" ]; then
      # Component source code changed - run all tests
      echo "run_mode=full" >> $GITHUB_OUTPUT
      echo "🎯 Run Mode: FULL - Component source code changes detected, running all tests"
    # END OF NEW CHECK
    elif [ "${{ steps.filter.outputs.has_l1_changes }}" = "true" ] && ...; then
      echo "run_mode=l1_only" >> $GITHUB_OUTPUT
    # ... other conditions
```

#### Why This Works

The `test_doc_yml_only` flag is calculated as:
```bash
non_test_code_changes=$(grep -v -E '(\.github/workflows/.*\.yml$|.*\.md$|evo_tools/L1Tests/|evo_tools/L2Tests/|evo_tools/droid/)' changed_files.txt | wc -l)

if [ "$non_test_code_changes" -eq 0 ]; then
  echo "test_doc_yml_only=true" >> $GITHUB_OUTPUT
else
  echo "test_doc_yml_only=false" >> $GITHUB_OUTPUT
fi
```

When `test_doc_yml_only = false`, it means there are changes in:
- Component directories: HAL, Iris, cmaf, core, engine, helper, metadata, network, player, security, system, xtv
- Any non-test, non-doc, non-yaml files

This is exactly when we want to run ALL tests!

---

## Run Mode Decision Flow

### Visual Decision Tree

```
┌─────────────────────────────────────────┐
│  PR File Changes Detected               │
└────────────────┬────────────────────────┘
                 │
                 ▼
         ┌───────────────┐
         │ YAML-only?    │
         │ (workflows)   │
         └───┬───────┬───┘
             │       │
         YES │       │ NO
             │       │
             ▼       ▼
        ┌─────────┐ ┌────────────────┐
        │SKELETON │ │  Docs-only?    │
        │  MODE   │ │  (*.md files)  │
        └─────────┘ └───┬────────┬───┘
                        │        │
                    YES │        │ NO
                        │        │
                        ▼        ▼
                   ┌─────────┐  ┌──────────────────────────┐
                   │SKELETON │  │ Component Source Code?   │
                   │  MODE   │  │ (non-test code changed)  │
                   └─────────┘  └───┬──────────────────┬───┘
                                    │                  │
                                YES │                  │ NO
                                    │                  │
                                    ▼                  ▼
                            ┌──────────────┐   ┌──────────────────┐
                            │  FULL MODE   │   │ Test-Specific    │
                            │ L1+L2+L3+L4  │   │ Optimizations    │
                            └──────────────┘   └────────┬─────────┘
                                                        │
                        ┌───────────────────────────────┼───────────────────────────┐
                        │                               │                           │
                        ▼                               ▼                           ▼
                 ┌──────────────┐              ┌──────────────┐           ┌──────────────┐
                 │  L1 only?    │              │  L2 only?    │           │  L3 only?    │
                 │  L1 MODE     │              │  L2 MODE     │           │  L3 MODE     │
                 └──────────────┘              └──────────────┘           └──────────────┘
                        │                               │                           │
                        └───────────────────────────────┴───────────────────────────┘
                                                        │
                                                        ▼
                                               ┌──────────────────┐
                                               │ Combination      │
                                               │ Modes or FULL    │
                                               └──────────────────┘
```

### Run Modes

| Mode | Triggers | Tests Run |
|------|----------|-----------|
| **SKELETON** | YAML-only or Docs-only changes | None (only PR checks) |
| **FULL** | Component source code changes | L1 + L2 + L3 + L4 |
| **L1_ONLY** | Only `evo_tools/L1Tests/` changed | L1 |
| **L2_ONLY** | Only `evo_tools/L2Tests/` changed | L2 |
| **L3_ONLY** | Only `evo_tools/droid/` or L3 scripts changed | L3 |
| **L4_ONLY** | Only L4 workflow files changed | L4 |
| **L1_L2** | L1 and L2 test changes only | L1 + L2 |
| **L1_L3** | L1 and L3 test changes only | L1 + L3 |
| **L2_L3** | L2 and L3 test changes only | L2 + L3 |
| ... | Other combinations | Respective tests |

---

## Key Rule

**Component source code changes ALWAYS trigger FULL mode**, regardless of which test directories also changed. This ensures complete validation of component changes.

### Component Directories Include:
- HAL
- Iris
- cmaf
- core
- engine
- helper
- metadata
- network
- player
- security
- system
- xtv

---

## Behavior Comparison (Before vs After Fix)

### Scenario: PR with Component Source Code Changes (like PR #1507)

**Changed Files:**
- `core/player.cpp`
- `engine/decoder.cpp`
- `HAL/audio/audio_hal.cpp`

#### BEFORE the Fix:
```
Detected Changes:
  yaml_only: false
  docs_only: false
  test_doc_yml_only: false  ← Flag exists but not used!
  has_l1_changes: false
  has_l2_changes: false
  has_l3_changes: false
  has_l4_changes: false

Run Mode Determination:
  ❌ Checks yaml_only: No
  ❌ Checks docs_only: No
  ❌ Checks has_l1_changes only: No
  ❌ Checks has_l2_changes only: No
  ❌ Checks has_l3_changes only: No
  ❌ Checks has_l4_changes only: No
  ❌ Falls through various combination checks
  ⚠️  Eventually triggers based on unclear logic
  
Result: Only L1 triggered (INCORRECT)
```

#### AFTER the Fix:
```
Detected Changes:
  yaml_only: false
  docs_only: false
  test_doc_yml_only: false  ← Now CHECKED and USED!
  has_l1_changes: false
  has_l2_changes: false
  has_l3_changes: false
  has_l4_changes: false

Run Mode Determination:
  ❌ Checks yaml_only: No
  ❌ Checks docs_only: No
  ✅ Checks test_doc_yml_only: YES! (false means component code changed)
  🎯 Sets run_mode=full immediately
  
Result: ALL tests triggered (L1, L2, L3, L4) ✓ CORRECT
```

---

## Test Cases

### Test Case 1: Component Source Code Only
**Files:** `core/player.cpp`, `engine/decoder.cpp`
- **Before:** Unclear (might trigger only L1)
- **After:** FULL mode → L1 + L2 + L3 + L4 ✓

### Test Case 2: Component + L1 Test Changes
**Files:** `core/player.cpp`, `evo_tools/L1Tests/test.cpp`
- **Before:** L1_ONLY mode (wrong priority)
- **After:** FULL mode → L1 + L2 + L3 + L4 ✓ (component takes priority)

### Test Case 3: Only L1 Test Changes
**Files:** `evo_tools/L1Tests/test.cpp`
- **Before:** L1_ONLY mode ✓
- **After:** L1_ONLY mode ✓ (no change, still optimized)

### Test Case 4: YAML-only Changes
**Files:** `.github/workflows/L3_tataplay.yml`
- **Before:** SKELETON mode ✓
- **After:** SKELETON mode ✓ (no change)

### Test Case 5: Documentation-only
**Files:** `README.md`, `docs/guide.md`
- **Before:** SKELETON mode ✓
- **After:** SKELETON mode ✓ (no change)

---

## Examples

### Example 1: Component Change
**Files Changed:**
- `core/player.cpp`
- `engine/decoder.cpp`

**Result:** FULL mode → Run L1, L2, L3, L4

### Example 2: Test-Only Change
**Files Changed:**
- `evo_tools/L1Tests/test_player.cpp`

**Result:** L1_ONLY mode → Run L1 only

### Example 3: Component + Test Change
**Files Changed:**
- `core/player.cpp` (component)
- `evo_tools/L1Tests/test_player.cpp` (test)

**Result:** FULL mode → Run L1, L2, L3, L4 (component change takes priority)

### Example 4: Documentation Change
**Files Changed:**
- `README.md`
- `docs/architecture.md`

**Result:** SKELETON mode → Skip all tests

### Example 5: Workflow Change
**Files Changed:**
- `.github/workflows/L3_tataplay.yml`

**Result:** SKELETON mode → Skip all tests (workflow changes don't need testing)

---

## Priority Order (After Fix)

1. **YAML-only** → skeleton (skip tests)
2. **Docs-only** → skeleton (skip tests)
3. **Component source code** → full (ALL tests) ← **KEY PRIORITY**
4. **Test-specific optimizations** → optimized modes
5. **Fallback** → full (ALL tests)

---

## Benefits

1. **Safety**: Component changes are now properly validated by all test levels
2. **Predictability**: Clear priority order for run mode decisions
3. **Efficiency**: Test-only changes still optimized
4. **Cost Savings**: Docs/YAML changes still skip tests
5. **Maintainability**: Logic is now explicit and documented

---

## Related Documentation

- **workflow-agent.md**: Section "PR Workflow Optimization Rules" with implementation patterns
- **pull_request_workflow.yml**: The actual workflow file with the fix implemented

---

## Maintenance Notes

This file consolidates all PR workflow improvements and should be updated whenever:
- New run modes are added
- Detection logic changes
- New component directories are added to the repository
- Test optimization rules change

Always append new changes to this document rather than creating separate documentation files.
