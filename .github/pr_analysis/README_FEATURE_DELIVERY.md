# Feature Delivery PR Analysis

## Overview

The **Feature Delivery PR Analyzer** retrieves and displays merged pull requests specifically related to feature delivery. It identifies PRs with `feat:` or `story:` prefixes, which indicate new features or user stories being delivered.

## Purpose

This tool helps teams:
- Track feature delivery velocity over time
- Understand what features have been delivered
- Monitor the ratio of feature work vs other types of changes
- Generate reports for stakeholders on feature progress
- Plan future releases based on historical delivery data

## What are Feature Delivery PRs?

According to the repository's PR naming conventions, feature delivery PRs are:
- **`feat:`** - PRs that introduce new features
- **`story:`** - PRs that implement user stories

These are distinguished from other PR types like:
- `test:` - Test-only changes
- `workflow:` - CI/CD workflow changes
- `l1:`, `l2:`, `l3:` - Test level changes
- `agent:` - Agent configuration changes
- `codeQL:` - Security changes

## Usage

### Basic Usage

```bash
# Set your GitHub token
export GITHUB_TOKEN="your_github_token_here"
export GITHUB_REPOSITORY="synamedia-evo-sw/evo_middleware"

# Run for default period (1 month)
python .github/scripts/get_feature_delivery_prs.py
```

### Specify Time Period

```bash
# Analyze last week
python .github/scripts/get_feature_delivery_prs.py --period 1week

# Analyze last 3 months
python .github/scripts/get_feature_delivery_prs.py --period 3months

# Analyze last 6 months
python .github/scripts/get_feature_delivery_prs.py --period 6months

# Analyze last year
python .github/scripts/get_feature_delivery_prs.py --period 1year

# Analyze all time
python .github/scripts/get_feature_delivery_prs.py --period all
```

### Output Options

```bash
# Print report to console
python .github/scripts/get_feature_delivery_prs.py --print

# Save to custom location
python .github/scripts/get_feature_delivery_prs.py --output /tmp/feature_report.md

# Generate JSON output
python .github/scripts/get_feature_delivery_prs.py --format json --output report.json
```

### Combined Options

```bash
# Analyze 6 months, print to console, and save
python .github/scripts/get_feature_delivery_prs.py --period 6months --print --output feature_delivery_6months.md
```

## Command Line Options

| Option | Description | Default | Choices |
|--------|-------------|---------|---------|
| `--period` | Time period to analyze | `1month` | `1week`, `1month`, `3months`, `6months`, `1year`, `all` |
| `--output` | Output file path | Auto-generated | Any valid path |
| `--format` | Output format | `markdown` | `markdown`, `json` |
| `--print` | Print report to console | `false` | flag |

## Report Structure

The generated markdown report includes:

### Summary Section
- Analysis period
- Start and end dates
- Total merged PRs in period
- Number of feature delivery PRs
- Breakdown by type (feat vs story)
- Feature delivery percentage

### Feature PRs (feat:) Section
Table showing:
- PR number
- PR title
- Author
- Merge timestamp (in IST)
- Link to PR

### Story PRs (story:) Section
Table showing:
- PR number
- PR title
- Author
- Merge timestamp (in IST)
- Link to PR

## Example Report

```markdown
# Feature Delivery PRs Report

**Generated:** 2026-02-12 12:00:00 IST

---

## Summary

- **Analysis Period:** 1month
- **Start Date:** 2026-01-12T12:00:00
- **End Date:** 2026-02-12T12:00:00
- **Total Merged PRs:** 45
- **Feature Delivery PRs:** 12
  - feat: PRs: 8
  - story: PRs: 4

**Feature Delivery Percentage:** 26.7%

---

## Feature PRs (feat:)

| PR# | Title | Author | Merged At | Link |
|-----|-------|--------|-----------|------|
| #1485 | feat: Add new authentication module | developer1 | 2026-02-10 14:30 IST | [View](https://...) |
| #1480 | feat: Implement streaming optimization | developer2 | 2026-02-08 10:15 IST | [View](https://...) |

---

## Story PRs (story:)

| PR# | Title | Author | Merged At | Link |
|-----|-------|--------|-----------|------|
| #1490 | story: User profile management | developer3 | 2026-02-11 16:20 IST | [View](https://...) |
```

## JSON Output Format

When using `--format json`, the output structure is:

```json
{
  "period": "1month",
  "start_time": "2026-01-12T12:00:00",
  "end_time": "2026-02-12T12:00:00",
  "total_merged_prs": 45,
  "total_feature_prs": 12,
  "feat_prs": [
    {
      "number": 1485,
      "title": "feat: Add new authentication module",
      "merged_at": "2026-02-10T09:00:00Z",
      "author": "developer1",
      "url": "https://github.com/...",
      "type": "feat"
    }
  ],
  "story_prs": [
    {
      "number": 1490,
      "title": "story: User profile management",
      "merged_at": "2026-02-11T10:50:00Z",
      "author": "developer3",
      "url": "https://github.com/...",
      "type": "story"
    }
  ]
}
```

## Output Location

By default, reports are saved to:
```
.github/pr_analysis/feature_delivery_<timestamp>.md
```

Where `<timestamp>` is in the format `YYYYMMDD_HHMMSS`.

## Integration with CI/CD

You can integrate this script into GitHub Actions workflows:

```yaml
name: Feature Delivery Report

on:
  schedule:
    - cron: '0 0 * * 1'  # Weekly on Monday
  workflow_dispatch:
    inputs:
      period:
        description: 'Analysis period'
        required: true
        default: '1week'
        type: choice
        options:
          - 1week
          - 1month
          - 3months
          - 6months
          - 1year

jobs:
  generate-report:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v3
      
      - name: Set up Python
        uses: actions/setup-python@v4
        with:
          python-version: '3.x'
      
      - name: Install dependencies
        run: |
          pip install requests pytz
      
      - name: Generate report
        env:
          GITHUB_TOKEN: ${{ secrets.GITHUB_TOKEN }}
          GITHUB_REPOSITORY: ${{ github.repository }}
        run: |
          python .github/scripts/get_feature_delivery_prs.py \
            --period ${{ github.event.inputs.period || '1week' }} \
            --print
      
      - name: Upload report
        uses: actions/upload-artifact@v3
        with:
          name: feature-delivery-report
          path: .github/pr_analysis/feature_delivery_*.md
```

## Use Cases

### 1. Monthly Feature Review
```bash
# Generate monthly feature delivery report for team review
python .github/scripts/get_feature_delivery_prs.py --period 1month --print
```

### 2. Release Planning
```bash
# Check features delivered in last quarter for release notes
python .github/scripts/get_feature_delivery_prs.py --period 3months --output release_features.md
```

### 3. Velocity Tracking
```bash
# Track feature delivery velocity over time
for period in 1month 3months 6months 1year; do
  python .github/scripts/get_feature_delivery_prs.py --period $period --output "velocity_$period.md"
done
```

### 4. Data Export for Analysis
```bash
# Export to JSON for further analysis
python .github/scripts/get_feature_delivery_prs.py --period 6months --format json --output features.json
```

## Requirements

- Python 3.6 or higher
- Required Python packages:
  - `requests`
  - `pytz`
- GitHub token with repository read permissions
- Environment variables:
  - `GITHUB_TOKEN` - GitHub personal access token
  - `GITHUB_REPOSITORY` - Repository in format `owner/repo` (optional, defaults to evo_middleware)

## Troubleshooting

### No PRs Found

If the report shows no feature delivery PRs:
- Verify that PRs in the period actually use `feat:` or `story:` prefixes
- Check the time period is correct
- Ensure PRs were merged (not just created) in the period

### Authentication Errors

If you get authentication errors:
- Ensure `GITHUB_TOKEN` environment variable is set
- Verify token has `repo` read permissions
- Check token hasn't expired

### API Rate Limiting

GitHub API has rate limits:
- Authenticated requests: 5,000 per hour
- The script uses pagination efficiently
- For large time periods (1year, all), it may take longer

## Related Documentation

- [PR Analysis Agent](./README_PR_ANALYSIS.md) - Comprehensive PR analysis including all categories
- [PR Template Check](./../workflows/pr_template_check.yml) - PR naming conventions
- [Agent Instructions](./../agents/*.instructions.md) - Agent guidelines for PR creation

## Best Practices

1. **Regular Analysis**: Run monthly to track feature delivery trends
2. **Release Notes**: Use for generating release notes and changelogs
3. **Team Metrics**: Share reports in retrospectives and planning meetings
4. **Historical Tracking**: Keep reports for long-term velocity analysis
5. **JSON Export**: Export to JSON for integration with dashboards and BI tools

## Support

For issues or questions:
- Check the script output for error messages
- Verify environment variables are set correctly
- Review this documentation
- Check existing reports in `.github/pr_analysis/`

## Future Enhancements

Potential improvements:
- Add filtering by author
- Include file change statistics per PR
- Generate trend graphs
- Email report distribution
- Slack/Teams integration
- Compare periods (month-over-month, etc.)
- Export to CSV format
