# Quick Fix Guide - Test Enablement Baseline Issue

## TL;DR - What's Broken?

The workflow fails because `test_enablement_baseline.json` is not available when the L3 Failure Analysis job needs it.

## Quick Diagnosis

Run this in the workflow logs to find the issue:

```bash
# In "Generate Test Enablement Baseline JSON" step:
grep "ERROR\|Warning\|✅" 

# In "Setup Test Enablement Baseline JSON for L3 Analysis" step:
grep "Baseline JSON artifact"
```

## The Two JSON Files - Simple Explanation

```
┌──────────────────────────────────────────────────────────────┐
│                     THE TWO JSON FILES                        │
├──────────────────────────────────────────────────────────────┤
│                                                               │
│  test_enablement_baseline.json                               │
│  ================================                             │
│  📚 THE REFERENCE BOOK                                        │
│  - Source: test_reference_baseline.xlsx                      │
│  - Purpose: "What tests SHOULD be enabled"                   │
│  - Generated: From Excel file (manual reference)             │
│  - When: During L3 Daily Summary job                         │
│  - Used by: L3 Failure Analysis (for expected counts)        │
│  - Example: "HW_PVRHD_Leo should have 49 enabled tests"      │
│                                                               │
├───────────────────────────────────────────────────────────────┤
│                                                               │
│  test_enablement_stats.json                                  │
│  ============================                                 │
│  📊 THE ACTUAL REPORT CARD                                    │
│  - Source: CSV files from L3 test runs                       │
│  - Purpose: "What tests ARE actually enabled"                │
│  - Generated: From actual test execution results             │
│  - When: During L3 Daily Summary job                         │
│  - Used by: consolidate_reports.py (for summary tables)      │
│  - Example: "HW_PVRHD_Leo has 47 enabled tests right now"    │
│                                                               │
└───────────────────────────────────────────────────────────────┘

         BASELINE (Excel)         vs        STATS (CSV)
              ↓                                 ↓
    "Expected/Reference"                  "Actual/Current"
              ↓                                 ↓
    Used for trend charts              Used for summary tables
```

## Common Failure Scenarios

### Scenario 1: Excel File Missing
**Symptom**: 
```
❌ ERROR: test_reference_baseline.xlsx not found!
FileNotFoundError: Excel file not found
```

**Fix**: 
```bash
# Check if file exists
ls -lh .github/scripts/test_reference_baseline.xlsx

# If missing, restore from git
git checkout HEAD -- .github/scripts/test_reference_baseline.xlsx
```

### Scenario 2: openpyxl Not Installed
**Symptom**:
```
Error: openpyxl is required. Install with: pip install openpyxl
ModuleNotFoundError: No module named 'openpyxl'
```

**Fix**:
Add to workflow before generation:
```yaml
- name: Install openpyxl
  run: pip3 install openpyxl
```

### Scenario 3: Artifact Upload Failed Silently
**Symptom**:
```
⚠️  Warning: Baseline JSON artifact not found at /tmp/test-enablement-baseline/
```

**Fix**:
Change `if-no-files-found: warn` to `if-no-files-found: error` in artifact upload step.

### Scenario 4: File Copy Permission Issue
**Symptom**:
```
cp: cannot create regular file: Permission denied
```

**Fix**:
```yaml
run: |
  mkdir -p $GITHUB_WORKSPACE/TestEnablement
  chmod 755 $GITHUB_WORKSPACE/TestEnablement
  cp -v /tmp/test-enablement-baseline/test_enablement_baseline.json $GITHUB_WORKSPACE/TestEnablement/
```

## Quick Fix - Apply These Changes

### Change 1: Add Validation to Generation Step (Line 678)

```yaml
- name: Generate Test Enablement Baseline JSON
  id: generate_baseline_json
  if: always()
  run: |
    echo "📊 Generating test enablement baseline JSON..."
    
    # ✅ ADD THIS: Check Excel file exists
    if [ ! -f .github/scripts/test_reference_baseline.xlsx ]; then
      echo "❌ ERROR: Excel file not found!"
      exit 1
    fi
    
    # ✅ ADD THIS: Install openpyxl
    pip3 install openpyxl --quiet
    
    # Generate
    python3 .github/scripts/generate_test_enablement_json.py
    
    # ✅ ADD THIS: Validate output
    if [ ! -f .github/scripts/test_enablement_baseline.json ]; then
      echo "❌ ERROR: JSON not generated!"
      exit 1
    fi
    
    # ✅ ADD THIS: Validate JSON format
    python3 -m json.tool .github/scripts/test_enablement_baseline.json > /dev/null
    
    echo "✅ Baseline JSON validated"
```

### Change 2: Make Artifact Upload Strict (Line 714)

```yaml
- name: Upload Test Enablement Baseline JSON as artifact
  if: always()
  uses: actions/upload-artifact@v4
  with:
    name: test-enablement-baseline
    path: .github/scripts/test_enablement_baseline.json
    if-no-files-found: error  # ✅ CHANGE from 'warn' to 'error'
    retention-days: 7
```

### Change 3: Better Error Handling in Setup (Line 1329)

```yaml
- name: Setup Test Enablement Baseline JSON for L3 Analysis
  run: |
    mkdir -p $GITHUB_WORKSPACE/TestEnablement
    
    # ✅ IMPROVED: Better path handling
    SOURCE="/tmp/test-enablement-baseline/test_enablement_baseline.json"
    DEST="$GITHUB_WORKSPACE/TestEnablement/test_enablement_baseline.json"
    
    if [ -f "$SOURCE" ]; then
      echo "✅ Found artifact at $SOURCE"
      
      # ✅ ADD: Copy with error checking
      if cp -v "$SOURCE" "$DEST"; then
        echo "✅ Copied successfully"
        
        # ✅ ADD: Validate the copy
        if [ -f "$DEST" ] && python3 -m json.tool "$DEST" > /dev/null 2>&1; then
          echo "✅ Baseline JSON ready"
        else
          echo "❌ Copy validation failed"
          exit 1
        fi
      else
        echo "❌ Copy failed"
        exit 1
      fi
    else
      echo "❌ Artifact not found at $SOURCE"
      ls -la /tmp/test-enablement-baseline/ || echo "Directory not found"
      exit 1
    fi
```

## Test Your Fix

### Test 1: Local Generation
```bash
cd .github/scripts
python3 generate_test_enablement_json.py
ls -lh test_enablement_baseline.json
python3 -m json.tool test_enablement_baseline.json | head -20
```

### Test 2: Workflow Logs
Check these messages in the workflow:
```
✅ Baseline JSON validated
✅ Uploaded artifact successfully  
✅ Downloaded artifact successfully
✅ Baseline JSON ready
✅ Loaded test enablement baseline from ...
```

### Test 3: Verify No Fallback
Should NOT see this in L3 analysis logs:
```
⚠️ JSON baseline not available, trying XML configuration as fallback
```

## When to Use Each File

| Task | Use This File |
|------|---------------|
| Generate trend charts showing expected vs actual | `test_enablement_baseline.json` |
| Show current test enablement in summary tables | `test_enablement_stats.json` |
| Track deviation from plan | Both (baseline - stats = gap) |
| Update reference data | Edit `test_reference_baseline.xlsx` then regenerate baseline |

## File Locations

```
Repository:
  .github/scripts/test_reference_baseline.xlsx       (Source of truth - Excel)
  .github/scripts/test_enablement_baseline.json      (Generated from Excel)
  
Workflow:
  $NFS_PATH/TestEnablement/test_enablement_baseline.json   (Copied for L3 analysis)
  $NFS_PATH/summaries/test_enablement_stats.json           (Generated from CSV)
  
Artifacts:
  test-enablement-baseline                                 (Uploaded for download)
```

## Critical Workflow Path

```mermaid
graph TD
    A[Excel File Exists?] -->|No| Z[❌ FAIL]
    A -->|Yes| B[Install openpyxl]
    B --> C[Generate Baseline JSON]
    C -->|Failed| Z
    C -->|Success| D[Validate JSON]
    D -->|Invalid| Z
    D -->|Valid| E[Upload Artifact]
    E -->|Failed| Z
    E -->|Success| F[L3 Analysis Job Starts]
    F --> G[Download Artifact]
    G -->|Failed| Z
    G -->|Success| H[Copy to Workspace]
    H -->|Failed| Z
    H -->|Success| I[Run L3 Analysis]
    I --> J[✅ Success]
```

## Quick Reference Commands

```bash
# Check if Excel file is valid
file .github/scripts/test_reference_baseline.xlsx

# Test generation locally
python3 .github/scripts/generate_test_enablement_json.py

# Validate generated JSON
python3 -m json.tool .github/scripts/test_enablement_baseline.json

# Check artifact in workflow
ls -la /tmp/test-enablement-baseline/

# Verify NFS location
ls -la $NFS_PATH/TestEnablement/

# Check L3 analysis found it
grep "Loaded test enablement" logs/l3_analysis.log
```

## When Things Still Fail

1. **Check Excel file**: Is it committed? Is it valid?
2. **Check openpyxl**: Is it installed in the right Python?
3. **Check artifact**: Was it uploaded? Can you see it in the UI?
4. **Check paths**: Is NFS_PATH set correctly?
5. **Check permissions**: Can the runner write/read the files?

## Get Help

Look at the full analysis report: `WORKFLOW_ANALYSIS_REPORT.md`

Key sections:
- Section 2: Detailed difference between the two JSON files
- Section 3: Root cause analysis with all failure scenarios
- Section 4: Complete fixes with code examples
