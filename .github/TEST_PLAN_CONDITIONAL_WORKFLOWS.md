# Test Plan for Conditional Workflow Execution

This document outlines how to test and verify the conditional workflow execution feature.

## Prerequisites

- Access to create PRs in the repository
- Ability to view GitHub Actions workflow runs
- Test branch with the conditional workflow changes

## Test Scenarios

### Scenario 1: YAML-Only Changes (Skeleton Mode)

**Objective:** Verify that only workflow YAML changes trigger skeleton mode

**Steps:**
1. Create a new branch from master
2. Modify only workflow files:
   ```bash
   # Example: Add a comment to a workflow file
   echo "# Updated comment" >> .github/workflows/L1.yml
   git add .github/workflows/L1.yml
   git commit -m "test: Update workflow comment"
   git push
   ```
3. Create a PR from the branch

**Expected Results:**
- `detect_changes` job shows: `🎯 Run Mode: SKELETON - YAML-only changes detected`
- PR checks (template, Cppcheck): ✅ Run
- L1 test job: ⏭️ Skipped
- L2 test job: ⏭️ Skipped
- L3 test jobs: ⏭️ Skipped
- L4 test job: ⏭️ Skipped
- All validation jobs (L1, L2, L3, L4): ✅ Pass (with skip message)
- Total run time: < 5 minutes

### Scenario 2: L1 Test Changes Only

**Objective:** Verify that L1 test changes run only L1/L2 tests

**Steps:**
1. Create a new branch from master
2. Modify only L1 test files:
   ```bash
   # Example: Update an L1 test
   echo "// Test update" >> evo_tools/L1Tests/tests/AppEngine/periodicrebootTest.cpp
   git add evo_tools/L1Tests/
   git commit -m "test: Update L1 test"
   git push
   ```
3. Create a PR from the branch

**Expected Results:**
- `detect_changes` job shows: `🎯 Run Mode: L1 ONLY - Only L1 test changes detected`
- PR checks: ✅ Run
- L1 test job: ✅ Run
- L2 test job: ✅ Run
- L3 test jobs: ⏭️ Skipped
- L4 test job: ⏭️ Skipped
- L3 and L4 validation jobs: ✅ Pass (with skip message)
- Run time: ~30% of full run

### Scenario 3: L3 Test Changes Only

**Objective:** Verify that L3 test changes run only L3/L4 tests

**Steps:**
1. Create a new branch from master
2. Modify only L3-related files:
   ```bash
   # Example: Update a Jenkins trigger script
   echo "# Script update" >> .github/scripts/trigger_jenkins.py
   git add .github/scripts/trigger_jenkins.py
   git commit -m "test: Update Jenkins trigger script"
   git push
   ```
3. Create a PR from the branch

**Expected Results:**
- `detect_changes` job shows: `🎯 Run Mode: L3 ONLY - Only L3 test changes detected`
- PR checks: ✅ Run
- L1 test job: ⏭️ Skipped
- L2 test job: ⏭️ Skipped
- L3 test jobs: ✅ Run
- L4 test job: ✅ Run
- L1 and L2 validation jobs: ✅ Pass (with skip message)
- Run time: ~50% of full run

### Scenario 4: Mixed Changes (Full Run)

**Objective:** Verify that code changes trigger full test suite

**Steps:**
1. Create a new branch from master
2. Modify core code and tests:
   ```bash
   # Example: Update core code
   echo "// Code update" >> core/player/src/player.cpp
   echo "// Test update" >> evo_tools/L1Tests/tests/player/playerTest.cpp
   git add core/ evo_tools/
   git commit -m "feat: Update player and tests"
   git push
   ```
3. Create a PR from the branch

**Expected Results:**
- `detect_changes` job shows: `🎯 Run Mode: FULL - Running all tests`
- PR checks: ✅ Run
- L1 test job: ✅ Run
- L2 test job: ✅ Run
- L3 test jobs: ✅ Run
- L4 test job: ✅ Run
- All validation jobs: ✅ Run and validate results
- Run time: 100% (normal full run)

### Scenario 5: Documentation Only

**Objective:** Verify documentation changes trigger full run (safe default)

**Steps:**
1. Create a new branch from master
2. Modify only documentation:
   ```bash
   echo "## New section" >> README.md
   git add README.md
   git commit -m "docs: Update README"
   git push
   ```
3. Create a PR from the branch

**Expected Results:**
- `detect_changes` job shows: `🎯 Run Mode: FULL - Running all tests`
- All tests run (safe default for documentation changes)

### Scenario 6: Multiple File Types

**Objective:** Verify complex change detection

**Steps:**
1. Create a new branch from master
2. Modify multiple file types:
   ```bash
   # YAML + L1 tests
   echo "# Comment" >> .github/workflows/L1.yml
   echo "// Test" >> evo_tools/L1Tests/tests/AppEngine/periodicrebootTest.cpp
   git add .github/ evo_tools/
   git commit -m "test: Update workflow and L1 tests"
   git push
   ```
3. Create a PR from the branch

**Expected Results:**
- `detect_changes` job shows: `🎯 Run Mode: L1 ONLY`
- L1/L2 tests run, L3/L4 tests skipped
- Rationale: L1 tests changed, no core code or L3 changes

## Verification Checklist

For each test scenario, verify:

- [ ] `detect_changes` job outputs correct run mode
- [ ] Changed files list is accurate in job logs
- [ ] Correct jobs are executed/skipped
- [ ] Skipped jobs show skip message in logs
- [ ] Validation jobs pass appropriately
- [ ] No false failures from dependency checks
- [ ] Workflow completes successfully
- [ ] PR status checks are all green

## Debugging

If tests don't behave as expected:

1. **Check `detect_changes` job logs:**
   - View "Changed files" output
   - Verify file patterns match expectations
   - Check run mode determination logic

2. **Check individual job logs:**
   - Look for "skipped due to X run mode" messages
   - Verify conditional logic evaluation

3. **Review file patterns:**
   - Ensure changed files match detection patterns
   - Check for edge cases (e.g., renamed files, submodules)

## Performance Benchmarks

Record baseline times for future comparison:

| Run Mode | Expected Time | Actual Time | Savings |
|----------|---------------|-------------|---------|
| Full     | ~60 min       |             | 0%      |
| L1 Only  | ~20 min       |             | ~67%    |
| L3 Only  | ~30 min       |             | ~50%    |
| Skeleton | ~3 min        |             | ~95%    |

## Regression Testing

After confirming all scenarios work:

1. Merge the feature to master
2. Monitor subsequent PRs for:
   - Unexpected skips
   - Unexpected full runs
   - False positive/negative detections
3. Collect feedback from developers
4. Adjust file patterns if needed

## Known Limitations

Document any discovered limitations:

1. **Renamed files:** May not be detected correctly by simple diff
2. **Submodule changes:** Treated as code changes (full run)
3. **Binary files:** Counted in change detection
4. **Case sensitivity:** File patterns are case-sensitive

## Success Criteria

The implementation is successful if:

- ✅ All test scenarios produce expected results
- ✅ No false negatives (skipping tests that should run)
- ✅ Clear skip messages in logs
- ✅ Time savings match expectations
- ✅ No workflow validation failures
- ✅ Developer feedback is positive

## Rollback Plan

If issues are discovered:

1. Revert the commit introducing conditional execution
2. Create hotfix PR
3. Investigate and fix issues
4. Re-test all scenarios
5. Redeploy with fixes

## Future Test Cases

Consider adding tests for:

- [ ] Comment-based overrides (e.g., `/test-all`)
- [ ] Manual workflow triggers
- [ ] Scheduled runs vs. PR runs
- [ ] Fork PRs vs. branch PRs
- [ ] Merge conflict scenarios
