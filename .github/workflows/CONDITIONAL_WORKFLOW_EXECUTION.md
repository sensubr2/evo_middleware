# Conditional Workflow Execution

## Overview

The Pull Request Workflow now intelligently skips test executions based on the types of files changed in your PR. This optimization significantly reduces CI/CD run times for targeted changes while maintaining comprehensive validation for code changes.

## Run Modes

The workflow automatically detects file changes and selects one of twelve run modes:

### 1. **SKELETON Mode** (Workflow infrastructure-only changes)
**Triggered when:** 
- Only `.github/workflows/*.yml` files are modified, OR
- Only documentation files (`.md` files) are modified, OR
- Only workflow infrastructure scripts (`.github/scripts/*.py`) are modified, OR
- Any combination of the above (yml + md + scripts)

**Behavior:**
- ✅ PR checks (template check, Cppcheck, workflow YAML validation) - **Run**
- ⏭️ L1 tests - **Skipped** (pass-through)
- ⏭️ L2 tests - **Skipped** (pass-through)
- ⏭️ L3 tests - **Skipped** (pass-through)
- ⏭️ L4 tests - **Skipped** (pass-through)

**Purpose:** Validates workflow syntax, job structure, and workflow scripts without running expensive test suites. These are infrastructure changes that don't affect component code functionality. All test jobs report as successful without execution.

### 2. **L1 ONLY Mode** (L1 test changes only)
**Triggered when:** Only files in `evo_tools/L1Tests/` or `.github/workflows/L1.yml` are modified

**Behavior:**
- ✅ PR checks - **Run**
- ✅ L1 tests - **Run**
- ⏭️ L2 tests - **Skipped** (pass-through)
- ⏭️ L3 tests - **Skipped** (pass-through)
- ⏭️ L4 tests - **Skipped** (pass-through)

**Purpose:** Executes only L1 unit tests when L1 test code changes don't affect other test levels.

### 3. **L2 ONLY Mode** (L2 test changes only)
**Triggered when:** Only files in `evo_tools/L2Tests/` or `.github/workflows/L2.yml` are modified

**Behavior:**
- ✅ PR checks - **Run**
- ⏭️ L1 tests - **Skipped** (pass-through)
- ✅ L2 tests - **Run**
- ⏭️ L3 tests - **Skipped** (pass-through)
- ⏭️ L4 tests - **Skipped** (pass-through)

**Purpose:** Executes only L2 integration tests when L2 test code changes don't affect other test levels.

### 4. **L3 ONLY Mode** (L3 test changes only)
**Triggered when:** Only L3-related files are modified:
- `evo_tools/droid/` directory
- L3 workflow files

**Behavior:**
- ✅ PR checks - **Run**
- ⏭️ L1 tests - **Skipped** (pass-through)
- ⏭️ L2 tests - **Skipped** (pass-through)
- ✅ L3 tests - **Run**
- ⏭️ L4 tests - **Skipped** (pass-through)

**Purpose:** Executes only system-level tests when changes affect test infrastructure without modifying core middleware code.

### 5. **L4 ONLY Mode** (L4 test changes only)
**Triggered when:** Only L4 workflow files are modified:
- `.github/workflows/L4*.yml`

**Behavior:**
- ✅ PR checks - **Run**
- ⏭️ L1 tests - **Skipped** (pass-through)
- ⏭️ L2 tests - **Skipped** (pass-through)
- ⏭️ L3 tests - **Skipped** (pass-through)
- ✅ L4 tests - **Run**

**Purpose:** Executes only L4 workflow validation when L4 workflow files are modified without affecting other test levels.

### 6. **L1 + L2 Mode** (L1 and L2 test changes)
**Triggered when:** Only files in `evo_tools/L1Tests/`, `evo_tools/L2Tests/`, or their workflow files are modified

**Behavior:**
- ✅ PR checks - **Run**
- ✅ L1 tests - **Run**
- ✅ L2 tests - **Run**
- ⏭️ L3 tests - **Skipped** (pass-through)
- ⏭️ L4 tests - **Skipped** (pass-through)

**Purpose:** Executes L1 and L2 tests when changes affect both test levels without impacting system-level tests.

### 7. **L1 + L3 Mode** (L1 and L3 test changes)
**Triggered when:** Only L1 and L3 test-related files are modified

**Behavior:**
- ✅ PR checks - **Run**
- ✅ L1 tests - **Run**
- ⏭️ L2 tests - **Skipped** (pass-through)
- ✅ L3 tests - **Run**
- ⏭️ L4 tests - **Skipped** (pass-through)

**Purpose:** Executes L1 and L3 tests when changes affect both unit and system-level tests.

### 8. **L1 + L4 Mode** (L1 and L4 test changes)
**Triggered when:** Only L1 test files and L4 workflow files are modified

**Behavior:**
- ✅ PR checks - **Run**
- ✅ L1 tests - **Run**
- ⏭️ L2 tests - **Skipped** (pass-through)
- ⏭️ L3 tests - **Skipped** (pass-through)
- ✅ L4 tests - **Run**

**Purpose:** Executes L1 and L4 tests when changes affect both unit tests and L4 workflows.

### 9. **L2 + L3 Mode** (L2 and L3 test changes)
**Triggered when:** Only L2 and L3 test-related files are modified

**Behavior:**
- ✅ PR checks - **Run**
- ⏭️ L1 tests - **Skipped** (pass-through)
- ✅ L2 tests - **Run**
- ✅ L3 tests - **Run**
- ⏭️ L4 tests - **Skipped** (pass-through)

**Purpose:** Executes L2 and L3 tests when changes affect both integration and system-level tests.

### 10. **L2 + L4 Mode** (L2 and L4 test changes)
**Triggered when:** Only L2 test files and L4 workflow files are modified

**Behavior:**
- ✅ PR checks - **Run**
- ⏭️ L1 tests - **Skipped** (pass-through)
- ✅ L2 tests - **Run**
- ⏭️ L3 tests - **Skipped** (pass-through)
- ✅ L4 tests - **Run**

**Purpose:** Executes L2 and L4 tests when changes affect both integration tests and L4 workflows.

### 11. **L3 + L4 Mode** (L3 and L4 test changes)
**Triggered when:** Only L3 and L4 test-related files are modified

**Behavior:**
- ✅ PR checks - **Run**
- ⏭️ L1 tests - **Skipped** (pass-through)
- ⏭️ L2 tests - **Skipped** (pass-through)
- ✅ L3 tests - **Run**
- ✅ L4 tests - **Run**

**Purpose:** Executes L3 and L4 tests when changes affect both system-level tests and L4 workflows.

### 12. **FULL Mode** (Mixed or core code changes)
**Triggered when:** Any other combination of changes, including:
- Core middleware code changes
- Multiple test level changes
- Documentation with code changes
- Any non-test, non-workflow changes

**Behavior:**
- ✅ PR checks - **Run**
- ✅ L1 tests - **Run**
- ✅ L2 tests - **Run**
- ✅ L3 tests - **Run**
- ✅ L4 tests - **Run**

**Purpose:** Full validation for any changes that could affect system behavior.

## File Change Detection

The workflow analyzes changed files to determine the appropriate run mode:

```bash
# Examples of file patterns detected:

# YAML-only → SKELETON mode
.github/workflows/L1.yml
.github/workflows/L3_tataplay.yml

# Documentation-only → SKELETON mode
README.md
.github/workflows/CONDITIONAL_WORKFLOW_EXECUTION.md
docs/architecture.md

# Workflow scripts-only → SKELETON mode (NEW)
.github/scripts/validate_workflows.py
.github/scripts/parse_agent_reports.py
.github/scripts/send_email_report.py

# Mixed workflow infrastructure → SKELETON mode (NEW)
.github/workflows/pr_checks.yml
.github/scripts/validate_workflows.py
.github/workflows/PR_Workflow_imp.md

# L1 test changes → L1 ONLY mode
evo_tools/L1Tests/tests/AppEngine/periodicrebootTest.cpp
evo_tools/L1Tests/CMakeLists.txt
.github/workflows/L1.yml

# L2 test changes → L2 ONLY mode
evo_tools/L2Tests/tests/ComponentTest.cpp
evo_tools/L2Tests/CMakeLists.txt
.github/workflows/L2.yml

# L3 test changes → L3 ONLY mode
evo_tools/droid/application/java/src/TestSuite.java
.github/workflows/L3_bein.yml

# Mixed changes → FULL mode
core/player/src/player.cpp
evo_tools/L1Tests/tests/player/playerTest.cpp
```

## Workflow Infrastructure Exclusion

**New Rule (Added 2026-02-20):** Files in `.github/scripts/` are now excluded from code change detection and treated as workflow infrastructure, similar to YAML and documentation files.

### Rationale

Workflow infrastructure scripts serve the CI/CD pipeline itself, not the component code:
- **Validation scripts:** `validate_workflows.py` - validates workflow YAML syntax
- **Report generation:** `parse_agent_reports.py`, `send_email_report.py` - generates HTML reports
- **Analysis tools:** `analyze_l3_workflow_failures.py` - analyzes test failures
- **Test utilities:** `test_*.py` - workflow testing helpers

These scripts should only trigger workflow validation (via `pr_checks`), not component tests (L1/L2/L3/L4).

### Impact

**Before:** PR with only workflow scripts → Triggered all tests (~45 minutes)  
**After:** PR with only workflow scripts → Triggers only pr_checks (~5 minutes)

**Time saved:** ~40 minutes per workflow infrastructure PR  
**Cost saved:** 4-5 fewer runners per PR

### Examples

Files that now correctly trigger SKELETON mode:
- `.github/scripts/validate_workflows.py` + `.github/workflows/*.yml` + `*.md`
- `.github/scripts/test_bar_chart.py`
- `.github/scripts/generate_test_enablement_json.py`

**Note:** Regular Python files outside `.github/scripts/` (e.g., `src/utils/helper.py`) still trigger full tests as expected.

## Pass-Through Jobs

When tests are skipped, the corresponding validation jobs act as pass-throughs:

- ✅ Report as **successful**
- 📊 Show in workflow status
- ⚡ Complete in seconds instead of minutes/hours
- 🔍 Log clearly indicates skip reason

Example output:
```
L3 tests skipped due to l1_only run mode
```

## Benefits

1. **Reduced CI Time**
   - YAML-only changes: ~95% time savings
   - Documentation-only changes: ~95% time savings
   - Workflow infrastructure changes (yml + md + scripts): ~89% time savings ← NEW
   - L1-only changes: ~85% time savings
   - L2-only changes: ~80% time savings
   - L3-only changes: ~50% time savings
   - L4-only changes: ~70% time savings
   - Combination modes: Proportional savings based on skipped tests

2. **Cost Efficiency**
   - Fewer runner hours consumed
   - Reduced queue times for other PRs
   - Lower infrastructure costs

3. **Developer Experience**
   - Faster feedback loops
   - Clearer validation scope
   - Same quality gates maintained

4. **Maintained Quality**
   - All validation checks still run as needed
   - No compromises on code quality
   - Full test coverage for code changes

## Workflow Dependency Validation

All workflow dependencies are preserved:

```yaml
# L1 job always waits for l1_test (or skip detection)
L1:
  needs: [detect_changes, l1_test]
  if: always() && !github.event.pull_request.draft

# L3 consolidation waits for all L3 sub-jobs
L3:
  needs: [detect_changes, L3_Tataplay, L3_Bein, L3_Beinc, L3_Airtel]
  if: always() && !github.event.pull_request.draft
```

## Forcing Full Runs

If you need to force a full run regardless of file changes:

1. **Convert to non-draft:** Ensure PR is not in draft state
2. **Add code change:** Make a trivial change to non-test code
3. **Manual workflow:** Use `workflow_dispatch` for individual test levels
4. **Comment-based trigger:** (Future enhancement) Comment `/test-all` on PR

## Monitoring and Debugging

### Check Run Mode

The run mode is displayed in the `detect_changes` job output:

```
🎯 Run Mode: SKELETON - YAML-only changes detected
🎯 Run Mode: SKELETON - Documentation-only changes detected
🎯 Run Mode: L1 ONLY - Only L1 test changes detected
🎯 Run Mode: L2 ONLY - Only L2 test changes detected
🎯 Run Mode: L3 ONLY - Only L3 test changes detected
🎯 Run Mode: L4 ONLY - Only L4 workflow changes detected
🎯 Run Mode: L1 + L2 - L1 and L2 changes detected
🎯 Run Mode: L1 + L3 - L1 and L3 changes detected
🎯 Run Mode: L1 + L4 - L1 and L4 changes detected
🎯 Run Mode: L2 + L3 - L2 and L3 changes detected
🎯 Run Mode: L2 + L4 - L2 and L4 changes detected
🎯 Run Mode: L3 + L4 - L3 and L4 changes detected
🎯 Run Mode: FULL - Running all tests
```

### View Changed Files

The `detect_changes` job logs all changed files:

```
Changed files:
.github/workflows/L1.yml
.github/workflows/L2.yml
```

### Verify Skip Logic

Each validation job (L1, L2, L3, L4) logs its skip decision:

```
L1 tests skipped due to skeleton run mode
L1 tests skipped due to l2_only run mode
L2 tests skipped due to skeleton run mode
L2 tests skipped due to l1_only run mode
L3 tests skipped due to skeleton run mode
L3 tests skipped due to l1_only run mode
L4 tests skipped due to skeleton run mode
L4 tests skipped due to l1_only run mode
```

## Implementation Details

### Job Structure

```yaml
detect_changes:
  # Analyzes PR file changes
  outputs:
    run_mode: skeleton|l1_only|l3_only|full
    
l1_test:
  needs: [detect_changes]
  if: run_mode != 'skeleton' && run_mode != 'l3_only'
  # Runs L1 test suite
  
L1:
  needs: [detect_changes, l1_test]
  if: always()
  # Validates L1 results or passes through
```

### Conditional Logic

The workflow uses complex conditional logic to determine which tests to run:

```yaml
# Example: L1 tests skip for specific modes
l1_test:
  if: |
    !github.event.pull_request.draft && 
    needs.detect_changes.outputs.run_mode != 'skeleton' && 
    needs.detect_changes.outputs.run_mode != 'l2_only' &&
    needs.detect_changes.outputs.run_mode != 'l3_only' &&
    needs.detect_changes.outputs.run_mode != 'l4_only' &&
    needs.detect_changes.outputs.run_mode != 'l2_l3' &&
    needs.detect_changes.outputs.run_mode != 'l2_l4' &&
    needs.detect_changes.outputs.run_mode != 'l3_l4'

# Example: L2 tests skip for specific modes
l2_test:
  if: |
    !github.event.pull_request.draft && 
    needs.detect_changes.outputs.run_mode != 'skeleton' && 
    needs.detect_changes.outputs.run_mode != 'l1_only' &&
    needs.detect_changes.outputs.run_mode != 'l3_only' &&
    needs.detect_changes.outputs.run_mode != 'l4_only' &&
    needs.detect_changes.outputs.run_mode != 'l1_l3' &&
    needs.detect_changes.outputs.run_mode != 'l1_l4' &&
    needs.detect_changes.outputs.run_mode != 'l3_l4'

# Example: L3 tests skip for specific modes
L3_Tataplay:
  if: |
    !github.event.pull_request.draft && 
    needs.detect_changes.outputs.run_mode != 'skeleton' && 
    needs.detect_changes.outputs.run_mode != 'l1_only' &&
    needs.detect_changes.outputs.run_mode != 'l2_only' &&
    needs.detect_changes.outputs.run_mode != 'l4_only' &&
    needs.detect_changes.outputs.run_mode != 'l1_l2' &&
    needs.detect_changes.outputs.run_mode != 'l1_l4' &&
    needs.detect_changes.outputs.run_mode != 'l2_l4'

# Example: L4 tests skip for specific modes
L4_Tataplay:
  if: |
    !github.event.pull_request.draft &&
    needs.detect_changes.outputs.run_mode != 'skeleton' &&
    needs.detect_changes.outputs.run_mode != 'l1_only' &&
    needs.detect_changes.outputs.run_mode != 'l2_only' &&
    needs.detect_changes.outputs.run_mode != 'l3_only' &&
    needs.detect_changes.outputs.run_mode != 'l1_l2' &&
    needs.detect_changes.outputs.run_mode != 'l1_l3' &&
    needs.detect_changes.outputs.run_mode != 'l2_l3'
```

## Automatic Workflow Cancellation on PR Merge

When a PR is merged to the main branch, any queued or in-progress workflows for that PR are automatically cancelled. This prevents unnecessary resource consumption from running tests on code that has already been merged.

### How It Works

The `pr_merge_cancellation.yml` workflow:
- **Triggers:** When a PR is closed (`pull_request` event with `closed` type)
- **Condition:** Only runs if `github.event.pull_request.merged == true` (not just closed)
- **Action:** 
  1. Searches for all queued and in-progress workflow runs associated with the merged PR
  2. Cancels each matching workflow run using the GitHub API
  3. Provides a summary of cancelled workflows

### Workflow File

Location: `.github/workflows/pr_merge_cancellation.yml`

### Benefits

1. **Resource Efficiency:** Prevents wasted runner time on workflows for already-merged PRs
2. **Cost Savings:** Reduces unnecessary workflow minutes consumption
3. **Clearer CI/CD Status:** Removes stale workflow runs from the queue
4. **Automatic:** No manual intervention required

### Example

When you merge PR #123:
```
🔍 PR #123 was merged. Checking for queued/in-progress workflows...
📋 Checking queued workflows for PR #123...
  ⏹️  Cancelling queued run ID: 12345678 (Pull Request Workflow)
  ⏹️  Cancelling queued run ID: 12345679 (L3_Tataplay)
📋 Checking in_progress workflows for PR #123...
  ⏹️  Cancelling in_progress run ID: 12345680 (L1_Test)

Summary:
  - Cancelled: 3 workflow run(s)
  - Skipped/Failed: 0 workflow run(s)
✅ Completed cancellation process for PR #123
```

## Future Enhancements

Potential improvements under consideration:

1. **Granular L3 skipping:** Skip specific L3 sub-jobs based on changed operators
2. **Comment-based overrides:** `/test-l3`, `/test-all` commands in PR comments
3. **Caching:** Reuse test artifacts for unchanged components
4. **Matrix optimization:** Dynamically adjust test matrices based on changes
5. **Time-based rules:** Force full runs after X days or Y commits

## Troubleshooting

### Problem: Tests not skipping when expected

**Solution:** Check the changed files list in `detect_changes` job logs. The file patterns may not match expected criteria.

### Problem: Tests skipping when they shouldn't

**Solution:** File an issue. This indicates the detection logic needs refinement for your use case.

### Problem: Workflow validation failed

**Solution:** YAML-only changes still validate syntax. Fix the workflow file issues reported.

## Related Documentation

- [Workflow Analysis](./README_WORKFLOW_ANALYSIS.md)
- [L3 Failure Analysis](./scripts/README_L3_FAILURE_ANALYSIS.md)
- [PR Template](./.github/pull_request_template.md)

## Support

For questions or issues with conditional workflow execution:

1. Check this documentation first
2. Review workflow run logs for your PR
3. File an issue with the workflow run URL and expected behavior
4. Tag the CI/CD team for assistance
