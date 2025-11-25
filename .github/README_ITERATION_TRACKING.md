# Iteration Tracking Agent

## Overview

The **Iteration Tracking Agent** monitors and tracks issues from GitHub Projects board throughout iterations, providing comprehensive analytics on issue completion, spillovers, and PR activity per feature.

## Purpose

This agent helps teams:
- **Track Progress**: Monitor issue status throughout an iteration
- **Measure Completion**: See what percentage of issues were completed vs spilled over
- **Analyze PR Activity**: Understand how many PRs are created per feature/issue
- **Historical Analysis**: Review past iterations to identify patterns and improve planning
- **Automatic Date Tracking**: Automatically tracks start and end dates based on issue lifecycle

## Features

### 1. Manual Tracking
- Manual trigger via GitHub Actions workflow
- Works on any branch including dev branches
- Takes snapshots of project board state on demand
- Stores historical data for trend analysis

### 2. Automatic Date Tracking
- **Start Date**: Automatically set to issue creation date
- **End Date**: Automatically updated when status changes to:
  - "Done" (completed)
  - "Paused" (temporarily stopped)
  - "Backlog" (moved back to backlog)
- Tracks issue lifecycle without manual intervention

### 3. Iteration Reports
- Completion vs spillover statistics
- **Completed Items List**: Shows all items marked as "Done" with dates
- PR count per feature
- Visual graphs (ASCII art) for quick understanding
- Detailed issue-by-issue breakdown with start/end dates

### 4. Summary Reports
- Cross-iteration comparison
- Team velocity trends
- Historical completion rates

## Usage

### Manual Execution

You can manually trigger the workflow with different actions:

#### 1. Take a Snapshot

```bash
# Via workflow dispatch
Action: snapshot
```

This captures the current state of all issues in the project board.

#### 2. Generate an Iteration Report

```bash
# Via workflow dispatch
Action: report
Iteration: "Sprint 1" # Replace with your iteration name
```

This generates a detailed report for a specific iteration showing:
- Total issues
- Completed vs spillover
- PRs created per issue
- Completion graphs

#### 3. List Tracked Iterations

```bash
# Via workflow dispatch
Action: list
```

Shows all iterations that have been tracked.

#### 4. Generate Summary Report

```bash
# Via workflow dispatch
Action: summary
```

Creates a summary across all tracked iterations.

### Command Line Usage

You can also run the script directly:

```bash
# Take a snapshot
python .github/scripts/iteration_tracking_agent.py --action snapshot

# Generate a report for specific iteration
python .github/scripts/iteration_tracking_agent.py --action report --iteration "Sprint 1"

# List all tracked iterations
python .github/scripts/iteration_tracking_agent.py --action list

# Generate summary report
python .github/scripts/iteration_tracking_agent.py --action summary
```

## How It Works

### 1. Data Collection

The agent uses GitHub's GraphQL API to fetch:
- Project board data from https://github.com/orgs/synamedia-evo-sw/projects/1
- Issue states (Open/Closed)
- Project field values (Status, Iteration, etc.)
- Associated PRs for each issue

### 2. Data Storage

Data is stored in `.github/iteration_tracking/`:
- `tracking_data.json` - Historical snapshots and iteration data with automatic date tracking
- `summary.md` - Overall summary report
- `iteration_report_*.md` - Individual iteration reports

**Enhanced Data Structure:**
Each issue now includes:
- `title`: Issue title
- `start_date`: Automatically set to issue creation date
- `end_date`: Automatically updated when status changes to Done/Paused/Backlog
- `history`: Array of status changes over time

### 3. Report Generation

Reports include:
- **Summary Statistics**: Total issues, completion rate, spillover rate
- **Completed Items List**: New section showing all completed items with start/end dates
- **Issue Breakdown**: Detailed table with start/end dates for each issue
- **Completion Graph**: Visual representation of completed vs spillover
- **PR Distribution**: Graph showing PRs per feature

## Report Example

```markdown
# Iteration Report: Sprint 1

**Generated:** 2025-11-20 15:49:20 UTC

**Start Date:** 2025-11-01
**Duration:** 14 days

## Summary Statistics

- **Total Issues:** 10
- **Completed:** 7 (70%)
- **Spillover:** 3 (30%)
- **Total PRs Created:** 15
- **Average PRs per Issue:** 1.5

## Completed Items

| Issue | Title | Start Date | End Date | PRs |
|-------|-------|------------|----------|-----|
| evo_middleware#123 | Feature A implementation | 2025-11-01 | 2025-11-15 | 2 |
| evo_middleware#124 | Bug fix for module X | 2025-11-02 | 2025-11-14 | 1 |
| evo_middleware#126 | Add new API endpoint | 2025-11-03 | 2025-11-16 | 3 |

## Issue Status Breakdown

| Issue | Title | Status | PR Count | Start Date | End Date | Current State |
|-------|-------|--------|----------|------------|----------|---------------|
| evo_middleware#123 | Feature A implementation | Completed | 2 | 2025-11-01 | 2025-11-15 | Done |
| evo_middleware#124 | Bug fix for module X | Completed | 1 | 2025-11-02 | 2025-11-14 | Done |
| evo_middleware#125 | New feature Y | Spillover | 3 | 2025-11-04 | N/A | In Progress |

## Completion Graph

```
Completed: ████████████████ 7
Spillover: ██████ 3
```

## PRs per Feature Distribution

```
evo_middleware#125             | ████████ 3
evo_middleware#123             | ████ 2
evo_middleware#124             | ██ 1
```
```

## Configuration

### Project Settings

By default, the agent tracks:
- **Organization**: `synamedia-evo-sw`
- **Project Number**: `1`
- **View**: View #7 (all items in project are tracked)

To change these, edit `.github/workflows/agent_iteration_tracking.yml`:

```yaml
--org synamedia-evo-sw \
--project-number 1
```

### Schedule

To change the snapshot frequency, edit the cron schedule:

```yaml
schedule:
  # Current: Daily at 9:00 AM IST (3:30 AM UTC)
  - cron: '30 3 * * *'
```

## Permissions Required

The workflow requires:
- `contents: write` - To commit tracking data
- `issues: read` - To read issue details
- `pull-requests: read` - To read PR associations

## Data Persistence

All tracking data is committed to the repository under `.github/iteration_tracking/`. This ensures:
- Historical data is preserved
- Reports are version controlled
- Data survives workflow runs

## Best Practices

1. **Regular Snapshots**: Let the daily scheduled run capture progress automatically
2. **End-of-Iteration Reports**: Generate detailed reports when an iteration ends
3. **Review Trends**: Use summary reports to identify patterns across iterations
4. **Adjust Planning**: Use spillover data to improve future iteration planning

## Troubleshooting

### No Data Found

If the agent reports no data:
1. Check that issues are added to the project board
2. Verify issues have the "Iteration" field set
3. Ensure the GitHub token has correct permissions

### Missing PRs

If PR counts are zero:
1. Verify PRs are linked to issues (using keywords like "fixes #123")
2. Check that PRs are in the same repository
3. Ensure PRs reference issues in their description or commits

### GraphQL Errors

If you see GraphQL errors:
1. Verify the project number is correct
2. Check organization name spelling
3. Ensure the token has `read:project` scope

### Large Project Boards

The current implementation fetches up to 100 issues per snapshot. For projects with more than 100 issues:
1. Consider filtering the project view to show only current iteration items
2. Or contact the maintainers to add pagination support
2. Check organization name spelling
3. Ensure the token has `read:project` scope

## Future Enhancements

Potential improvements:
- Interactive HTML graphs using Chart.js or D3.js
- Email notifications for iteration end reports
- Slack/Teams integration
- Predictive analytics for sprint planning
- Integration with JIRA or other project management tools

## Related Documentation

- [GitHub Projects V2 API](https://docs.github.com/en/graphql/reference/objects#projectv2)
- [PR Analysis Agent](.github/README_PR_LABELING.md)
- [Workflow Analysis](.github/README_WORKFLOW_ANALYSIS.md)
