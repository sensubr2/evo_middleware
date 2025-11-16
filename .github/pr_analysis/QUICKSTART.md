# Quick Start: PR Analysis Agent

## What It Does

The **agent_pr_analysis** workflow analyzes your repository's Pull Request activity and generates reports showing:
- How PRs are distributed between Copilot-created, user-created, and copilot-conversed
- What types of files are being changed (tests, source code, docs, configs)
- Percentage breakdowns for easy trend analysis
- Comprehensive detailed PR list with all PR information in a single table

## How to Run

### Option 1: GitHub Actions - Manual (Recommended)

1. Go to your repository's **Actions** tab
2. Click on **Agent PR Analysis** in the left sidebar
3. Click **Run workflow** (top right)
4. Select time period: `1week` (or choose another)
5. Click **Run workflow**

Wait 1-2 minutes, then view:
- **Summary** tab for quick overview
- **Artifacts** section to download full report
- `.github/pr_analysis/` directory for committed report

### Option 2: GitHub Actions - Automatic on Dev Branches

The workflow automatically runs when you push to development branches:
- Push to branches like `dev/my-feature`, `dev-feature-x`
- Push to branches like `feature/new-feature`, `feature-improvement`
- Analysis runs automatically with 1-day period
- Great for checking PR activity while developing

Supported branch patterns:
```
dev/**        (e.g., dev/my-feature)
dev-*         (e.g., dev-my-feature)
feature/**    (e.g., feature/new-feature)
feature-*     (e.g., feature-new-feature)
```

### Option 3: Automatic Schedule

- Runs automatically at 4:00 AM IST every day
- Analyzes last 24 hours
- No action required

### Option 4: Command Line

```bash
export GITHUB_TOKEN="your_personal_access_token"
cd /path/to/evo_middleware
python .github/scripts/agent_pr_analysis.py --period 1week
```

## Understanding Your Report

### Summary: All Metrics in One Row

```
| Analysis Period | Start Date | End Date | Total PRs | Copilot Agent | ... |
|-----------------|------------|----------|-----------|---------------|-----|
| 1week          | 2025-11-09 | 2025-11-16 | 20      | 5 (25.0%)    | ... |
```

All key metrics displayed in a single horizontal row for easy scanning.

### Creator Summary: Simplified PR List

```
| Creator Type          | PR Link                    |
|-----------------------|----------------------------|
| Copilot Agent Created | [#123](...): Add feature X |
|                       | [#124](...): Fix bug Y     |
| User Created          | [#125](...): Update docs   |
|                       | [#126](...): Refactor Z    |
| Copilot Conversed     | [#127](...): Improve perf  |
```

Streamlined view showing just creator type and PR links.

### Changes Summary: What Was Changed?

```
| Change Type      | Files | Percentage | PR Count | PR Links        |
|------------------|-------|------------|----------|-----------------|
| Test Files       |  150  |   40.00%   |    15    | 1. [#123](...)  |  ← Test code changes
| Source Code      |  180  |   48.00%   |    18    | 1. [#124](...)  |  ← Production code
| Documentation    |   30  |    8.00%   |     8    | 1. [#125](...)  |  ← Docs updates
| YAML/Config      |   15  |    4.00%   |     5    | 1. [#126](...)  |  ← Workflow changes
```

### Detailed PR List: Complete Information

```
| # | PR | Title | Author | Creator Type | Merged Date | Files | Test | Source | Docs | YAML |
|---|----|----|--------|--------------|-------------|-------|------|--------|------|------|
| 1 | [#123](...) | Add feature X | @user1 | Copilot Agent | 2025-11-14 | 5 | 3 | 2 | 0 | 0 |
```

## Time Period Options

- **1day**: Last 24 hours - for daily snapshots
- **1week**: Last 7 days - for weekly reviews (default)
- **1month**: Last 30 days - for monthly reports
- **3months**: Last 90 days - for quarterly analysis
- **6months**: Last 180 days - for half-year trends
- **1year**: Last 365 days - for annual summaries

## Where Are Reports Saved?

1. **In Repository**: `.github/pr_analysis/pr_analysis_1week_20231115.md`
2. **As Artifact**: Download from workflow run page (kept for 90 days)
3. **In Summary**: View directly in GitHub Actions summary

## Common Questions

**Q: How often should I run this?**  
A: Weekly or monthly, depending on your team's needs. Or let it run automatically on dev branch pushes!

**Q: Can I run analysis while developing on a branch?**  
A: Yes! Just push to a dev branch (dev/*, dev-*, feature/*, feature-*) and the analysis runs automatically.

**Q: What's the difference between manual and dev branch trigger?**  
A: Manual allows you to choose the time period. Dev branch push uses 1-day period by default.

**Q: What if no PRs are found?**  
A: The report will show "0 PRs" - this is normal if no PRs were merged in the selected period.

**Q: Can I customize categories?**  
A: Yes! Edit `.github/scripts/agent_pr_analysis.py` to add custom categorization logic.

## Need Help?

- 📖 Full documentation: `.github/scripts/README_PR_ANALYSIS.md`
- 📁 Quick reference: `.github/pr_analysis/README.md`
- 🐛 Issues: Check workflow run logs for errors

## Example Use Cases

1. **Team Standups**: "Show me PRs from last week"
2. **Sprint Reviews**: "What changed in the last 2 weeks?"
3. **Quarterly Reports**: "How much did Copilot contribute this quarter?"
4. **Process Improvement**: "Are we writing enough tests?"
5. **Dev Branch Analysis**: Push to dev branch and see recent PR activity

---

**Pro Tip**: Run this at the end of each sprint to track your team's velocity and contribution patterns! Or create a dev branch to automatically check PR activity during development.
