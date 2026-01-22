# Target Summary Chart - Dynamic Total Calculation Based on Daily Target Runs

## User Request (Comment 3784382170)

The user explained that the Total should be calculated based on how many targets ran each day, not as a flat reference line.

### Requirements

**From SANITY TEST MATRIX TABLE:**
```
Airtel has 11 targets, each with 277 total tests
Bein has 7 targets, each with 277 total tests
Tataplay has 14 targets, each with 277 total tests
```

**Calculation Method:**
- **Total per day**: `number_of_targets_that_ran * 277`
- **Test Enabled per day**: Sum of enabled tests for targets that ran
- **Pass per day**: Already aggregated across all targets
- **Fail per day**: Already aggregated across all targets

**Example for Bein (7 targets):**
- If 2 targets ran on a day with 52 tests each: Total = 2 × 277 = 554, Pass+Fail = 2 × 52 = 104
- If 5 targets ran: Total = 5 × 277 = 1385
- If all 7 targets ran: Total = 7 × 277 = 1939

## Implementation (Commit 12d3ef30b)

### Previous Approach (Incorrect)
```python
# OLD: Flat reference line
if expected_total_count and expected_total_count > 0:
    total_count = expected_total_count  # Same value for all dates
    
test_enabled_data = [expected_test_count] * len(dates)  # Flat line
```

This showed Total and Test Enabled as flat lines, not reflecting actual daily activity.

### New Approach (Correct)
```python
# NEW: Dynamic calculation per date
for date_str in date_strings:
    targets_that_ran = []
    
    # Check which targets have data for this date
    if target_daily_data and project in target_daily_data:
        for target_name, target_dates in target_daily_data[project].items():
            if date_str in target_dates:
                target_passes = target_dates[date_str].get('passes', 0)
                target_failures = target_dates[date_str].get('failures', 0)
                if target_passes > 0 or target_failures > 0:
                    targets_that_ran.append(target_name)
    
    # Calculate totals based on targets that ran
    num_targets_ran = len(targets_that_ran)
    if num_targets_ran > 0:
        # Total = number of targets * 277
        total_count_for_date = num_targets_ran * 277
        
        # Test Enabled = sum of enabled tests for targets that ran
        test_enabled_for_date = 0
        if test_enablement_stats and 'targets' in test_enablement_stats:
            for target_name in targets_that_ran:
                if target_name in test_enablement_stats['targets']:
                    test_enabled_for_date += test_enablement_stats['targets'][target_name].get('enabled', 0)
```

### Key Changes

1. **Dynamic Target Count**: For each date, count how many targets have data in `target_daily_data[project][target][date]`
2. **Total Calculation**: `num_targets_ran * 277`
3. **Test Enabled Calculation**: Sum the `enabled` value from baseline JSON for each target that ran
4. **Fallback Logic**: If target data unavailable, falls back to pass+fail count

## Data Structure Used

**target_daily_data structure:**
```python
{
  'Bein': {
    'vSTB_DvrliteType1.5HD_Humax': {
      '2026-01-15': {'passes': 55, 'failures': 10},
      '2026-01-16': {'passes': 59, 'failures': 6},
      ...
    },
    'vSTB_DvrliteType1.5HD_Tch': {
      '2026-01-15': {'passes': 55, 'failures': 10},
      ...
    },
    ...
  }
}
```

**test_enablement_stats structure:**
```python
{
  'targets': {
    'vSTB_DvrliteType1.5HD_Humax': {
      'enabled': 65,
      'total': 277
    },
    ...
  }
}
```

## Example Calculation

### Bein Project on 2026-01-15

**Targets that ran (from target_daily_data):**
1. vSTB_DvrliteType1.5HD_Humax: 55 pass, 10 fail = 65 tests
2. vSTB_DvrliteType1.5HD_Tch: 55 pass, 10 fail = 65 tests  
3. vSTB_DvrliteType2HD_Tch: 54 pass, 11 fail = 65 tests
4. vSTB_PVRHD_Tch: 53 pass, 12 fail = 65 tests

**Calculations:**
- **Pass**: 55 + 55 + 54 + 53 = 217 (already aggregated correctly)
- **Fail**: 10 + 10 + 11 + 12 = 43 (already aggregated correctly)
- **Total**: 4 targets × 277 = **1108**
- **Test Enabled**: 65 + 65 + 65 + 65 = **260** (from baseline)

### Airtel Project on 2026-01-16

**Targets that ran:**
1. vSTB_Kaon_7325: 49 pass, 13 fail = 62 tests

**Calculations:**
- **Pass**: 49
- **Fail**: 13
- **Total**: 1 target × 277 = **277**
- **Test Enabled**: 62 (from baseline)

## Visual Representation

**Before (Flat Reference Lines):**
```
Y-axis
1939 |
1385 | ══════════════════════════════  Blue (Total) - FLAT at 1939
1108 |
 554 | ══════════════════════════════  Yellow (Enabled) - FLAT at some value
 260 |    ■      ■        ■           Green (Pass) - varies
  43 |    ▲      ▲        ▲           Red (Fail) - varies
   0 +────────────────────────────→
      Days
```

**After (Dynamic Calculation):**
```
Y-axis
1939 |              ●                 Blue (Total) - varies with target count
1385 |       ●           ●           
1108 |    ●                          
 554 | ●                             
 260 |    ◆      ◆        ◆           Yellow (Enabled) - varies with targets
 217 |    ■      ■        ■           Green (Pass) - varies with results
  43 |    ▲      ▲        ▲           Red (Fail) - varies with results
   0 +────────────────────────────→
      Day1  Day2  Day3   Day4
      (1)   (4)   (2)    (7)  <- Number of targets that ran
```

## Benefits

1. **Accurate Representation**: Total now reflects actual test capacity based on targets that ran
2. **Proportional Lines**: Total and Test Enabled scale with actual activity
3. **Better Analysis**: Can see correlation between number of targets run and results
4. **Matches Reality**: No more phantom capacity on days with no/few targets

## Files Modified

- `.github/scripts/analyze_l3_workflow_failures.py` (lines 3338-3400)
  - Added logic to iterate through target_daily_data for each date
  - Count targets with data (passes > 0 or failures > 0)
  - Calculate Total = count × 277
  - Calculate Test Enabled = sum of enabled for targets that ran
  - Fallback to pass+fail if target data unavailable

## Verification

Next workflow run will show:
- Total line varying based on number of targets that ran each day
- Test Enabled line varying based on which targets ran
- Both lines with value labels showing the calculated values
- Green (Pass) and Red (Fail) continuing to show actual results

## Related Commits

1. **4bf38e361** - Fix high-range data compression
2. **b69d4c000** - Include test_enabled_data in y-axis calculation
3. **1e78dfbbe** - Fix Total/Test Enabled conditional display
4. **9e83a0a77** - Add labels and make lines straight reference
5. **12d3ef30b** - Calculate Total/Test Enabled dynamically per day ← **LATEST**
