# Target Summary Chart - Straight Reference Lines Update

## User Request
From comment #3784037711:
1. Add value labels on Blue (Total) and Yellow (Test Enabled) lines (like Green and Red have)
2. Make Blue and Yellow lines straight/flat over the days

## Implementation (Commit 9e83a0a)

### Changes Made

#### 1. Blue Line (Total) - Straight Reference Line
**Before:** Conditional - only showed when tests ran
**After:** Flat horizontal line at `expected_total_count` across ALL dates

```python
# Updated logic at lines 3343-3361:
if expected_total_count and expected_total_count > 0:
    total_count = expected_total_count  # Always use expected value
else:
    total_count = actual_count
```

**Result:** Blue line now shows as a constant reference line (e.g., at 100) across all dates

#### 2. Yellow Line (Test Enabled) - Straight Reference Line
**Before:** Conditional - only showed when tests ran
**After:** Flat horizontal line at `expected_test_count` across ALL dates

```python
# Updated logic at lines 3363-3370:
if expected_test_count and expected_test_count > 0:
    test_enabled_data = [expected_test_count] * len(dates)  # Flat line
else:
    test_enabled_data = totals_data
```

**Result:** Yellow line now shows as a constant reference line (e.g., at 62) across all dates

#### 3. Added Labels to Yellow Line
**Before:** No labels on Yellow line
**After:** Value labels on every data point

```python
# Added at lines 3437-3443:
test_enabled = test_enabled_data[i]
if test_enabled > 0:
    ax.text(x_positions[i], test_enabled + label_offset * 0.5, f'{test_enabled}',
           ha='center', va='bottom', fontsize=8, fontweight='bold',
           color='#ffc107',
           bbox=dict(boxstyle='round,pad=0.3', facecolor='white', 
                   edgecolor='#ffc107', alpha=0.7, linewidth=1.2))
```

**Result:** Yellow line now has value labels matching the style of Green and Red lines

## Chart Interpretation

### Line Types Now:

1. **Blue (Total) - Reference Line**
   - Flat at expected_total_count (e.g., 100)
   - Shows total test capacity
   - Has labels on all points

2. **Yellow (Test Enabled) - Reference Line**
   - Flat at expected_test_count (e.g., 62)
   - Shows enabled test capacity
   - Has labels on all points

3. **Green (Pass) - Actual Data**
   - Varies by date based on actual pass counts
   - Has labels on points with data

4. **Red (Fail) - Actual Data**
   - Varies by date based on actual fail counts
   - Has labels on points with data

### Visual Representation

```
Y-axis
120 |
100 | ●═══●═══●═══●═══●═══●═══●═══●  Blue (Total) - FLAT at 100
    | [100][100][100][100][100]...    with labels
 80 |
 62 | ◆═══◆═══◆═══◆═══◆═══◆═══◆═══◆  Yellow (Enabled) - FLAT at 62
    | [62] [62] [62] [62] [62] ...    with labels
 50 |       ■         ■               Green (Pass) - actual data
    |      [49]      [49]             with labels
 20 |   ▲         ▲                   Red (Fail) - actual data
    |  [13]      [13]                 with labels
  0 +──────────────────────────────→
      Days
```

## Purpose

- **Blue and Yellow**: Reference lines showing test capacity (what's available)
- **Green and Red**: Actual results (what actually happened)
- **All lines**: Now have value labels for easy reading

## Files Modified

- `.github/scripts/analyze_l3_workflow_failures.py`
  - Lines 3343-3370: Updated data collection to create flat reference lines
  - Lines 3437-3443: Added label generation for Yellow line

## Verification

Next workflow run will show:
1. Blue line as straight horizontal line with labels at every point
2. Yellow line as straight horizontal line with labels at every point
3. Green line with actual pass data and labels
4. Red line with actual fail data and labels
5. All four lines properly labeled and visible

## Related Commits

1. **4bf38e361** - Fix high-range data compression
2. **b69d4c000** - Include test_enabled_data in y-axis calculation
3. **1e78dfbbe** - Fix Total/Test Enabled to only show on dates with data
4. **9e83a0a77** - Make Blue/Yellow straight reference lines with labels ← **LATEST**
