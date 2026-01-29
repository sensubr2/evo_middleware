# Troubleshooting Guide: agent_release_tag_report.yml

## Overview

This guide helps diagnose and resolve common issues with the Agent evo_mw release workflow.

## Quick Diagnostics

### Workflow Status Check
```bash
# Check recent workflow runs
gh workflow view "Agent evo_mw release" --repo <org>/<repo>

# View specific run logs
gh run view <run-id> --repo <org>/<repo>
```

### Key Files and Locations
- Workflow: `.github/workflows/agent_release_tag_report.yml`
- Scripts: `.github/scripts/`
- Artifacts: Available in GitHub Actions UI
- Reports: Email and workflow summary

---

## Common Issues

### 1. Email Not Sending

**Symptoms:**
- Workflow completes but no email received
- Email status shows "not sent" in summary
- Step output: "⚠️ Email notification failed or not configured"

**Causes:**
1. SMTP credentials not configured
2. SMTP server blocking connection
3. Network connectivity issues
4. Invalid recipient email addresses

**Solutions:**

**Check Secrets Configuration:**
```bash
# Required secrets:
SMTP_USER=<office365-email>
SMTP_USER_TOKEN=<office365-password-or-app-token>

# Optional secrets (use defaults or override):
MAIL_SERVER=smtp.office365.com  # default (Office 365 SMTP)
MAIL_PORT=587                    # default (Office 365 with STARTTLS)
MAIL_FROM=<from-email>           # defaults to SMTP_USER
MAIL_RECIPIENTS=<emails>         # defaults to evoplatformteam@synamedia.com
```

**Verify SMTP Server Settings:**
- Office 365 (default): `smtp.office365.com:587` (requires SMTP_USER/SMTP_USER_TOKEN authentication)
- Gmail: `smtp.gmail.com:587` (requires authentication and App Password if 2FA enabled)
- Internal relay: `mail.synamedia.com:25` (may work without authentication, contact IT)
- Custom: Verify with your IT department

**Test Office 365 SMTP Credentials:**
```python
import smtplib
server = smtplib.SMTP('smtp.office365.com', 587)
server.starttls()
server.login('your-email@domain.com', 'your-password-or-token')
server.quit()
print("✅ Office 365 SMTP credentials valid")
```

**Test Other SMTP Servers:**
```python
import smtplib
# For authenticated servers
server = smtplib.SMTP('smtp.gmail.com', 587)
server.starttls()
server.login('username', 'password')
server.quit()
print("✅ SMTP credentials valid")
```

**Workarounds:**
- Report is always available in workflow artifacts
- Download HTML report manually
- Share artifact link with stakeholders

---

### 2. L3 Tests Failing

**Symptoms:**
- All L3 test jobs show failure
- Test summary shows no results
- NFS mount errors in logs

**Causes:**
1. Jenkins connection issues
2. Test infrastructure unavailable
3. NFS storage not accessible
4. Runner permissions issues
5. Actual code failures

**Solutions:**

**Check Jenkins Status:**
```bash
# Verify Jenkins is accessible
curl -I https://jenkins.example.com

# Check Jenkins queue
# (requires Jenkins credentials)
```

**Verify NFS Mount:**
```bash
# On runner, check if NFS is mounted
ls -la /auto/spvss-evo-astro/IB_CI/RUNNER_JOBS

# Check permissions
stat /auto/spvss-evo-astro/IB_CI/RUNNER_JOBS
```

**Check Runner Availability:**
- Verify self-hosted runners are online
- Check runner group: CICD
- Ensure runners have required labels

**Review L3 Logs:**
1. Navigate to failed L3 job
2. Check "Trigger Jenkins job" step
3. Review "Monitor Jenkins job" step
4. Look for specific error messages

**Common L3 Issues:**
- **Timeout:** Jenkins job running too long → increase timeout
- **Permission Denied:** Runner can't access NFS → check permissions
- **Jenkins Offline:** Infrastructure issue → contact DevOps
- **Test Failures:** Actual code issues → review test logs

---

### 3. CodeQL Analysis Skipped

**Symptoms:**
- CodeQL analysis job skipped
- Report shows "Analysis Skipped - No Source Code Changes"

**Expected Behavior:**
This is normal! CodeQL only runs when source code changes are detected.

**Verify Behavior:**
```bash
# Check what files changed in last 24 hours
git log --since="24 hours ago" --name-only --pretty=format:

# Check if any .c, .cpp, .h, .hpp files changed
git log --since="24 hours ago" --name-only --pretty=format: | grep -E '\.(c|cpp|h|hpp)$'
```

**Force CodeQL Run:**
Use workflow_dispatch with manual trigger to test CodeQL regardless of changes.

**CodeQL Not Running When Expected:**
1. Check `check_codeql_changes` job output
2. Verify file filter logic in step "Check for source code changes"
3. Ensure source files match expected patterns

---

### 4. Workflow Timing Out

**Symptoms:**
- Workflow cancelled after 6 hours (GitHub default)
- Individual jobs showing "cancelled"
- Incomplete reports

**Causes:**
1. Long-running L3 tests
2. Jenkins jobs stuck
3. Resource contention on runners
4. Network issues

**Solutions:**

**Add/Adjust Timeouts:**
```yaml
jobs:
  long_running_job:
    timeout-minutes: 120  # 2 hours
```

**Check for Stuck Jobs:**
```bash
# View currently running jobs
gh run list --workflow="Agent evo_mw release" --status in_progress

# Cancel stuck run
gh run cancel <run-id>
```

**Optimize Performance:**
- Review cache effectiveness
- Parallelize independent jobs
- Reduce artifact sizes
- Use faster runners if available

---

### 5. Artifacts Not Available

**Symptoms:**
- "No artifacts found" message
- Download artifact step fails
- Empty artifact files

**Causes:**
1. Previous jobs failed before uploading
2. Artifact retention expired
3. Incorrect artifact paths
4. Permissions issues

**Solutions:**

**Verify Job Completion:**
```bash
# Check if all dependent jobs completed
gh run view <run-id> --log-failed
```

**Check Artifact Retention:**
- Temporary artifacts: 1 day
- L3 reports: 7 days
- Consolidated reports: 30 days

**Verify Upload Paths:**
```yaml
- uses: actions/upload-artifact@v4
  with:
    name: my-artifact
    path: path/to/files/  # Make sure path exists
    if-no-files-found: warn  # Or 'error' to fail job
```

**Manual Recovery:**
1. Re-run failed jobs
2. Check workflow summary for inline reports
3. Access reports from NFS if available

---

### 6. Python Dependency Errors

**Symptoms:**
- `ModuleNotFoundError: No module named 'requests'`
- Import errors in Python scripts
- pip install failures

**Causes:**
1. requirements.txt not found
2. Cache corruption
3. Network issues during pip install
4. Version conflicts

**Solutions:**

**Clear Cache:**
```yaml
# In workflow file, temporarily disable cache
# - uses: actions/cache@v4  # Comment out

# Or clear cache via GitHub UI:
# Settings → Actions → Caches → Delete
```

**Verify requirements.txt:**
```bash
cat .github/scripts/requirements.txt

# Expected content:
# requests==2.31.0
# pytz==2024.1
# pandas==2.2.0
# matplotlib==3.8.2
# tabulate==0.9.0
# plotext==5.2.8
```

**Test Locally:**
```bash
python3 -m venv venv
source venv/bin/activate
pip install -r .github/scripts/requirements.txt
python3 .github/scripts/agent_pr_analysis.py --help
```

**Temporary Fix:**
Use inline installation:
```yaml
- name: Install dependencies
  run: |
    python3 -m pip install --upgrade pip
    python3 -m pip install requests==2.31.0 pytz==2024.1 pandas==2.2.0
```

---

### 7. Dev Branch Testing Issues

**Symptoms:**
- Workflow not triggering on dev branch push
- Unexpected behavior in test mode
- Email sent from test run

**Expected Behavior:**
- Dev branches trigger workflow for validation
- Email is skipped for dev branch runs
- Reports available in artifacts only

**Verify Trigger:**
```yaml
on:
  push:
    branches:
      - 'dev/**'
      - 'dev-*'
      - 'feature/**'
      - 'feature-*'
      - 'copilot/**'
      - 'copilot-*'
```

**Check Branch Name:**
```bash
# Must match one of the patterns above
git branch --show-current

# Examples:
# ✅ dev/my-feature
# ✅ dev-my-feature
# ✅ feature/my-work
# ❌ develop (doesn't match)
```

**Email Sent from Dev Branch:**
Check workflow output for:
```
📧 Email notification skipped - dev branch validation mode
```

If email was sent, verify the `is_dev_branch` detection logic.

---

### 8. Concurrent Workflow Runs

**Symptoms:**
- Multiple workflows running simultaneously
- Conflicting reports
- Resource contention

**Cause:**
Concurrency control not working or multiple triggers

**Verify Concurrency:**
```yaml
concurrency:
  group: agent-release-report-${{ github.ref }}
  cancel-in-progress: false
```

**Check Running Workflows:**
```bash
# List active runs
gh run list --workflow="Agent evo_mw release" --status in_progress

# Cancel if needed
gh run cancel <run-id>
```

**Prevention:**
- Only one scheduled run per day
- Avoid manual triggers during scheduled runs
- Use workflow_dispatch only for testing

---

### 9. Missing Secrets

**Symptoms:**
- "Secret not found" errors
- Authentication failures
- 401/403 HTTP errors

**Required Secrets:**
- `GEN_PAT` - GitHub Personal Access Token (required)
- `MAIL_USERNAME` - SMTP username (optional)
- `MAIL_PASSWORD` - SMTP password (optional)
- `JENKINS_USER` - Jenkins username (required for L3)
- `JENKINS_API_TOKEN` - Jenkins token (required for L3)

**Verify Secrets:**
```bash
# Check if secret is configured (GitHub UI)
# Settings → Secrets and variables → Actions

# Secrets should show:
# ✅ GEN_PAT (Updated X days ago)
# ✅ MAIL_USERNAME (Updated X days ago)
# etc.
```

**Test Secret Access:**
```yaml
- name: Verify Secrets
  run: |
    if [ -z "${{ secrets.GEN_PAT }}" ]; then
      echo "❌ GEN_PAT not configured"
      exit 1
    fi
    echo "✅ GEN_PAT present"
```

**Common Issues:**
- Secret expired (especially PATs)
- Wrong secret name (case-sensitive)
- Missing required permissions

---

## Advanced Debugging

### Enable Debug Logging

**Method 1: Secret Variables**
Set repository secrets:
```
ACTIONS_STEP_DEBUG=true
ACTIONS_RUNNER_DEBUG=true
```

**Method 2: Re-run with Debug**
1. Go to failed workflow run
2. Click "Re-run jobs"
3. Select "Enable debug logging"

**Method 3: Workflow Input**
```yaml
on:
  workflow_dispatch:
    inputs:
      debug_enabled:
        description: 'Enable debug logging'
        type: boolean
        default: false
```

### Viewing Detailed Logs

```bash
# Download all logs for a run
gh run download <run-id> --repo <org>/<repo>

# View specific job logs
gh run view <run-id> --job=<job-id> --log

# Search logs for errors
gh run view <run-id> --log | grep -i error
```

### Testing Workflow Locally

Use `act` to test workflows locally:
```bash
# Install act
brew install act  # macOS
# or
curl https://raw.githubusercontent.com/nektos/act/master/install.sh | sudo bash

# Run workflow
act -W .github/workflows/agent_release_tag_report.yml

# Run specific job
act -W .github/workflows/agent_release_tag_report.yml -j pr_analysis

# With secrets
act --secret-file .secrets -W .github/workflows/agent_release_tag_report.yml
```

### Monitoring Performance

**Job Duration Tracking:**
```bash
# Get run details with timing
gh run view <run-id> --json jobs --jq '.jobs[] | {name: .name, duration: .completed_at - .started_at}'
```

**Identify Bottlenecks:**
1. Check job dependencies
2. Look for sequential jobs that could be parallel
3. Review longest-running steps
4. Monitor cache hit rates

---

## Preventive Measures

### Regular Maintenance

**Weekly:**
- [ ] Review workflow run history
- [ ] Check for failed runs
- [ ] Verify email delivery
- [ ] Monitor artifact storage

**Monthly:**
- [ ] Review and update dependencies
- [ ] Check runner health
- [ ] Verify secret expiration dates
- [ ] Update action versions

**Quarterly:**
- [ ] Performance audit
- [ ] Security review
- [ ] Documentation updates
- [ ] Stakeholder feedback

### Monitoring Best Practices

1. **Set up Alerts:**
   - Workflow failures
   - Email delivery failures
   - L3 test failures

2. **Track Metrics:**
   - Success rate
   - Average duration
   - Artifact sizes
   - Resource usage

3. **Regular Reviews:**
   - Weekly failure analysis
   - Monthly performance review
   - Quarterly process improvement

---

## Getting Help

### Internal Resources

1. **Workflow Documentation:**
   - `.github/workflows/RELEASE_TAG_AGENT_FLOW.md`
   - `.github/workflows/AGENT_RELEASE_TAG_IMPROVEMENTS.md`

2. **DevOps Team:**
   - Email: devops@example.com
   - Slack: #devops-support
   - On-call: Check wiki

3. **Repository Issues:**
   - Create issue with label: `workflow-support`
   - Include: workflow run ID, error logs, expected vs actual behavior

### External Resources

1. **GitHub Actions Documentation:**
   - https://docs.github.com/en/actions

2. **GitHub Community:**
   - https://github.community/

3. **Stack Overflow:**
   - Tag: `github-actions`

---

## Escalation Path

**Level 1: Self-Service** (< 30 min)
- Review this guide
- Check workflow logs
- Verify configuration

**Level 2: Team Support** (< 2 hours)
- Contact DevOps team
- Provide workflow run ID
- Share error logs

**Level 3: Critical Issues** (Immediate)
- Production workflow blocked
- Data loss risk
- Security concern
→ Use emergency escalation process

---

## Appendix

### Useful Commands

```bash
# List all workflow runs
gh run list --workflow="Agent evo_mw release" --limit 10

# View run status
gh run view <run-id>

# Download artifacts
gh run download <run-id> --name daily-agent-summary

# Re-run failed jobs
gh run rerun <run-id> --failed

# Cancel run
gh run cancel <run-id>

# Watch run in real-time
gh run watch <run-id>
```

### Log Analysis Patterns

**Common Error Patterns:**
```bash
# Authentication failures
grep -i "401\|403\|unauthorized" logs.txt

# Timeout errors
grep -i "timeout\|timed out" logs.txt

# Network errors
grep -i "connection refused\|network\|dns" logs.txt

# Python errors
grep -i "traceback\|error:\|exception:" logs.txt
```

### Health Check Script

```bash
#!/bin/bash
# check_workflow_health.sh

echo "Checking Agent evo_mw release workflow health..."

# Check recent runs
FAILED_RUNS=$(gh run list --workflow="Agent evo_mw release" \
  --limit 10 --json conclusion \
  --jq '[.[] | select(.conclusion=="failure")] | length')

echo "Failed runs (last 10): $FAILED_RUNS"

if [ "$FAILED_RUNS" -gt 3 ]; then
  echo "⚠️ High failure rate detected!"
  exit 1
fi

echo "✅ Workflow health OK"
```

---

Last Updated: 2024-12-31
Version: 1.0
