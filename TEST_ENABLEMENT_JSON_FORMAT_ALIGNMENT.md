# Test Enablement JSON Format Alignment - Implementation Summary

## Overview

This document describes the changes made to align the format of `test_enablement_stats.json` with `test_enablement_baseline.json`, ensuring both files can be used interchangeably for graph generation and test enablement tracking.

## Problem Statement

Previously, two different JSON files were used for test enablement data:

1. **test_enablement_baseline.json**: Generated from Excel (`test_reference_baseline.xlsx`), containing expected/reference test enablement data
2. **test_enablement_stats.json**: Generated from actual test CSV results, containing actual test enablement data

These files had different structures, making it difficult to use them interchangeably. The goal was to:
1. Align the format of `test_enablement_stats.json` to match `test_enablement_baseline.json`
2. Upload `test_enablement_stats.json` as an artifact
3. Use `test_enablement_stats.json` instead of `test_enablement_baseline.json` wherever possible (as it contains actual test data)
4. Ensure graph generation works properly with the new format

## Changes Made

### 1. Updated JSON Format Generation (`.github/workflows/agent_release_tag_report.yml`)

#### Modified `generate_summary_stats()` function:
- **Added** `metadata` section with generation timestamp, source file, and description
- **Added** `statistics` section with overall aggregated statistics:
  - `total_targets`: Number of targets
  - `total_tests`: Total number of tests across all targets
  - `total_enabled`: Total enabled tests
  - `total_disabled`: Total disabled tests
  - `overall_enabled_percentage`: Overall enablement percentage
  - `hw_targets_count`: Count of hardware targets (starting with "HW_")
  - `vstb_targets_count`: Count of virtual STB targets (starting with "vSTB_")
  - `targets_with_zero_tests`: List of targets with no tests
- **Renamed** `enabled_pct` to `enabled_percentage` in target data (to match baseline format)
- **Maintained** existing fields: `enabled`, `disabled`, `total` in target data

#### Updated `write_enhanced_summary()` function:
- Modified to use the new `statistics` structure instead of calculating stats inline
- Updated summary output to display overall stats from the `statistics` section

#### Added artifact upload:
- `test_enablement_stats.json` is now saved locally in the workspace
- Uploaded as an artifact with name `test-enablement-stats`
- Retention period: 7 days

### 2. Updated Priority for Data Loading (`.github/scripts/analyze_l3_workflow_failures.py`)

Modified the script to prioritize data sources in the following order:

1. **First Priority**: `test_enablement_stats.json` from `summaries/` directory
   - Most up-to-date data from actual test runs
   - Reflects current state of test enablement
   
2. **Second Priority**: `test_enablement_baseline.json` from `TestEnablement/` directory
   - Reference baseline from Excel
   - Used as fallback if stats file is not available
   
3. **Third Priority**: XML configuration parsing
   - Ultimate fallback if neither JSON file is available

This change was applied in two locations in the script:
- Main analysis function (line ~4608)
- Command-line analysis function (line ~5151)

### 3. Updated Workflow Artifact Handling

Modified the L3 Failure Trend Analysis job to:
- Download both `test-enablement-stats` and `test-enablement-baseline` artifacts
- Setup both JSON files in appropriate directories:
  - `test_enablement_stats.json` → `$GITHUB_WORKSPACE/summaries/`
  - `test_enablement_baseline.json` → `$GITHUB_WORKSPACE/TestEnablement/`
- Added status messages indicating which file will be used (stats, baseline, or XML fallback)

### 4. Added Validation Script

Created `test_json_format.py` to validate JSON format compatibility:
- Checks that both JSON files have the required structure
- Validates presence of all required fields
- Compares structures between baseline and stats files
- Ensures compatibility for scripts that use these files

## JSON Structure Comparison

### Before (test_enablement_stats.json - Old Format)
```json
{
  "total_unique_tests": 150,
  "targets": {
    "HW_PVRHD_Leo": {
      "enabled": 49,
      "disabled": 0,
      "total": 49,
      "enabled_pct": 100.0
    }
  },
  "suites": {
    "SuiteName": {
      "test_count": 10
    }
  }
}
```

### After (test_enablement_stats.json - New Format)
```json
{
  "metadata": {
    "generated_at": "2026-01-28T07:15:00.000000+00:00",
    "source_file": "test_list_*.csv",
    "description": "Test enablement statistics generated from L3 test results"
  },
  "statistics": {
    "total_targets": 22,
    "total_tests": 1559,
    "total_enabled": 1221,
    "total_disabled": 338,
    "overall_enabled_percentage": 78.3,
    "hw_targets_count": 3,
    "vstb_targets_count": 19,
    "targets_with_zero_tests": []
  },
  "targets": {
    "HW_PVRHD_Leo": {
      "enabled": 49,
      "disabled": 0,
      "total": 49,
      "enabled_percentage": 100.0
    }
  }
}
```

### test_enablement_baseline.json (Reference Format)
```json
{
  "metadata": {
    "generated_at": "2026-01-28T07:11:47.774075+00:00",
    "source_file": "test_reference_baseline.xlsx",
    "description": "Test reference baseline data for trend tracking in evo_mw release workflow"
  },
  "statistics": {
    "total_targets": 22,
    "total_tests": 1559,
    "total_enabled": 1221,
    "total_disabled": 338,
    "overall_enabled_percentage": 78.3,
    "hw_targets_count": 3,
    "vstb_targets_count": 19,
    "targets_with_zero_tests": []
  },
  "targets": {
    "HW_PVRHD_Leo": {
      "enabled": 49,
      "disabled": 0,
      "total": 49,
      "enabled_percentage": 100.0
    }
  }
}
```

## Benefits

1. **Format Consistency**: Both JSON files now have identical structure
2. **Interchangeability**: Scripts can use either file without modification
3. **Better Data Source**: Prioritizes actual test data (stats) over reference data (baseline)
4. **Artifact Availability**: Stats file is now available as an artifact for debugging and analysis
5. **Fallback Strategy**: Graceful degradation if stats file is not available
6. **Validation**: Automated validation ensures format compatibility

## Testing

To test the changes:

1. **Run the workflow** to generate both JSON files
2. **Check artifacts** for `test-enablement-stats` artifact
3. **Run validation script**:
   ```bash
   cd .github/scripts
   python3 test_json_format.py
   ```
4. **Verify graph generation** in the workflow output
5. **Check L3 analysis logs** to confirm which JSON file is being used

## Files Modified

1. `.github/workflows/agent_release_tag_report.yml`
   - Updated `generate_summary_stats()` function
   - Updated `write_enhanced_summary()` function
   - Added artifact upload step
   - Updated L3 analysis artifact download and setup

2. `.github/scripts/analyze_l3_workflow_failures.py`
   - Updated data source priority logic (2 locations)

3. `.github/scripts/test_json_format.py` (new file)
   - Validation script for JSON format compatibility

4. `.github/scripts/.gitignore`
   - Added `test_enablement_stats.json` to avoid committing generated files

## Backward Compatibility

The changes maintain backward compatibility:
- Scripts using `test_enablement_stats['targets'][target_name]['enabled']` continue to work
- Scripts accessing statistics can use either old or new format
- Fallback to baseline ensures existing functionality works if stats file is unavailable
- XML parsing provides ultimate fallback

## Future Enhancements

Potential future improvements:
1. Deprecate `test_enablement_baseline.json` in favor of always using stats file
2. Add JSON schema validation to catch format issues earlier
3. Create a unified test enablement data class for easier access
4. Add more detailed statistics (per-suite, per-project, etc.)
