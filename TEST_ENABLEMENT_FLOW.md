# Test Enablement Data Flow in Agent Release Workflow

## Overview

This document explains how test enablement data flows through the agent_release_tag_report workflow, from source files to final reports.

---

## Data Flow Diagram

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                          SOURCE DATA                                         │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                              │
│  📋 test_reference_baseline.xlsx              📊 L3 Test Execution          │
│     (Manual reference document)                   (Automated test runs)     │
│     - Maintained by test team                     - Generates CSV files     │
│     - Expected test counts                        - Actual test results     │
│     - Target configurations                       - Per-target data         │
│                                                                              │
└──────────────────┬─────────────────────────────────────┬────────────────────┘
                   │                                      │
                   │                                      │
                   ▼                                      ▼
┌──────────────────────────────────────┐  ┌─────────────────────────────────┐
│  GENERATION STEP (Line 678-721)      │  │  CSV PARSING (Line 723-1052)    │
│  ================================    │  │  ===========================    │
│                                      │  │                                 │
│  generate_test_enablement_json.py   │  │  Parse CSV files from L3 tests  │
│  ↓                                   │  │  ↓                              │
│  Reads Excel file                    │  │  Reads test result CSVs         │
│  ↓                                   │  │  ↓                              │
│  Parses target data                  │  │  Counts enabled/disabled tests  │
│  ↓                                   │  │  ↓                              │
│  Generates JSON structure            │  │  Generates statistics           │
│  ↓                                   │  │  ↓                              │
│  Validates output                    │  │  Writes to NFS                  │
│                                      │  │                                 │
└──────────────────┬───────────────────┘  └────────────────┬────────────────┘
                   │                                         │
                   ▼                                         ▼
┌──────────────────────────────────────┐  ┌─────────────────────────────────┐
│  test_enablement_baseline.json       │  │  test_enablement_stats.json     │
│  ==============================       │  │  ===========================    │
│                                      │  │                                 │
│  {                                   │  │  {                              │
│    "metadata": {...},                │  │    "total_unique_tests": 1200,  │
│    "statistics": {                   │  │    "targets": {                 │
│      "total_targets": 22,            │  │      "HW_PVRHD_Leo": {          │
│      "total_tests": 1559,            │  │        "enabled": 47,           │
│      "total_enabled": 1221           │  │        "disabled": 2,           │
│    },                                │  │        "total": 49              │
│    "targets": {                      │  │      }                           │
│      "HW_PVRHD_Leo": {               │  │    },                           │
│        "enabled": 49,                │  │    "suites": {...}              │
│        "disabled": 0,                │  │  }                              │
│        "total": 49                   │  │                                 │
│      }                               │  │  Location:                      │
│    }                                 │  │  $NFS_PATH/summaries/           │
│  }                                   │  │                                 │
│                                      │  │  Used by:                       │
│  Location:                           │  │  - consolidate_reports.py       │
│  - .github/scripts/                  │  │  - Summary table generation     │
│  - $NFS_PATH/TestEnablement/         │  │                                 │
│                                      │  │  Purpose:                       │
│  Uploaded as:                        │  │  Show ACTUAL test enablement    │
│  - Artifact: test-enablement-baseline│  │  from this specific run         │
│                                      │  │                                 │
│  Used by:                            │  └─────────────────────────────────┘
│  - L3 failure analysis               │
│  - Trend charts                      │
│                                      │
│  Purpose:                            │
│  Show EXPECTED test enablement       │
│  (reference baseline)                │
│                                      │
└──────────────────┬───────────────────┘
                   │
                   │ (Artifact Upload)
                   ▼
┌──────────────────────────────────────┐
│  ARTIFACT STORAGE                    │
│  ================                    │
│                                      │
│  Artifact: test-enablement-baseline  │
│  Retention: 7 days                   │
│                                      │
└──────────────────┬───────────────────┘
                   │
                   │ (Artifact Download)
                   ▼
┌──────────────────────────────────────┐
│  L3 FAILURE ANALYSIS JOB             │
│  (Line 1306-1420)                    │
│  ========================             │
│                                      │
│  1. Download artifact                │
│  2. Copy to workspace                │
│  3. Run analyze_l3_workflow_failures │
│                                      │
└──────────────────┬───────────────────┘
                   │
                   ▼
┌─────────────────────────────────────────────────────────────────────────────┐
│  OUTPUT - L3 FAILURE ANALYSIS REPORT                                        │
│  ====================================                                        │
│                                                                              │
│  Uses baseline JSON to:                                                     │
│  - Calculate expected test counts per target                                │
│  - Generate trend charts (Pass/Fail/Enabled over time)                      │
│  - Show deviation from baseline                                             │
│  - Identify missing tests                                                   │
│                                                                              │
│  Example Chart Data:                                                        │
│  - Pass: 45 tests (actual from run)                                         │
│  - Fail: 2 tests (actual from run)                                          │
│  - Enabled: 49 tests (expected from baseline)                               │
│  - Missing: 2 tests (49 - 47 = gap)                                         │
│                                                                              │
└─────────────────────────────────────────────────────────────────────────────┘
```

---

## File Lifecycle

### test_enablement_baseline.json

```
Creation:
  Excel file → Python script → JSON file → NFS copy → Artifact upload

Distribution:
  Artifact → Download in next job → Copy to workspace → Used by L3 analysis

Usage:
  - L3 failure analysis script (analyze_l3_workflow_failures.py)
  - Loaded at line 4617: Path(nfs_path) / "TestEnablement" / "test_enablement_baseline.json"
  - Provides expected test counts for trend charts
  - Used for target summary line charts
  - Shows "what should be enabled"

Validation Points:
  1. After generation: Check file exists
  2. Before upload: Check file is valid JSON
  3. After download: Check artifact exists
  4. After copy: Check file in workspace
  5. In L3 script: Check JSON structure
```

### test_enablement_stats.json

```
Creation:
  CSV files → Python parsing → Statistics calculation → JSON file → NFS save

Distribution:
  Saved to NFS → Used by consolidate_reports.py

Usage:
  - consolidate_reports.py (lines ~50-90)
  - Loaded from: Path(nfs_path) / "summaries" / "test_enablement_stats.json"
  - Adds Enabled/Disabled columns to L3 summary table
  - Shows "what is actually enabled"

Validation Points:
  1. After CSV parsing: Check data completeness
  2. After generation: Check file written to NFS
  3. In consolidate script: Check file exists before loading
```

---

## Comparison: Baseline vs Stats

| Aspect | baseline.json | stats.json |
|--------|--------------|------------|
| **Created from** | Excel file | CSV files |
| **Represents** | Expected/Reference | Actual/Current |
| **Frequency** | Once per workflow | Once per workflow |
| **Changes when** | Excel file updated | Test execution changes |
| **Primary use** | Trend analysis, charts | Summary tables |
| **Location (NFS)** | TestEnablement/ | summaries/ |
| **Consumed by** | analyze_l3_workflow_failures.py | consolidate_reports.py |
| **Example value** | "Should have 49 enabled" | "Has 47 enabled now" |

---

## Critical Dependencies

```
┌─────────────────────────────────────────────────────────────────┐
│  DEPENDENCY CHAIN                                                │
├─────────────────────────────────────────────────────────────────┤
│                                                                  │
│  1. Excel file must exist                                       │
│     ↓                                                            │
│  2. openpyxl must be installed                                  │
│     ↓                                                            │
│  3. Python script must succeed                                  │
│     ↓                                                            │
│  4. JSON file must be valid                                     │
│     ↓                                                            │
│  5. Artifact upload must succeed                                │
│     ↓                                                            │
│  6. L3 analysis job must run                                    │
│     ↓                                                            │
│  7. Artifact download must succeed                              │
│     ↓                                                            │
│  8. File copy to workspace must succeed                         │
│     ↓                                                            │
│  9. L3 script must find file at correct path                    │
│     ↓                                                            │
│  10. SUCCESS: Charts use accurate baseline data                 │
│                                                                  │
│  ⚠️  If ANY step fails → Fallback to XML parsing (less accurate)│
│                                                                  │
└─────────────────────────────────────────────────────────────────┘
```

---

## Troubleshooting Checklist

When baseline JSON is not available, check each step:

```bash
# Step 1: Check Excel file exists
ls -lh .github/scripts/test_reference_baseline.xlsx

# Step 2: Check openpyxl is available
python3 -c "import openpyxl; print('OK')"

# Step 3: Test generation manually
cd .github/scripts
python3 generate_test_enablement_json.py

# Step 4: Validate JSON format
python3 -m json.tool test_enablement_baseline.json > /dev/null
echo $?  # Should be 0

# Step 5: Check artifact was uploaded (in workflow logs)
grep "Uploaded artifact" workflow.log

# Step 6: Check artifact was downloaded (in workflow logs)
grep "Downloaded artifact" workflow.log

# Step 7: Check file in workspace
ls -la $GITHUB_WORKSPACE/TestEnablement/

# Step 8: Check NFS_PATH is set
echo $NFS_PATH

# Step 9: Check L3 script found the file (in logs)
grep "Loaded test enablement" l3_analysis.log
```

---

## Example: How Data is Used

### Scenario: Generate L3 Failure Report for HW_PVRHD_Leo

```python
# 1. L3 tests run → Generate results
# CSV shows: 47 passed, 2 failed

# 2. Load baseline JSON
baseline = load_json("test_enablement_baseline.json")
expected_enabled = baseline['targets']['HW_PVRHD_Leo']['enabled']  # 49

# 3. Compare with actual results
actual_run = 47 + 2  # 49 tests ran
passes = 47
failures = 2

# 4. Generate chart data
chart_data = {
    'Pass': passes,           # 47 (actual - green bar)
    'Fail': failures,         # 2 (actual - red bar)
    'Enabled': expected_enabled  # 49 (baseline - blue line)
}

# 5. Calculate gap
missing = expected_enabled - actual_run  # 49 - 49 = 0 ✅

# 6. Report
if missing > 0:
    print(f"⚠️ Missing {missing} tests compared to baseline")
else:
    print(f"✅ All {expected_enabled} enabled tests executed")
```

### Scenario: Generate Summary Table with Enabled/Disabled Columns

```python
# 1. Load stats JSON (actual from this run)
stats = load_json("test_enablement_stats.json")

# 2. For each target in L3 results
for target in l3_results:
    # Get actual enabled/disabled counts from stats
    enabled = stats['targets'][target]['enabled']    # 47
    disabled = stats['targets'][target]['disabled']  # 2
    
    # Add to summary table
    table.add_row({
        'Target': target,
        'Enabled': enabled,   # Shows what's actually enabled
        'Disabled': disabled, # Shows what's actually disabled
        'Pass': 45,
        'Fail': 2
    })
```

---

## Key Insights

1. **Two Different Purposes**
   - Baseline: "What we planned" (Excel → JSON)
   - Stats: "What we have" (CSV → JSON)

2. **Both Are Generated Per Run**
   - Baseline: From static Excel (doesn't change often)
   - Stats: From dynamic CSV (changes with each run)

3. **Used by Different Components**
   - Baseline: L3 failure analysis (trends, deviations)
   - Stats: Consolidate reports (current state)

4. **Failure Impact**
   - Missing baseline: Charts less accurate (XML fallback)
   - Missing stats: Summary table lacks enabled/disabled columns

5. **Workflow Coupling**
   - Baseline must be generated → uploaded → downloaded → copied
   - Stats written directly to NFS (simpler path)

---

## Recommendations

1. **Always validate Excel file** before generation
2. **Install openpyxl explicitly** in workflow
3. **Fail fast** if baseline generation fails (don't continue)
4. **Use artifact versioning** for troubleshooting
5. **Add health checks** after each step
6. **Monitor baseline vs stats divergence** for quality issues

---

## Related Files

- `.github/workflows/agent_release_tag_report.yml` - Main workflow
- `.github/scripts/generate_test_enablement_json.py` - Baseline generator
- `.github/scripts/analyze_l3_workflow_failures.py` - Uses baseline
- `.github/scripts/consolidate_reports.py` - Uses stats
- `.github/scripts/test_reference_baseline.xlsx` - Source of truth
