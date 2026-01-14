# evo_mw L3 Metrics

This page provides comprehensive L3 testing metrics and visualizations for the evo_middleware project.

## Overview

The L3 testing framework runs daily automated tests across multiple projects and targets. This page consolidates key metrics, failure analysis, and sanity test status to provide visibility into the health of the middleware.

## 📊 Automated Graph Updates

**NEW: All visualization graphs are automatically uploaded to this wiki!**

Every time the **Agent evo_mw release** workflow runs, the generated PNG graphs are automatically pushed to the wiki repository. You can find them in:

- **Latest graphs**: `images/l3-metrics/latest/` - Always contains the most recent graphs
- **Historical graphs**: `images/l3-metrics/YYYY-MM-DD/` - Date-specific archives for historical analysis

**How to view graphs:**
1. Navigate to the wiki's [images/l3-metrics/latest](images/l3-metrics/latest) directory
2. Or browse historical data by date in `images/l3-metrics/YYYY-MM-DD/`
3. Graphs are automatically updated every time the workflow runs (daily at 11:15 PM IST)

## Daily L3 Test Reports

Daily L3 test reports are generated automatically by the **Agent evo_mw release** workflow and include:

- Test execution results across all projects
- Failure analysis with categorization (New, Continuous, Intermittent)
- Sanity Test Matrix visualizations
- Target-level pass/fail trends
- Email notifications with consolidated HTML reports
- **Automatic upload of all PNG graphs to wiki**

### Accessing Reports

**Wiki Graphs (Recommended):**
- View latest graphs directly in wiki: [images/l3-metrics/latest](images/l3-metrics/latest)
- Browse historical graphs by date: `images/l3-metrics/YYYY-MM-DD/`
- Automatically updated with every workflow run

**Workflow Runs:**
- Navigate to [Actions → Agent evo_mw release](../../actions/workflows/agent_release_tag_report.yml)
- View recent workflow runs to access generated reports and artifacts

**Email Reports:**
- HTML reports are sent daily via email to configured recipients
- Reports include all charts embedded inline for easy viewing

**Artifacts:**
- Test CSV files
- Failure analysis markdown reports
- Chart images (PNG format) - **Also uploaded to wiki**
- Consolidated HTML summary

## Key Visualizations

### 1. Test Failure Ranking Chart

Shows tests ranked by total failure count (highest to lowest), with failures broken down by project.

**Purpose:** Identify the most problematic tests across all projects
**Format:** Horizontal stacked bar chart
**Update Frequency:** Daily

### 2. Target-wise Failure Type Analysis

Categorizes failures by type per target:
- **New Failures** (Purple): Failed in latest run, not in previous runs
- **Continuous Failures** (Red): Failed ≥3 consecutive times or ≥80% rate
- **Intermittent Failures** (Yellow): Other failures

**Purpose:** Understand failure patterns at target level
**Format:** Horizontal stacked bar chart
**Update Frequency:** Daily

### 3. Failure Type Analysis Bar Chart

Shows failure type distribution by project.

**Purpose:** Project-level failure categorization
**Format:** Vertical stacked bar chart
**Update Frequency:** Daily

### 4. Project Summary Bar Chart

Daily pass/fail counts by project over the analysis period.

**Purpose:** Track overall project health trends
**Format:** Vertical stacked bar chart (Green for Pass, Red for Fail)
**Update Frequency:** Daily

### 5. Target Summary Line Charts

Daily test count trends for each project showing Total, Pass, and Fail counts.

**Purpose:** Detailed target-level trend analysis
**Format:** Line charts (Blue=Total, Green=Pass, Red=Fail)
**Update Frequency:** Daily
**Charts:** One per project

### 6. Sanity Test Matrix 🆕

**NEW LINE GRAPH VISUALIZATION**

Shows the relationship between sanity requirements and actual test status for each target.

**Visualization Elements:**
- **🔵 Blue Line (○)**: Sanity requirement (277 tests) - horizontal reference line
- **🟢 Green Line (□)**: Tests Enabled - shows actual enabled tests per target
- **🔴 Red Dots (●)**: Failed Count - larger scatter dots showing failures from last run

**Purpose:** 
- Monitor sanity test compliance (target: 277 tests per target)
- Visualize actual enabled tests vs requirement
- Highlight targets with test failures

**Format:** Line graph with scatter overlay
**Update Frequency:** Daily
**Charts:** One per project (Tataplay, Airtel, Bein, Beinc, etc.)

**Benefits of Line Graph Format:**
- Clearer visualization for comparing multiple targets
- Direct failure visibility (red dots show actual failures)
- Better data accuracy using target-level daily metrics
- Easier to identify targets below sanity requirement threshold

**How to Read the Chart:**
1. **Blue line at 277**: This is the sanity requirement all targets should meet
2. **Green line**: Shows how many tests are currently enabled for each target
   - If green line is below blue line → Target needs more tests enabled
   - If green line meets/exceeds blue line → Target meets sanity requirement
3. **Red dots**: Show the number of failed tests from the last test run
   - Larger dots for easier visibility
   - Only appear for targets that had test runs with failures

**Example Interpretation:**
```
Target: HW_PVRHD_Leo
- Blue line: 277 (requirement)
- Green line: 265 (enabled tests)
- Red dot: 15 (failed tests)

Interpretation: 
- Target is 12 tests short of sanity requirement (277 - 265 = 12)
- Of the 265 enabled tests, 15 failed in the last run
- 250 tests passed (265 - 15 = 250)
```

## Projects Tracked

The following projects are monitored in L3 testing:

- **Tataplay**: Hardware (HW) and virtual STB (vSTB) targets
- **Airtel**: Hardware and vSTB targets (11 vSTB variants)
- **Bein**: Hardware targets
- **Beinc**: Hardware targets

## Failure Classification

Tests failures are classified into three categories:

| Category | Definition | Color Code |
|----------|-----------|------------|
| **New** | Failed in latest run, not in previous runs | 🟣 Purple |
| **Continuous** | Failed ≥3 consecutive times OR ≥80% failure rate | 🔴 Red |
| **Intermittent** | Failed occasionally, doesn't meet continuous criteria | 🟡 Yellow |

## Metrics Retention

- **Workflow Artifacts**: 7-30 days (configurable)
- **Analysis Period**: Last 10 days by default
- **Email Reports**: Stored in recipient mailboxes
- **Chart Images**: Available in workflow artifacts as PNG files

## Report Generation Schedule

The **Agent evo_mw release** workflow runs:

**Scheduled Run:**
- **Time**: 11:15 PM IST (17:45 UTC) daily
- **Trigger**: Automatically after daily release tag creation
- **Scope**: Full L3 test execution + comprehensive analysis

**Manual Trigger:**
- **Access**: Actions → Agent evo_mw release → Run workflow
- **Options**: 
  - Specify a release tag for historical analysis
  - Enable/disable L3 test execution
  - Use master branch for latest changes

## Accessing Historical Data

### Via GitHub Actions
1. Go to [Actions → Agent evo_mw release](../../actions/workflows/agent_release_tag_report.yml)
2. Click on a specific workflow run
3. Scroll to "Artifacts" section
4. Download:
   - `l3-failure-report` - Markdown analysis with charts
   - `consolidated-html-report` - HTML email report
   - `l3-daily-run-reports` - CSV test results

### Via Wiki (NEW)
1. Navigate to [images/l3-metrics/](images/l3-metrics/)
2. Browse historical data by date: `images/l3-metrics/YYYY-MM-DD/`
3. View latest graphs: [images/l3-metrics/latest](images/l3-metrics/latest)
4. All PNG charts are automatically uploaded here with every workflow run

### Via Email
- Daily HTML reports are sent automatically
- Reports include all charts embedded inline
- Searchable by date in email client

## Chart Files

All charts are generated as PNG images and are available in:
- **Wiki repository**: Automatically uploaded to `images/l3-metrics/` (persistent)
- **Workflow artifacts**: Available for 7 days in GitHub Actions artifacts

| Chart Type | Filename Pattern | Format | Wiki Location |
|-----------|------------------|---------|---------------|
| Test Failure Ranking | `test_failure_ranking_chart_*.png` | PNG | ✅ Auto-uploaded |
| Target-wise Failure Type | `target_failure_type_bar_chart_*.png` | PNG | ✅ Auto-uploaded |
| Failure Type Analysis | `failure_type_bar_chart_*.png` | PNG | ✅ Auto-uploaded |
| Project Summary | `project_summary_bar_chart_*.png` | PNG | ✅ Auto-uploaded |
| Target Summary Line | `target_summary_line_chart_<project>.png` | PNG | ✅ Auto-uploaded |
| Target Pass Count Line | `target_pass_count_line_chart_<project>.png` | PNG | ✅ Auto-uploaded |
| **Sanity Test Matrix** | `sanity_test_matrix_<project>.png` | PNG | ✅ Auto-uploaded |

## Configuration

### Analysis Parameters

The L3 failure analysis can be configured via workflow inputs:

- **Analysis Period**: Default 10 days (minimum 5 days recommended)
- **Branch**: Default `master` for latest changes
- **Workflows Analyzed**: 
  - `agent_release_tag_report.yml` (current)
  - `L3_DailyRun.yml` (legacy)

### Sanity Test Requirements

- **Target Requirement**: 277 sanity tests per target
- **Coverage**: All HW and vSTB targets across all projects
- **Validation**: Daily automated checks via Sanity Test Matrix

### Wiki Upload Configuration

- **Automatic Upload**: Enabled by default for all workflow runs
- **Upload Location**: `images/l3-metrics/` in wiki repository
- **Authentication**: Uses `GEN_PAT` secret for wiki repository access
- **Retry Policy**: `continue-on-error: true` - workflow continues even if wiki upload fails

## Troubleshooting

### Graphs Not in Wiki

**Possible Causes:**
1. Wiki repository not initialized (visit wiki page to initialize)
2. `GEN_PAT` secret missing or lacks permissions
3. Wiki upload step failed silently (`continue-on-error: true`)
4. No PNG files generated during workflow run

**Solutions:**
1. Initialize wiki by visiting: https://github.com/synamedia-evo-sw/evo_middleware/wiki
2. Verify `GEN_PAT` secret has `repo` scope and wiki access
3. Check workflow logs for "Upload PNG Graphs to Wiki" step
4. Verify L3 Failure Analysis step completed successfully

### No Sanity Test Matrix Charts

**Possible Causes:**
1. Workflow run failed before chart generation
2. No test data available for the analysis period
3. matplotlib not available in runner environment

**Solutions:**
1. Check workflow logs for errors in "L3 Failure Analysis" job
2. Verify test runs have CSV artifacts with test data
3. Ensure Python dependencies are installed (matplotlib)

### Charts Not Showing in HTML Report

**Possible Causes:**
1. Chart files not found in artifacts
2. HTML parsing/embedding failed
3. File naming pattern mismatch

**Solutions:**
1. Verify artifacts contain PNG files with correct naming
2. Check `parse_agent_reports.py` logs for embedding errors
3. Ensure chart filename matches pattern: `sanity_test_matrix_*.png`

### Incorrect Test Counts

**Possible Causes:**
1. Missing CSV artifacts from test runs
2. Data parsing errors
3. Multiple runs on same date

**Solutions:**
1. Verify L3 test runs completed successfully
2. Check CSV file format matches expected structure
3. Review consolidation logic in analysis script

## Technical Details

### Chart Generation

Charts are generated by `.github/scripts/analyze_l3_workflow_failures.py`:

```python
# Sanity Test Matrix function signature
def generate_sanity_test_matrix(
    project_daily_passes: Dict[str, Dict[str, int]],
    project_daily_failures: Dict[str, Dict[str, int]],
    test_analysis: Dict,
    target_daily_data: Dict,  # Per-target pass/fail data
    start_date: str,
    end_date: str,
    save_to_file: str = None,
    title: str = "Sanity Test Matrix - Tests Enabled vs Sanity Total (277)"
) -> Optional[str]
```

### HTML Embedding

Charts are embedded in HTML reports using base64 encoding:

```python
# From parse_agent_reports.py
with open(sanity_matrix_png_file, 'rb') as img_file:
    img_data = img_file.read()
    img_base64 = base64.b64encode(img_data).decode('utf-8')

html += f'<img src="data:image/png;base64,{img_base64}" ... />'
```

### Data Sources

1. **GitHub Actions API**: Workflow run metadata
2. **Workflow Artifacts**: Test CSV files with pass/fail data
3. **Job Logs**: Additional failure details
4. **Analysis Dictionary**: Aggregated metrics and classifications

## Related Documentation

- [L3 Failure Analysis README](../../.github/scripts/README_L3_FAILURE_ANALYSIS.md)
- [Agent Release Tag Report Flow](../../.github/workflows/RELEASE_TAG_AGENT_FLOW.md)
- [Workflow Improvements Summary](../../.github/workflows/WORKFLOW_IMPROVEMENTS_SUMMARY.md)

## Quick Reference

### View Latest Report
```bash
# Navigate to Actions tab
# → Agent evo_mw release
# → Click latest run
# → View Summary or download artifacts
```

### Trigger Manual Analysis
```bash
# Navigate to Actions tab
# → Agent evo_mw release
# → Run workflow
# → Specify tag (optional) and options
```

### Download Artifacts via CLI
```bash
# Using GitHub CLI
gh run download <run-id> --name l3-failure-report
gh run download <run-id> --name consolidated-html-report
```

## Support

For issues or questions about L3 metrics:

1. Check [Troubleshooting](#troubleshooting) section above
2. Review workflow logs in GitHub Actions
3. Contact the DevOps team or workflow maintainers

---

**Last Updated**: 2026-01-13  
**Workflow**: [Agent evo_mw release](../../actions/workflows/agent_release_tag_report.yml)  
**Analysis Script**: [analyze_l3_workflow_failures.py](../../.github/scripts/analyze_l3_workflow_failures.py)
