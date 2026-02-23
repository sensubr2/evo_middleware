# Agent Usage Tracking Workflow - Implementation Guide

## Overview

This document describes the implementation of the Agent Usage Tracking workflow, created to track and visualize GitHub Copilot agent usage across PRs in the repository.

## Implementation Date

**Created:** 2026-02-20

## Problem Statement

The team needed a way to:
1. Track which PRs use GitHub Copilot agents
2. Analyze agent usage patterns over configurable time periods
3. Categorize agent usage by type (coding, workflow, doc, review, test)
4. Generate visual reports showing usage statistics
5. Provide PR links and detailed tables for analysis

## Solution

Created a comprehensive GitHub Actions workflow with Python-based analysis script that:
- Fetches merged PRs from GitHub API
- Detects agent usage through keyword analysis
- Categorizes agents by type
- Generates detailed reports with tables and graphs
- Provides multiple output formats (markdown, HTML, PNG)

## Files Created

### 1. Workflow File
**Path:** `.github/workflows/agent_usage_tracking.yml`

**Key Features:**
- Manual trigger only (workflow_dispatch)
- Configurable time period selection (1day, 1week, 1month, 3months, 6months)
- Runs on CICD runner group
- Python 3.10 setup with required dependencies
- Report generation and artifact upload
- Workflow summary display with embedded visualizations

**Permissions:**
- `contents: read` - Read repository data
- `pull-requests: read` - Access PR information

### 2. Analysis Script
**Path:** `.github/scripts/agent_usage_analysis.py`

**Main Class:** `AgentUsageAnalyzer`

**Key Methods:**
- `parse_time_period()` - Convert period string to timedelta
- `get_time_range()` - Calculate time range for analysis
- `fetch_merged_prs()` - Fetch PRs from GitHub API
- `get_pr_comments()` - Get PR comments for analysis
- `detect_agent_usage()` - Analyze PR metadata for agent usage
- `analyze_prs()` - Process all PRs and categorize
- `generate_markdown_report()` - Create markdown report
- `generate_graphs()` - Create visualizations
- `generate_html_report()` - Create HTML report with embedded graphs
- `run_analysis()` - Main orchestration method

**Agent Types Tracked:**
```python
AGENT_TYPES = {
    'coding': ['coding agent', 'code agent', 'copilot coding', '@copilot'],
    'workflow': ['workflow agent', 'ci/cd agent', 'pipeline agent'],
    'doc': ['doc agent', 'documentation agent', 'docagent'],
    'review': ['review agent', 'code review', 'pr review agent'],
    'test': ['test agent', 'testing agent', 'l1 agent', 'l2 agent', 'l3 agent'],
    'other': ['agent', 'copilot', 'bot']
}
```

**Detection Logic:**
The script searches for agent keywords in:
- PR title and body
- Branch name
- PR labels
- PR comments

### 3. Documentation
**Files:**
- `.github/README_AGENT_USAGE_TRACKING.md` - Comprehensive guide (8.3 KB)
- `.github/QUICKSTART_AGENT_USAGE.md` - Quick reference (4.5 KB)

**Documentation Includes:**
- Overview and purpose
- Feature descriptions
- Usage instructions
- Report structure
- Examples
- Best practices
- Troubleshooting
- Technical details

### 4. Configuration
**Modified:** `.gitignore`

**Added:** `.github/agent_usage/` to exclude generated reports from version control

## Time Periods Supported

| Period | Days | Use Case |
|--------|------|----------|
| 1day | 1 | Daily snapshot |
| 1week | 7 | Weekly trend analysis |
| 1month | 30 | Monthly review |
| 3months | 90 | Quarterly overview |
| 6months | 180 | Long-term trend analysis |

## Report Contents

### 1. Summary Statistics
- Total PRs analyzed
- Agent-assisted PRs (count + percentage)
- Non-agent PRs (count + percentage)

### 2. Agent Type Distribution
- Count per agent type
- Percentage of total PRs
- Percentage of agent-assisted PRs

### 3. User Metrics (NEW)
User-focused metrics grouped by PR assignees:
- Total PRs merged per assignee
- Agent-assisted vs self-merged PRs
- List of agents used by each assignee
- Premium requests per assignee
- Token usage per assignee
- **Grouped by**: PR Assign (assignees) - supports multiple assignees per PR
- **Fallback**: Uses PR creator if no assignees exist
- Sorted by highest token usage (descending)

### 4. All Agent-Assisted PRs (with Extended Metrics)
Enhanced table with comprehensive PR details:
- Agent combination used (grouped by agent type combinations)
- Clickable PR number with direct link (no separate Link column)
- PR title
- LLM model used (Claude Sonnet 3.5, GPT-4, etc.)
- PR Dates in combined format (Created → Merged)
- Days to merge
- Conversation count
- Premium requests
- Token usage
- PR Assign (assignees)
- Sorted by premium requests (descending), then tokens (descending)
- Up to 100 PR entries displayed

### 5. Visualizations
- **Pie Chart**: Agent vs Non-Agent distribution
- **Bar Chart**: Agent type breakdown

## Output Files

Generated in `.github/agent_usage/` (gitignored):
```
agent_usage_report_{period}_{timestamp}.md      # Markdown report
agent_usage_report_{period}_{timestamp}.html    # HTML with embedded graphs
agent_usage_pie_{period}_{timestamp}.png        # Pie chart
agent_type_distribution_{period}_{timestamp}.png # Bar chart
```

## Usage

### Manual Trigger
1. Navigate to repository's Actions tab
2. Select "Agent Usage Tracking" workflow
3. Click "Run workflow"
4. Select desired time period
5. Click "Run workflow" to start

### Viewing Results

**Workflow Summary:**
- Displayed immediately after run completes
- Includes full report with embedded visualizations
- No download required

**Artifacts:**
- Name: `agent-usage-report-{period}`
- Retention: 90 days
- Contains all generated files

## Dependencies

**Python Packages:**
- `requests` - GitHub API interaction
- `pytz` - Timezone handling (IST)
- `matplotlib` - Graph generation

**Python Version:** 3.10+

## Integration Points

### Workflow Summary Display
The workflow automatically embeds:
- Complete markdown report
- Base64-encoded PNG graphs
- Tables and statistics

### Artifact Upload
Uses `actions/upload-artifact@v4`:
- 90-day retention
- Named by period for easy identification
- Contains all report formats

## Validation

All components validated:
- ✅ Workflow YAML syntax
- ✅ Python script syntax
- ✅ Module structure
- ✅ All required methods present
- ✅ Documentation complete

## Best Practices for Users

### For PR Authors
1. Include agent type in PR title or description
2. Use labels like "agent-assisted", "copilot-coding"
3. Use branch prefixes like `copilot/` for agent branches
4. Mention agent involvement in PR comments

### For Teams
1. Run monthly reports for regular tracking
2. Share HTML reports with stakeholders
3. Set agent adoption percentage goals
4. Use insights for training and process improvement

## Example Output

```
Summary Statistics
------------------
Total PRs:            45
Agent-Assisted PRs:   32 (71.1%)
Non-Agent PRs:        13 (28.9%)

Agent Type Distribution
-----------------------
Coding:     18 PRs (40.0% of total, 56.3% of agent PRs)
Workflow:    8 PRs (17.8% of total, 25.0% of agent PRs)
Doc:         5 PRs (11.1% of total, 15.6% of agent PRs)
Test:        4 PRs (8.9% of total, 12.5% of agent PRs)
Review:      2 PRs (4.4% of total, 6.3% of agent PRs)
Other:       1 PR (2.2% of total, 3.1% of agent PRs)
```

## Technical Considerations

### Time Range Calculation
- Uses IST timezone (Asia/Kolkata)
- Aligns to midnight for consistency
- Calculates exact delta for each period

### GitHub API
- Uses search API for efficiency
- Fetches merged PRs only
- Handles pagination (up to 50 pages)
- Includes rate limit handling

### Graph Generation
- Uses matplotlib with Agg backend (non-interactive)
- DPI: 150 for high quality
- Standard colors for consistency
- Error handling for missing matplotlib

### HTML Report
- Simple markdown-to-HTML conversion
- Base64 embedded images for portability
- Styled with inline CSS
- Works in all email clients

## Limitations

1. **Detection Accuracy**: Keyword-based detection may miss some agent usage if not properly tagged
2. **Historical Data**: Limited by GitHub API rate limits
3. **PR Scope**: Only merged PRs analyzed (not open/closed unmerged)
4. **Comment Analysis**: May timeout on PRs with many comments

## Future Enhancements

Potential improvements:
- Scheduled automatic runs (daily/weekly/monthly)
- Email report distribution integration
- Dashboard integration
- Trend analysis across multiple periods
- Comparison charts (period vs period)
- Agent effectiveness metrics (PR size, complexity, review time)
- Multi-repository support

## Related Workflows

- **Agent PR Analysis** (`agent_pr_analysis.yml`): Analyzes PR patterns by creator type
- **Iteration Tracking** (`agent_iteration_tracking.yml`): Tracks issue completion
- **Agent Release Tag Report** (`agent_release_tag_report.yml`): Daily consolidated reports

## Troubleshooting

### No PRs Found
- Verify time period selection
- Check that PRs were merged in timeframe
- Ensure proper repository permissions

### Low Agent Detection Rate
- Encourage team to tag agent usage in PRs
- Review detection keywords
- Check PR metadata for agent mentions

### Graph Generation Failed
- Verify matplotlib installation
- Check Python dependencies in workflow logs
- Review error messages for specific issues

## Testing

The workflow can be tested by:
1. Manual trigger with small time period (1day)
2. Review workflow logs for errors
3. Check artifact contents
4. Verify report accuracy against known PRs

## Maintenance

To maintain the workflow:
1. Update agent type keywords as new patterns emerge
2. Adjust detection logic based on team usage
3. Monitor workflow performance and costs
4. Update documentation as features change
5. Review and update retention policies

## Support

For issues or questions:
1. Check workflow logs in GitHub Actions
2. Review documentation (README and QUICKSTART)
3. Test with small time periods first
4. Contact workflow team or create repository issue

## Change Log

### 2026-02-23 - User Metrics Grouping by Assignees and Contributors Removal
- **CHANGED: User Metrics Grouping**: User Metrics section now groups by PR Assign (assignees) instead of PR creator
  - Column header changed from "User" to "PR Assign"
  - Metrics aggregated per assignee (people assigned to PRs)
  - Supports multiple assignees per PR - each gets proper metrics
  - Fallback to PR creator if no assignees exist
  - Better reflects who is responsible for the work
  - Maintains consistency with "PR Assign" column in "All Agent-Assisted PRs" section
- **REMOVED: Contributors Column**: Removed "Contributors" column from "All Agent-Assisted PRs" table
  - Simplified table structure (removed redundant information)
  - Table now ends with "PR Assign" column
  - Cleaner, more focused report
- **Benefits**: Improved accuracy, better consistency, cleaner tables, proper multi-assignee support

### 2026-02-23 - Enhanced User Metrics and Table Improvements
- **NEW: User Metrics Table**: Added dedicated section showing metrics grouped by user
  - Tracks total PRs merged, agent-assisted vs self-merged PRs per user
  - Shows which agents each user has used
  - Displays premium requests and token usage per user
  - Sorted by highest token usage for power user identification
- **Enhanced PR Table**: Improved "All Agent-Assisted PRs" table
  - PR number now clickable (link embedded directly in PR # column)
  - Removed separate "Link" column for cleaner layout
  - Merged "Created" and "Merged" into single "PR Dates" column (format: YYYY-MM-DD → YYYY-MM-DD)
- **Removed Duplicate Section**: Removed "PRs by Agent Type" section (redundant with "All Agent-Assisted PRs")
- **Benefits**: Better user-level insights, cleaner table design, reduced duplication

### 2026-02-23 - Agent Type Grouping with PR Count Sorting
- **NEW: Grouped Display**: "All Agent-Assisted PRs" section now groups PRs by agent type
- **NEW: Smart Sorting**: Agent type groups sorted by PR count (highest first)
- **Enhanced Organization**: Each agent type has its own sub-section with header showing count
- **Multi-Agent Handling**: PRs using multiple agents appear in each relevant group
- **Maintained Prioritization**: Within each group, PRs still sorted by premium requests and tokens
- **Better Insights**: Immediately see which agents are most popular and their associated PRs

### 2026-02-23 - Combined Agent Type Tables
- **Consolidated PRs Display**: Changed from separate tables per agent type to a single combined table
- **Added Agent Type Column**: New column makes it easy to identify which agent was used
- **Increased Capacity**: Now shows up to 100 PRs total (vs. 50 per type previously)
- **Improved UX**: Easier to scan all agent activity at a glance
- **Better Sorting**: Table sorted by PR number in descending order

### 2026-02-20 - Initial Implementation
- Created workflow file with manual trigger
- Implemented analysis script with agent detection
- Added visualization generation (pie + bar charts)
- Created markdown and HTML report generation
- Added comprehensive documentation
- Configured gitignore for generated reports
- Set 90-day artifact retention

## Success Criteria

✅ Workflow triggers manually with period selection
✅ Fetches merged PRs from GitHub API
✅ Detects agent usage through keyword analysis
✅ Categorizes agents by type (coding, workflow, doc, review, test)
✅ Generates usage statistics and percentages
✅ Creates visualizations (pie chart, bar chart)
✅ Produces multiple report formats (MD, HTML, PNG)
✅ Displays results in workflow summary
✅ Uploads artifacts with proper retention
✅ Includes comprehensive documentation
✅ Validated and ready to use

## Conclusion

The Agent Usage Tracking workflow is now fully implemented and ready for use. It provides comprehensive insights into agent usage patterns across PRs, with configurable time periods, detailed reports, and visualizations. The workflow follows repository best practices and integrates seamlessly with existing GitHub Actions infrastructure.
