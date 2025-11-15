# Quick Start Guide: L3 Workflow Failure Analysis

This guide shows how to quickly analyze L3 workflow failures.

## Prerequisites

1. **Python 3.6+** installed
2. **GitHub Personal Access Token** with `repo` scope
   - Generate at: https://github.com/settings/tokens
   - Select the `repo` scope (Full control of private repositories)

## Quick Start

### Step 1: Install Dependencies

```bash
pip install requests
```

### Step 2: Set Your GitHub Token

```bash
export GITHUB_TOKEN="ghp_your_token_here"
```

### Step 3: Run the Analysis

```bash
cd /path/to/evo_middleware

# Basic analysis (last 6 days)
python3 .github/scripts/analyze_l3_workflow_failures.py

# Save report to file
python3 .github/scripts/analyze_l3_workflow_failures.py --output report.md

# Analyze different time period (e.g., 10 days)
python3 .github/scripts/analyze_l3_workflow_failures.py --days 10 --output report.md
```

## Understanding the Output

The script will:
1. Fetch workflow runs from the L3_DailyRun workflow
2. Analyze each job's failure rate
3. Categorize failures as:
   - **Continuous** (≥80% failure rate) - needs immediate attention
   - **Intermittent** (<80% failure rate) - may be flaky tests or environment issues

### Example Output

```markdown
# L3 Workflow Failure Analysis Report

**Analysis Period:** 2025-10-23 to 2025-10-28
**Total Workflow Runs Analyzed:** 6

## Summary
- **Continuous Failures:** 3 jobs (failed in ≥80% of runs)
- **Intermittent Failures:** 8 jobs (failed in <80% of runs)

## Tataplay Project

### Continuous Failures (2 jobs)
| Job Name | Failure Count | Total Runs | Failure Rate | Recent History |
|----------|---------------|------------|--------------|----------------|
| vSTB_ZapHDHEVC_IVY | 6 | 6 | 100.0% | F → F → F → F → F |
...
```

See [EXAMPLE_OUTPUT.md](EXAMPLE_OUTPUT.md) for a complete example.

## Common Use Cases

### 1. Daily Health Check

Run every morning to see overnight failures:

```bash
python3 .github/scripts/analyze_l3_workflow_failures.py \
  --output reports/l3_$(date +%Y%m%d).md
```

### 2. Weekly Summary

Analyze a full week of data:

```bash
python3 .github/scripts/analyze_l3_workflow_failures.py \
  --days 7 \
  --output weekly_report.md
```

### 3. Before Release

Check stability before a release:

```bash
python3 .github/scripts/analyze_l3_workflow_failures.py \
  --days 14 \
  --output pre_release_stability.md
```

## Automated Reporting with GitHub Actions

We've included a workflow file that runs automatically:

1. **Schedule**: Runs daily at 6:00 AM UTC (11:30 AM IST)
2. **On-Demand**: Can be triggered manually via workflow_dispatch
3. **Output**: Generates report and uploads as artifact

See `.github/workflows/agent_evpl3_reportcheck.yml`

To enable:
1. The workflow file is already in the repository
2. It will run automatically using the repository's `GITHUB_TOKEN`
3. Reports are saved as artifacts for 30 days

## Interpreting Results

### Continuous Failures (Priority: High)

These jobs are consistently failing and need immediate investigation:

- **100% failure rate**: Complete blocker, feature is broken
- **80-99% failure rate**: Critical issue, needs urgent fix

**Action Items:**
1. Review recent code changes
2. Check for infrastructure issues
3. Examine test logs for root cause
4. Create bug tickets with high priority

### Intermittent Failures (Priority: Medium)

These jobs fail occasionally:

- **50-79% failure rate**: Significant instability, needs attention
- **20-49% failure rate**: Flaky test or environment issue
- **<20% failure rate**: Minor flakiness, monitor

**Action Items:**
1. Check for race conditions in tests
2. Review test timeouts
3. Investigate environment-specific issues
4. Consider quarantining flaky tests

## Troubleshooting

### "Error: GitHub token is required"

Solution: Export your token before running:
```bash
export GITHUB_TOKEN="your_token_here"
```

### "No workflow runs found"

Possible causes:
- Workflow hasn't run in the specified time period
- Wrong workflow name (should be `L3_DailyRun.yml`)
- Repository owner/name incorrect

### Rate Limiting

If you hit rate limits:
- Wait an hour (authenticated: 5,000 requests/hour)
- Reduce the number of days analyzed
- Use a different token

## Advanced Usage

### Compare Multiple Time Periods

```bash
# Last week
python3 .github/scripts/analyze_l3_workflow_failures.py \
  --days 7 --output last_week.md

# This week
python3 .github/scripts/analyze_l3_workflow_failures.py \
  --days 7 --output this_week.md

# Compare the reports to see trends
```

### Filter by Project

The script automatically groups by project. To focus on one project, you can grep the output:

```bash
python3 .github/scripts/analyze_l3_workflow_failures.py | grep -A 50 "Tataplay Project"
```

## Getting Help

For more details, see:
- [README_L3_FAILURE_ANALYSIS.md](README_L3_FAILURE_ANALYSIS.md) - Full documentation
- [EXAMPLE_OUTPUT.md](EXAMPLE_OUTPUT.md) - Sample output
- Script source: `analyze_l3_workflow_failures.py`

## Contributing

Suggestions for improvements:
- Add trend analysis over longer periods
- Generate visual charts
- Compare against historical baselines
- Add email notifications for critical failures
- Support for multiple workflows
