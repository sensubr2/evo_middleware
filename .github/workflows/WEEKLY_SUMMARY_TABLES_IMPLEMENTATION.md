# Weekly Summary Tables Implementation

## Overview

This document describes the implementation of weekly summary tables for L3 test increment tracking, added to the evo_mw-matrics-L3 wiki page.

## Problem Statement

The requirement was to add summary tables to the main wiki page showing:
1. Table showing test increment counts by project (Tataplay, Bein, Airtel, Bein-c) for current month/week
2. Tables for each project showing target-level test increment counts
3. Constants: Sanity count (277) and can_automate (156) for calculating % coverage weekly
4. Add manual workflow trigger option to update wiki (default: false)

## Solution

### 1. Weekly Summary Tables

Two types of tables are automatically generated and added to the main wiki page:

#### Table 1: Project-Level Summary

Shows aggregated statistics for each project:

| Column | Description |
|--------|-------------|
| Project | Project name (Tataplay, Bein, Airtel, Bein-c) |
| Enabled Tests | Total enabled tests across all targets |
| Targets | Number of targets in the project |
| Increment (Week) | Change from previous week (+/- count) |
| Sanity Target | Required sanity test count (277) |
| Coverage % | `(enabled / sanity) * 100` |
| Can Automate | Max automatable tests (156) |
| Auto Coverage % | `(enabled / can_automate) * 100` |

#### Table 2: Target-Level Details

One table per project showing details for each target:

| Column | Description |
|--------|-------------|
| Target | Target name |
| Enabled Tests | Tests enabled for this target |
| Disabled Tests | Tests disabled for this target |
| Total | Total tests (enabled + disabled) |
| Increment | Change from previous week |
| Sanity Gap | Tests needed to reach 277, or ✓ if met |
| Coverage % | `(enabled / 277) * 100` |

### 2. Manual Workflow Trigger Option

Added `update_wiki` parameter to workflow inputs:
- **Default**: `false` (wiki not updated on manual runs)
- **When true**: Wiki is updated even on manual workflow triggers
- **Scheduled runs**: Wiki is always updated

## Implementation Details

### New Script: `generate_weekly_summary.py`

**Purpose**: Generate markdown tables for weekly summary

**Key Functions**:

1. `load_test_enablement_data(nfs_path)`: Loads test statistics from JSON
2. `load_historical_data(wiki_dir)`: Loads previous weeks' data for increment calculation
3. `generate_project_summary_table(...)`: Creates Table 1 (project-level)
4. `generate_target_level_tables(...)`: Creates Table 2 (target-level)
5. `update_historical_data_for_week(...)`: Updates and maintains 8 weeks of history

**Historical Data Storage**:
- File: `test_increment_history.json` in wiki repository
- Structure:
  ```json
  {
    "weekly": {
      "2026-01-12": {
        "Tataplay": {"enabled": 535, "disabled": 14, "total_targets": 2},
        "Bein": {"enabled": 260, "disabled": 17, "total_targets": 1},
        ...
      },
      "2026-01-19": {...}
    }
  }
  ```
- Keeps last 8 weeks of data
- Week starts on Monday (ISO week convention)

**Constants**:
- `SANITY_COUNT = 277`: Required sanity test count per target
- `CAN_AUTOMATE = 156`: Maximum automatable tests per target

### Updated Script: `update_wiki_page.py`

**New Function**: `update_weekly_summary_tables(report_date, nfs_path)`

- Calls `generate_weekly_summary.py` subprocess
- Inserts tables between markers in main wiki page
- Markers:
  - `<!-- AUTO-GENERATED WEEKLY SUMMARY - DO NOT EDIT BELOW THIS LINE -->`
  - Positioned before daily runs section

**Updated Main Function**: `update_wiki_page(report_date, run_id, image_dir, nfs_path=None)`

- Now accepts optional 4th parameter: `nfs_path`
- If provided, generates and updates weekly summary tables

### Workflow Changes: `agent_release_tag_report.yml`

**New Input Parameter**:
```yaml
update_wiki:
  description: 'Update wiki - Set to true to update wiki with test results and graphs. By default, wiki is only updated for scheduled runs.'
  required: false
  type: boolean
  default: false
```

**Updated Wiki Upload Condition**:
```yaml
if: always() && (github.event_name == 'schedule' || inputs.update_wiki == true)
```

**Updated Script Call**:
```bash
# Pass NFS path for weekly summary generation
NFS_RUN_PATH="/auto/spvss-evo-astro/IB_CI/RUNNER_JOBS/${{ github.run_id }}"
python3 ../.github/scripts/update_wiki_page.py "$REPORT_DATE" "${{ github.run_id }}" "$DATE_DIR" "$NFS_RUN_PATH"
```

## Data Flow

```
1. L3 Tests Run → Generate test_enablement_stats.json
                  └─> Stored in NFS: /auto/spvss-evo-astro/IB_CI/RUNNER_JOBS/{run_id}/summaries/

2. Wiki Update Process:
   a. update_wiki_page.py called with NFS path
   b. Calls generate_weekly_summary.py:
      - Loads test_enablement_stats.json from NFS
      - Loads test_increment_history.json from wiki
      - Calculates weekly increments
      - Generates markdown tables
      - Updates history file
   c. Inserts tables into main wiki page
   d. Commits and pushes to wiki repository

3. Historical Data:
   - test_increment_history.json stored in wiki repo
   - Updated weekly
   - Contains last 8 weeks of data
```

## Wiki Page Structure

```markdown
# evo_mw L3 Metrics

[... existing content ...]

<!-- AUTO-GENERATED WEEKLY SUMMARY - DO NOT EDIT BELOW THIS LINE -->

## 📈 Project Test Increment Summary - Jan 2026

**Week Starting:** 2026-01-12  
**Report Date:** 2026-01-17

| Project | Enabled Tests | Targets | Increment (Week) | ... |
|---------|--------------|---------|------------------|-----|
| Tataplay | 535 | 2 | +15 | ... |
| Bein | 260 | 1 | +5 | ... |
...

## 🎯 Target-Level Test Increment Details - Jan 2026

### Tataplay Project Targets
| Target | Enabled Tests | ... |
|--------|--------------|-----|
...

<!-- AUTO-GENERATED DAILY RUNS - DO NOT EDIT BELOW THIS LINE -->

[... daily run links ...]
```

## Usage

### Automatic (Scheduled Runs)

**When**: Every day at 11:15 PM IST (17:45 UTC)
**What happens**:
1. L3 tests run and generate test_enablement_stats.json
2. Wiki is automatically updated with:
   - New child page for the day
   - Link on main page
   - **Weekly summary tables (refreshed with latest data)**

### Manual Workflow Trigger

#### Option 1: Skip Wiki Update (Default)
```
Actions → Agent evo_mw release → Run workflow
- update_wiki: false (default)
```
→ Tests run but wiki is NOT updated

#### Option 2: Include Wiki Update
```
Actions → Agent evo_mw release → Run workflow
- update_wiki: true
```
→ Tests run AND wiki is updated with child page and weekly summaries

## Coverage Calculations

### Sanity Coverage %
```
Coverage = (Enabled Tests / 277) × 100
```
- Target: Each target should have 277 tests enabled
- >100% indicates target has exceeded sanity requirements

### Automation Coverage %
```
Auto Coverage = (Enabled Tests / 156) × 100
```
- Target: Each target should have 156 automatable tests
- >100% indicates more tests than automation target

### Weekly Increment
```
Increment = Current Week Enabled - Previous Week Enabled
```
- Positive: Tests were added
- Negative: Tests were removed/disabled
- Zero: No change

## Benefits

1. **Visibility**: Easy to see test growth trends week-over-week
2. **Accountability**: Track which projects/targets are improving
3. **Coverage Tracking**: See how close each target is to sanity requirements
4. **Historical Context**: 8 weeks of data for trend analysis
5. **Manual Control**: Option to skip wiki updates on manual test runs

## Example Output

### Project Summary Table
```
| Project  | Enabled Tests | Targets | Increment (Week) | Sanity Target | Coverage % | Can Automate | Auto Coverage % |
|----------|--------------|---------|------------------|---------------|------------|--------------|----------------|
| Tataplay | 535          | 2       | +15              | 277           | 96.6%      | 156          | 100.0%         |
| Bein     | 260          | 1       | +5               | 277           | 93.9%      | 156          | 100.0%         |
| Airtel   | 250          | 1       | +8               | 277           | 90.3%      | 156          | 100.0%         |
| Bein-c   | 255          | 1       | +3               | 277           | 92.1%      | 156          | 100.0%         |
```

### Target-Level Table (Example: Tataplay)
```
| Target                   | Enabled Tests | Disabled Tests | Total | Increment | Sanity Gap | Coverage % |
|--------------------------|--------------|----------------|-------|-----------|------------|------------|
| Tataplay_HW_PVRHD_Gemini | 270          | 7              | 277   | +8        | -7         | 97.5%      |
| Tataplay_HW_PVRHD_Leo    | 265          | 12             | 277   | +7        | -12        | 95.7%      |
```

## Troubleshooting

### Issue: Weekly summary not appearing

**Causes**:
1. Test enablement stats file missing
2. NFS path not accessible
3. Script error

**Solutions**:
1. Check workflow logs for "Updating wiki page with daily section and weekly summaries"
2. Verify test_enablement_stats.json exists in NFS path
3. Check for Python errors in wiki upload step

### Issue: Increments show as 0

**Cause**: No historical data yet (first run)

**Solution**: Wait until next week's run - increments will calculate once history exists

### Issue: Wrong project assignment

**Cause**: Target name doesn't match project naming patterns

**Solution**: Update `generate_target_level_tables()` function to handle new naming patterns

## Future Enhancements

Potential improvements:

1. **Monthly Summary**: Aggregate monthly data in addition to weekly
2. **Graphical Trends**: Generate line charts showing coverage trends
3. **Target Alerts**: Highlight targets below threshold coverage
4. **Comparison View**: Compare current month vs previous month
5. **Export**: Generate CSV/Excel export of summary data

## Related Files

- **Script**: `.github/scripts/generate_weekly_summary.py`
- **Script**: `.github/scripts/update_wiki_page.py`
- **Workflow**: `.github/workflows/agent_release_tag_report.yml`
- **Main Wiki Page**: Wiki repository `evo_mw-matrics-L3.md`
- **Historical Data**: Wiki repository `test_increment_history.json`
- **Source Data**: NFS `/auto/spvss-evo-astro/IB_CI/RUNNER_JOBS/{run_id}/summaries/test_enablement_stats.json`

---

**Implementation Date**: 2026-01-17  
**Commit**: 40e0bb092  
**Status**: ✅ Complete and tested
