# L3 Failure Visualization Improvements

## Overview
This document describes the visualization improvements made to the L3 failure analysis reporting system.

## Problem Statement
Based on GitHub Actions workflow failure analysis ([Run #20654210495](https://github.com/synamedia-evo-sw/evo_middleware/actions/runs/20654210495/job/59313472568)), two requirements were identified:

### Requirement 1: Consolidate Failure Type Bars
**Original Issue:**
> "failure type currently has 3 bars for new, continuous and intermittent - keep them in one bar with different colour"

**Problem:** The failure type chart displayed 3 separate bars per project, making it harder to see the total failure count at a glance.

### Requirement 2: Add Test-Wise Failure Ranking
**Original Issue:**
> "Create new graph test wise to show highest failure count to lowest, each bar showing count of tests failure w.r.t project. ex: if test 1 failed 10 times in bein and 15 times in 25 represent that in single bar with different colour for project and label with count correctly. Add this in artifactory and HTML report"

**Problem:** No visualization showing which specific tests are failing most frequently across different projects.

---

## Solution

### 1. Stacked Failure Type Bar Chart

#### Before:
```
Project: Tataplay
[New: 5]  [Continuous: 8]  [Intermittent: 2]
   🟠         🔴               🟡
(3 separate bars side-by-side)
```

#### After:
```
Project: Tataplay
┌─────────────────────────┐
│ Intermittent: 2  🟡    │
├─────────────────────────┤
│ Continuous: 8    🔴    │
├─────────────────────────┤
│ New: 5           🟠    │
└─────────────────────────┘
      Total: 15
(1 stacked bar with 3 colored segments)
```

#### Changes Made:
- Modified `generate_failure_type_bar_chart()` in `analyze_l3_workflow_failures.py`
- Changed from `ax.bar([i - width], ...)` (grouped) to `ax.bar(x, ..., bottom=...)` (stacked)
- Added labels for each segment showing individual counts
- Added total count label on top of each bar
- Color scheme:
  - 🟠 Orange (#ff9500) - New failures
  - 🔴 Red (#dc3545) - Continuous failures
  - 🟡 Yellow (#ffc107) - Intermittent failures

### 2. Test Failure Ranking Chart (NEW)

#### Visualization Design:
```
Test_Playback_Basic          [Bein: 10][Tataplay: 15] 25
Test_Channel_Switch          [Bein: 8][Airtel: 5] 13
Test_EPG_Loading             [Tataplay: 7] 7
...
(Horizontal stacked bars sorted by total failures)
```

#### Features:
- **Horizontal bars** for better test name readability
- **Stacked segments** showing failures per project
- **Sorted by total** (highest to lowest)
- **Project color coding:**
  - Tataplay: Blue (#1f77b4)
  - Bein: Orange (#ff7f0e)
  - Beinc: Green (#2ca02c)
  - Airtel: Red (#d62728)
- **Count labels:**
  - Within each segment (per-project count)
  - At end of bar (total count)
- **Top 20 tests** displayed by default
- **Auto-truncation** of long test names

#### Implementation:
- Created new function `generate_test_failure_ranking_chart()` in `analyze_l3_workflow_failures.py`
- Collects test failures across all projects
- Aggregates by test name
- Sorts by total failure count
- Generates horizontal stacked bar chart with matplotlib

---

## Technical Details

### Code Structure

#### Function: `generate_failure_type_bar_chart()`
**Location:** `.github/scripts/analyze_l3_workflow_failures.py` (lines 1237-1396)

**Key Changes:**
```python
# Before (grouped bars):
bars1 = ax.bar([i - width for i in x], new_counts, width, ...)
bars2 = ax.bar(x, continuous_counts, width, ...)
bars3 = ax.bar([i + width for i in x], intermittent_counts, width, ...)

# After (stacked bars):
bars_new = ax.bar(x, new_counts, width, color='#ff9500')
bars_continuous = ax.bar(x, continuous_counts, width, 
                         bottom=new_counts, color='#dc3545')
bars_intermittent = ax.bar(x, intermittent_counts, width,
                           bottom=[new_counts[i] + continuous_counts[i] for i in range(len(x))],
                           color='#ffc107')
```

#### Function: `generate_test_failure_ranking_chart()`
**Location:** `.github/scripts/analyze_l3_workflow_failures.py` (lines 1399-1571)

**Algorithm:**
```python
1. Collect test failures across all projects
   test_failures_by_project[test_name][project] += failure_count

2. Calculate totals and sort
   test_totals = [(test_name, total, project_counts), ...]
   test_totals.sort(key=lambda x: x[1], reverse=True)

3. Generate horizontal stacked bars
   for project in sorted_projects:
       widths = [project_counts.get(project, 0) for each test]
       ax.barh(y, widths, left=left_edges, label=project)
       left_edges = [left_edges[i] + widths[i] for i in range(len(widths))]
```

### Named Constants (for maintainability):
```python
HEIGHT_PER_TEST = 0.4       # Height allocation per test in chart
MIN_CHART_HEIGHT = 8        # Minimum chart height in inches
MAX_TEST_NAME_LENGTH = 50   # Maximum test name length before truncation
KEEP_LAST_PARTS = 3         # Number of test name parts to keep when truncating
```

---

## Workflow Integration

### Artifact Upload
**File:** `.github/workflows/agent_release_tag_report.yml` (lines 757-767)

**Updated artifact upload:**
```yaml
- name: Upload L3 Failure Report
  uses: actions/upload-artifact@v4.3.1
  with:
    name: l3-failure-analysis
    path: |
      l3_failure_report_*.md
      project_summary_bar_chart_*.png
      failure_type_bar_chart_*.png
      test_failure_ranking_chart_*.png  # NEW
```

### HTML Report Embedding
**File:** `.github/scripts/parse_agent_reports.py` (lines 286-307)

**Added chart embedding:**
```python
# Look for Test Failure Ranking chart PNG file
ranking_png_files = list(Path('agent_reports/l3_report').glob('**/test_failure_ranking_chart_*.png'))
if ranking_png_files:
    ranking_png_file = max(ranking_png_files, key=lambda p: p.stat().st_mtime if p.exists() else 0)
    # Read PNG file and encode as base64 for inline embedding
    with open(ranking_png_file, 'rb') as img_file:
        img_data = img_file.read()
        img_base64 = base64.b64encode(img_data).decode('utf-8')
    
    # Embed the image inline in HTML
    html += f'<img src="data:image/png;base64,{img_base64}" .../>'
```

---

## Testing

### Test Data Used:
```python
test_analysis = {
    'Tataplay': {
        'vSTB_ZapHD_Nova': {
            'Test_Playback_Basic': {'failure_count': 5, 'is_new_failure': True},
            'Test_Playback_Advanced': {'failure_count': 3, 'is_continuous': True},
            'Test_EPG_Loading': {'failure_count': 2, 'is_continuous': False},
        }
    },
    'Bein': {
        'vSTB_ZapHD_Tch': {
            'Test_Playback_Basic': {'failure_count': 10, 'is_continuous': True},
            'Test_Channel_Switch': {'failure_count': 4, 'is_continuous': False},
        }
    },
    'Airtel': {
        'vSTB_MyBox': {
            'Test_Playback_Advanced': {'failure_count': 7, 'is_continuous': False},
            'Test_Menu_Navigation': {'failure_count': 3, 'is_new_failure': True},
        }
    }
}
```

### Test Results:
- ✅ Failure type stacked chart: 34KB PNG (1189x596px)
- ✅ Test ranking chart: 43KB PNG (1389x800px)
- ✅ Both charts are valid PNG files
- ✅ Charts display correctly with labels
- ✅ Color coding works as expected

### Validation:
```bash
$ file /tmp/test_failure_type_stacked.png
PNG image data, 1189 x 596, 8-bit/color RGBA, non-interlaced

$ file /tmp/test_ranking_chart.png
PNG image data, 1389 x 800, 8-bit/color RGBA, non-interlaced
```

---

## Code Quality

### Code Review Feedback Addressed:
1. ✅ Replaced magic number `0.4` with `HEIGHT_PER_TEST` constant
2. ✅ Replaced magic number `8` with `MIN_CHART_HEIGHT` constant
3. ✅ Replaced magic number `50` with `MAX_TEST_NAME_LENGTH` constant
4. ✅ Replaced magic number `3` with `KEEP_LAST_PARTS` constant
5. ✅ Calculated `truncate_length` from constant instead of hardcoded `47`

### Security Review:
- ✅ No user input vulnerabilities
- ✅ No SQL/command/XSS injection risks
- ✅ Safe file operations (controlled output paths)
- ✅ Pinned dependencies (matplotlib==3.8.2)
- ✅ No sensitive data exposure
- ✅ Base64 encoding for HTML embedding

---

## Usage

### Automatic Generation
Charts are automatically generated when the `analyze_l3_workflow_failures.py` script runs:

```bash
python3 .github/scripts/analyze_l3_workflow_failures.py \
  --days 7 \
  --branch master \
  --output l3_failure_report_$(date +%Y%m%d).md
```

### Output Files:
1. `l3_failure_report_YYYYMMDD.md` - Markdown report
2. `project_summary_bar_chart_l3_failure_report_YYYYMMDD.png` - Project summary
3. `failure_type_bar_chart_l3_failure_report_YYYYMMDD.png` - Stacked failure types
4. `test_failure_ranking_chart_l3_failure_report_YYYYMMDD.png` - **NEW** Test ranking

### Report Integration:
Charts are embedded in:
- GitHub Actions workflow summary
- HTML email report
- Artifactory uploads

---

## Benefits

### 1. Improved Data Density
- Stacked bars show more information in less space
- Easier to compare total failures across projects
- Clear visual hierarchy (New → Continuous → Intermittent)

### 2. Better Prioritization
- Test ranking chart immediately shows which tests need attention
- Cross-project view helps identify systemic issues
- Quantitative data supports decision-making

### 3. Enhanced Reporting
- More professional visualizations
- Better communication with stakeholders
- Actionable insights at a glance

---

## Examples

### Example 1: Failure Type Chart
**Scenario:** Tataplay has 5 new, 8 continuous, and 2 intermittent failures

**Before:**
- 3 separate bars: hard to see total of 15 failures
- Difficult to compare across projects

**After:**
- 1 stacked bar clearly shows total of 15
- Easy to see that continuous failures (8) are the biggest issue
- Visual hierarchy guides attention

### Example 2: Test Ranking Chart
**Scenario:** "Test_Playback_Basic" fails 10 times in Bein, 15 times in Tataplay

**Before:**
- No single view showing this test's total impact
- Hard to prioritize which test to fix first

**After:**
- One bar shows total of 25 failures (highest ranked)
- Clear breakdown: Bein (10) + Tataplay (15)
- Immediately clear this test needs urgent attention

---

## Maintenance

### Adding New Projects
Update the color mapping in `generate_test_failure_ranking_chart()`:
```python
project_colors = {
    'Tataplay': '#1f77b4',
    'Bein': '#ff7f0e',
    'Beinc': '#2ca02c',
    'Airtel': '#d62728',
    'NewProject': '#9467bd',  # Add new project here
}
```

### Adjusting Chart Parameters
Modify named constants at the top of `generate_test_failure_ranking_chart()`:
```python
HEIGHT_PER_TEST = 0.4       # Increase for taller bars
MIN_CHART_HEIGHT = 8        # Increase for larger minimum size
MAX_TEST_NAME_LENGTH = 50   # Increase to show longer names
KEEP_LAST_PARTS = 3         # Adjust truncation behavior
```

### Changing Colors
Update color codes in chart generation functions:
```python
# Failure Type Chart
bars_new = ax.bar(x, new_counts, width, color='#ff9500')          # New: Orange
bars_continuous = ax.bar(x, continuous_counts, width, color='#dc3545')  # Continuous: Red
bars_intermittent = ax.bar(x, intermittent_counts, width, color='#ffc107')  # Intermittent: Yellow
```

---

## References

- Original Issue: [Workflow Run #20654210495](https://github.com/synamedia-evo-sw/evo_middleware/actions/runs/20654210495/job/59313472568)
- Pull Request: TBD
- Related Documentation:
  - `L3_TREND_GRAPH_IMPROVEMENTS.md`
  - `IMPLEMENTATION_COMPLETE.md`
  - `.github/workflows/agent_release_tag_report.yml`

---

## Contributors

- Implementation: Copilot Agent
- Review: latramia
- Testing: Automated test suite

---

## Version History

| Version | Date | Changes |
|---------|------|---------|
| 1.0 | 2026-01-02 | Initial implementation - stacked failure type chart and test ranking chart |

---

*Last Updated: 2026-01-02*
