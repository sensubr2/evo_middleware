# GitHub Actions Runner Cost Monitoring

## Overview

This document describes the GitHub Actions runner cost monitoring system implemented across the evo_middleware repository. The system ensures zero-cost operation by preventing the use of GitHub-hosted runners and enforcing self-hosted runner usage.

## Problem Statement

GitHub Actions charges for workflow execution time on GitHub-hosted runners (ubuntu-latest, macos-latest, windows-latest). To maintain zero operational costs, all workflows must use self-hosted runners.

**Reference:** PR #1507 - GitHub Actions Runner Usage Report

## Solution Architecture

### Three-Layer Monitoring Approach

1. **PR-Time Checks** (`pull_request_workflow.yml`)
   - Runs on every pull request
   - Catches cost issues before merge
   - Blocks PRs that introduce GitHub-hosted runners
   - Position: Early in workflow (after pr_checks)

2. **Daily Monitoring** (`agent_release_tag_report.yml`)
   - Runs daily at 12:30 AM IST
   - Monitors production workflows
   - Alerts team to any cost issues
   - Position: End of workflow (after release_tag_report)

3. **Weekly Analysis** (`workflow_cost_monitor.yml`)
   - Runs weekly on Monday at 9:00 AM IST
   - Provides detailed cost reports
   - Tracks runner distribution trends
   - Standalone scheduled workflow

## Reusable Workflow: check_runner_cost.yml

### Purpose

Scans all workflow files in `.github/workflows/` directory for GitHub-hosted runner usage and fails if any are found.

### Usage

```yaml
jobs:
  check_runner_cost:
    name: Check Runner Cost
    uses: ./.github/workflows/check_runner_cost.yml
    secrets: inherit
```

### Outputs

- `has_github_hosted`: Boolean - true if GitHub-hosted runners found
- `cost_status`: String - "pass" (no cost) or "fail" (has cost)

### Detection Logic

**Scans for patterns:**
- `ubuntu-latest`
- `ubuntu-*` (e.g., ubuntu-22.04)
- `macos-latest`
- `macos-*` (e.g., macos-13)
- `windows-latest`
- `windows-*` (e.g., windows-2022)

**Excludes false positives:**
- Comments (lines starting with `#` or containing `# ... runs-on`)
- Echo statements (lines containing `echo`)
- String literals in backticks (lines containing `` ` ``)

### Behavior

1. **Success (No Cost):**
   - All workflows use self-hosted runners
   - Report shows: "✅ No GitHub-Hosted Runners Detected"
   - Cost status: "pass"
   - Monthly cost: $0
   - Job succeeds

2. **Failure (Has Cost):**
   - One or more workflows use GitHub-hosted runners
   - Report shows: "⚠️ GitHub-Hosted Runners Found (COSTS MONEY)"
   - Lists affected workflows with line numbers
   - Cost status: "fail"
   - **Job fails with exit code 1**
   - **Workflow fails**

### Report Contents

The cost report includes:

1. **Runner Usage Analysis**
   - List of workflows using GitHub-hosted runners
   - Specific line numbers for each occurrence

2. **Runner Type Distribution**
   - Total workflows count
   - Self-hosted runners count (FREE ✓)
   - GitHub-hosted runners count (COSTS MONEY ⚠️)

3. **Self-Hosted Runner Groups**
   - CICD group workflows
   - CICD_HW group workflows
   - EngIT runner workflows

4. **Cost Impact**
   - Current status (Zero Cost or Incurring Costs)
   - Estimated monthly cost per workflow ($5-20)
   - Recommendations for migration

### Artifact

- **Name:** `runner-cost-report-<run_id>`
- **Path:** `runner_usage_report.md`
- **Retention:** 90 days
- **Format:** Markdown

## Integration in Pull Request Workflow

### Configuration

**File:** `.github/workflows/pull_request_workflow.yml`

**Job Definition:**
```yaml
check_runner_cost:
  name: Check Runner Cost
  uses: ./.github/workflows/check_runner_cost.yml
  secrets: inherit
```

**Position:** After `pr_checks` job, before test jobs

### Behavior

- Runs on all PRs (opened, synchronize, reopened)
- **Fails PR if GitHub-hosted runners detected**
- Provides clear error message with fix instructions
- Prevents cost-incurring changes from being merged
- Independent of test execution (runs even if tests skipped)

### Error Message

When GitHub-hosted runners are detected:

```
❌ GitHub-hosted runners detected in workflows!
This workflow incurs costs. Please use self-hosted runners instead.
See the runner cost report artifact for details.

To fix: Change 'runs-on: ubuntu-latest' to 'runs-on: { group: CICD }' or 'runs-on: EngIT'
```

## Integration in Daily Workflow

### Configuration

**File:** `.github/workflows/agent_release_tag_report.yml`

**Job Definition:**
```yaml
check_runner_cost:
  name: Check Runner Cost
  needs: [release_tag_report]
  uses: ./.github/workflows/check_runner_cost.yml
  if: always() && needs.release_tag_report.result != 'cancelled'
  secrets: inherit
```

**Position:** Last job in workflow (after release_tag_report)

### Behavior

- Runs daily after all other jobs complete
- Uses `always()` to run even if other jobs fail
- **Fails daily workflow if cost issues detected**
- Alerts team to cost problems in production
- Does not block report generation (runs after report completes)

## Self-Hosted Runner Usage

### Recommended Patterns

**Pattern 1: Runner Group (Preferred)**
```yaml
runs-on:
  group: CICD
```

**Pattern 2: Runner Group with Hardware**
```yaml
runs-on:
  group: CICD_HW
```

**Pattern 3: Named Runner**
```yaml
runs-on: EngIT
```

### Available Runner Groups

1. **CICD**
   - Purpose: General CI/CD tasks
   - Capabilities: Build, test, analysis
   - Cost: FREE ✓
   
2. **CICD_HW**
   - Purpose: Hardware-specific testing
   - Capabilities: Hardware integration tests
   - Cost: FREE ✓
   
3. **EngIT**
   - Purpose: Engineering infrastructure tasks
   - Capabilities: General purpose execution
   - Cost: FREE ✓

## Cost Status by Workflow

### Workflows with GitHub-Hosted Runners (as of 2026-02-23)

These workflows currently use GitHub-hosted runners and will cause the cost check to fail:

1. **L4_astro.yml**
   - Line 18: `runs-on: ubuntu-latest`
   - Context: Placeholder job (actual jobs disabled)
   - Fix: Change to `runs-on: { group: CICD }`

2. **L4_bein.yml**
   - Line 18: `runs-on: ubuntu-latest`
   - Context: Placeholder job (actual jobs disabled)
   - Fix: Change to `runs-on: { group: CICD }`

3. **workflow_yaml_validation.yml**
   - Line 21: `runs-on: ubuntu-latest`
   - Context: YAML validation job
   - Fix: Change to `runs-on: { group: CICD }`

### Action Required

To pass cost checks, these workflows must be updated to use self-hosted runners.

## Testing and Validation

### Validate Workflows

```bash
# Validate the cost check workflow
python3 .github/scripts/validate_workflows.py --file .github/workflows/check_runner_cost.yml

# Validate PR workflow integration
python3 .github/scripts/validate_workflows.py --file .github/workflows/pull_request_workflow.yml

# Validate Daily workflow integration
python3 .github/scripts/validate_workflows.py --file .github/workflows/agent_release_tag_report.yml
```

### Manual Testing

```bash
# Run cost check locally (requires repo checkout)
cd .github/workflows
grep -l "runs-on.*ubuntu-latest" *.yml
```

### Test Scenarios

1. **No GitHub-hosted runners:**
   - Expected: Cost check passes ✓
   - Cost: $0/month

2. **One GitHub-hosted runner:**
   - Expected: Cost check fails ❌
   - Workflow fails with error message
   - Cost report artifact uploaded

3. **Multiple GitHub-hosted runners:**
   - Expected: Cost check fails ❌
   - Report lists all offending workflows
   - Each workflow shown with line numbers

## Maintenance

### Adding Cost Check to New Workflows

When creating a new workflow:

```yaml
jobs:
  # ... other jobs ...
  
  check_runner_cost:
    name: Check Runner Cost
    needs: [previous_jobs]  # Optional
    uses: ./.github/workflows/check_runner_cost.yml
    if: always()  # Run even if other jobs fail
    secrets: inherit
```

### Monitoring Cost Trends

1. **Daily:** Check agent_release_tag_report workflow results
2. **Weekly:** Review workflow_cost_monitor reports
3. **Per PR:** Developers notified immediately if cost issues

### Updating Detection Logic

To modify what's detected as a cost issue:

**File:** `.github/workflows/check_runner_cost.yml`

**Detection patterns:** Lines 52-68
```bash
for pattern in "ubuntu-latest" "ubuntu-" "macos-latest" "macos-" "windows-latest" "windows-"; do
  # ... detection logic ...
done
```

**False positive exclusions:** Line 55
```bash
if grep "runs-on.*$pattern" "$file" | grep -v "echo\|#.*runs-on\|\`" | grep -q .; then
```

## Benefits

1. **Zero-Cost Operation**
   - Prevents GitHub-hosted runner usage
   - Maintains $0/month operational cost
   - Protects against unexpected charges

2. **Automated Enforcement**
   - No manual review needed
   - Immediate feedback to developers
   - Blocks cost-incurring changes at PR time

3. **Visibility**
   - Clear reports on runner usage
   - Trend analysis over time
   - Audit trail (90-day artifact retention)

4. **Developer Experience**
   - Clear error messages
   - Actionable fix instructions
   - Fast feedback loop

## Related Files

- `.github/workflows/check_runner_cost.yml` - Reusable cost check workflow
- `.github/workflows/pull_request_workflow.yml` - PR workflow with cost check
- `.github/workflows/agent_release_tag_report.yml` - Daily workflow with cost check
- `.github/workflows/workflow_cost_monitor.yml` - Weekly cost monitoring
- `.github/workflows/WORKFLOW_IMPROVEMENTS_SUMMARY.md` - Implementation details
- `.github/agents/workflow-agent.md` - Workflow agent instructions

## References

- **PR #1507:** GitHub Actions Runner Usage Report
- **Implementation Date:** 2026-02-23
- **Version:** 1.0

---

**Maintained by:** Workflow Agent Team
**Last Updated:** 2026-02-23
