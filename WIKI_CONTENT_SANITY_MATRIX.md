# Wiki Update Content for evo_mw-metrics-L3

This document contains the content to be added to the wiki page:
https://github.com/synamedia-evo-sw/evo_middleware/wiki/evo_mw-metrics-L3

---

## Sanity Test Matrix

### Overview
The Sanity Test Matrix provides visual tracking of test enablement status against the requirement of 277 sanity tests per target. This feature was implemented as part of the L3 test metrics tracking system.

### Requirement
**Each target should have 277 sanity tests enabled for comprehensive testing coverage.**

This is a baseline requirement to ensure adequate test coverage across all targets in the evo_middleware project.

### Matrix Components

The sanity matrix uses stacked bar charts to visualize test enablement status:

- **Tests Enabled (Green):** Count of currently enabled tests (passes + failures from latest run)
- **Tests Disabled (Red):** Gap to reach 277 tests (calculated as: 277 - enabled)
- **Sanity Line (Yellow):** Horizontal dashed reference line showing the 277 target
- **Per-Target Breakdown:** Individual bars for each target within a project

### Projects Tracked

The sanity matrix is generated for the following projects:
- **Tataplay** - Including HW and vSTB targets
- **Bein** - Including HW and vSTB targets
- **Beinc** - Including HW and vSTB targets
- **Airtel** - Including HW and vSTB targets

Each project gets its own dedicated chart showing all targets within that project.

### How to Read the Charts

1. **Green bar height** = Number of enabled tests (those currently running)
2. **Red bar height** = Number of tests still needed to reach 277
3. **Total bar height** = Should reach or exceed 277 (sanity requirement)
4. **Goal:** Maximize green (enabled), minimize red (disabled)

#### Visual Indicators
- Each bar is labeled with the count of enabled and disabled tests
- "Sanity: 277" appears at the top of each bar
- X-axis shows target names (rotated for readability)
- Y-axis shows test count (0 to ~280)
- Yellow dashed line at 277 provides a clear visual reference

### Compliance Levels

Use these guidelines to assess test enablement status:

| Level | Percentage | Test Count | Status | Action Needed |
|-------|-----------|------------|--------|---------------|
| 🟢 **Compliant** | 95%+ | 260+ tests | Meeting requirements | Maintain current level |
| 🟡 **Partially Compliant** | 80-95% | 222-259 tests | Close to target | Enable remaining tests |
| 🟠 **Below Target** | 50-80% | 139-221 tests | Significant gap | Prioritize test enablement |
| 🔴 **Non-Compliant** | <50% | <139 tests | Critical gap | Immediate action required |

### Example Interpretations

#### Example 1: Well-Enabled Target
- **Enabled:** 270 tests (green bar)
- **Disabled:** 7 tests (small red section)
- **Status:** 🟢 97.5% compliant
- **Action:** Add 7 more tests to reach 100%

#### Example 2: Partially Enabled Target
- **Enabled:** 180 tests (green bar)
- **Disabled:** 97 tests (larger red section)
- **Status:** 🟠 65% compliant
- **Action:** Focus on enabling 97 additional tests

#### Example 3: Low Enablement Target
- **Enabled:** 90 tests (small green bar)
- **Disabled:** 187 tests (large red section)
- **Status:** 🔴 32.5% compliant
- **Action:** Critical - significant test enablement work needed

### Location in Reports

The Sanity Test Matrix can be found in:

1. **Daily L3 Report**
   - Section: "📊 Sanity Test Matrix"
   - Location: After Target Summary charts, before Target Daily Summary
   - Format: Embedded PNG images

2. **Email Reports**
   - Included as base64-encoded images
   - One chart per project
   - Automatically delivered with daily L3 reports

3. **Workflow Artifacts**
   - Available in GitHub Actions workflow artifacts
   - Retention: 30 days (as per artifact retention policy)
   - File naming: `sanity_test_matrix_<report_date>_<ProjectName>.png`

### Update Frequency

- **Generated:** Daily with L3 workflow runs
- **Schedule:** As part of `agent_release_tag_report.yml` workflow (11:15 PM IST / 17:45 UTC)
- **Data Source:** Latest workflow run data from L3 test execution
- **Included in:** Consolidated daily release reports

### Technical Details

#### Implementation
- **Script:** `.github/scripts/analyze_l3_workflow_failures.py`
- **Function:** `generate_sanity_test_matrix()`
- **Technology:** Python with matplotlib for chart generation
- **Output Format:** PNG images (300-500KB per project)

#### Data Calculation
```
Enabled Tests = Passes + Failures (from latest run)
Disabled Tests = 277 - Enabled Tests
Per-Target Distribution = Total Enabled / Number of Targets in Project
```

#### File Naming Convention
```
sanity_test_matrix_<report_basename>_<ProjectName>.png

Examples:
- sanity_test_matrix_20260113_Tataplay.png
- sanity_test_matrix_20260113_Bein.png
- sanity_test_matrix_20260113_Airtel.png
```

### Viewing the Matrices

#### In Daily Reports (Markdown)
Navigate to the L3 failure analysis report and scroll to the "Sanity Test Matrix" section. Each project will have its own chart displayed.

#### In Email Reports (HTML)
Open the daily L3 email report. Charts are embedded as images and will display directly in the email (no download needed).

#### From Artifacts
1. Go to the workflow run in GitHub Actions
2. Download the report artifacts
3. Extract and open PNG files

### Maintenance and Updates

#### Updating the Sanity Requirement
If the 277 test requirement changes:
1. Edit `.github/scripts/analyze_l3_workflow_failures.py`
2. Locate the `generate_sanity_test_matrix()` function
3. Update the `SANITY_TOTAL = 277` constant
4. Commit and push changes

#### Adding New Projects
New projects are automatically included when:
1. They appear in `project_daily_passes` or `project_daily_failures` data
2. They have test run data in the analysis period
3. No code changes needed - charts auto-generate

### Troubleshooting

#### Charts Not Appearing in Reports
**Possible Causes:**
- Matplotlib not installed in workflow environment
- No test data available for the analysis period
- Workflow run failures

**Solution:**
- Check workflow logs for errors
- Verify test runs completed successfully
- Ensure dependencies are installed

#### All Red Bars (No Enabled Tests)
**Possible Causes:**
- Test data extraction issue
- CSV artifacts not available
- Date range mismatch

**Solution:**
- Verify CSV artifacts are uploaded by test jobs
- Check project names match exactly
- Review workflow run logs

#### Missing Project Charts
**Possible Causes:**
- Project filtered out due to no data
- Project name mismatch
- Test runs didn't execute for that project

**Solution:**
- Check project has test runs in the analysis period
- Verify project name spelling matches
- Review console output for skipped projects

### Related Documentation

- [SANITY_TEST_MATRIX_IMPLEMENTATION.md](../SANITY_TEST_MATRIX_IMPLEMENTATION.md) - Detailed implementation guide
- [README_daily_release_and_l3.md](../.github/workflows/README_daily_release_and_l3.md) - Daily release workflow documentation
- [README_L3_FAILURE_ANALYSIS.md](../.github/scripts/README_L3_FAILURE_ANALYSIS.md) - L3 failure analysis documentation

### Contact and Support

For issues, questions, or feature requests related to the Sanity Test Matrix:
- Open an issue in the repository
- Contact the DevOps/QA team
- Review workflow logs for diagnostic information

---

**Last Updated:** 2026-01-13  
**Feature Version:** 1.0  
**Implemented By:** GitHub Copilot  
**Related Issue:** Create sanity test matrices with stacked bar graphs
