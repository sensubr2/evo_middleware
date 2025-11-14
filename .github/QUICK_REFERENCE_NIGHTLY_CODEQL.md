# Nightly CodeQL - Quick Reference

## Quick Start

### View Latest Report
```bash
# In repository
cat .github/nightly_analysis/codeql_report_$(date +%Y-%m-%d).md
```

### Manual Trigger
1. Go to: **Actions** → **Nightly CodeQL Security Analysis**
2. Click: **Run workflow**
3. Select branch and run

## What Gets Scanned?

### ✅ Included (Will Trigger CodeQL)
- `*.c` - C source files
- `*.cpp` - C++ source files  
- `*.h` - C header files
- `*.hpp` - C++ header files

### ❌ Excluded (Will NOT Trigger CodeQL)
- `evo_tools/L1Tests/` - L1 unit tests
- `evo_tools/L2Tests/` - L2 integration tests
- `evo_tools/droid/` - L3 system tests
- `*/test/` or `*/tests/` - Any test directory
- `*/docs/` - Documentation directories
- `*.yml`, `*.yaml` - YAML configuration files
- `*.md`, `*.rst`, `*.txt` - Documentation files

## Workflow Jobs

```
check_changes → codeql_analysis → generate_report
```

1. **check_changes**: Checks last 24 hours for source code changes
2. **codeql_analysis**: Runs only if source code changed
3. **generate_report**: Creates severity-sorted alert report

## Alert Severity Levels

```
🔴 Critical  - Immediate action required
🟠 High      - Priority fix needed
🟡 Medium    - Should be addressed
🟢 Low       - Nice to have fixed
⚠️  Warning  - Potential issues
ℹ️  Note     - Informational
❌ Error     - Build/analysis errors
```

## Exit Codes

- **0**: No critical/high alerts found ✅
- **1**: Critical or high alerts detected ❌

## Common Commands

### Test Change Detection Locally
```bash
# Check what changed in last 24 hours
git log --since="24 hours ago" --name-only --pretty=format: | sort -u

# Check what would trigger CodeQL
git log --since="24 hours ago" --name-only --pretty=format: | sort -u | \
  grep -E '\.(c|cpp|h|hpp)$' | \
  grep -v -E '(evo_tools/L1Tests|evo_tools/L2Tests|evo_tools/droid|/test/|/tests/|/docs/|\.yml$|\.yaml$|\.md$|\.rst$|\.txt$)'
```

### View CodeQL Alerts (API)
```bash
# Get all open alerts
curl -H "Authorization: token $GITHUB_TOKEN" \
  https://api.github.com/repos/synamedia-evo-sw/evo_middleware/code-scanning/alerts?state=open&tool_name=CodeQL
```

## Report Location

### In Repository
```
.github/nightly_analysis/codeql_report_YYYY-MM-DD.md
```

### In GitHub
- **Security Tab**: Code scanning alerts
- **Actions Tab**: Workflow artifacts → `codeql-alert-report`

## Schedule

- **Cron**: `0 2 * * *` (2:00 AM UTC / 7:30 AM IST)
- **Frequency**: Daily
- **On**: All branches (typically main)

## Troubleshooting

### No Analysis Run?
- Check if commits in last 24 hours
- Verify commits contain source code changes (not just tests/docs)

### Workflow Failed?
- Check for critical/high severity alerts (expected behavior)
- Review job logs in Actions tab

### Report Missing?
- Check `.github/nightly_analysis/` directory
- Verify workflow completed successfully
- Check Actions artifacts

## Files

- **Workflow**: `.github/workflows/copilot_night_codeQL.yml`
- **Documentation**: `.github/README_NIGHTLY_CODEQL.md`
- **Quick Ref**: `.github/QUICK_REFERENCE_NIGHTLY_CODEQL.md` (this file)
- **Reports**: `.github/nightly_analysis/codeql_report_*.md`

## Integration

Works alongside:
- **DocAgent** - Documentation verification
- **Cppcheck** - Static analysis
- **L1/L2/L3** - Functional tests

## Best Practices

1. ✅ Review reports daily
2. ✅ Fix critical/high alerts first
3. ✅ Track alert trends over time
4. ✅ Validate fixes by re-running
5. ✅ Keep CodeQL queries updated

## Resources

- [CodeQL Documentation](https://codeql.github.com/docs/)
- [GitHub Code Scanning](https://docs.github.com/en/code-security/code-scanning)
- [Security Best Practices](https://docs.github.com/en/code-security)

## Support

Questions? Check:
1. Full documentation: `.github/README_NIGHTLY_CODEQL.md`
2. Workflow logs in Actions tab
3. Contact security team
