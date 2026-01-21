# Test Reference Data

## Overview

This directory contains test reference data used for tracking test enablement trends over time in the evo_mw release agent workflows.

## Files

### `test_reference_baseline.xlsx`

Excel file containing baseline test count data for various target platforms. This file serves as a reference for trend generation and tracking test enablement progress.

**Data Structure:**
- **Target Name**: Platform/device identifier (e.g., vSTB_PVRHD_Leo, HW_ZapHD_Nova)
- **Total Tests**: Total number of tests available for the target
- **Total Enabled**: Number of tests currently enabled
- **Total Disabled**: Number of tests currently disabled

**Summary Statistics:**
- Total targets: 22
- Total tests across all targets: 1,430
- Total enabled tests: 1,092
- Total disabled tests: 338

### `test_reference_data.py`

Python script to generate or update the `test_reference_baseline.xlsx` file.

**Usage:**
```bash
# Generate the Excel file in the current directory
python3 test_reference_data.py

# Generate the Excel file at a specific path
python3 test_reference_data.py /path/to/output.xlsx
```

**Requirements:**
- Python 3.x
- openpyxl library (specified in requirements.txt)

### `generate_test_enablement_json.py`

Python script to convert the Excel baseline file to JSON format for use in workflows.

**Usage:**
```bash
# Generate JSON from default Excel file
python3 generate_test_enablement_json.py

# Generate JSON from specific Excel file
python3 generate_test_enablement_json.py input.xlsx output.json
```

**Output (`test_enablement_baseline.json`):**
- **metadata**: Generation timestamp, source file, description
- **statistics**: Overall statistics (total targets, tests, enabled/disabled counts, percentages)
- **targets**: Array of target objects with test counts and percentages

**Requirements:**
- Python 3.x
- openpyxl library (specified in requirements.txt)

## Integration with evo_mw Release Workflow

The test reference data is used by the **Agent evo_mw release** workflow (`agent_release_tag_report.yml`) for:

1. **Baseline JSON Generation**: Converts Excel baseline to JSON format for programmatic access
2. **Trend Generation**: Track test enablement progress over time
3. **Baseline Comparison**: Compare current test counts against baseline values
4. **Test Coverage Analysis**: Identify gaps in test coverage across different targets

### Workflow Steps

The workflow includes a dedicated step called **"Generate Test Enablement Baseline JSON"** that:

1. Runs `generate_test_enablement_json.py` to convert the Excel file to JSON
2. Generates `test_enablement_baseline.json` with:
   - Metadata (generation time, source file)
   - Overall statistics (total targets, tests, enabled/disabled counts, percentages)
   - Per-target details (test counts and enablement percentages)
3. Copies the JSON file to NFS at `$NFS_PATH/summaries/` for use by `consolidate_reports.py`
4. This step runs before "Generate Test Enablement Summary Table"

### Workflow Triggers

The Agent evo_mw release workflow is triggered by:

1. **Scheduled Run**: Daily at 11:15 PM IST (17:45 UTC)
2. **Manual Trigger**: Via workflow_dispatch for on-demand runs
3. **Push Trigger**: When test reference data files are updated
   - Branches: `master`, `copilot/**`
   - Paths: `.github/scripts/test_reference_baseline.xlsx`, `.github/scripts/test_reference_data.py`

### Testing Workflow Integration

When you update the test reference data:

1. Modify the data in `test_reference_data.py`
2. Run the script to regenerate the Excel file
3. Commit and push the changes to a copilot branch
4. The workflow will automatically trigger to validate the changes
5. Review the workflow results before merging the PR

## Updating Test Reference Data

To update the baseline test counts:

1. **Edit the data in `test_reference_data.py`:**
   ```python
   TEST_REFERENCE_DATA = [
       ("Target_Name", total_tests, enabled_tests, disabled_tests),
       # Add or modify entries as needed
   ]
   ```

2. **Regenerate the Excel file:**
   ```bash
   cd .github/scripts
   python3 test_reference_data.py
   ```

3. **Verify the changes:**
   - Check the script output for summary statistics
   - Open the Excel file to visually verify the data
   - Ensure all targets have correct test counts

4. **Commit and push:**
   ```bash
   git add test_reference_baseline.xlsx test_reference_data.py
   git commit -m "Update test reference data"
   git push
   ```

## Target Categories

The test reference data includes targets from different categories:

### Hardware Targets (HW)
- HW_PVRHD_Leo
- HW_ZapHD_Nova
- HW_ZapHDHEVC_IVY

### Virtual Set-Top Boxes (vSTB)

**DVR Lite Type 1.5 HD:**
- vSTB_DvrliteType1.5HD_Humax
- vSTB_DvrliteType1.5HD_Tch

**DVR Lite Type 2 HD:**
- vSTB_DvrliteType2HD_Tch

**Kaon Platforms:**
- vSTB_Kaon_7325

**PVR HD:**
- vSTB_PVRHD_Leo
- vSTB_PVRHD_Pace
- vSTB_PVRHD_Tch

**Zap HD:**
- vSTB_ZapHD_Jade
- vSTB_ZapHD_Jupiter
- vSTB_ZapHD_Kaon
- vSTB_ZapHD_Nova
- vSTB_ZapHD_Pace
- vSTB_ZapHD_Panna
- vSTB_ZapHD_Phoenix1
- vSTB_ZapHD_T51
- vSTB_ZapHD_T52
- vSTB_ZapHD_Tch
- vSTB_ZapHD_Zoran

**Zap HD HEVC:**
- vSTB_ZapHDHEVC_IVY

## Best Practices

1. **Keep data synchronized**: Update the test reference data whenever significant changes are made to test suites
2. **Document changes**: Include clear commit messages explaining why test counts changed
3. **Verify accuracy**: Always double-check test counts before committing changes
4. **Monitor trends**: Regularly review trends to identify testing gaps or improvements
5. **Automate updates**: Consider automating the update process by parsing actual test results

## Troubleshooting

### Excel file not generating

**Issue**: Script fails with import error for openpyxl

**Solution**: Install the required dependencies:
```bash
pip3 install -r requirements.txt
```

### Workflow not triggering on push

**Issue**: Workflow doesn't run after pushing changes

**Solution**: 
- Verify you're pushing to a monitored branch (master or copilot/**)
- Check that you've modified one of the monitored files
- Review the workflow file for any syntax errors

### Data validation errors

**Issue**: Test counts don't match expected values

**Solution**:
- Verify the source of the data
- Cross-reference with actual test results
- Check for recent changes in test suites

## Related Documentation

- [Agent evo_mw release workflow](./../workflows/agent_release_tag_report.yml)
- [Weekly Summary Tables](../workflows/WEEKLY_SUMMARY_TABLES_IMPLEMENTATION.md)
- [Release Tag Agent Flow](../workflows/RELEASE_TAG_AGENT_FLOW.md)
- [Troubleshooting Release Report](../workflows/TROUBLESHOOTING_RELEASE_REPORT.md)

## Support

For questions or issues related to test reference data:
1. Check the related documentation above
2. Review the workflow logs in GitHub Actions
3. Contact the evo_middleware team
