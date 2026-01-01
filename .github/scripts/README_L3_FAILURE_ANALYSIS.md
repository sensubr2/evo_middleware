# L3 Workflow Failure Analysis Tool

This tool analyzes the L3_DailyRun workflow to track and categorize test failures across multiple runs with both job-level and test-level details.

## Purpose

The script provides:
- Analysis of all workflow runs in the last 6 days (not limited to 6 runs)
- **Job-level failure tracking** with classification into **Intermittent** vs **Continuous** failures
- **Test-level failure analysis** by fetching and parsing workflow artifacts
- Results grouped by **Project** (Tataplay, Bein, Beinc, Airtel) and **Target Type** (HW, vSTB)
- Executive summary with comprehensive statistics
- Detailed failure history and patterns

## Features

### Job-Level Analysis
- Track which jobs (targets) are failing
- Classify failures as Continuous (≥80% failure rate) or Intermittent (<80% failure rate)
- Show failure history and trends

### Test-Level Analysis (New!)
- Fetch test results from workflow artifacts (CSV files)
- Parse individual test failures for each target
- Track which specific tests are failing continuously vs intermittently
- Provide drill-down details for each failed job

### Visual Charts and Graphs
- **Project Summary Bar Chart**: Visual representation of pass/fail test counts by project and day using matplotlib
  - Color-coded bars (Green=Pass, Red=Fail) for easy trend identification
  - Grouped by project with daily breakdowns
  - Exported as PNG file for inclusion in reports and emails
- **Project Failure Trends**: ASCII bar charts showing daily failure counts by project

### Structured Reporting
- **Executive Summary**: Overview of all failures at job and test levels
- **Project-based grouping**: Tataplay, Bein, Beinc, Airtel
- **Target Type grouping**: HW (hardware) vs vSTB (virtual set-top box)
- **Hierarchical view**: Project → Target Type → Job → Tests
- **Project Summary Table**: Consolidated view of total tests, passes, and failures by project

## Requirements

- Python 3.6+
- `requests` library (install with `pip install requests`)
- `matplotlib` library (optional, for bar chart generation - install with `pip install matplotlib`)
  - If matplotlib is not available, the script will skip chart generation and display a warning
  - Charts enhance visualization but are not required for core analysis functionality

**Authentication:**
- When running inside a GitHub Actions workflow, the default `GITHUB_TOKEN` already has the required `actions:read` scope—no additional configuration is needed.
- When running locally or outside of GitHub Actions, use a GitHub Personal Access Token (PAT) with `repo` and `actions:read` scopes.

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

The script generates a comprehensive markdown report with:

### 1. Executive Summary
- Total jobs with failures (continuous and intermittent)
- Total tests with failures (continuous and intermittent)
- High-level statistics
- **Project Summary Table**: Aggregated view of all projects with total tests, passes, failures, and breakdown by type (new, continuous, intermittent)

### 2. Project Summary Bar Chart (NEW!)
When matplotlib is available, the script generates a visual bar chart showing:
- Daily pass/fail test counts by project
- Color-coded bars (Green=Pass, Red=Fail)
- Multiple subplots, one for each project
- Saved as `project_summary_bar_chart_<report_name>.png`
- Automatically embedded in HTML email reports using base64 encoding

**Integration with Workflow:**
- The PNG file is uploaded to GitHub Actions artifacts along with the markdown report
- The `parse_agent_reports.py` script automatically detects and embeds the chart in HTML emails
- Images are encoded as base64 data URIs for inline embedding (no external dependencies)

### 3. Project-Level Analysis
For each project (Tataplay, Bein, Beinc, Airtel):

#### Summary by Target Type
- Table showing number of targets, continuous failures, and intermittent failures per target type (HW, vSTB)

#### Detailed Failures by Target Type
For each target type:

**Continuous Job Failures**:
- Jobs that failed in ≥80% of runs
- Failure statistics (count, rate, history)
- **Failure Type**: Indicates whether failures are due to Build, Tests, Job infrastructure, or Unknown
- **Test-level details**: Individual tests that are failing within each job
  - Continuous test failures (≥80% failure rate)
  - Intermittent test failures (<80% failure rate)

**Intermittent Job Failures**:
- Jobs that failed in <80% of runs
- Failure statistics and history
- **Failure Type**: Indicates whether failures are due to Build, Tests, Job infrastructure, or Unknown
- **Test-level details**: Which tests failed and how often

### 3. Legend
- Explanation of symbols and classifications

### Example Output

```markdown
# L3 Workflow Failure Analysis Report

**Analysis Period:** 2025-10-23 to 2025-10-28
**Total Workflow Runs Analyzed:** 6

## 📊 Executive Summary

### Job-Level Failures

- **Total Jobs with Failures:** 8
- **Continuous Job Failures:** 2 (failed in ≥80% of runs)
- **Intermittent Job Failures:** 6 (failed in <80% of runs)

### Test-Level Failures

- **Total Tests with Failures:** 15
- **Continuous Test Failures:** 5 (failed in ≥80% of runs)
- **Intermittent Test Failures:** 10 (failed in <80% of runs)

---

## Tataplay Project

### Summary by Target Type

| Target Type | Total Targets | Continuous Failures | Intermittent Failures |
|-------------|---------------|---------------------|----------------------|
| vSTB | 6 | 2 | 4 |

### vSTB Targets

#### Continuous Job Failures (2 targets)

| Target Name | Failure Count | Total Runs | Failure Rate | Failure Type | Recent History |
|-------------|---------------|------------|--------------|--------------|----------------|
| L3_Tataplay_vSTB_ZapHD | 5 | 6 | 83.3% | Tests | F → F → P → F → F |
| L3_Tataplay_vSTB_PVR | 5 | 6 | 83.3% | Build | F → F → F → F → P |
| vSTB_ZapHD_IVY | 6 | 6 | 100.0% | F → F → F → F → F |
| vSTB_ZapHD_Nova | 5 | 6 | 83.3% | F → F → F → P → F |

**Test Failures for vSTB_ZapHD_IVY:**

*Continuous Test Failures (3):*
- `TestCase_VideoPlayback_1080p` - Failed 6/6 runs (100.0%)
- `TestCase_AudioSync_Dolby` - Failed 6/6 runs (100.0%)
- `TestCase_EPG_Navigation` - Failed 5/6 runs (83.3%)

*Intermittent Test Failures (2):*
- `TestCase_ChannelChange_Speed` - Failed 3/6 runs (50.0%)
- `TestCase_Recording_Basic` - Failed 2/6 runs (33.3%)

#### Intermittent Job Failures (4 targets)

| Target Name | Failure Count | Total Runs | Failure Rate | Recent History |
|-------------|---------------|------------|--------------|----------------|
| vSTB_ZapHD_Phoenix1 | 3 | 6 | 50.0% | F → P → F → P → F |
| vSTB_PVRHD_Leo | 2 | 6 | 33.3% | P → F → P → P → F |

**Test Failures for vSTB_ZapHD_Phoenix1:**

- `TestCase_VideoPlayback_4K` (Intermittent) - Failed 3/6 runs (50.0%)
- `TestCase_Subtitle_Display` (Intermittent) - Failed 2/6 runs (33.3%)
```

## Failure Classification

### Continuous Failure
- **Definition**: A job or test that failed in ≥80% of the analyzed runs
- **Indicates**: A persistent issue that needs immediate attention
- **Action Required**: High priority - likely requires code fixes or configuration changes
- **Examples**: 
  - 100% failure rate: Complete blocker
  - 80-99% failure rate: Critical issue

### Intermittent Failure
- **Definition**: A job or test that failed in <80% of the analyzed runs
- **Indicates**: A flaky test, race condition, or environment-related issue
- **Action Required**: Medium priority - investigate patterns and improve test stability
- **Examples**:
  - 50-79% failure rate: Significant instability
  - 20-49% failure rate: Flaky test or environment issue
  - <20% failure rate: Minor flakiness, monitor

## How Test-Level Analysis Works

1. **Artifact Fetching**: For each workflow run, the script fetches all artifacts uploaded during that run
2. **CSV Parsing**: Looks for CSV files in artifacts with names containing 'summary' and 'csv', or artifacts ending with '-reports' (e.g., `l3-daily-run-reports` from L3_DailyRun workflow)
3. **Test Extraction**: Parses the "Failure Details" column which contains semicolon-separated test names
4. **Tracking**: Tracks each test failure across multiple runs to calculate failure rates
5. **Classification**: Classifies each test as Continuous (≥80%) or Intermittent (<80%) based on failure rate

### CSV Format Expected

The script expects CSV files with the following structure (as generated by the L3 workflows):

```csv
Project,Target Type,Target Name,Build,Total,Passed,Failed,Pass %,Fail %,Failure Details
Tataplay,vSTB,vSTB_ZapHD_IVY,✅,50,45,5,90.00%,10.00%,"TestCase_VideoPlayback_1080p;TestCase_AudioSync_Dolby"
```

> **Note:** The script only parses and uses the `Total`, `Passed`, and `Failed` columns from the CSV. The `Pass %` and `Fail %` columns are ignored by the parsing logic and are included in the example for completeness only.

### Artifact Requirements

Test-level analysis requires workflow runs to upload artifacts containing CSV summary files:
- **Artifact naming**: Must contain both 'summary' AND 'csv' in the name, OR end with '-reports' (e.g., `l3-daily-run-reports`)
- **CSV format**: Must include columns: Project, Target Type, Target Name, Total, Passed, Failed, Failure Details
- **L3_DailyRun compatibility**: The L3_DailyRun workflow already uploads compatible artifacts as `l3-daily-run-reports` - test-level analysis will work automatically for these runs

## Integration with CI/CD

The script is automatically run daily via GitHub Actions (see `.github/workflows/agent_evpl3_reportcheck.yml`):
- **Schedule**: Daily at 6:00 AM IST (00:30 UTC)
- **Manual Trigger**: Available via workflow_dispatch
- **Artifacts**: Report is uploaded with 30-day retention
- **Alerts**: Warns if continuous failures are detected

### Example GitHub Actions Usage

```yaml
- name: Run L3 Failure Analysis
  env:
    GITHUB_TOKEN: ${{ secrets.GITHUB_TOKEN }}
  run: |
    python3 .github/scripts/analyze_l3_workflow_failures.py \
      --days 6 \
      --output l3_failure_report.md
```

## Understanding the Reports

### For Continuous Failures

**What to Do:**
1. Review recent code changes
2. Check job logs for error details
3. Look at specific test failures to identify root cause
4. Reproduce locally if possible
5. Create high-priority bug tickets
6. Assign to appropriate team
7. Track until resolved

**Questions to Ask:**
- When did this start failing?
- What changed around that time?
- Is it failing in the same way each time?
- Which specific tests are always failing?
- Is it blocking other work?

### For Intermittent Failures

**What to Do:**
1. Look for patterns in failures (specific tests, conditions)
2. Check for timing/race conditions
3. Review test implementation
4. Investigate environment issues
5. Consider test stability improvements
6. Monitor frequency trends

**Questions to Ask:**
- Under what conditions does it fail?
- Is there a pattern to the failures?
- Are specific tests intermittently failing?
- Are there timing dependencies?
- Could it be environment-related?

## Troubleshooting

### Authentication Error

If you get an authentication error, ensure:
1. Your GitHub token is valid and not expired
2. The token has `repo` and `actions:read` scopes
3. The token is properly exported: `export GITHUB_TOKEN="your_token"`

### No Runs Found

If no runs are found:
1. Check the workflow name is correct (default: `L3_DailyRun.yml`)
2. Verify the repository owner and name
3. Ensure there are runs in the specified time period

### No Test-Level Data

If test-level data is not showing:
1. Verify that workflow runs are uploading CSV summary artifacts
2. Check that the artifact names contain "summary" or "csv"
3. Ensure the CSV format matches the expected structure
4. Check artifact retention period (artifacts may have expired)

### Rate Limiting

GitHub API has rate limits:
- Authenticated: 5,000 requests per hour
- Unauthenticated: 60 requests per hour

This script uses authenticated requests and is designed to stay well within limits. However, if analyzing many runs or runs with many artifacts, you may approach the limit.

## Best Practices

1. **Regular Analysis**: Run the tool daily or before key milestones to track trends
2. **Prioritization**: Focus on continuous failures first, especially those with high failure rates
3. **Root Cause Analysis**: Use test-level details to identify specific failing functionality
4. **Team Communication**: Share reports with relevant project teams for action
5. **Trend Tracking**: Compare reports over time to see if situations are improving
6. **Action Items**: Convert findings into concrete bug tickets and tasks

## Contributing

To enhance this tool:
1. Add support for more project types
2. Improve test failure parsing for different test frameworks
3. Add visualization/charts for trends
4. Integrate with bug tracking systems
5. Add email/Slack notifications for critical failures

## See Also

- `.github/scripts/consolidate_reports.py` - Consolidates test reports for PR workflows
- `.github/scripts/generate_summary.py` - Generates test summaries from XML results
- `.github/workflows/L3_DailyRun.yml` - Main L3 daily workflow
- `.github/workflows/agent_evpl3_reportcheck.yml` - Failure analysis workflow
