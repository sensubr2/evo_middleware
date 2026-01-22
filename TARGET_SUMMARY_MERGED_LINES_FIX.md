# Target Summary Chart Fix - Lines Merged Together Issue

## Problem from Workflow 21246823069

After the previous two fixes, the user reported: "All lines are shown as merged together"

## Debug Logs Analysis

From workflow run 21246823069, the debug logs showed:

### Airtel Chart:
```
[Airtel] Y-axis calculation:
  all_values range: 1 to 100
  totals_data: [100, 100, 100, 100, 100, 100, 100, 100, 100, 100]
  passes_data: [0, 0, 49, 0, 0, 0, 0, 0, 49, 0]
  failures_data: [1, 1, 13, 0, 0, 0, 0, 0, 13, 1]
  test_enabled_data: [62, 62, 62, 62, 62, 62, 62, 62, 62, 62]
  WIDE RANGE: y_axis will be [0, 120]
```

### The Problem
**Look at the data arrays:**
- `totals_data = [100, 100, 100, ...]` - FLAT LINE at 100 for ALL 10 days
- `passes_data = [0, 0, 49, 0, ...]` - Only has data on 2 days (days 3 and 9)
- `test_enabled_data = [62, 62, 62, ...]` - FLAT LINE at 62 for ALL 10 days

**What this means:**
- On day 1: Total=100, Pass=0, Fail=1 → This is WRONG! If Pass=0 and Fail=1, Total should be 1, not 100!
- On day 2: Total=100, Pass=0, Fail=1 → Again WRONG!
- On day 3: Total=100, Pass=49, Fail=13 → This is correct! (Pass+Fail=62, but using expected_total=100)
- On days 4-8: Total=100, Pass=0, Fail=0 → WRONG! If no tests ran, Total should be 0, not 100!

**Visual representation of BEFORE fix:**
```
Y-axis
120 |
100 | ================================  Total (blue) - FLAT at 100
 80 |
 62 | ================================  Test Enabled (yellow) - FLAT at 62
 50 |   ▲        ▲                      Pass (green) - only 2 points
 40 |
 20 |
  0 | ▲▲              ▲                 Fail (red) - sparse
    +---------------------------------> X-axis (dates)
```

All lines appear "merged" because:
1. Total and Test Enabled are flat horizontal lines spanning all dates
2. Pass and Fail only show on specific dates
3. Result: 2 continuous lines overlapping with 2 sparse lines = looks merged!

## Root Cause

Lines 3347-3351 in the original code:
```python
if expected_total_count and expected_total_count > 0:
    total_count = expected_total_count  # Uses 100 for ALL dates!
else:
    total_count = pass_count + fail_count
```

This logic uses `expected_total_count` (100) for ALL dates, even dates where NO tests ran (pass=0, fail=0).

## The Fix

**New logic (commit 1e78dfbbe):**
```python
actual_count = pass_count + fail_count
if expected_total_count and expected_total_count > 0 and actual_count > 0:
    total_count = expected_total_count  # Only use if tests actually ran
else:
    total_count = actual_count  # Use 0 if no tests ran
```

**Key change:** Added `and actual_count > 0` check!

Also fixed test_enabled_data:
```python
test_enabled_data = [expected_test_count if totals_data[i] > 0 else 0 for i in range(len(dates))]
```

## Expected Results AFTER Fix

### Airtel Chart (after fix):
```
[Airtel] Y-axis calculation:
  totals_data: [1, 1, 100, 0, 0, 0, 0, 0, 100, 1]  # Only shows when tests ran
  passes_data: [0, 0, 49, 0, 0, 0, 0, 0, 49, 0]
  failures_data: [1, 1, 13, 0, 0, 0, 0, 0, 13, 1]
  test_enabled_data: [0, 0, 62, 0, 0, 0, 0, 0, 62, 0]  # Only shows when tests ran
```

**Visual representation of AFTER fix:**
```
Y-axis
120 |
100 |       ●                   ●        Total (blue) - only 2 main points
 80 |
 62 |       ◆                   ◆        Test Enabled (yellow) - only 2 points
 50 |       ■                   ■        Pass (green) - 2 points
 40 |
 20 |
  0 | ▲▲                       ▲        Fail (red) - 3 small points
    +---------------------------------> X-axis (dates)
```

Now the lines are properly separated:
1. Total and Test Enabled only show on dates with actual test data
2. All four lines follow the same pattern (data only on days 1-3 and 9-10)
3. Result: Clear, separated lines that don't appear merged!

## Verification

Next workflow run should show:
- Total line only visible on dates where tests actually ran
- Test Enabled line only visible on dates where tests actually ran
- All lines properly separated and visible
- No "merged together" appearance

## Commits for This Issue

1. **4bf38e361** - Fix high-range data compression
2. **b69d4c000** - Include test_enabled_data in y-axis calculation
3. **1e78dfbbe** - Fix Total/Test Enabled to only show on dates with actual data ← **THIS FIX**
