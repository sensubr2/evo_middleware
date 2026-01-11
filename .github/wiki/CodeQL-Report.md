# CodeQL Security Analysis Reports

> **Note:** This page documents the automated CodeQL security analysis workflow, reports, and how to trigger/access them.

## Overview

The CodeQL Security Analysis workflow performs automated security scanning on the evo_middleware codebase. It analyzes C/C++ source code for potential security vulnerabilities and quality issues.

- **Workflow File:** `.github/workflows/agent_codeQL_alert.yml`
- **Report Generator:** `.github/scripts/generate_codeql_report.py`
- **Report Location:** `.github/nightly_analysis/codeql_report_YYYY-MM-DD.md`

## Schedule & Triggers

### Automated Nightly Run
- **Schedule:** Daily at 11:15 PM IST (17:45 UTC)
- **Target:** Daily release tag (created 15 minutes prior at 11:00 PM IST)
- **Behavior:** Analyzes complete source code regardless of recent changes

### Manual Trigger
You can manually trigger the workflow via GitHub Actions:

1. Go to [Actions → Agent CodeQL alert](https://github.com/synamedia-evo-sw/evo_middleware/actions/workflows/agent_codeQL_alert.yml)
2. Click **"Run workflow"**
3. **Options:**
   - **Branch:** Select branch (default: `master`)
   - **Release tag:** (Optional) Specify a release tag to analyze (e.g., `daily-2026-01-05`)
     - If empty: Analyzes current branch code
     - If provided: Analyzes the specified release tag

### Trigger Details

| Trigger Type | Target | Source Code Analysis | Change Detection |
|--------------|--------|----------------------|------------------|
| **Scheduled (Nightly)** | Daily release tag (`daily-YYYY-MM-DD`) | Complete codebase | Runs regardless of changes |
| **Manual (with tag)** | Specified release tag | Complete codebase at tag | Runs regardless of changes |
| **Manual (no tag)** | Current branch | Current branch code | Runs regardless of changes |

## Report Formats

### 1. Console Output (Workflow Logs)

The workflow generates a formatted console report visible in the GitHub Actions workflow logs. This provides an at-a-glance view of security alerts organized by component.

**Access:** 
- Go to the [workflow run](https://github.com/synamedia-evo-sw/evo_middleware/actions/workflows/agent_codeQL_alert.yml)
- Click on any completed run
- Click on the **"Generate Alert Report"** job
- View the console output

**Format:**
```
================================================================================
CodeQL SECURITY ANALYSIS - CONSOLE REPORT
================================================================================
Generated: 2026-01-10 23:55:00 IST
================================================================================

📊 SUMMARY BY SEVERITY
--------------------------------------------------------------------------------
  🔴 Critical:   1
  🟠 High:       2
  🟡 Medium:     1
  🟢 Low:        1
  ⚠️  Warning:    0
  ℹ️  Note:       0
  ❌ Error:      0
  ────────────────────────────────────────────────────────────────────────────
  Total Alerts: 5
--------------------------------------------------------------------------------

📦 ALERTS BY COMPONENT
================================================================================

┌─ Component: CORE
│  Total Alerts: 3
├──────────────────────────────────────────────────────────────────────────────
│  🟠 HIGH (2 alerts)
│     #1: Uncontrolled format string
│          Location: core/src/logger.c:42
│          Rule: cpp/uncontrolled-format-string
│     ──────────────────────────────────────────────────────────────────────
│     #2: Buffer overflow in call to sprintf
│          Location: core/src/utils.c:156
│          Rule: cpp/overflow-buffer
│  🟡 MEDIUM (1 alert)
│     #3: Missing NULL check after malloc
│          Location: core/src/memory.c:89
│          Rule: cpp/missing-null-check
└──────────────────────────────────────────────────────────────────────────────

┌─ Component: PLAYER
│  Total Alerts: 2
├──────────────────────────────────────────────────────────────────────────────
│  🔴 CRITICAL (1 alert)
│     #4: Use after free vulnerability
│          Location: player/src/decoder.c:234
│          Rule: cpp/use-after-free
│  🟢 LOW (1 alert)
│     #5: Unused variable
│          Location: player/src/renderer.c:67
│          Rule: cpp/unused-local-variable
└──────────────────────────────────────────────────────────────────────────────

================================================================================
Full report saved to: .github/nightly_analysis/codeql_report_2026-01-10.md
================================================================================
```

**Features:**
- Summary count by severity with visual icons
- Alerts grouped by component (HAL, Iris, cmaf, core, engine, evo_tools, helper, metadata, network, player, security, system, xtv)
- First 5 alerts per severity per component with full details
- Clean formatting using box-drawing characters
- Indicator for additional alerts beyond first 5

### 2. Markdown Report (Committed to Repository)

A detailed markdown report is generated and committed to the repository at `.github/nightly_analysis/codeql_report_YYYY-MM-DD.md`.

**Access:**
- Navigate to [`.github/nightly_analysis/`](https://github.com/synamedia-evo-sw/evo_middleware/tree/master/.github/nightly_analysis)
- Open the report file for the desired date: `codeql_report_YYYY-MM-DD.md`

**Contents:**
- Report generation timestamp
- Summary count table by severity
- Detailed alert tables organized by:
  - Severity level (Critical → High → Medium → Low → Warning → Note → Error)
  - Component within each severity
- Each alert includes:
  - Alert number
  - Rule name and ID
  - File location with line number
  - Link to view details in GitHub

### 3. GitHub Step Summary

The workflow also outputs the report to the GitHub Step Summary, visible at the bottom of the workflow run page.

**Access:**
- Go to any [workflow run](https://github.com/synamedia-evo-sw/evo_middleware/actions/workflows/agent_codeQL_alert.yml)
- Scroll to the bottom of the run page
- View the "Summary" section

## Alert Severity Levels

| Icon | Severity | Description |
|------|----------|-------------|
| 🔴 | **Critical** | Severe security vulnerabilities requiring immediate attention |
| 🟠 | **High** | Serious security issues that should be addressed promptly |
| 🟡 | **Medium** | Moderate security concerns or quality issues |
| 🟢 | **Low** | Minor issues or potential improvements |
| ⚠️ | **Warning** | Code patterns that may lead to issues |
| ℹ️ | **Note** | Informational findings |
| ❌ | **Error** | Analysis errors or problems |

## Components Analyzed

The reports organize alerts by the following middleware components:

- **HAL** - Hardware Abstraction Layer
- **Iris** - Iris component
- **cmaf** - CMAF streaming
- **core** - Core middleware functionality
- **engine** - Engine components
- **evo_tools** - Evolution tools and utilities
- **helper** - Helper utilities
- **metadata** - Metadata handling
- **network** - Network layer
- **player** - Media player
- **security** - Security modules
- **system** - System integration
- **xtv** - XTV components
- **other** - Uncategorized files

## Workflow Behavior

### When Analysis Runs
The workflow includes a change detection mechanism:

1. **Scheduled runs:** Always analyze complete source code on the daily release tag
2. **Manual runs:** Always analyze (regardless of changes)
3. **Skipped scenarios:** None - all triggers result in full analysis

### Exit Codes
- **0 (Success):** Analysis completed with no critical/high severity alerts
- **1 (Failure):** Analysis found critical or high severity alerts

### Build Process
The workflow:
1. Checks out the specified release tag or branch
2. Initializes CodeQL with `security-and-quality` queries
3. Builds C/C++ code using L1Tests as a representative sample
4. Performs CodeQL analysis
5. Generates reports in multiple formats
6. Commits markdown report to repository (master branch only)
7. Uploads SARIF results as workflow artifacts

## Report Retention

- **Markdown Reports:** Committed to repository, permanent
- **SARIF Results:** Stored as workflow artifacts, 30 days retention
- **Workflow Logs:** Available per GitHub's workflow log retention policy (90 days default)

## Accessing Historical Reports

### Via Repository
1. Navigate to [`.github/nightly_analysis/`](https://github.com/synamedia-evo-sw/evo_middleware/tree/master/.github/nightly_analysis)
2. Browse reports by date: `codeql_report_YYYY-MM-DD.md`

### Via Workflow Runs
1. Go to [Actions → Agent CodeQL alert](https://github.com/synamedia-evo-sw/evo_middleware/actions/workflows/agent_codeQL_alert.yml)
2. Click on any past run
3. View console output or download artifacts

### Via Git History
```bash
# View report history
git log -- .github/nightly_analysis/codeql_report_*.md

# View specific report from history
git show <commit>:.github/nightly_analysis/codeql_report_YYYY-MM-DD.md
```

## Troubleshooting

### No Alerts Showing in Console
- Ensure the "Generate Alert Report" job completed successfully
- Check that Code Scanning is enabled for the repository
- Verify the GitHub token has `security-events: write` permission

### Report Not Committed
- Reports are only committed on the `master` branch
- Check the "Commit alert report" step in workflow logs
- Verify no git conflicts occurred

### Build Failures
- The workflow builds L1Tests as a sample
- Some build errors are expected for missing dependencies
- CodeQL captures compilation information for security analysis

## Related Documentation

- **Implementation Details:** [CODEQL_CONSOLE_REPORT_IMPLEMENTATION.md](https://github.com/synamedia-evo-sw/evo_middleware/blob/master/CODEQL_CONSOLE_REPORT_IMPLEMENTATION.md)
- **Workflow File:** [`.github/workflows/agent_codeQL_alert.yml`](https://github.com/synamedia-evo-sw/evo_middleware/blob/master/.github/workflows/agent_codeQL_alert.yml)
- **Report Generator:** [`.github/scripts/generate_codeql_report.py`](https://github.com/synamedia-evo-sw/evo_middleware/blob/master/.github/scripts/generate_codeql_report.py)

## Quick Reference

### Trigger Manual Run
```bash
# Via GitHub CLI
gh workflow run agent_codeQL_alert.yml -f release_tag=daily-2026-01-10

# Via GitHub UI
Actions → Agent CodeQL alert → Run workflow → Specify parameters
```

### View Latest Report
```bash
# Console output
gh run list --workflow=agent_codeQL_alert.yml --limit 1
gh run view <run-id> --log

# Markdown report
ls -t .github/nightly_analysis/codeql_report_*.md | head -1
```

---

**Last Updated:** 2026-01-11  
**Maintained by:** DevOps & Security Team
