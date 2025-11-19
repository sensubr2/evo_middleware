# Workflow Summary Generator

## Overview

The `generate_workflow_summary.py` script generates comprehensive GitHub Actions workflow summaries with complete tables for all agent reports in the Agent Release Tag workflow.

## Purpose

Previously, the Agent Release Tag workflow only displayed basic links to workflow runs without showing the actual data. This script extracts and formats the complete data from all agent reports into GitHub Actions-compatible Markdown tables.

## Usage

```bash
# Set environment variables
export TAG_NAME="daily-2024-11-18"
export PR_RUN_ID="12345"
export CODEQL_RUN_ID="12346"
export DOC_RUN_ID="12347"
export L3_RUN_ID="12348"
export L3_REPORT_RUN_ID="12349"
export GITHUB_SERVER_URL="https://github.com"
export GITHUB_REPOSITORY="owner/repo"

# Generate summary (outputs to stdout)
python3 .github/scripts/generate_workflow_summary.py
```

## Features

### 1. PR Analysis Summary
- **Creator Type Breakdown**: Shows distribution of human vs agent-created PRs
- **Change Type Distribution**: Categorizes PRs by type (code, docs, tests)
- **PR Categories**: Lists all PR categories with counts

### 2. CodeQL Security Analysis
- **Security Alerts by Severity**: Table showing critical, high, medium, low alerts
- **Recent Alerts**: Lists top 5 most recent security alerts
- **Emoji Indicators**: Visual severity indicators (🔴 Critical, 🟠 High, 🟡 Medium, 🟢 Low)

### 3. Documentation Generation
- Shows complete summary of documentation verification and generation

### 4. L3 Daily Test Results
- **Overall Statistics**: Total tests, passed, failed, pass rate
- **Test Targets**: Per-target breakdown with status indicators
- **Status Emojis**: ✅ for passing targets, ❌ for failing targets

### 5. L3 Failure Analysis (6-Day Trend)
- **Failure Summary**: Continuous vs intermittent failures
- **Top Failing Tests**: Lists up to 10 most frequently failing tests with failure counts

## Input Requirements

The script expects agent reports to be downloaded to the following directories:
- `agent_reports/pr_analysis/` - PR analysis markdown reports
- `agent_reports/codeql/` - CodeQL security markdown reports
- `agent_reports/l3_report/` - L3 failure analysis reports
- `agent_reports/l3_daily/` - L3 daily test CSV files

## Output Format

The script outputs GitHub Actions-compatible Markdown that includes:
- Section headers with emoji icons
- Markdown tables with proper formatting
- Workflow run links for detailed views
- Visual indicators (emojis) for status and severity

## Integration with Workflow

Used in `.github/workflows/agent_release_tag_report.yml`:

```yaml
- name: Display agent reports in workflow summary
  if: always()
  env:
    TAG_NAME: ${{ needs.collect_workflow_info.outputs.tag_name }}
    PR_RUN_ID: ${{ needs.collect_workflow_info.outputs.pr_analysis_run_id }}
    CODEQL_RUN_ID: ${{ needs.collect_workflow_info.outputs.codeql_run_id }}
    DOC_RUN_ID: ${{ needs.collect_workflow_info.outputs.doc_gen_run_id }}
    L3_RUN_ID: ${{ needs.collect_workflow_info.outputs.l3_run_id }}
    L3_REPORT_RUN_ID: ${{ needs.collect_workflow_info.outputs.l3_report_run_id }}
    GITHUB_SERVER_URL: ${{ github.server_url }}
    GITHUB_REPOSITORY: ${{ github.repository }}
  run: |
    python3 .github/scripts/generate_workflow_summary.py >> $GITHUB_STEP_SUMMARY
```

## Error Handling

- Gracefully handles missing report files
- Returns informative messages when data is unavailable
- Catches and reports parsing exceptions
- Continues processing even if individual sections fail

## Dependencies

- Python 3.6+
- Standard library only (no external dependencies required)
- Uses: os, json, re, csv, pathlib, datetime

## Related Files

- `.github/workflows/agent_release_tag_report.yml` - Main workflow that uses this script
- `.github/scripts/parse_agent_reports.py` - HTML report generator (different from this script)
