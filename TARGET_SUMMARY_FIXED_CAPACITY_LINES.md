# Target Summary Chart - Fixed Capacity Lines with Can Automate

## User Request (Comment 3784502505)

The user clarified that the previous implementation was incorrect. The chart should show **FIXED capacity lines** (not dynamic), with proper calculation per project.

### Requirements Clarification

**For Bein with 7 targets:**
- **Total** = 7 × 277 = 1939 (FIXED per day)
- **Can Automate** = (5 PVR × 153) + (2 Zap × 113) = 991 (FIXED per day) - **NEW LINE!**
- **Test Enabled** = (5 × 65) + (2 × 53) = 431 (FIXED per day)
- **Pass** = sum of passes for 7 targets on that day (VARIES per day)
- **Fail** = sum of fails for 7 targets on that day (VARIES per day)

**Key Insight:**
1. **Lines 1-3 are FIXED** (same value for all days) - represent project capacity
2. **Lines 4-5 VARY** per day - represent actual test results
3. **Can Automate is a NEW line** that was missing before

## Implementation (Commit 62adcba78)

### Previous Incorrect Approach
```python
# WRONG: Dynamically calculated based on targets that ran each day
for date_str in date_strings:
    targets_that_ran = [...]  # Different per day
    total = len(targets_that_ran) * 277  # Varies per day
```

This made Total, Can Automate, and Test Enabled vary per day, which was incorrect.

### New Correct Approach

**Step 1: Calculate FIXED values for entire project (once)**
```python
expected_test_count = 0  # Test Enabled
expected_total_count = 0  # Total
expected_can_automate = 0  # Can Automate
num_targets_in_project = 0

for target_name, target_stats in test_enablement_stats['targets'].items():
    if belongs_to_project:
        num_targets_in_project += 1
        expected_total_count += 277  # Each target has 277 total tests
        expected_test_count += target_stats.get('enabled', 0)  # From baseline
        
        # Can automate based on target type
        if is_pvr_target(target_name):
            expected_can_automate += 153  # PVR/DVRLite
        else:
            expected_can_automate += 113  # Zap
```

**Step 2: Use FIXED values for all dates**
```python
for date_str in date_strings:
    pass_count = project_passes.get(date_str, 0)  # VARIES
    fail_count = project_failures.get(date_str, 0)  # VARIES
    
    # Use FIXED values (same for all days)
    total_count = expected_total_count  # e.g., 1939
    can_automate = expected_can_automate  # e.g., 991
    test_enabled = expected_test_count  # e.g., 431
    
    totals_data.append(total_count)
    can_automate_data.append(can_automate)
    test_enabled_data.append(test_enabled)
    passes_data.append(pass_count)
    failures_data.append(fail_count)
```

**Step 3: Plot 5 lines**
```python
# Fixed capacity lines (horizontal)
ax.plot(x_positions, totals_data, marker='o', label='Total', color='#1f77b4')
ax.plot(x_positions, can_automate_data, marker='v', label='Can Automate', color='#9c27b0')
ax.plot(x_positions, test_enabled_data, marker='D', label='Test Enabled', color='#ffc107')

# Variable result lines
ax.plot(x_positions, passes_data, marker='s', label='Pass', color='#28a745')
ax.plot(x_positions, failures_data, marker='^', label='Fail', color='#dc3545')
```

### Key Changes

1. **Added Can Automate calculation**: Uses `CAN_AUTOMATE_REQUIREMENT_PVR` (153) and `CAN_AUTOMATE_REQUIREMENT_ZAP` (113)
2. **Fixed capacity values**: Total, Can Automate, and Test Enabled are now CONSTANT for all days
3. **Added Can Automate line**: New purple line plotted on chart
4. **Added Can Automate labels**: Purple labels matching other lines
5. **Updated y-axis calculation**: Includes can_automate_data

## Example Calculations

### Bein Project (7 targets)

**Target breakdown:**
- 5 PVR/DVRLite targets (DvrliteType1.5HD_Humax, DvrliteType1.5HD_Tch, DvrliteType2HD_Tch, PVRHD_Pace, PVRHD_Tch)
- 2 Zap targets (ZapHD_Pace, ZapHD_Tch)

**Calculations:**
```python
# FIXED values (same for all days):
Total = 7 targets × 277 = 1939
Can Automate = (5 PVR × 153) + (2 Zap × 113) = 765 + 226 = 991
Test Enabled = (5 × 65) + (2 × 53) = 325 + 106 = 431

# VARIABLE values (per day):
Pass = sum of passes for all 7 targets on that day (e.g., 217)
Fail = sum of fails for all 7 targets on that day (e.g., 43)
```

### Airtel Project (11 targets)

**Target breakdown:**
- 1 target with actual tests (vSTB_Kaon_7325): 62 enabled
- 10 targets with minimal tests (1 test each)

**Calculations:**
```python
# FIXED values:
Total = 11 targets × 277 = 3047
Can Automate = 11 × 153 = 1683  # All appear to be PVR-type
Test Enabled = 62 + (10 × 1) = 72

# VARIABLE values (per day):
Pass = actual pass count (e.g., 49)
Fail = actual fail count (e.g., 13)
```

### Tataplay Project (14 targets)

**Target breakdown:**
- Mix of PVR and Zap targets

**Calculations:**
```python
# FIXED values:
Total = 14 targets × 277 = 3878
Can Automate = (num_PVR × 153) + (num_Zap × 113)
Test Enabled = sum of enabled for all 14 targets

# VARIABLE values (per day):
Pass = actual pass count
Fail = actual fail count
```

## Visual Representation

**Chart with 5 lines:**
```
Y-axis
1939 | ●═══●═══●═══●═══●═══●═══●  Blue (Total) - FLAT at 1939
     | [1939][1939][1939][1939]    with labels
 991 | ▼═══▼═══▼═══▼═══▼═══▼═══▼  Purple (Can Automate) - FLAT at 991
     | [991][991][991][991]        with labels
 431 | ◆═══◆═══◆═══◆═══◆═══◆═══◆  Yellow (Test Enabled) - FLAT at 431
     | [431][431][431][431]        with labels
 217 |       ■         ■           Green (Pass) - varies
     |      [217]     [215]        with labels
  43 |   ▲         ▲               Red (Fail) - varies
     |  [43]      [45]             with labels
   0 +────────────────────────────→
      Days (x-axis)
```

## Line Interpretation

1. **Blue (Total)**: Horizontal line showing total test capacity (all targets × 277)
2. **Purple (Can Automate)**: Horizontal line showing automatable test capacity
3. **Yellow (Test Enabled)**: Horizontal line showing enabled test capacity from baseline
4. **Green (Pass)**: Variable line showing actual daily pass counts
5. **Red (Fail)**: Variable line showing actual daily fail counts

**Gap Analysis:**
- Gap between Blue and Purple: Tests that cannot be automated
- Gap between Purple and Yellow: Automatable tests not yet enabled
- Gap between Yellow and Green: Enabled tests that didn't pass
- Red line: Tests that failed

## Benefits

1. **Clear Capacity View**: Fixed lines show project capacity at a glance
2. **Progress Tracking**: Pass line shows progress toward Test Enabled capacity
3. **Automation Status**: Can Automate line shows automation potential
4. **Easy Comparison**: All projects use same calculation method
5. **No Confusion**: Fixed lines don't vary with daily target runs

## Files Modified

- `.github/scripts/analyze_l3_workflow_failures.py`
  - Lines 3308-3345: Added can_automate calculation for projects
  - Lines 3346-3390: Use fixed values for Total, Can Automate, Test Enabled
  - Lines 3422-3425: Added Can Automate line to plot
  - Lines 3430-3433: Include can_automate_data in y-axis calculation
  - Lines 3470-3479: Added Can Automate labels
  - Lines 3247-3273: Updated docstring for 5 lines

## Verification

Next workflow run will show:
1. Blue line flat at expected_total_count
2. Purple line flat at expected_can_automate (NEW!)
3. Yellow line flat at expected_test_count
4. Green line varying with daily pass counts
5. Red line varying with daily fail counts
6. All 5 lines with value labels

## Related Commits

1. **4bf38e361** - Fix high-range data compression
2. **b69d4c000** - Include test_enabled_data in y-axis calculation
3. **1e78dfbbe** - Conditional display (later superseded)
4. **9e83a0a77** - Add labels and straight lines
5. **12d3ef30b** - Dynamic calculation (incorrect approach)
6. **62adcba78** - Fixed capacity lines with Can Automate ← **LATEST & CORRECT**
