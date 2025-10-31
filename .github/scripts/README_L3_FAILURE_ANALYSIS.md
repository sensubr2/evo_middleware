# L3 Workflow Failure Analysis Tool

This tool analyzes the L3_DailyRun workflow to track and categorize test failures across multiple runs.

## Purpose

The script provides:
- Analysis of the last 6 workflow runs (latest + 5 previous days)
- Failure classification into **Intermittent** vs **Continuous** failures
- Results grouped by **Project** (Tataplay, Bein)
- Detailed failure statistics and history

## Requirements

- Python 3.6+
- `requests` library (install with `pip install requests`)
- GitHub Personal Access Token with `repo` scope

## Usage

### Basic Usage

```bash
# Set your GitHub token
export GITHUB_TOKEN="your_github_token_here"

# Run the analysis
python3 .github/scripts/analyze_l3_workflow_failures.py
```

### Save Report to File

```bash
python3 .github/scripts/analyze_l3_workflow_failures.py --output l3_failure_report.md
```

### Analyze Different Time Period

```bash
# Analyze last 10 days instead of 6
python3 .github/scripts/analyze_l3_workflow_failures.py --days 10
```

### All Options

```bash
python3 .github/scripts/analyze_l3_workflow_failures.py \
  --token YOUR_TOKEN \
  --owner synamedia-evo-sw \
  --repo evo_middleware \
  --workflow L3_DailyRun.yml \
  --days 6 \
  --output report.md
```

## Output

The script generates a markdown report with:

1. **Summary**: Total continuous and intermittent failures
2. **Per-Project Analysis**:
   - **Continuous Failures**: Jobs that failed in ≥80% of runs
   - **Intermittent Failures**: Jobs that failed in <80% of runs
3. **Detailed Statistics**:
   - Job name
   - Failure count
   - Total runs
   - Failure rate (%)
   - Recent history (last 5 runs)

### Example Output

```markdown
# L3 Workflow Failure Analysis Report

**Analysis Period:** 2025-10-23 to 2025-10-28
**Total Workflow Runs Analyzed:** 6

## Summary

- **Continuous Failures:** 2 jobs (failed in ≥80% of runs)
- **Intermittent Failures:** 5 jobs (failed in <80% of runs)

## Tataplay Project

### Continuous Failures (2 jobs)

These jobs failed consistently across most runs:

| Job Name | Failure Count | Total Runs | Failure Rate | Recent History |
|----------|---------------|------------|--------------|----------------|
| vSTB_ZapHD_IVY | 6 | 6 | 100.0% | F → F → F → F → F |
| vSTB_ZapHD_Nova | 5 | 6 | 83.3% | F → F → F → P → F |

### Intermittent Failures (3 jobs)

These jobs failed occasionally:

| Job Name | Failure Count | Total Runs | Failure Rate | Recent History |
|----------|---------------|------------|--------------|----------------|
| vSTB_ZapHD_Phoenix1 | 3 | 6 | 50.0% | F → P → F → P → F |
| vSTB_PVRHD_Leo | 2 | 6 | 33.3% | P → F → P → P → F |
```

## Failure Classification

- **Continuous Failure**: A job that failed in ≥80% of the analyzed runs
  - Indicates a persistent issue that needs immediate attention
  - Likely requires code fixes or configuration changes

- **Intermittent Failure**: A job that failed in <80% of the analyzed runs
  - Indicates a flaky test or environment-related issue
  - May require investigation of test stability or infrastructure

## Integration with CI/CD

You can run this script as part of your CI/CD pipeline or as a scheduled job to:
- Track failure trends over time
- Identify which failures need immediate attention
- Monitor test stability across projects

### Example GitHub Actions Workflow

```yaml
name: L3 Failure Analysis

on:
  schedule:
    - cron: '0 9 * * *'  # Run daily at 9 AM UTC
  workflow_dispatch:

jobs:
  analyze:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v3
      
      - name: Set up Python
        uses: actions/setup-python@v4
        with:
          python-version: '3.9'
      
      - name: Install dependencies
        run: pip install requests
      
      - name: Run L3 Failure Analysis
        env:
          GITHUB_TOKEN: ${{ secrets.GITHUB_TOKEN }}
        run: |
          python3 .github/scripts/analyze_l3_workflow_failures.py \
            --output l3_failure_report.md
      
      - name: Upload Report
        uses: actions/upload-artifact@v3
        with:
          name: l3-failure-report
          path: l3_failure_report.md
```

## Troubleshooting

### Authentication Error

If you get an authentication error, ensure:
1. Your GitHub token is valid and not expired
2. The token has `repo` scope
3. The token is properly exported: `export GITHUB_TOKEN="your_token"`

### No Runs Found

If no runs are found:
1. Check the workflow name is correct (default: `L3_DailyRun.yml`)
2. Verify the repository owner and name
3. Ensure there are runs in the specified time period

### Rate Limiting

GitHub API has rate limits:
- Authenticated: 5,000 requests per hour
- Unauthenticated: 60 requests per hour

This script uses authenticated requests, so you should be well within limits.

## Contributing

To improve this tool:
1. Add support for more workflows
2. Enhance failure classification logic
3. Add trend analysis across longer time periods
4. Generate visual charts/graphs
