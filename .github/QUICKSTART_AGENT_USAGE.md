# Quick Reference: Agent Usage Tracking

## One-Minute Overview

Track and visualize GitHub Copilot agent usage in PRs with conversation metrics, token usage, and merge timelines across configurable time periods (1 day to 6 months).

## Scheduled Runs

Automatically runs:
- **Every Friday at 11:45 PM IST** - Weekly analysis (1week)
- **Every month end at 11:45 PM IST** - Monthly analysis (1month)

## Manual Quick Start

1. Go to **Actions** → **Agent Usage Tracking**
2. Click **Run workflow**
3. Select time period: `1day`, `1week`, `1month`, `3months`, or `6months`
4. View results in workflow summary or download artifacts

## What You Get

- **Summary table**: Total PRs, agent-assisted PRs, percentages
- **Conversation metrics**: Comments, tokens used, merge time (NEW)
- **Agent breakdown**: Usage by type (coding, workflow, doc, review, test)
- **PR lists**: Detailed tables with extended metrics and links
- **Visualizations**: Pie chart (agent vs non-agent), bar chart (agent types)
- **Reports**: Markdown + HTML formats with embedded graphs

## New Metrics (Added)

| Metric | Description |
|--------|-------------|
| **Conversation Count** | Total comments + review comments per PR |
| **Tokens Used** | Estimated tokens (~4 chars/token) |
| **Created Date** | When PR was created |
| **Merged Date** | When PR was merged |
| **Days to Merge** | Time from creation to merge |

## Time Periods

| Period | Days | Use Case | Schedule |
|--------|------|----------|----------|
| `1day` | 1 | Daily snapshot | Manual only |
| `1week` | 7 | Weekly trend | **Auto: Fridays** |
| `1month` | 30 | Monthly review | **Auto: Month end** |
| `3months` | 90 | Quarterly analysis | Manual only |
| `6months` | 180 | Long-term trends | Manual only |

## Agent Types Detected

| Type | Keywords |
|------|----------|
| **Coding** | "coding agent", "code agent", "@copilot" |
| **Workflow** | "workflow agent", "ci/cd agent", "pipeline agent" |
| **Doc** | "doc agent", "documentation agent", "docagent" |
| **Review** | "review agent", "code review" |
| **Test** | "test agent", "l1 agent", "l2 agent", "l3 agent" |
| **Other** | Generic "agent", "copilot", "bot" |

## Report Locations

1. **Workflow Summary**: View immediately after run completes
2. **Artifacts**: Download `agent-usage-report-{period}` (90-day retention)

## Files Generated

```
.github/agent_usage/
├── agent_usage_report_{period}_{timestamp}.md      # Markdown report
├── agent_usage_report_{period}_{timestamp}.html    # HTML report
├── agent_usage_pie_{period}_{timestamp}.png        # Pie chart
└── agent_type_distribution_{period}_{timestamp}.png # Bar chart
```

## How to Tag Agent Usage (PR Authors)

Ensure agent detection by including keywords in:
- ✅ PR title: "feat: Add login feature using coding agent"
- ✅ PR description: "Implemented with @copilot assistance"
- ✅ Branch name: `copilot/add-feature`
- ✅ PR labels: `agent-assisted`, `copilot-coding`
- ✅ Comments: "Used workflow agent for CI updates"

## Sample Output

```
Summary Statistics
------------------
Total PRs:            45
Agent-Assisted PRs:   32 (71.1%)
Non-Agent PRs:        13 (28.9%)

Conversation & Token Metrics (NEW)
-----------------------------------
Total Conversations:  256
Total Tokens (Est.):  128,450
Avg Conversations/PR: 5.7
Avg Tokens/PR (Est.): 2,854
Avg Days to Merge:    2.45 days

Agent Type Distribution
-----------------------
Coding:     18 PRs (40.0% total, 56.3% of agent PRs)
Workflow:    8 PRs (17.8% total, 25.0% of agent PRs)
Doc:         5 PRs (11.1% total, 15.6% of agent PRs)
Test:        4 PRs (8.9% total, 12.5% of agent PRs)
```

## Extended PR Table

New table includes all metrics:
- PR number, title, agent types
- Created date, merged date
- Days to merge
- Conversation count
- Token usage estimate
- PR author and link

## Common Use Cases

### Monthly Team Review
```
Period: 1month
Goal: Discuss agent adoption in team meeting
```

### Quarterly Planning
```
Period: 3months or 6months
Goal: Analyze long-term trends for planning
```

### Adoption Campaign Tracking
```
Before: Run 1month analysis
Campaign: Promote agent usage
After: Run 1month analysis (compare results)
```

## Interpreting Results

| Agent Usage % | Interpretation |
|---------------|----------------|
| > 60% | Excellent adoption |
| 40-60% | Good adoption |
| 20-40% | Moderate adoption, room for growth |
| < 20% | Low adoption, training opportunity |

## Troubleshooting

| Issue | Solution |
|-------|----------|
| No PRs found | Check time period, verify merged PRs exist |
| Low detection rate | Encourage team to tag agent usage |
| Graphs missing | Check matplotlib dependency in workflow logs |

## Tips for Better Results

1. **Consistent tagging**: Use standard keywords in PR metadata
2. **Regular analysis**: Run monthly for tracking progress
3. **Share reports**: Distribute HTML reports to stakeholders
4. **Set goals**: Target specific adoption percentages
5. **Training**: Use insights to identify areas needing support

## Technical Reference

- **Workflow**: `.github/workflows/agent_usage_tracking.yml`
- **Script**: `.github/scripts/agent_usage_analysis.py`
- **Output Dir**: `.github/agent_usage/` (gitignored)
- **Retention**: 90 days for artifacts

## Related Workflows

- `agent_pr_analysis.yml` - PR pattern analysis
- `agent_iteration_tracking.yml` - Issue completion tracking
- `agent_release_tag_report.yml` - Daily consolidated reports

## Full Documentation

See: `.github/README_AGENT_USAGE_TRACKING.md`

## Permissions

- Manual trigger only (workflow_dispatch)
- Requires: `contents: read`, `pull-requests: read`
- No scheduled runs (on-demand only)
