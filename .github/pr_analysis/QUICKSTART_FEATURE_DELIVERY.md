# Quick Start: Feature Delivery PR Analysis

Get merged PRs for feature delivery in 3 easy steps!

## Prerequisites

- GitHub token with repository read permissions
- Python 3.6+ with `requests` and `pytz` packages

## Method 1: Command Line (Fastest)

### Step 1: Set Environment Variables

```bash
export GITHUB_TOKEN="your_github_token_here"
export GITHUB_REPOSITORY="synamedia-evo-sw/evo_middleware"
```

### Step 2: Run the Script

```bash
# Using the wrapper script (recommended)
.github/scripts/run_feature_delivery_report.sh --period 1month --print

# Or directly with Python
python .github/scripts/get_feature_delivery_prs.py --period 1month --print
```

### Step 3: View the Report

The report is automatically saved to `.github/pr_analysis/feature_delivery_<timestamp>.md`

## Method 2: GitHub Actions (No Setup Required)

### Step 1: Navigate to Actions

Go to: https://github.com/synamedia-evo-sw/evo_middleware/actions/workflows/feature_delivery_analysis.yml

### Step 2: Run Workflow

1. Click "Run workflow"
2. Select period (1week, 1month, 3months, etc.)
3. Choose whether to print report
4. Click "Run workflow"

### Step 3: Download Report

- View in workflow run summary
- Download from artifacts section

## Common Commands

```bash
# Last week's features
.github/scripts/run_feature_delivery_report.sh --period 1week --print

# Last month's features (default)
.github/scripts/run_feature_delivery_report.sh --print

# Last 3 months, save to custom location
.github/scripts/run_feature_delivery_report.sh --period 3months --output my_report.md

# Export to JSON for data analysis
.github/scripts/run_feature_delivery_report.sh --period 6months --format json --output features.json

# All feature PRs ever
.github/scripts/run_feature_delivery_report.sh --period all --print
```

## Understanding the Output

The report shows:

### Summary Section
- How many PRs were merged in total
- How many were feature delivery PRs (`feat:` or `story:`)
- Percentage of PRs that were features

### Feature Tables
Two tables listing:
- **feat: PRs** - New feature implementations
- **story: PRs** - User story implementations

Each with PR number, title, author, merge date, and link

## Tips

💡 **Tip 1:** Use `--print` to see the report immediately in your terminal

💡 **Tip 2:** Reports are automatically saved with timestamps, so you can run multiple analyses without overwriting

💡 **Tip 3:** Use JSON format (`--format json`) if you want to process the data programmatically

💡 **Tip 4:** The GitHub Actions workflow runs monthly automatically (1st of each month)

## Troubleshooting

**"GITHUB_TOKEN not set"**
- Run: `export GITHUB_TOKEN="your_token_here"`
- Get token from: https://github.com/settings/tokens

**"No PRs found"**
- Check if any PRs with `feat:` or `story:` were actually merged in the period
- Try a longer time period: `--period 6months`

**"Authentication failed"**
- Verify your token has `repo` read permissions
- Check token hasn't expired

## Next Steps

For more details, see the [full documentation](./README_FEATURE_DELIVERY.md).

## Example Output

```
Analyzing feature delivery PRs for period: 1month
Fetching merged PRs from synamedia-evo-sw/evo_middleware...

Report saved to: .github/pr_analysis/feature_delivery_20260212_120000.md

Found 8 feature delivery PRs out of 45 total merged PRs
  - feat: PRs: 5
  - story: PRs: 3
```

---

**Need help?** Check the [full documentation](./README_FEATURE_DELIVERY.md) or review existing reports in `.github/pr_analysis/`.
