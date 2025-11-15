# Nightly CodeQL Security Analysis

## Overview

The Nightly CodeQL Security Analysis workflow performs automated security scanning of the codebase every night. It intelligently runs CodeQL analysis only when source code changes are detected, excluding test files, documentation, and configuration files.

## What It Does

### 1. **Smart Change Detection**
The workflow checks commits from the last 24 hours and determines if CodeQL analysis is needed:
- ✅ **Runs CodeQL** if source code files (`.c`, `.cpp`, `.h`, `.hpp`) changed
- ⏭️  **Skips CodeQL** if only the following changed:
  - L1/L2/L3 test files (`evo_tools/L1Tests/`, `evo_tools/L2Tests/`, `evo_tools/droid/`)
  - Test directories (`/test/`, `/tests/`)
  - Documentation files (`/docs/`, `.md`, `.rst`, `.txt`)
  - YAML configuration files (`.yml`, `.yaml`)

### 2. **CodeQL Security Analysis**
When source code changes are detected:
- Initializes CodeQL for C/C++ language
- Runs security and quality queries using the same configuration as codeql_checker tool in agent mode
  - `security-and-quality`: Combined security and code quality analysis
- Uses autobuild to compile the codebase
- Uploads results to GitHub Security tab

### 3. **Alert Report Generation**
Generates a comprehensive report with:
- Total alert count
- Alerts organized by severity (Critical → Low)
- Complete details for each alert:
  - Alert number and rule ID
  - Description and message
  - File location and line number
  - Direct link to view the alert
  - Creation timestamp

## Schedule

- **Automatic Run**: Daily at 2:00 AM UTC (7:30 AM IST)
- **Manual Trigger**: Can be triggered manually from GitHub Actions UI

## Workflow Jobs

### Job 1: Check Changes
**Purpose**: Determine if CodeQL analysis is needed

**Logic**:
1. Fetch commits from last 24 hours
2. Get list of changed files
3. Filter for source code files only
4. Exclude test files, docs, and YAML files
5. Set `should_run` output based on findings

### Job 2: CodeQL Analysis
**Purpose**: Run security analysis on C/C++ code

**Configuration**:
- **Language**: C/C++
- **Queries**: `security-and-quality` (same as codeql_checker in agent mode)
- **Build**: Autobuild (automatic compilation)
- **Upload**: SARIF results to GitHub Security

**Runs only if**: Job 1 detected source code changes

### Job 3: Generate Report
**Purpose**: Create detailed alert report

**Features**:
- Fetches all open CodeQL alerts via GitHub API
- Organizes alerts by severity levels:
  - 🔴 Critical
  - 🟠 High
  - 🟡 Medium
  - 🟢 Low
  - ⚠️  Warning
  - ℹ️  Note
  - ❌ Error
- Saves report to `.github/nightly_analysis/codeql_report_YYYY-MM-DD.md`
- Commits report back to repository
- Uploads as workflow artifact

## Report Format

### Location
`.github/nightly_analysis/codeql_report_YYYY-MM-DD.md`

### Structure
```markdown
# CodeQL Security Analysis Report

Generated: YYYY-MM-DD HH:MM:SS IST

## Summary
- Total Alerts: X
- 🔴 Critical: X
- 🟠 High: X
- 🟡 Medium: X
- 🟢 Low: X

## 🔴 CRITICAL Severity Alerts (X)

### 1. Buffer Overflow Vulnerability
- Alert Number: #123
- Rule ID: `cpp/buffer-overflow`
- Description: Potential buffer overflow detected
- State: open
- Created: 2025-11-14T10:30:00Z
- Location: `network/http/client.cpp:245`
- Message: Array access may exceed bounds
- View Alert: [https://github.com/...](https://github.com/...)
```

## Exit Codes

- **0**: No critical/high severity alerts found
- **1**: Critical or high severity alerts detected (workflow marked as failed)

## Source Code Detection

The workflow considers the following as source code:
- Files matching: `*.c`, `*.cpp`, `*.h`, `*.hpp`

The workflow excludes:
- `evo_tools/L1Tests/` - L1 unit tests
- `evo_tools/L2Tests/` - L2 integration tests
- `evo_tools/droid/` - L3 system tests
- Any `/test/` or `/tests/` directories
- Any `/docs/` directories
- Documentation files: `.md`, `.rst`, `.txt`
- Configuration files: `.yml`, `.yaml`

## How to Use

### View Results

1. **GitHub Security Tab**:
   - Go to repository → Security → Code scanning alerts
   - Filter by "CodeQL" tool
   - View detailed alerts with code context

2. **Workflow Artifacts**:
   - Actions tab → Nightly CodeQL Security Analysis workflow
   - Download "codeql-alert-report" artifact
   - View markdown report

3. **Repository Reports**:
   - Navigate to `.github/nightly_analysis/`
   - Open latest `codeql_report_YYYY-MM-DD.md`

### Manual Execution

To run the workflow manually:

1. Go to Actions tab in GitHub
2. Select "Nightly CodeQL Security Analysis" workflow
3. Click "Run workflow"
4. Select branch and click "Run workflow"

### Local Testing

Test the change detection logic:
```bash
# Check commits from last 24 hours
SINCE_DATE=$(date -u -d '24 hours ago' '+%Y-%m-%d %H:%M:%S')
git log --since="$SINCE_DATE" --name-only --pretty=format: | sort -u

# Filter for source code only
git log --since="$SINCE_DATE" --name-only --pretty=format: | sort -u | \
  grep -E '\.(c|cpp|h|hpp)$' | \
  grep -v -E '(evo_tools/L1Tests|evo_tools/L2Tests|evo_tools/droid|/test/|/tests/|/docs/|\.yml$|\.yaml$|\.md$|\.rst$|\.txt$)'
```

## Benefits

### Security
✅ **Automated vulnerability detection** - Daily security scans
✅ **Comprehensive analysis** - Extended security queries
✅ **Prioritized alerts** - Organized by severity
✅ **Early detection** - Catches issues before they reach production

### Efficiency
✅ **Smart filtering** - Runs only when needed
✅ **Focused scanning** - Only analyzes source code changes
✅ **Automated reporting** - No manual intervention required
✅ **Historical tracking** - Daily reports committed to repo

### Developer Experience
✅ **Clear severity levels** - Easy to prioritize fixes
✅ **Detailed information** - Complete context for each alert
✅ **Direct links** - Quick navigation to alerts
✅ **Summary view** - High-level overview in workflow summary

## Workflow File

Located at: `.github/workflows/copilot_night_codeQL.yml`

## Requirements

- GitHub Actions runner (ubuntu-latest)
- Python 3.11+
- Dependencies: `requests`, `pytz`
- GitHub token with permissions:
  - `contents: read` - Read repository
  - `security-events: write` - Upload CodeQL results
  - `actions: read` - Read workflow information

## Permissions

```yaml
permissions:
  contents: read          # Read repository code
  security-events: write  # Upload CodeQL SARIF results
  actions: read          # Read workflow runs
```

## Troubleshooting

### No Analysis Run
**Symptom**: Workflow completes without running CodeQL
**Cause**: No source code changes in last 24 hours
**Solution**: Check git log for recent commits with source code changes

### Build Failures
**Symptom**: Autobuild step fails
**Cause**: Missing dependencies or compilation errors
**Solution**: Review build logs and ensure codebase compiles successfully

### No Alerts Shown
**Symptom**: Report shows 0 alerts but security tab has alerts
**Cause**: Alerts may be closed or filtered differently
**Solution**: Check GitHub Security tab and adjust API query parameters

### Report Not Generated
**Symptom**: No report file created
**Cause**: API rate limiting or permission issues
**Solution**: Check GitHub token permissions and API rate limits

## Integration with Existing Workflows

This workflow complements:
- **DocAgent** (`agent_overnight_doc_generation.yml`) - Documentation verification
- **Cppcheck** (`Cppcheck.yml`) - Static code analysis
- **L1/L2/L3 Tests** - Functional testing workflows

## Best Practices

1. **Review alerts promptly**: Check reports daily
2. **Prioritize by severity**: Fix critical/high alerts first
3. **Track trends**: Monitor alert counts over time
4. **Validate fixes**: Re-run analysis after fixes
5. **Update queries**: Keep CodeQL queries up-to-date

## Future Enhancements

Possible improvements:
- Slack/Teams notifications for critical alerts
- Trend analysis (alert count over time)
- Integration with issue tracking
- Custom CodeQL queries for project-specific patterns
- Differential analysis (only new alerts)
- Alert suppression mechanism

## CodeQL Query Suites

### security-and-quality
This is the standard query suite used by codeql_checker in agent mode and now in the nightly workflow for consistency.

Includes:
- Buffer overflows and memory corruption
- SQL injection
- Command injection
- Path traversal vulnerabilities
- Use after free and double free
- Memory leaks
- Code quality issues
- Maintainability problems
- Best practice violations
- Performance issues

This comprehensive suite provides both security vulnerability detection and code quality analysis, ensuring consistent analysis between agent mode and nightly runs.

## Support

For issues or questions:
1. Check workflow logs in Actions tab
2. Review CodeQL documentation: https://codeql.github.com/docs/
3. Check GitHub Security documentation
4. Contact the security team

## Version History

- **v1.0** (2025-11-14): Initial release
  - Smart change detection
  - C/C++ CodeQL analysis
  - Severity-based alert reporting
  - Daily execution at 2:00 AM UTC
