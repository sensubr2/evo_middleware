# Child Wiki Page Implementation for Daily evo_mw Release Reports

## Overview

This document describes the implementation of child wiki pages for daily evo_mw release reports, as requested in the problem statement.

## Problem Statement

The requirement was to:
1. Create a new child page for each day with date as wiki name
2. Update the evo_mw release workflow to create new child pages for each day's report instead of adding new sections to the main wiki page

## Solution

### Previous Behavior

Before this change, the `update_wiki_page.py` script would:
- Add a new section to the main wiki page (`evo_mw-matrics-L3.md`) for each day's report
- All daily reports accumulated in a single page under a "Daily Test Run Results" section
- As more days passed, the main page would grow indefinitely

### New Behavior

After this change, the script now:
1. **Creates a child page for each day** with the naming format: `evo_mw-matrics-L3-YYYY-MM-DD.md`
2. **Updates the main page** with a link to the child page (not the full content)
3. **Preserves historical links** to previous days' child pages

## Implementation Details

### Script Changes: `.github/scripts/update_wiki_page.py`

#### 1. New Function: `create_child_page()`

Creates a standalone wiki page for a specific date containing:
- Page header with run ID, date, and navigation links
- Full daily test results and metrics
- All charts and visualizations for that date
- Navigation footer with links back to main page

```python
def create_child_page(report_date, run_id, image_dir):
    """Create a child page for the given date with all daily content."""
    CHILD_PAGE = f"evo_mw-matrics-L3-{report_date}.md"
    # ... creates page content and writes to file
    return CHILD_PAGE
```

#### 2. New Function: `update_main_wiki_page()`

Updates the main wiki page with a link to the child page:
- Adds a link entry in chronological order (newest first)
- Includes date, run ID, and last updated timestamp
- Preserves existing links to previous days

```python
def update_main_wiki_page(report_date, run_id, child_page):
    """Update the main wiki page with a link to the child page."""
    # ... creates link entry and inserts into main page
```

#### 3. Updated Main Function: `update_wiki_page()`

Orchestrates the two-step process:
1. Create child page
2. Update main page with link

#### 4. Technical Improvements

- **Fixed deprecation warning**: Changed from `datetime.utcnow()` to `datetime.now(timezone.utc)`
- **Maintained backward compatibility**: Script interface remains the same (same parameters)
- **Update support**: Running the script twice for the same date updates the existing child page

### Workflow Integration

The existing workflow in `agent_release_tag_report.yml` already calls the script correctly:

```bash
python3 ../.github/scripts/update_wiki_page.py "$REPORT_DATE" "${{ github.run_id }}" "$DATE_DIR"
```

No workflow changes are needed because:
- The script parameters remain the same
- The script is called from within the wiki directory (after cloning)
- All PNG files are already copied to the correct directories before calling the script

## Directory Structure

### Wiki Pages

```
evo_mw-matrics-L3.md                      # Main page with index of daily reports
evo_mw-matrics-L3-2026-01-14.md          # Child page for Jan 14, 2026
evo_mw-matrics-L3-2026-01-15.md          # Child page for Jan 15, 2026
evo_mw-matrics-L3-2026-01-17.md          # Child page for Jan 17, 2026
...
```

### Image Files

```
images/
└── l3-metrics/
    ├── latest/                           # Most recent graphs
    │   └── *.png
    ├── 2026-01-14/                       # Date-specific archive
    │   └── *.png
    ├── 2026-01-15/
    │   └── *.png
    └── ...
```

## Example Child Page

A child page (`evo_mw-matrics-L3-2026-01-17.md`) contains:

```markdown
# evo_mw L3 Metrics - 2026-01-17

**Run ID:** #12345  
**Report Date:** 2026-01-17  
**Last Updated:** 2026-01-17 10:30:00 UTC  
**Back to:** [Main Metrics Page](evo_mw-matrics-L3)

---

## 📊 Daily Test Results

This page contains the L3 test metrics and visualizations for 2026-01-17.

### 📊 Tataplay Project

**Sanity Test Matrix:**  
![Sanity Matrix - Tataplay](images/l3-metrics/2026-01-17/sanity_test_matrix_Tataplay.png)

**Target Summary Line Chart:**  
![Target Summary - Tataplay](images/l3-metrics/2026-01-17/target_summary_line_chart_20260117_Tataplay.png)

... (more charts and projects)

---

**Navigation:**  
- [⬅️ Back to Main Metrics Page](evo_mw-matrics-L3)
- [📊 View All Daily Reports](evo_mw-matrics-L3#daily-test-run-results)
- [🔍 Workflow Run Details](../../actions/runs/12345)
```

## Example Main Page Update

The main page includes a "Daily Test Run Results" section:

```markdown
## 📅 Daily Test Run Results

Daily test results are now organized as child pages. Click on a date below to view detailed results.

<!-- AUTO-GENERATED DAILY RUNS - DO NOT EDIT BELOW THIS LINE -->

### [2026-01-17](evo_mw-matrics-L3-2026-01-17) - Run #12345

_Last Updated: 2026-01-17 10:30:00 UTC_

View detailed test results, metrics, and visualizations for 2026-01-17.

---

### [2026-01-16](evo_mw-matrics-L3-2026-01-16) - Run #12300

_Last Updated: 2026-01-16 10:25:00 UTC_

View detailed test results, metrics, and visualizations for 2026-01-16.

---

... (more days)
```

## Benefits

### 1. Better Organization
- Each day has its own dedicated page
- Main page serves as a clean index/table of contents
- No single-page bloat issues

### 2. Improved Navigation
- Direct links to specific dates
- Easy to share links to specific days
- Clear breadcrumb navigation on child pages

### 3. Scalability
- Supports unlimited number of daily reports
- No performance degradation as history grows
- Each page loads independently

### 4. Backward Compatibility
- Existing workflow requires no changes
- Script parameters unchanged
- PNG files still uploaded to same locations

### 5. Maintainability
- Easier to update a specific day's content
- Clear separation of concerns
- Reduced risk of accidentally modifying old reports

## Testing

The implementation was tested with:

1. **Multiple date entries**: Verified that multiple child pages are created and main page contains all links
2. **Duplicate dates**: Verified that running twice for the same date updates the child page
3. **PNG file references**: Verified that images are correctly linked in child pages
4. **Navigation links**: Verified that all navigation links work correctly
5. **Syntax validation**: Python syntax validated with py_compile

## Security Considerations

- **No user input sanitization needed**: All inputs are from trusted GitHub Actions workflow
- **File paths are controlled**: Script only writes to current directory (wiki repository)
- **No shell injection risk**: No shell commands executed with user input
- **No SQL injection risk**: No database operations
- **Fixed deprecation warning**: Using timezone-aware datetime objects

## Future Enhancements

Potential improvements for future consideration:

1. **Automatic archival**: Script to move old child pages to archive section after N days
2. **Index page generation**: Auto-generate monthly or yearly index pages
3. **Search functionality**: Add search across all child pages
4. **Comparison views**: Link to compare two different days
5. **Cleanup automation**: Remove child pages older than retention period

## Documentation Updates

Updated the following documentation:
- `.github/workflows/WIKI_GRAPH_UPLOAD.md`: Added child page documentation
- This document: Complete implementation details

## Related Files

- **Script**: `.github/scripts/update_wiki_page.py`
- **Workflow**: `.github/workflows/agent_release_tag_report.yml`
- **Documentation**: `.github/workflows/WIKI_GRAPH_UPLOAD.md`
- **Main Wiki Page**: `.github/wiki/evo_mw-matrics-L3.md`

---

**Implementation Date**: 2026-01-17  
**Author**: GitHub Copilot (via automated workflow)  
**Status**: ✅ Complete and tested
