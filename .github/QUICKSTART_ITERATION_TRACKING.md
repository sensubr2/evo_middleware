# Quick Start: Iteration Tracking Agent

## What It Does

Tracks issues from your GitHub Projects board and generates reports showing:
- ✅ Completed issues vs spillovers
- 📊 PRs created per feature
- 📈 Progress over time
- 📅 **Automatic date tracking** - start and end dates for all issues

## Key Features

- **Manual Trigger Only**: Run on-demand via GitHub Actions
- **Works on Dev Branches**: Can run on any branch including dev branches
- **Automatic Dates**: 
  - Start date = issue creation
  - End date = when status → Done/Paused/Backlog
- **Completed Items List**: See exactly what was done with dates

## Quick Actions

### 1. View Latest Summary

**Location**: `.github/iteration_tracking/summary.md`

This file is updated each time you run a snapshot.

### 2. Generate Report for Current Iteration

1. Go to **Actions** → **Iteration Tracking Agent**
2. Click **Run workflow**
3. Select branch (e.g., `dev/your-branch`)
4. Select:
   - Action: `report`
   - Iteration: Enter your current iteration name (e.g., "Sprint 1")
5. Click **Run workflow**

Report will be saved to `.github/iteration_tracking/iteration_report_*.md`

### 3. See All Tracked Iterations

1. Go to **Actions** → **Iteration Tracking Agent**
2. Click **Run workflow**
3. Select:
   - Action: `list`
4. Click **Run workflow**
5. Check the workflow output for the list

## First Time Setup

### Step 1: Ensure Project Board is Configured

Your issues should be added to: https://github.com/orgs/synamedia-evo-sw/projects/1/views/7

Make sure issues have:
- **Iteration** field set (e.g., "Sprint 1", "Q4 2025")
- **Status** field set (e.g., "In Progress", "Done", "Paused", "Backlog")

### Step 2: Take First Snapshot

**Manual trigger only** - no automatic scheduled runs:

1. Go to **Actions** → **Iteration Tracking Agent**
2. Click **Run workflow**
3. Select your branch (e.g., `dev/feature-branch` or `main`)
4. Select Action: `snapshot`
5. Click **Run workflow**

**Can run on dev branches!** The workflow works on any branch and commits back to that branch.

### Step 3: Generate Your First Report

After taking at least one snapshot:

1. Go to **Actions** → **Iteration Tracking Agent**
2. Click **Run workflow**
3. Select your branch
4. Select:
   - Action: `report`
   - Iteration: Your iteration name
5. Click **Run workflow**

## Understanding the Reports

### New: Completed Items Section
```markdown
| Issue | Title | Start Date | End Date | PRs |
|-------|-------|------------|----------|-----|
| evo_middleware#123 | Feature A | 2025-11-01 | 2025-11-15 | 2 |
```
Shows exactly what was completed with automatic date tracking!

### Completion Graph
```
Completed: ████████████████ 7
Spillover: ██████ 3
```
- Each █ represents issues completed
- Each ░ represents spillover issues

### PRs per Feature
```
evo_middleware#125  | ████████ 3
evo_middleware#123  | ████ 2
```
Shows which features had the most PR activity.

## Automatic Date Tracking

**No manual date entry needed!**

- **Start Date**: Set automatically when issue is created
- **End Date**: Set automatically when status changes to:
  - "Done" (completed)
  - "Paused" (temporarily stopped)
  - "Backlog" (moved back to backlog)

The agent tracks these transitions for you in every snapshot.

## Common Scenarios

### Running on Dev Branch

1. Switch to your dev branch
2. Go to Actions → Iteration Tracking Agent
3. Select your dev branch in the dropdown
4. Run snapshot or report as needed
5. Changes commit back to your dev branch

### End of Iteration

1. Generate iteration report: `action: report`, `iteration: "Your Iteration Name"`
2. Review completion percentage
3. Analyze spillover reasons
4. Use data for retrospective

### Mid-Iteration Check

1. Generate summary report: `action: summary`
2. Check current progress
3. Identify blockers (issues with low PR count)

### Planning Next Iteration

1. Review previous iteration reports
2. Check average completion rate
3. Analyze typical spillover count
4. Adjust capacity planning

## Tips

- **Let it run daily**: The scheduled job captures progress automatically
- **Use consistent iteration names**: Makes tracking easier
- **Link PRs to issues**: Use "fixes #123" or "closes #456" in PR descriptions
- **Generate reports at iteration end**: Capture final state before moving issues

## Troubleshooting

**Q: No data showing?**  
A: Wait for the next scheduled run (9 AM IST daily) or manually trigger a snapshot.

**Q: Iteration not listed?**  
A: Ensure issues in that iteration have been captured in at least one snapshot.

**Q: PR count is zero?**  
A: Make sure PRs reference issues using keywords like "fixes", "closes", or "resolves".

## Next Steps

- 📖 Read full documentation: [README_ITERATION_TRACKING.md](./README_ITERATION_TRACKING.md)
- 🔧 Customize schedule in `.github/workflows/agent_iteration_tracking.yml`
- 📊 Export data from `tracking_data.json` for custom analysis
