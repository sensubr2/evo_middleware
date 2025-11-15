# L3 Workflow Failure Analysis

This directory contains tools for analyzing L3_DailyRun workflow failures.

## 📁 Files

### Scripts (`.github/scripts/`)

- **`analyze_l3_workflow_failures.py`** - Main Python script for analyzing workflow failures
- **`README_L3_FAILURE_ANALYSIS.md`** - Complete documentation
- **`QUICKSTART.md`** - Quick start guide
- **`EXAMPLE_OUTPUT.md`** - Sample report output

### Workflows (`.github/workflows/`)

- **`agent_evpl3_reportcheck.yml`** - Automated daily failure analysis workflow

## 🚀 Quick Start

### Prerequisites

```bash
pip install requests
export GITHUB_TOKEN="your_token_here"
```

### Run Analysis

```bash
# Basic usage (last 6 days)
python3 .github/scripts/analyze_l3_workflow_failures.py

# Save to file
python3 .github/scripts/analyze_l3_workflow_failures.py --output report.md

# Custom time range
python3 .github/scripts/analyze_l3_workflow_failures.py --days 10
```

## 📊 What It Does

The tool analyzes L3_DailyRun workflow runs and:

1. **Fetches** workflow runs for the specified time period (default: 6 days)
2. **Analyzes** each job's failure rate across all runs
3. **Classifies** failures into two categories:
   - **Continuous Failures** (≥80% failure rate) - Need immediate attention
   - **Intermittent Failures** (<80% failure rate) - Flaky tests or environment issues
4. **Groups** results by project (Tataplay, Bein)
5. **Generates** a detailed markdown report with statistics and history

## 📈 Report Format

```markdown
# L3 Workflow Failure Analysis Report

**Analysis Period:** 2025-10-23 to 2025-10-28
**Total Workflow Runs Analyzed:** 6

## Summary
- **Continuous Failures:** 3 jobs (failed in ≥80% of runs)
- **Intermittent Failures:** 8 jobs (failed in <80% of runs)

## Tataplay Project
### Continuous Failures
| Job Name | Failure Count | Total Runs | Failure Rate | Recent History |
|----------|---------------|------------|--------------|----------------|
| vSTB_ZapHDHEVC_IVY | 6 | 6 | 100.0% | F → F → F → F → F |
...
```

## 🤖 Automated Reports

The GitHub Actions workflow runs automatically:
- **Schedule**: Daily at 6:00 AM UTC (11:30 AM IST)
- **Manual**: Via workflow_dispatch
- **Output**: Report uploaded as artifact (30-day retention)

## 📖 Documentation

- **Full Documentation**: [README_L3_FAILURE_ANALYSIS.md](scripts/README_L3_FAILURE_ANALYSIS.md)
- **Quick Start**: [QUICKSTART.md](scripts/QUICKSTART.md)
- **Example Output**: [EXAMPLE_OUTPUT.md](scripts/EXAMPLE_OUTPUT.md)

## 🎯 Use Cases

1. **Daily Health Check**: Monitor overnight workflow failures
2. **Pre-Release Validation**: Check stability before releases
3. **Trend Analysis**: Track failure patterns over time
4. **Prioritization**: Identify which failures need immediate attention

## 🔍 Interpreting Results

### Continuous Failures (High Priority)
- **100%**: Complete blocker, immediate investigation required
- **80-99%**: Critical issue, urgent fix needed

**Actions**: Review recent changes, check logs, create high-priority bug tickets

### Intermittent Failures (Medium Priority)
- **50-79%**: Significant instability, needs attention
- **20-49%**: Flaky test or environment issue
- **<20%**: Minor flakiness, monitor

**Actions**: Check for race conditions, review timeouts, investigate environment issues

## 💡 Tips

- Run analysis regularly to catch trends early
- Compare reports over time to see improvements
- Use continuous failures as input for prioritizing bug fixes
- Share reports with the team during standup or planning

## 🛠️ Customization

The script supports several options:

```bash
python3 .github/scripts/analyze_l3_workflow_failures.py \
  --owner synamedia-evo-sw \
  --repo evo_middleware \
  --workflow L3_DailyRun.yml \
  --days 6 \
  --output report.md
```

## 🤝 Contributing

Suggestions for improvements:
- Add trend analysis over longer periods
- Generate visual charts/graphs
- Compare against historical baselines
- Add email/Slack notifications
- Support for multiple workflows

---

For detailed usage instructions, see [QUICKSTART.md](scripts/QUICKSTART.md)
