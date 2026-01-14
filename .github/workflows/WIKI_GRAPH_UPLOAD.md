# Automatic Wiki Graph Upload Feature

## Overview

This document describes the automatic upload of L3 metrics PNG graphs to the GitHub wiki, implemented as part of the `agent_release_tag_report.yml` workflow.

## Problem Statement

Previously, PNG graphs generated during L3 failure analysis were only available as workflow artifacts with a 7-day retention period. This made it difficult to:
- Access historical graphs after the retention period
- Share graphs with team members who don't have GitHub Actions access
- Compare trends over longer time periods
- Maintain a persistent visual record of test metrics

## Solution

Added automatic wiki upload functionality that runs every time the **Agent evo_mw release** workflow executes. All generated PNG graphs are automatically pushed to the wiki repository for persistent storage and easy access.

## Implementation Details

### Workflow Changes

**File**: `.github/workflows/agent_release_tag_report.yml`

Added new step "Upload PNG Graphs to Wiki" in the `l3_failure_analysis` job:

```yaml
- name: Upload PNG Graphs to Wiki
  if: always()
  continue-on-error: true
  env:
    GITHUB_TOKEN: ${{ secrets.GEN_PAT }}
  run: |
    # Clone wiki repository
    # Create directory structure
    # Copy PNG files
    # Commit and push changes
```

**Location**: After the "Upload L3 Failure Report" step (line ~1014)

**Runner**: EngIT (same as the L3 Failure Analysis job)

### Directory Structure

Graphs are organized in the wiki repository as follows:

```
images/
└── l3-metrics/
    ├── latest/                          # Always contains most recent graphs
    │   ├── project_summary_bar_chart_*.png
    │   ├── failure_type_bar_chart_*.png
    │   ├── test_failure_ranking_chart_*.png
    │   ├── target_summary_line_chart_*.png
    │   ├── target_failure_type_bar_chart_*.png
    │   ├── target_pass_count_line_chart_*.png
    │   └── sanity_test_matrix_*.png
    ├── 2026-01-14/                      # Date-specific archive
    │   └── [same PNG files]
    ├── 2026-01-15/
    │   └── [same PNG files]
    └── ...
```

### Generated PNG Files

The following PNG files are automatically uploaded:

| File Pattern | Description |
|--------------|-------------|
| `project_summary_bar_chart_*.png` | Daily pass/fail counts by project |
| `failure_type_bar_chart_*.png` | Failure type distribution by project |
| `test_failure_ranking_chart_*.png` | Tests ranked by failure count |
| `target_summary_line_chart_*.png` | Target-level trend analysis (per project) |
| `target_failure_type_bar_chart_*.png` | Categorized failures per target |
| `target_pass_count_line_chart_*.png` | Pass count trends per target (per project) |
| `sanity_test_matrix_*.png` | Sanity test matrix (per project) |

**Note**: Some charts generate multiple files (one per project), hence the `_*.png` pattern.

## Key Features

### 1. Graceful Failure Handling

- Uses `continue-on-error: true` to prevent wiki upload failures from blocking the workflow
- Provides helpful error messages if the wiki is not initialized
- Exits gracefully if no PNG files are generated

### 2. Historical Archive

- Creates date-specific directories for each workflow run
- Maintains historical data indefinitely (not subject to artifact retention limits)
- Enables long-term trend analysis

### 3. Easy Access

- `latest/` directory always points to the most recent graphs
- No need to search through workflow runs to find graphs
- Accessible to anyone with wiki read permissions

### 4. Automatic Updates

- Runs on every workflow execution (scheduled and manual)
- No manual intervention required
- Consistent commit messages with date and run ID

## Prerequisites

### Wiki Initialization

The wiki repository must be initialized before graphs can be uploaded. To initialize:

1. Visit: https://github.com/synamedia-evo-sw/evo_middleware/wiki
2. Click "Create the first page" or "New Page"
3. Create any page (can be a placeholder)
4. Save the page

The wiki repository is automatically created by GitHub when the first page is created.

### Repository Secrets

**Required Secret**: `GEN_PAT`
- **Purpose**: Authenticate to the wiki repository
- **Required Permissions**: `repo` scope (includes wiki access)
- **Location**: Repository → Settings → Secrets and variables → Actions

If `GEN_PAT` is not configured or lacks permissions, the step will fail gracefully with a warning message.

## Usage

### Accessing Graphs

#### Option 1: Via Wiki (Recommended)

**Latest Graphs:**
```
https://github.com/synamedia-evo-sw/evo_middleware/wiki
→ Navigate to images/l3-metrics/latest/
```

**Historical Graphs:**
```
https://github.com/synamedia-evo-sw/evo_middleware/wiki
→ Navigate to images/l3-metrics/YYYY-MM-DD/
```

#### Option 2: Via Git Clone

```bash
# Clone the wiki repository
git clone https://github.com/synamedia-evo-sw/evo_middleware.wiki.git

# View latest graphs
cd evo_middleware.wiki/images/l3-metrics/latest/
ls -l *.png

# View historical graphs
cd ../2026-01-14/
ls -l *.png
```

### Viewing in Wiki Pages

To embed graphs in a wiki page:

```markdown
# L3 Test Failure Ranking

![Test Failure Ranking](images/l3-metrics/latest/test_failure_ranking_chart_20260114.png)

# Sanity Test Matrix - Tataplay

![Sanity Matrix Tataplay](images/l3-metrics/latest/sanity_test_matrix_Tataplay.png)
```

## Troubleshooting

### Issue: "Unable to clone wiki repository"

**Cause**: Wiki is not initialized

**Solution**:
1. Visit: https://github.com/synamedia-evo-sw/evo_middleware/wiki
2. Create the first page to initialize the wiki
3. Re-run the workflow

### Issue: "Failed to push changes to wiki"

**Possible Causes**:
1. `GEN_PAT` secret missing or invalid
2. `GEN_PAT` lacks `repo` scope
3. Wiki is read-only or has branch protection

**Solutions**:
1. Verify `GEN_PAT` secret exists in repository settings
2. Regenerate `GEN_PAT` with `repo` scope
3. Check wiki settings for any restrictions

### Issue: No PNG files found

**Cause**: L3 Failure Analysis step failed or didn't generate graphs

**Solution**:
1. Check logs for "Run L3 Failure Analysis" step
2. Verify matplotlib is installed in the runner
3. Ensure test data is available for the analysis period

### Issue: Graphs not showing in wiki page

**Cause**: Incorrect file path or file name in wiki markdown

**Solution**:
1. Verify file exists in wiki repository: `images/l3-metrics/latest/`
2. Check exact filename (case-sensitive)
3. Use relative path from wiki root: `images/l3-metrics/latest/filename.png`

## Workflow Behavior

### Scheduled Runs
- **Time**: 11:15 PM IST (17:45 UTC) daily
- **Trigger**: Automatic after daily release tag creation
- **Wiki Upload**: Enabled (always runs)

### Manual Runs
- **Trigger**: workflow_dispatch
- **Wiki Upload**: Enabled (always runs)
- **Note**: L3 tests may be skipped for manual runs, but wiki upload still processes any existing PNG files

### On Failure
- If PNG generation fails, wiki upload is skipped (no files to upload)
- If wiki upload fails, workflow continues (doesn't fail the entire run)
- Error messages are logged for debugging

## Maintenance

### Disk Space Management

The wiki repository will grow over time as more graphs are added. To manage disk space:

#### Option 1: Periodic Cleanup (Recommended)

Create a maintenance script to remove old date-specific directories:

```bash
# Keep only last 90 days
find images/l3-metrics/ -maxdepth 1 -type d -name "20*" -mtime +90 -exec rm -rf {} \;
```

#### Option 2: Archive Old Data

Move older graphs to a separate archive repository:

```bash
# Archive data older than 1 year
tar -czf l3-metrics-archive-2025.tar.gz images/l3-metrics/2025-*
git rm -r images/l3-metrics/2025-*
```

### Monitoring

Check wiki upload status in workflow logs:

1. Go to Actions → Agent evo_mw release
2. Click on a workflow run
3. Expand "L3 Failure Trend Analysis" job
4. Look for "Upload PNG Graphs to Wiki" step
5. Check for success/failure messages

## Testing

### Test with Workflow Dispatch

1. Go to Actions → Agent evo_mw release
2. Click "Run workflow"
3. Leave inputs as default or specify a tag
4. Wait for workflow to complete
5. Check wiki for updated graphs

### Verify Upload

```bash
# Clone wiki and check latest upload
git clone https://github.com/synamedia-evo-sw/evo_middleware.wiki.git
cd evo_middleware.wiki
git log --oneline -5  # Check recent commits
ls -lh images/l3-metrics/latest/  # Verify files
```

## Related Documentation

- **Wiki Page**: [evo_mw L3 Metrics](https://github.com/synamedia-evo-sw/evo_middleware/wiki/evo_mw-matrics-L3)
- **Workflow**: [agent_release_tag_report.yml](./agent_release_tag_report.yml)
- **Analysis Script**: [analyze_l3_workflow_failures.py](../scripts/analyze_l3_workflow_failures.py)
- **Wiki Content**: [.github/wiki/evo_mw-matrics-L3.md](../wiki/evo_mw-matrics-L3.md)

## Benefits

1. **Persistent Storage**: Graphs retained indefinitely, not subject to artifact retention limits
2. **Easy Access**: Simple URL-based access, no GitHub Actions permissions needed
3. **Historical Analysis**: Compare trends over any time period
4. **Team Collaboration**: Share graphs via wiki links
5. **Reduced Maintenance**: Automatic updates, no manual intervention
6. **Audit Trail**: Git history shows all graph updates with dates and run IDs

## Future Enhancements

Potential improvements for future consideration:

1. **Index Page**: Auto-generate wiki index page with embedded latest graphs
2. **Cleanup Automation**: Workflow to automatically remove graphs older than N days
3. **Comparison Views**: Generate side-by-side comparison images
4. **Thumbnails**: Create thumbnail versions for quick browsing
5. **JSON Metadata**: Store graph metadata for programmatic access

---

**Implementation Date**: 2026-01-14  
**Workflow**: [Agent evo_mw release](./agent_release_tag_report.yml)  
**Author**: GitHub Actions Bot (Automated)
