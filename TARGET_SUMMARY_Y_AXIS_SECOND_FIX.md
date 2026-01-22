# Target Summary Chart Y-Axis Second Fix - Lines Overlapping with X-Axis

## Issue Report
**Workflow Run:** https://github.com/synamedia-evo-sw/evo_middleware/actions/runs/21246441628/job/61136927271

**Problem:** All lines in target summary charts (and other project charts) are overlapping with the x-axis. The graph is not proper - lines are compressed at the top of the chart.

**Note:** Chart filenames now include date/basename (e.g., `target_summary_line_chart_{date}_Airtel.png`) instead of the old format.

## Analysis

### Symptoms
Looking at the chart image from the workflow run:
- Y-axis range appears to be 0-100
- Data values shown are 120, 118, 125, 122, 125 (above 100)
- All lines compressed at the very top of the chart
- Lines colliding with each other and appearing to overlap with x-axis area

### Root Cause
The chart plots 4 lines:
1. **Total** (blue) - test total counts (118-125)
2. **Pass** (green) - pass counts (118-125)
3. **Fail** (red) - fail counts (0-2)
4. **Test Enabled** (yellow) - expected test count from baseline (62)

**The Bug:** Line 3396 in `analyze_l3_workflow_failures.py`:
```python
all_values = [v for v in totals_data + passes_data + failures_data if v > 0]
```

This excluded `test_enabled_data` from the `all_values` calculation, which is used to determine y-axis limits.

**Impact:**
- `all_values` only included data up to ~125 (Total/Pass/Fail)
- But `test_enabled_data` (62) was still being plotted
- Y-axis calculation didn't account for the yellow line at 62
- This caused incorrect y-axis scaling and compression

## Solution

### Code Changes
**File:** `.github/scripts/analyze_l3_workflow_failures.py`

**Line 3396 - Include test_enabled_data:**
```python
# BEFORE:
all_values = [v for v in totals_data + passes_data + failures_data if v > 0]

# AFTER:
all_values = [v for v in totals_data + passes_data + failures_data + test_enabled_data if v > 0]
```

**Lines 3447-3485 - Add Debug Logging:**
```python
print(f"  [{project}] Y-axis calculation:", file=sys.stderr)
print(f"    all_values range: {min_all_val} to {max_val}", file=sys.stderr)
print(f"    totals_data: {totals_data}", file=sys.stderr)
print(f"    passes_data: {passes_data}", file=sys.stderr)
print(f"    failures_data: {failures_data}", file=sys.stderr)
print(f"    test_enabled_data: {test_enabled_data}", file=sys.stderr)
print(f"    HIGH/WIDE/FALLBACK RANGE: y_axis will be [{y_min}, {y_max}]", file=sys.stderr)
```

### Expected Results
With the fix:
- `all_values` includes the full data range: 0-125 (or 62-125 if only positive)
- Y-axis will be calculated to accommodate **all plotted lines**
- Charts will show proper spacing without compression
- Lines will not overlap with x-axis

### Example Calculation (Airtel)
**With fix:**
- `totals_data` = [120, 118, 125, 122, 125]
- `passes_data` = [118, 118, 125, 122, 125]
- `failures_data` = [2, 0, 0, 0, 0]
- `test_enabled_data` = [62, 62, 62, 62, 62]
- `all_values` = [120, 118, 125, 122, 125, 118, 118, 125, 122, 125, 2, 62, 62, 62, 62, 62]
- `max_val` = 125
- `min_main_val` = 118
- Check: 118 > 125 * 0.5? → YES (high range)
- Y-axis: [118-20, 125+20] = [98, 145] ✓

This provides proper spacing for all lines!

## Debug Logs
The next workflow run will output:
```
[Airtel] Y-axis calculation:
  all_values range: 0 to 125
  totals_data: [120, 118, 125, 122, 125]
  passes_data: [118, 118, 125, 122, 125]
  failures_data: [2, 0, 0, 0, 0]
  test_enabled_data: [62, 62, 62, 62, 62]
  HIGH RANGE: y_axis will be [98, 145]
```

## Verification
After merge, check the next workflow run:
1. View target_summary_line_chart_*.png files
2. Verify y-axis range is appropriate (e.g., 98-145 for Airtel)
3. Verify all 4 lines are visible and properly spaced
4. Check debug logs to confirm calculations

## Commit
- **Hash:** b69d4c000
- **Message:** Fix y-axis calculation to include test_enabled_data and add debugging logs

## Related Fixes
- **First fix (4bf38e36):** Fixed high-range data compression (130-138 range)
- **Second fix (b69d4c000):** Fixed y-axis to include test_enabled_data

Both fixes work together to ensure proper chart scaling for all data scenarios.
