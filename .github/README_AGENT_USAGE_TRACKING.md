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
- Percentage of agent PRs

#### User Metrics (NEW)
User-focused metrics grouped by PR assignees:
- Total PRs merged per assignee
- Agent PRs count
- Self-merged PRs count (human-only PRs with no agent involvement)
- List of agents used by each assignee (shown with full agent names)
- **Total Premium Requests**: Sum across all agents for the user
- **Total Tokens Used**: Sum across all agents for the user
- **Per-Agent Metrics**: Individual Premium Requests and Tokens Used for each agent
- **Grouped by**: PR Assign (assignees) - supports multiple assignees per PR
- **Fallback**: Uses PR creator if no assignees exist
- **Sorted by**: Highest token usage (descending)

#### All Agent PRs (with Extended Metrics)
Enhanced table with all agent PRs:
- Agent combination used (grouped by agent type combinations)
- Clickable PR number with direct link
- PR title
- LLM model used (detected from PR comments/body)
- PR Dates (combined Created → Merged format)
- Days to merge
- Conversation count
- Premium requests (estimated from agent interactions)
- Token usage
- PR Assign (assignees)
- **Sorted by**: Premium requests (descending), then tokens (descending)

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
   - Combined table with all agent PRs
   - Agent Type column for filtering
   - Up to 100 PRs shown (increased from 50 per type)
   - Includes PR number, title, author, and link
   - Sorted by PR number (descending)

4. **All Agent PRs (Grouped by Agent Type)**
   - PRs grouped by agent type (coding, workflow, review, etc.)
   - Agent types sorted by PR count (highest first)
   - Within each group, PRs sorted by premium requests and tokens
   - Shows which agents were used per PR
   - Up to 100 PR entries displayed across all groups

5. **Visualizations**
   - Pie chart showing agent adoption rate
   - Bar chart showing agent type distribution

## Understanding the Reports

### PR Classification Logic

The system classifies PRs into two categories:

#### Agent PRs
PRs that show evidence of agent involvement. The system searches for agent-related keywords in:
- PR title and description
- PR labels
- Branch name
- All comments on the PR

If **any** agent keyword is found, the PR is classified as an "Agent PR".

#### Self-Merged PRs
PRs that were created, developed, and merged entirely by humans without any agent assistance. These are identified by the **absence** of any agent keywords in the PR metadata and comments.

**Key characteristics of Self-Merged PRs:**
- Raised by a human GitHub user
- All code changes made manually by humans
- No agent keywords in title, body, branch, labels, or comments
- Merged by a human

This classification ensures clear distinction between human-only work and agent-assisted development.

### Agent Detection Logic

The system looks for specific keywords in PR metadata:

- **Coding Agent**: "code-writer-agent", "code-writer"
- **Workflow Agent**: "workflow-agent", "workflow agent"
- **Review Agent**: "@copilot" (GitHub Copilot for PR reviews)
- **Analyser Agent**: "code-analyser-agent", "code-analyser" (for defect debug, memory analysis, code flow analysis)
- **Design Agent**: "code-designer-agent", "code-designer"
- **Test Agent**: "l1-writer-agent", "l2-writer-agent", "l3-writer-agent", "l1-writer", "l2-writer", "l3-writer" (handles .rst test documentation)
- **Creator Agent**: "agent-creator"
- **Build Agent**: "build-config"

### Agent Name Mapping

The report uses full agent names in "agent-X" format for clarity:
- `coding` → `agent-code-writer`
- `workflow` → `agent-workflow`
- `review` → `agent-copilot`
- `analyser` → `agent-code-analyser`
- `design` → `agent-code-designer`
- `test` → `agent-test-writer`
- `creator` → `agent-creator`
- `build` → `agent-build-config`

### LLM Model Detection

The system automatically detects LLM models mentioned in PR body or comments:
- Supported models: Claude Sonnet 3.5, Claude Sonnet, GPT-4, GPT-3.5
- Detection is case-insensitive
- Shows "N/A" if no model is detected

### Premium Requests Estimation

Premium requests are estimated by counting:
- Comments mentioning `@copilot`, `agent`, or `github-actions`
- Comments containing code blocks (```)
- PR body with agent mentions

This provides an estimate of agent interaction intensity.

### Interpreting Results

**High agent usage percentage (>50%)**: Team is effectively leveraging agents for development

**Low agent usage percentage (<20%)**: Opportunity to increase agent adoption

**Dominant agent types**: Indicates primary use cases (e.g., high coding agent usage means development work, high test agent means test automation)

**High premium requests**: Indicates heavy agent interaction and iteration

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
Agent PRs: 32 (71.1%)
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

### 2026-02-24 - Terminology Update: Agent-Assisted PRs → Agent PRs
- **Terminology Simplification**: Renamed "Agent-Assisted PRs" to "Agent PRs" throughout the system
  - Updated all table headers, section titles, and chart labels
  - Simplified terminology for better clarity and brevity
  - Internal variable names kept unchanged for code stability
- **Self-Merged PRs Clarification**: Documented the meaning and detection logic
  - **Definition**: Self-Merged PRs are PRs created, developed, and merged entirely by humans without any agent involvement
  - **Detection**: PRs with no agent keywords found in title, body, branch name, labels, or comments
  - **Agent PRs**: All other PRs that show any sign of agent involvement (keywords in PR metadata or comments)
- **Benefits**: Clearer terminology, better understanding of PR classification, consistent naming across reports

### 2026-02-24 - Enhanced Per-Agent Metrics Tracking
- **User Metrics Table Enhancement**: Improved agent tracking with per-agent breakdown
  - Renamed columns: "Premium Requests" → "Total Premium Requests", "Tokens Used" → "Total Tokens Used"
  - Added new columns: "Premium Requests" and "Tokens Used" to show split counts per agent
  - Total columns now show aggregate across all agents for the user
  - Per-agent columns show individual metrics for each agent used
- **Agent Name Display**: Updated to show full agent names in "agent-X" format
  - Examples: `agent-code-writer`, `agent-workflow`, `agent-copilot`
  - Consistent "agent-" prefix for all agent types
  - More readable and professional display
- **Enhanced Data Tracking**: Modified internal data structure to track per-agent premium requests and tokens
  - Each agent's contribution is now individually tracked
  - Enables better analysis of which agents consume more resources
- **Benefits**: Better visibility into per-agent resource usage, clearer distinction between total and per-agent metrics, improved agent name consistency

### 2026-02-23 - User Metrics Table Reordering and Graph Size Optimization
- **User Metrics Table Column Reordering**: Improved table readability by moving numerical metrics together
  - "Premium Requests" and "Tokens Used" columns now appear before "Agent Used" column
  - Better visual hierarchy: User → PR Counts → Metrics → Agent Details → Links
  - Easier to scan and compare user performance metrics
- **Graph Size Reduction**: All visualizations reduced to 75% of original size
  - Pie Chart: 10"×6" → 7.5"×4.5"
  - Bar Charts: 12"×8" → 9"×6", 14"×8" → 10.5"×6"
  - Results in ~44% smaller graph area for more compact reports
- **Bar Width Optimization**: Reduced bar thickness by 25% for better visual density
  - Stacked bars: 0.6 → 0.45 height
  - Grouped bars: 0.12 → 0.09 width
- **HTML Display Constraint**: Images constrained to 75% width in HTML reports
  - Prevents oversized graphs in email and web displays
  - Maintains readability while improving page layout
- **Benefits**: More compact and professional reports, faster loading, better metric visibility

### 2026-02-23 - Enhanced User Metrics and Table Improvements
- **NEW: User Metrics Table**: Added dedicated table showing metrics grouped by user
  - Tracks total PRs merged, agent PRs vs self-merged PRs per user
  - Shows which agents each user has used
  - Displays premium requests and token usage per user
  - Sorted by highest token usage for easy identification of power users
- **Enhanced PR Table**: "All Agent PRs" table improvements
  - PR number now clickable (includes link directly in PR # column)
  - Removed separate "Link" column for cleaner table
  - Merged "Created" and "Merged" columns into single "PR Dates" column (format: YYYY-MM-DD → YYYY-MM-DD)
- **Removed Duplicate Section**: Removed "PRs by Agent Type" section as it was redundant with "All Agent PRs"
- **Benefits**: Better user-level insights, cleaner table layout, reduced redundancy

### 2026-02-23 - Grouped Agent View with PR Count Sorting
- **NEW: Agent Type Grouping**: "All Agent PRs" section now groups PRs by agent type with dedicated sub-sections
- **NEW: Smart Sorting**: Agent type groups sorted by PR count (highest first) - easily see which agents are most used
- **Enhanced Headers**: Each agent type shows PR count (e.g., "### code-writer-agent (15 PRs)")
- **Maintained Sorting**: Within each group, PRs still sorted by premium requests and tokens for priority visibility
- **Multi-Agent Support**: PRs using multiple agents appear in each relevant agent's section
- **Benefits**: Better organization, quick insights into agent popularity, easier to scan specific agent usage

### 2026-02-23 - Combined Agent Type Tables
- **Combined PRs by Agent Type Table**: All agent PRs now displayed in a single consolidated table instead of separate tables per agent type
- **Agent Type Column**: Added "Agent Type" column to easily identify which agent was used
- **Increased Display Limit**: Shows up to 100 PRs total (previously 50 per type)
- **Improved Sorting**: Table sorted by PR number in descending order for better readability
- **Benefits**: Easier to scan all agent activity at a glance, better for reporting and analysis

### 2026-02-23 - Agent Type Cleanup and Corrections
- **Removed 'doc' agent type**: Test/code agents handle .rst documentation themselves
- **Corrected 'analyser' categorization**: Changed from 'review' to 'analyser' - code-analyser-agent is for defect debug, memory analysis, and code flow analysis
- **Added 'review' for @copilot**: GitHub Copilot is used for PR reviews
- **Moved @copilot**: Removed from 'coding' category to 'review' category where it belongs

### 2026-02-23 - Enhanced PR Metrics
- **Enhanced Agent Names**: Display full agent names (e.g., agent-code-writer, agent-workflow) instead of abbreviations
- **LLM Detection**: Added automatic detection of LLM models used (Claude Sonnet 3.5, GPT-4, etc.)
- **Premium Requests Tracking**: Added estimation of premium requests based on agent interactions in PR comments
- **Smart Sorting**: Table now sorted by premium requests (descending), then by tokens (descending)
- **Improved Detection**: Enhanced agent type detection with more keywords (code-writer, doc-gen, l1-writer, etc.)

### 2026-02-20 - Initial Release
- Created agent usage tracking workflow
- Implemented multi-period analysis (1day to 6months)
- Added visualization graphs (pie chart, bar chart)
- Generated markdown and HTML reports
- Artifact upload with 90-day retention
