# Agent Usage Tracking

## Overview

The **Agent Usage Tracking** workflow analyzes PR history to track and visualize GitHub Copilot agent usage patterns across the repository. It provides comprehensive reports showing which PRs used agents, what types of agents were involved, conversation metrics, token usage, and merge timelines.

## Purpose

This workflow helps teams:
- **Track Agent Adoption**: Monitor how GitHub Copilot agents are being used across PRs
- **Measure Impact**: Understand the percentage of PRs that involve agent assistance
- **Categorize Usage**: See which types of agents are most commonly used (coding, workflow, doc, review, test)
- **Analyze Conversations**: Track comment activity and estimated token usage
- **Monitor Merge Performance**: Measure time from PR creation to merge
- **Generate Reports**: Create comprehensive reports with tables and visualizations
- **Analyze Trends**: Compare agent usage across different time periods

## Scheduled Runs

The workflow runs automatically:
- **Every Friday at 11:45 PM IST** (18:15 UTC) - Analyzes 1-week period
- **Every month end at 11:45 PM IST** (18:15 UTC) - Analyzes 1-month period

## Features

### 1. Configurable Time Periods
- **1 day**: Daily snapshot of agent usage
- **1 week**: Weekly trend analysis
- **1 month**: Monthly usage patterns
- **3 months**: Quarterly overview
- **6 months**: Long-term trend analysis

### 2. Agent Type Detection
The system automatically detects agent usage by analyzing:
- PR titles and descriptions
- PR labels
- Branch names
- PR comments and reviews

Agent types tracked:
- **Coding Agent**: General code changes and development work
- **Workflow Agent**: CI/CD, GitHub Actions, pipeline work
- **Doc Agent**: Documentation updates and improvements
- **Review Agent**: Code review assistance
- **Test Agent**: Test creation, L1/L2/L3 test work
- **Other**: General agent usage not fitting other categories

### 3. Conversation & Token Metrics (NEW)
Enhanced tracking of PR activity:
- **Conversation Count**: Total comments + review comments per PR
- **Token Usage**: Estimated tokens based on text length (1 token ≈ 4 characters)
- **Average Metrics**: Aggregated conversations and tokens per PR
- **Timeline Tracking**: Days from PR creation to merge

### 4. Comprehensive Reports
Generated reports include:

#### Summary Statistics
- Total PRs in the period
- Agent-assisted PRs count and percentage
- Non-agent PRs count and percentage

#### Conversation & Token Metrics (NEW)
- Total conversations across all PRs
- Total tokens used (estimated)
- Average conversations per PR
- Average tokens per PR
- Average days to merge

#### Agent Type Distribution
- Count of PRs per agent type
- Percentage of total PRs
- Percentage of agent-assisted PRs

#### PR Lists by Agent Type
- Detailed tables with PR numbers
- PR titles
- Merged by information
- Direct links to PRs

#### Extended PR Metrics (NEW)
All agent-assisted PRs with:
- PR number and title
- Agents used
- Created and merged dates
- Days to merge
- Conversation count
- Token usage
- PR author
- Direct link

### 5. Visualizations
- **Pie Chart**: Agent vs Non-Agent PR distribution
- **Bar Chart**: Agent type distribution showing relative usage

### 6. Multiple Output Formats
- **Markdown (.md)**: Text-based report with tables for GitHub
- **HTML (.html)**: Styled report with embedded graphs for email/sharing
- **PNG graphs**: Individual visualizations for presentations

## Usage

### Scheduled Runs
The workflow automatically runs:
- Every Friday at 11:45 PM IST for weekly analysis
- Every month end at 11:45 PM IST for monthly analysis

Results are available in:
- Workflow run summary
- Workflow artifacts (90-day retention)

### Manual Runs

1. Navigate to the repository's Actions tab
2. Select "Agent Usage Tracking" workflow
3. Click "Run workflow"
4. Select the desired time period:
   - `1day` - Last 24 hours
   - `1week` - Last 7 days
   - `1month` - Last 30 days
   - `3months` - Last 90 days
   - `6months` - Last 180 days
5. Click "Run workflow" to start

### Viewing Results

Results are available in multiple locations:

#### 1. Workflow Summary
- Displayed directly in the GitHub Actions run summary
- Includes embedded visualizations
- Shows complete tables and statistics

#### 2. Artifacts
- Download from workflow run artifacts section
- Named: `agent-usage-report-{period}`
- Contains all generated files (markdown, HTML, PNGs)
- Retention: 90 days

### Report Structure

Each report contains the following sections:

1. **Summary Statistics**
   - Total PRs analyzed
   - Agent-assisted vs non-agent breakdown
   - Usage percentages

2. **Agent Type Distribution**
   - Detailed breakdown by agent type
   - Multiple percentage views

3. **PRs by Agent Type**
   - Separate sections for each agent type
   - Up to 50 PRs shown per type
   - Includes PR number, title, author, and link

4. **All Agent-Assisted PRs**
   - Complete list of all PRs with agent usage
   - Shows which agents were used per PR
   - Up to 100 PRs displayed

5. **Visualizations**
   - Pie chart showing agent adoption rate
   - Bar chart showing agent type distribution

## Understanding the Reports

### Agent Detection Logic

The system looks for specific keywords in PR metadata:

- **Coding Agent**: "coding agent", "code agent", "copilot coding", "@copilot"
- **Workflow Agent**: "workflow agent", "ci/cd agent", "pipeline agent"
- **Doc Agent**: "doc agent", "documentation agent", "docagent"
- **Review Agent**: "review agent", "code review", "pr review agent"
- **Test Agent**: "test agent", "testing agent", "l1 agent", "l2 agent", "l3 agent"
- **Other**: Generic "agent", "copilot", "bot" references

### Interpreting Results

**High agent usage percentage (>50%)**: Team is effectively leveraging agents for development

**Low agent usage percentage (<20%)**: Opportunity to increase agent adoption

**Dominant agent types**: Indicates primary use cases (e.g., high coding agent usage means development work, high test agent means test automation)

### Use Cases

#### 1. Monthly Team Reviews
Run with `1month` period to discuss agent adoption in team meetings

#### 2. Quarterly Planning
Use `3months` or `6months` for long-term trend analysis

#### 3. Daily Monitoring
Run with `1day` for continuous tracking

#### 4. Adoption Campaigns
Track before/after metrics when promoting agent usage

## Technical Details

### Workflow File
`.github/workflows/agent_usage_tracking.yml`

### Analysis Script
`.github/scripts/agent_usage_analysis.py`

### Output Directory
`.github/agent_usage/` (gitignored, not committed)

### Dependencies
- Python 3.10+
- `requests`: GitHub API interaction
- `pytz`: Timezone handling (IST)
- `matplotlib`: Graph generation

### Permissions Required
- `contents: read` - Read repository data
- `pull-requests: read` - Access PR information

## Examples

### Example Output (1 week analysis)

```
Summary Statistics
------------------
Total PRs: 45
Agent-Assisted PRs: 32 (71.1%)
Non-Agent PRs: 13 (28.9%)

Agent Type Distribution
-----------------------
Coding: 18 PRs (40.0% of total, 56.3% of agent PRs)
Workflow: 8 PRs (17.8% of total, 25.0% of agent PRs)
Doc: 5 PRs (11.1% of total, 15.6% of agent PRs)
Test: 4 PRs (8.9% of total, 12.5% of agent PRs)
Review: 2 PRs (4.4% of total, 6.3% of agent PRs)
Other: 1 PR (2.2% of total, 3.1% of agent PRs)
```

## Limitations

- Keyword-based detection may miss some agent usage if not properly tagged
- Cannot detect agent usage if not mentioned in PR metadata
- Limited to merged PRs only (open/closed but unmerged PRs not included)
- Historical analysis limited by GitHub API rate limits (max ~100 PRs per page)

## Best Practices

### For PR Authors
1. **Tag agent usage**: Include agent type in PR title or description
2. **Use labels**: Add labels like "agent-assisted", "copilot-coding"
3. **Branch naming**: Use prefixes like `copilot/` for agent-created branches
4. **Comment**: Mention agent involvement in PR comments

### For Teams
1. **Regular analysis**: Run monthly reports to track adoption
2. **Share results**: Distribute HTML reports to stakeholders
3. **Set goals**: Target specific agent adoption percentages
4. **Training**: Use reports to identify areas needing more agent training

## Troubleshooting

### No PRs found
- Check the time period selected
- Verify PRs were merged in that timeframe
- Ensure repository permissions are correct

### Low agent detection
- Encourage team to tag agent usage properly
- Update detection keywords if using different terminology
- Review PR metadata to ensure agent mentions are present

### Graph generation failed
- Check matplotlib installation
- Verify Python dependencies are available
- Check workflow logs for specific errors

## Future Enhancements

Potential improvements:
- Scheduled automatic runs (daily/weekly/monthly)
- Email report distribution
- Integration with team dashboards
- Trend analysis across multiple time periods
- Comparison charts (period vs period)
- Agent effectiveness metrics (PR size, complexity, review time)

## Related Workflows

- **Agent PR Analysis** (`agent_pr_analysis.yml`): Analyzes PR patterns by creator type
- **Iteration Tracking** (`agent_iteration_tracking.yml`): Tracks issue completion
- **Agent Release Tag Report** (`agent_release_tag_report.yml`): Daily consolidated reports

## Support

For issues or questions:
1. Check workflow logs in GitHub Actions
2. Review this documentation
3. Contact the workflow team
4. Create an issue in the repository

## Changelog

### 2026-02-20 - Initial Release
- Created agent usage tracking workflow
- Implemented multi-period analysis (1day to 6months)
- Added visualization graphs (pie chart, bar chart)
- Generated markdown and HTML reports
- Artifact upload with 90-day retention
