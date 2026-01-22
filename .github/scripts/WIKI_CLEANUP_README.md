# Wiki Page Cleanup Guide

This guide explains how to clean up old L3 metrics wiki pages and create fresh pages with the latest HTML reports.

## Problem Statement

Over time, the wiki accumulates many dated child pages (e.g., `evo_mw-matrics-L3-2026-01-19.md`). These need to be periodically cleaned up while keeping recent reports accessible.

## Solution Overview

1. **Automated Chart Generation**: Charts are automatically generated and uploaded by the `agent_release_tag_report.yml` workflow
2. **Wiki Page Creation**: The `update_wiki_page.py` script creates new wiki pages for each day's run
3. **Old Page Cleanup**: Use the `cleanup_wiki_pages.py` script to remove old dated pages

## Quick Start

### Option 1: Manual Cleanup via GitHub Web UI

1. Go to https://github.com/synamedia-evo-sw/evo_middleware/wiki
2. Navigate to the wiki pages you want to delete
3. Click on the page, then click "Edit" and "Delete Page"
4. Repeat for each old dated page you want to remove

### Option 2: Automated Cleanup via Script

```bash
# Step 1: Clone the wiki repository
git clone https://github.com/synamedia-evo-sw/evo_middleware.wiki.git wiki_repo
cd wiki_repo

# Step 2: Run cleanup script (dry-run first to see what will be deleted)
python3 ../.github/scripts/cleanup_wiki_pages.py . --keep-days 30 --dry-run

# Step 3: If the dry-run looks good, run actual cleanup
python3 ../.github/scripts/cleanup_wiki_pages.py . --keep-days 30

# Step 4: Commit and push changes
git add .
git commit -m "Clean up old L3 metrics pages older than 30 days"
git push
```

## Usage Examples

### Keep only the last 30 days of reports (recommended)
```bash
python3 cleanup_wiki_pages.py /path/to/wiki --keep-days 30
```

### Keep only the last 7 days (for testing)
```bash
python3 cleanup_wiki_pages.py /path/to/wiki --keep-days 7
```

### Remove ALL dated child pages (clean slate)
```bash
python3 cleanup_wiki_pages.py /path/to/wiki --keep-days 0
```

### Dry run (see what would be deleted without actually deleting)
```bash
python3 cleanup_wiki_pages.py /path/to/wiki --keep-days 30 --dry-run
```

## What the Script Does

1. **Identifies dated wiki pages**: Finds files like `evo_mw-matrics-L3-YYYY-MM-DD.md`
2. **Checks age**: Compares each page's date against the `--keep-days` threshold
3. **Deletes old pages**: Removes pages older than the threshold
4. **Cleans up images**: Removes corresponding image directories in `images/l3-metrics/YYYY-MM-DD/`
5. **Updates main page**: Removes links to deleted pages from `evo_mw-matrics-L3.md`
6. **Preserves recent data**: Keeps the `images/l3-metrics/latest/` directory and recent pages

## Automated Wiki Updates

The wiki is automatically updated by the `agent_release_tag_report.yml` workflow:

1. **Daily Schedule**: Runs at 11:15 PM IST (17:45 UTC)
2. **Chart Generation**: Creates PNG charts via `analyze_l3_workflow_failures.py`
3. **Wiki Upload**: Uploads charts and creates child pages via `update_wiki_page.py`
4. **HTML Reports**: Converts markdown to HTML via `convert_l3_report_to_html.py`

### Key Workflow Steps (lines 1031-1129 in agent_release_tag_report.yml):

```yaml
- name: Upload PNG Graphs to Wiki
  run: |
    # Clone wiki repository
    git clone "$WIKI_REPO" "$WIKI_DIR"
    
    # Create date-specific directory
    DATE_DIR="$IMAGES_DIR/$REPORT_DATE"
    mkdir -p "$DATE_DIR"
    
    # Copy PNG files
    cp *.png "$DATE_DIR/"
    
    # Update wiki page
    python3 update_wiki_page.py "$REPORT_DATE" "$RUN_ID" "$DATE_DIR"
    
    # Commit and push
    git add .
    git commit -m "Update L3 metrics graphs - $REPORT_DATE"
    git push
```

## Fresh Page Creation for Latest Run

To create a fresh page with the latest HTML report:

### Automatic (Recommended)
The workflow automatically creates a new child page for each run with:
- Run ID and date
- All generated charts (sanity matrix, target summary, pass count trends)
- Links back to main page and workflow run

### Manual
If you need to manually create a fresh page:

```bash
# Step 1: Get the latest run ID from GitHub Actions
# https://github.com/synamedia-evo-sw/evo_middleware/actions/workflows/agent_release_tag_report.yml

# Step 2: Get the report date (usually today or yesterday)
REPORT_DATE=$(date +%Y-%m-%d)
RUN_ID="your_run_id_here"

# Step 3: Clone wiki
git clone https://github.com/synamedia-evo-sw/evo_middleware.wiki.git wiki_repo
cd wiki_repo

# Step 4: Run update script (requires PNG files in correct location)
python3 ../.github/scripts/update_wiki_page.py "$REPORT_DATE" "$RUN_ID" "images/l3-metrics/$REPORT_DATE"

# Step 5: Commit and push
git add .
git commit -m "Add fresh L3 metrics page for $REPORT_DATE"
git push
```

## Troubleshooting

### "Permission denied" when pushing to wiki
- Ensure you have write access to the wiki repository
- Check that you're using a personal access token (PAT) with `repo` scope
- For workflows, ensure `secrets.GEN_PAT` is configured

### "No PNG files found"
- Verify the workflow has run successfully: https://github.com/synamedia-evo-sw/evo_middleware/actions
- Check the `l3-failure-analysis` artifact for PNG files
- Ensure the analyze_l3_workflow_failures.py script ran without errors

### Charts not showing in HTML report
- The convert_l3_report_to_html.py script embeds PNGs as base64
- Ensure PNG files exist in the same directory as the markdown report
- Check the HTML file size (should be larger with embedded images)

## Best Practices

1. **Regular Cleanup**: Run cleanup monthly to keep wiki manageable (keep 30-60 days)
2. **Dry Run First**: Always use `--dry-run` to preview deletions
3. **Backup Important Data**: Before major cleanup, backup important reports
4. **Monitor Workflow**: Check that daily workflow runs successfully
5. **Test After Cleanup**: Verify wiki navigation still works after cleanup

## File Structure

```
wiki_repo/
├── evo_mw-matrics-L3.md                      # Main wiki page (index)
├── evo_mw-matrics-L3-2026-01-19.md          # Daily child page
├── evo_mw-matrics-L3-2026-01-18.md          # Daily child page (older)
└── images/
    └── l3-metrics/
        ├── latest/                           # Always keep (latest charts)
        │   ├── sanity_test_matrix_Tataplay.png
        │   ├── target_summary_line_chart_{date}_Tataplay.png
        │   └── ...
        ├── 2026-01-19/                       # Date-specific directory
        │   ├── sanity_test_matrix_Tataplay.png
        │   └── ...
        └── 2026-01-18/                       # Older date directory
            └── ...
```

## Related Scripts

- `.github/scripts/analyze_l3_workflow_failures.py` - Generates charts and analysis
- `.github/scripts/update_wiki_page.py` - Creates/updates wiki pages
- `.github/scripts/convert_l3_report_to_html.py` - Converts markdown to HTML
- `.github/scripts/cleanup_wiki_pages.py` - Cleans up old wiki pages (this script)
- `.github/workflows/agent_release_tag_report.yml` - Orchestrates daily workflow

## Support

For issues or questions:
1. Check GitHub Actions logs for workflow failures
2. Review script output for error messages
3. Contact the DevOps team
4. Open an issue in the repository

## Summary

- **Chart Size Fix**: ✅ Fixed by increasing figure size to 20x14 inches
- **HTML Report**: ✅ Charts automatically embedded via base64 encoding
- **Wiki Cleanup**: ✅ Use cleanup_wiki_pages.py script (documented above)
- **Fresh Pages**: ✅ Automatically created by daily workflow
