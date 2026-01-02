# L3 Trend Graph and Release Tag Report Improvements

## Overview

This document describes the improvements made to the L3 failure analysis reporting and the Agent evo_mw release workflow's HTML report generation. The changes address three key requirements:

1. **Stacked Bar Charts**: Merge separate pass/fail bars into single stacked bars showing Total, Pass, and Fail counts
2. **Failure Type Graphs**: New graphs showing Intermittent vs Continuous test failures
3. **Enhanced HTML Report**: Comprehensive workflow execution summary with job details

## Changes Implemented

### 1. Stacked Bar Charts for Project Summary

#### Before
- Two separate bars per day per project (one for Pass, one for Fail)
- Required side-by-side comparison to understand total tests
- Cluttered visualization with many bars

#### After
- **Single stacked bar** per day per project
- **Green segment (bottom)**: Pass count with "Pass: N" label
- **Red segment (top)**: Fail count with "Fail: N" label
- **Top label**: Total count "Total: N"
- Cleaner visualization, easier to interpret

#### Code Changes
**File**: `.github/scripts/analyze_l3_workflow_failures.py`

**Function**: `generate_project_summary_bar_chart()`

Key changes:
```python
# Calculate total for each day
totals_data = [passes_data[i] + failures_data[i] for i in range(len(dates))]

# Create stacked bars - Pass at bottom, Fail on top
bars_pass = ax.bar(x, passes_data, width, label='Pass', color='#28a745')
bars_fail = ax.bar(x, failures_data, width, bottom=passes_data, label='Fail', color='#dc3545')

# Add value labels on bars
# Total count on top of bar
for i in x:
    total = totals_data[i]
    if total > 0:
        ax.text(i, total, f'Total: {total}',
               ha='center', va='bottom', fontsize=8, fontweight='bold')

# Pass count in the pass section (green)
for i, bar in enumerate(bars_pass):
    height = bar.get_height()
    if height > 0:
        ax.text(bar.get_x() + bar.get_width()/2., height/2,
               f'Pass: {int(height)}',
               ha='center', va='center', fontsize=7, color='white', fontweight='bold')

# Fail count in the fail section (red)
for i in x:
    fail_count = failures_data[i]
    pass_count = passes_data[i]
    if fail_count > 0:
        y_position = pass_count + (fail_count / 2)
        ax.text(i, y_position, f'Fail: {fail_count}',
               ha='center', va='center', fontsize=7, color='white', fontweight='bold')
```

#### Testing
```bash
cd .github/scripts
python3 test_bar_chart.py --output-dir /tmp --days 7
```

Expected output:
- PNG file created (e.g., `test_project_summary_bar_chart_20260102_073631.png`)
- File size: ~147KB
- Four subplots (one per project: Airtel, Bein, Beinc, Tataplay)
- Each subplot shows 7 days with stacked bars

### 2. Failure Type Analysis Graphs

#### New Feature
Created `generate_failure_type_bar_chart()` function to visualize test failure classification.

#### Graph Details
- **X-axis**: Projects (Airtel, Bein, Beinc, Tataplay)
- **Y-axis**: Number of test failures
- **Bar Groups**: Three bars per project
  - **Orange bar**: New failures (first occurrence in latest run)
  - **Red bar**: Continuous failures (≥3 consecutive failures or ≥80% failure rate)
  - **Yellow bar**: Intermittent failures (other failures)

#### Code Implementation
**File**: `.github/scripts/analyze_l3_workflow_failures.py`

**Function**: `generate_failure_type_bar_chart()`

```python
def generate_failure_type_bar_chart(test_analysis: Dict, 
                                    start_date: str, 
                                    end_date: str,
                                    save_to_file: str = None,
                                    title: str = "Test Failure Types - Intermittent vs Continuous") -> Optional[str]:
    """
    Generate a bar chart showing intermittent vs continuous test failures by project.
    
    Returns:
        Filename of the saved graph, or None if matplotlib is not available
    """
    # Collect failure type counts by project
    for project, targets in test_analysis.items():
        new_count = 0
        continuous_count = 0
        intermittent_count = 0
        
        for target_name, tests in targets.items():
            for test_name, test_info in tests.items():
                if test_info.get("is_new_failure", False):
                    new_count += 1
                elif test_info.get("is_continuous", False):
                    continuous_count += 1
                else:
                    intermittent_count += 1
    
    # Create grouped bars with three colors
    bars1 = ax.bar([i - width for i in x], new_counts, width, label='New', color='#ff9500')
    bars2 = ax.bar(x, continuous_counts, width, label='Continuous', color='#dc3545')
    bars3 = ax.bar([i + width for i in x], intermittent_counts, width, label='Intermittent', color='#ffc107')
```

#### Integration
1. **Markdown Report**: PNG reference added in `generate_report()`
2. **HTML Report**: Base64-encoded PNG embedded in `parse_agent_reports.py`
3. **Workflow**: Artifact upload includes `failure_type_bar_chart_*.png`

### 3. Enhanced HTML Report with Workflow Execution Summary

#### New Section: Agent evo_mw Release Workflow Execution

**File**: `.github/scripts/parse_agent_reports.py`

**Function**: `generate_workflow_execution_summary()`

#### Features

##### 1. Workflow Architecture Diagram
Visual representation of the 6-step workflow execution flow:

1. **Step 1: Collect Workflow Information** (Blue)
   - Validate trigger context
   - Get or create release tag (daily-YYYY-MM-DD)

2. **Step 2: PR Analysis (1 day)** (Orange)
   - Analyze merged PRs from last 24 hours
   - Generate PR analysis report
   - Upload artifacts

3. **Step 3: CodeQL Security Analysis** (Pink)
   - Check for source code changes
   - Run CodeQL analysis (if changes detected)
   - Generate security alert report

4. **Step 4: L3 Daily Test Runs** (Green)
   - L3_Tataplay (HW and vSTB targets)
   - L3_Bein (vSTB targets)
   - L3_Beinc (vSTB targets)
   - L3_Airtel (vSTB targets)
   - Generate consolidated summary

5. **Step 5: L3 Failure Trend Analysis** (Purple)
   - Analyze last 7 days of L3 test results
   - Classify failures (New, Continuous, Intermittent)
   - **Generate Project Summary bar chart (stacked)**
   - **Generate Failure Type bar chart**
   - Upload PNG graphs and markdown report

6. **Step 6: Release Tag Report Generation** (Teal)
   - Download all artifacts
   - Parse and consolidate reports
   - Embed PNG graphs in HTML
   - Generate comprehensive HTML report
   - Send email notification

##### 2. Jobs Summary Table
Complete list of workflow jobs with:
- **Job Name**: Display name in workflow
- **Description**: What the job does
- **Dependencies**: Which jobs must complete before this job runs

Example entries:
| Job Name | Description | Dependencies |
|----------|-------------|--------------|
| Collect Workflow Information | Get/create release tag and validate context | None |
| L3_Tataplay | Run L3 tests for Tataplay | collect_workflow_info |
| L3 Failure Trend Analysis | Analyze 7-day failure trends + generate graphs | collect_workflow_info, l3_daily_summary |
| Release Tag Report | Generate consolidated HTML report and send email | All above jobs |

## Usage

### Running the Analysis

#### Full Analysis (7 days)
```bash
cd .github/scripts
python3 analyze_l3_workflow_failures.py \
  --token $GITHUB_TOKEN \
  --days 7 \
  --branch master \
  --output l3_failure_report_$(date +%Y%m%d).md
```

#### Test Graph Generation
```bash
cd .github/scripts
python3 test_bar_chart.py --output-dir /tmp --days 7
```

### Generated Files

After running `analyze_l3_workflow_failures.py`:

1. **Markdown Report**: `l3_failure_report_YYYYMMDD.md`
   - Comprehensive text report with analysis
   - References to PNG files

2. **Project Summary PNG**: `project_summary_bar_chart_l3_failure_report_YYYYMMDD.png`
   - Stacked bar chart showing daily pass/fail counts
   - One subplot per project

3. **Failure Type PNG**: `failure_type_bar_chart_l3_failure_report_YYYYMMDD.png`
   - Grouped bar chart showing failure classification
   - New, Continuous, Intermittent categories

### HTML Report Integration

The PNG files are automatically:
1. **Uploaded** to GitHub Actions artifacts
2. **Downloaded** by the Release Tag Report job
3. **Embedded** in HTML using base64 encoding
4. **Sent** via email in the HTML report

## Workflow Integration

### Artifact Upload

**File**: `.github/workflows/agent_release_tag_report.yml`

```yaml
- name: Upload L3 Failure Report
  if: always()
  uses: actions/upload-artifact@v4.3.1
  with:
    name: l3-failure-analysis
    path: |
      l3_failure_report_*.md
      project_summary_bar_chart_*.png
      failure_type_bar_chart_*.png    # NEW
    retention-days: 7
    if-no-files-found: warn
```

### HTML Report Generation

**File**: `.github/workflows/agent_release_tag_report.yml`

The `release_tag_report` job:
1. Downloads all artifacts
2. Runs `parse_agent_reports.py` to generate HTML
3. Embeds both PNG files using base64
4. Adds workflow execution summary
5. Sends email with complete HTML report

## Benefits

### 1. Improved Clarity
- **Stacked bars** provide immediate visual understanding of total test counts
- **Failure classification** helps prioritize issues (Continuous > Intermittent > New)
- **Workflow summary** clarifies what the automation does

### 2. Better Decision Making
- Identify which projects have consistent failures
- Understand failure patterns (continuous vs intermittent)
- See complete picture of daily test execution

### 3. Enhanced Communication
- HTML report suitable for stakeholders
- PNG graphs viewable in email clients
- Self-documenting workflow execution flow

## Troubleshooting

### Issue: Matplotlib not available
**Solution**: Install matplotlib
```bash
pip3 install matplotlib
```

### Issue: PNG files not generated
**Check**:
1. Matplotlib installed? `python3 -c "import matplotlib"`
2. Sufficient data? Need at least one project with test results
3. Error messages? Check stderr output from `analyze_l3_workflow_failures.py`

### Issue: PNG not embedded in HTML
**Check**:
1. PNG files in artifacts? Look in `agent_reports/l3_report/`
2. File naming? Must match `*_bar_chart_*.png` pattern
3. Parse script errors? Check workflow logs for `parse_agent_reports.py`

### Issue: Workflow execution summary not showing
**Check**:
1. Using latest `parse_agent_reports.py`?
2. HTML report generation completed?
3. Check workflow logs for errors in report generation step

## Examples

### Stacked Bar Chart
For Tataplay on 2026-01-02:
- Total: 150 (displayed at top)
- Pass: 145 (green segment, 96.7%)
- Fail: 5 (red segment, 3.3%)

### Failure Type Chart
For all projects:
- Airtel: 12 New, 5 Continuous, 18 Intermittent
- Bein: 8 New, 3 Continuous, 12 Intermittent
- Beinc: 10 New, 7 Continuous, 15 Intermittent
- Tataplay: 5 New, 2 Continuous, 8 Intermittent

## Future Enhancements

### Potential Improvements
1. **Artifactory Integration**: Upload PNGs to Artifactory for long-term storage
2. **Interactive Graphs**: HTML5 canvas or SVG for interactive exploration
3. **Historical Trends**: Show week-over-week comparison
4. **Target-Level Graphs**: Drill-down charts for individual test targets
5. **Email Customization**: Different report formats for different stakeholders

## References

- **Original Workflow**: `.github/workflows/agent_release_tag_report.yml`
- **Analysis Script**: `.github/scripts/analyze_l3_workflow_failures.py`
- **HTML Parser**: `.github/scripts/parse_agent_reports.py`
- **Test Script**: `.github/scripts/test_bar_chart.py`
- **Problem Statement**: GitHub workflow run #20643616475

## Change History

| Date | Version | Changes |
|------|---------|---------|
| 2026-01-02 | 1.0 | Initial implementation of all three requirements |

## Contributors

| Name | Role | Date |
|------|------|------|
| GitHub Copilot | Implementation of stacked bar charts, failure type graphs, and HTML enhancements | 2026-01-02 |
| Latramia | Requirements analysis, testing, and review | 2026-01-02 |
