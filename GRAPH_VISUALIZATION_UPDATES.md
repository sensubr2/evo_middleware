# L3 Failure Analysis Graph Visualization Updates

## Summary
Updated the L3 failure analysis visualization script (`analyze_l3_workflow_failures.py`) to improve chart readability and organization based on user feedback.

## Changes Implemented

### 1. Bar Width Reduction ✅
**What Changed:** Reduced bar widths across all chart types for better readability
- Project Summary Bar Chart: `width = 0.35` (was `0.6`)
- Target Summary Bar Chart: `width = 0.35` (was `0.7`)
- Failure Type Analysis Bar Chart: `width = 0.35` (was `0.6`)
- Target-wise Failure Type Bar Chart: `height = 0.35` (was `0.6`)
- Target Daily Summary Chart: `bar_width = 0.35 / num_targets` (was `0.8 / num_targets`)

**Impact:** All bars are now consistently smaller and more visually appealing

### 2. Label Simplification ✅
**What Changed:** Removed "Pass:" and "Fail:" text labels from stacked bars, showing only counts
- Changed from: `f'Pass: {int(height)}'` → `f'{int(height)}'`
- Changed from: `f'Fail: {fail_count}'` → `f'{fail_count}'`

**Impact:** Cleaner, less cluttered visualizations with better readability

### 3. Color Code Updates ✅
**What Changed:** Updated color codes for failure types to match user preferences
- **New failures**: `#9b59b6` (Purple) - was `#ff9500` (Orange)
- **Continuous failures**: `#dc3545` (Red) - unchanged
- **Intermittent failures**: `#ffc107` (Yellow) - unchanged

**Impact:** More intuitive color scheme with purple for new issues, red for serious continuous failures, and yellow for intermittent issues

### 4. Chart Reordering ✅
**What Changed:** Reorganized the order of charts in the generated report

**New Order:**
1. Test Failure Ranking Chart
2. Target-wise Failure Type Analysis Bar Chart
3. Failure Type Analysis Bar Chart
4. Project Summary Bar Chart
5. Target Summary Bar Chart

**Previous Order:**
1. Project Summary Bar Chart
2. Target Daily Summary Charts
3. Failure Type Analysis Bar Chart
4. Test Failure Ranking Chart
5. Target Summary Bar Chart
6. Target-wise Failure Type Analysis Bar Chart

**Impact:** More logical flow - starts with test-level details, then target-level, then project-level summaries

### 5. All Project Graphs in Target Summary ✅
**Status:** Already working correctly - the script generates one graph per project
- Generates files like: `target_summary_bar_chart_{date}_Airtel.png`
- Generates files like: `target_summary_bar_chart_{date}_Bein.png`
- Generates files like: `target_summary_bar_chart_{date}_Tataplay.png`
- Each project graph shows all targets for that project

**Impact:** All projects (Airtel, Bein, Tataplay, etc.) are properly displayed with their own graphs

## Testing

### Unit Test
Successfully ran `test_bar_chart.py` which verified:
- ✅ Matplotlib integration working
- ✅ Chart generation with new settings
- ✅ Smaller bar widths applied
- ✅ Label changes applied
- ✅ Output file created successfully

### Integration Test
To fully test in workflow context:
1. Trigger the "Agent evo_mw release" workflow
2. Wait for L3 failure analysis to complete
3. Download and review generated chart artifacts
4. Verify all changes are visible in the charts

## Files Modified

### `.github/scripts/analyze_l3_workflow_failures.py`
**Lines Modified:**
- Lines 1217-1218: Project Summary bar width reduced to 0.35
- Lines 1236-1249: Project Summary label text simplified (removed "Pass:"/"Fail:" prefixes)
- Lines 1351: Target Daily Summary bar width calculation updated to 0.35 / num_targets
- Lines 1526-1537: Failure Type Analysis bar width reduced to 0.35, colors updated (New=#9b59b6)
- Lines 1926: Target Summary bar width reduced to 0.35
- Lines 1943-1956: Target Summary label text simplified (removed "Pass:"/"Fail:" prefixes)
- Lines 2095-2106: Target-wise Failure Type bar height reduced to 0.35, colors updated (New=#9b59b6)
- Lines 2322-2601: Chart sections reordered in generate_report() function

## Benefits

1. **Better Readability**: Smaller bars prevent visual clutter
2. **Cleaner Design**: Removing redundant labels reduces noise
3. **Intuitive Colors**: Purple for new issues is more distinctive than orange
4. **Logical Flow**: Reordered charts follow a natural progression from specific to general
5. **Complete Coverage**: All projects get their own detailed target summary graphs

## Backward Compatibility

- ✅ No breaking changes to function signatures
- ✅ Same chart types generated
- ✅ Same file naming conventions
- ✅ Compatible with existing workflow configuration
- ✅ All existing features preserved

## Next Steps

1. Monitor the next scheduled workflow run (Agent evo_mw release at 11:15 PM IST)
2. Review generated charts in workflow artifacts
3. Gather feedback from stakeholders
4. Make any additional adjustments if needed

## Related Issues

- Original request from GitHub Actions workflow run: `Agent evo_mw release` run #152 (2026-01-04)
  - Workflow: `.github/workflows/agent_release_tag_report.yml`
  - Run ID: 20696821580
- PR: Created for branch `copilot/update-graph-bar-charts`
