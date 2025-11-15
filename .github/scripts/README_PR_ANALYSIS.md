# PR Analysis Agent - User Guide

## Overview

The **agent_pr_analysis** workflow provides comprehensive analysis of Pull Request check-in patterns over configurable time periods. It generates detailed reports showing PR categorization by creator type and file change distribution.

## Purpose

This tool helps teams:
- Track GitHub Copilot's contribution to the development process
- Understand the distribution of changes across different file types
- Monitor PR trends over various time periods
- Generate data-driven insights for process improvement

## How It Works

The workflow:
1. Fetches all merged PRs from a specified time period
2. Analyzes each PR to determine:
   - Creator type (Copilot agent, user, or copilot-conversed)
   - File change types (test, source, docs, YAML)
3. Generates comprehensive reports with:
   - Summary statistics
   - Percentage-based analysis tables
   - Detailed PR listings by category

## Running the Analysis

### Via GitHub Actions UI

1. Navigate to **Actions** tab in the repository
2. Select **Agent PR Analysis** workflow
3. Click **Run workflow** button
4. Choose analysis period from dropdown:
   - `1day` - Last 24 hours
   - `1week` - Last 7 days
   - `1month` - Last 30 days
   - `3months` - Last 90 days
   - `6months` - Last 180 days
   - `1year` - Last 365 days
5. Click **Run workflow** to start

### Manual Execution (Local)

```bash
# Set your GitHub token
export GITHUB_TOKEN="your_github_token_here"
export GITHUB_REPOSITORY="synamedia-evo-sw/evo_middleware"

# Run the analysis
python .github/scripts/agent_pr_analysis.py --period 1week

# Or specify custom output location
python .github/scripts/agent_pr_analysis.py --period 1month --output /tmp/report.md
```

## Report Structure

### Table 1: PR Classification by Creator Type

Shows how PRs are distributed based on their creator:

| Creator Type | Description |
|--------------|-------------|
| **Copilot Agent Created** | PRs created entirely by GitHub Copilot bot/agent |
| **User Created** | PRs created by human developers without Copilot involvement |
| **Copilot Conversed** | PRs where Copilot participated via comments or reviews |

### Table 2: File Changes by Type

Shows distribution of file changes across categories:

| Change Type | Description |
|-------------|-------------|
| **Test Files** | L1/L2/L3 tests, unit tests, integration tests |
| **Source Code** | C/C++ source files in main components (engine, player, network, etc.) |
| **Documentation** | Markdown, RST, text files, README files |
| **YAML/Config** | Workflow files, configuration files |

## Report Output

Reports are generated in two locations:

1. **Repository**: `.github/pr_analysis/pr_analysis_<period>_<timestamp>.md`
   - Committed to the repository for historical tracking
   - Accessible via Git history

2. **Workflow Artifacts**: 
   - Available for download from workflow run page
   - Retained for 90 days
   - Named: `pr-analysis-report-<period>`

## Example Report

```markdown
# PR Checkin Summary Report

**Analysis Period:** 1week
**Start Date:** 2023-11-08 12:00:00 IST
**End Date:** 2023-11-15 12:00:00 IST
**Generated:** 2023-11-15 14:30:20 IST

---

## Summary

- **Total PRs Analyzed:** 15
- **Total Files Changed:** 247

---

## Table 1: PR Classification by Creator Type

| Creator Type | Count | Percentage | PR Links |
|-------------|-------|------------|----------|
| **Copilot Agent Created** | 3 | 20.00% | PRs created by GitHub Copilot bot/agent |
| **User Created** | 10 | 66.67% | PRs created by users without Copilot involvement |
| **Copilot Conversed** | 2 | 13.33% | PRs created by users with Copilot comments/reviews |
| **TOTAL** | **15** | **100.00%** | |

---

## Table 2: File Changes by Type

| Change Type | PR Count | Percentage | PR Links |
|------------|----------|------------|----------|
| **Test Files** | 95 | 38.46% | [View PRs](#) |
| **Source Code** | 102 | 41.30% | [View PRs](#) |
| **Documentation** | 35 | 14.17% | [View PRs](#) |
| **YAML/Config** | 15 | 6.07% | [View PRs](#) |
| **TOTAL** | **247** | **100.00%** | |
```

## Configuration

### Workflow Configuration

Edit `.github/workflows/agent_pr_analysis.yml` to:
- Change default time period
- Modify retention days for artifacts
- Add scheduled runs (cron)

Example: Add weekly scheduled run:

```yaml
on:
  schedule:
    - cron: '0 9 * * 1'  # Every Monday at 9 AM UTC
  workflow_dispatch:
    # ... existing config
```

### Script Configuration

The Python script can be extended to:
- Add more file categorization rules
- Include additional PR metadata
- Export data in different formats (JSON, CSV)

## Troubleshooting

### No PRs Found

If the report shows no PRs:
- Verify the time period selected is correct
- Check if any PRs were actually merged in that period
- Ensure the GitHub token has proper permissions

### Missing Categories

If some PRs don't appear in expected categories:
- Check the categorization logic in `agent_pr_analysis.py`
- Verify file paths match the expected patterns
- Review PR metadata (comments, user info)

### Workflow Fails

Common issues:
- **Token permissions**: Ensure workflow has `pull-requests: read` permission
- **Python dependencies**: Verify `requests` and `pytz` are installed
- **API rate limits**: GitHub API has rate limits; reduce frequency if needed

## Advanced Usage

### Custom Categorization

Edit `.github/scripts/agent_pr_analysis.py` to add custom categories:

```python
def categorize_pr_by_changes(self, files: List[Dict]) -> Dict[str, int]:
    categories = {
        "test": 0,
        "source": 0,
        "docs": 0,
        "yml": 0,
        "custom": 0,  # Add custom category
    }
    # Add custom logic...
```

### Integration with Other Tools

Export report data for use in:
- BI dashboards
- Slack notifications
- Email reports
- Jira tickets

## Best Practices

1. **Regular Analysis**: Run weekly or monthly to track trends
2. **Historical Tracking**: Keep reports in repository for long-term analysis
3. **Team Reviews**: Share reports in team meetings to discuss trends
4. **Process Improvement**: Use insights to optimize development workflow

## Support

For issues or questions:
- Check existing workflow runs for error messages
- Review the README files in `.github/pr_analysis/`
- Contact the DevOps team

## Related Documentation

- [GitHub Actions Workflows](./../workflows/)
- [Other Agent Workflows](./README_NIGHTLY_ANALYSIS.md)
- [Workflow Analysis](./README_WORKFLOW_ANALYSIS.md)
