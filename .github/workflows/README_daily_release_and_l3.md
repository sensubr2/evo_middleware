# Agent Release Tag Workflow

## Overview

The `agent_release_tag_report.yml` workflow (renamed to "Agent Release Tag") automates the daily release tagging and consolidates overnight agent workflow results by:
1. Creating a daily release tag at 11:00 PM IST
2. Waiting for overnight agent workflows to complete naturally on their schedules
3. Collecting summaries from all agent workflows
4. Sending a comprehensive consolidated email report

## Schedule

- **Runs Daily at:** 11:00 PM IST (17:30 UTC) - Tag creation
- **Workflow File:** `.github/workflows/agent_release_tag_report.yml`
- **Workflow Name:** Agent Release Tag

## Features

### 1. Daily Release Tag Creation
- **Format:** `daily-YYYY-MM-DD` (e.g., `daily-2025-11-16`)
- **Behavior:** If tag already exists, it is deleted and recreated
- **Purpose:** Provides a consistent reference point for daily test runs
- **Time:** 11:00 PM IST (17:30 UTC)

### 2. Overnight Agent Workflow Monitoring
The workflow monitors the following agent workflows that run on their own schedules:
- **L3_DailyRun** - 11:30 PM IST (18:00 UTC) - Uses the release tag created 30 min earlier
- **agent_doc_generation** - 3:00 AM IST (21:30 UTC) - Documentation verification
- **agent_codeQL_alert** - 3:30 AM IST (22:00 UTC) - Security analysis
- **agent_pr_analysis** - 4:00 AM IST (22:30 UTC) - PR analysis
- **agent_evpl3_reportcheck** - 4:30 AM IST (23:00 UTC) - L3 failure trend analysis (6 days)

**Note:** These workflows run automatically on their own schedules. This workflow does NOT trigger them - it only waits for and collects their results.

### 3. Automated Wait for Completion
- **Wait Until:** 5:00 AM IST (23:30 UTC) - 30 minutes after last scheduled workflow
- **Max Wait Time:** 8 hours (28800 seconds) for all workflows to complete
- **Check Interval:** 5 minutes (300 seconds)
- **Behavior:** Monitors all overnight workflows until completion or timeout

### 4. Consolidated Report Collection
- **Collects from:** All 5 overnight agent workflows
- **Output:** Single consolidated HTML email report
- **Content:**
  - Workflow execution status table
  - L3 nightly test results
  - L3 continuous/intermittent failure analysis (6-day trend)
  - PR analysis summary
  - CodeQL security alerts
  - Documentation generation status

### 5. Email Notification
- **Recipient:** latramai@synamedia.com
- **Format:** HTML email with formatted tables and styling
- **Timing:** Sent after all workflows complete (approximately 5:00 AM IST or later)

### 6. Development Branch Support
The workflow can also run on development branches:
- `dev/**`
- `dev-*`
- `feature/**`
- `feature-*`

## Manual Dispatch Inputs

The workflow supports manual triggering with the following inputs:

| Input | Description | Type | Default |
|-------|-------------|------|---------|
| `skip_tag_creation` | Skip tag creation (use existing tag) | boolean | false |
| `tag_name` | Tag name to use (if skip_tag_creation is true) | string | - |

### Example: Manual Trigger

1. **Standard Run:**
   - Leave all inputs as default
   - Workflow will create today's tag and wait for overnight workflows

2. **Use Existing Tag:**
   - Set `skip_tag_creation`: true
   - Set `tag_name`: daily-2025-11-15
   - Workflow will use the existing tag

## Jobs

### 1. `create_daily_tag`
- **Runs When:** Tag creation is not skipped
- **Runner:** ubuntu-latest
- **Permissions:** Requires `contents: write` for tag creation
- **Output:** `tag_name` - The created tag name

**Steps:**
- Checkout repository with full history
- Create or recreate daily tag
- Push tag to origin
- Upload tag info artifact

### 2. `use_existing_tag`
- **Runs When:** Tag creation is skipped (manual dispatch)
- **Runner:** ubuntu-latest
- **Output:** `tag_name` - The existing tag name

**Steps:**
- Set tag name from input or default

### 3. `wait_for_workflows`
- **Runs When:** Either tag job succeeds
- **Runner:** ubuntu-latest
- **Permissions:** Requires `actions: read` for workflow status
- **Outputs:**
  - `tag_name` - The tag used
  - `l3_run_id` - L3_DailyRun workflow run ID
  - `pr_analysis_run_id` - PR analysis workflow run ID
  - `codeql_run_id` - CodeQL workflow run ID
  - `doc_gen_run_id` - Doc generation workflow run ID
  - `l3_report_run_id` - L3 report check workflow run ID

**Steps:**
- Wait until 5:00 AM IST (23:30 UTC)
- Discover workflow run IDs for all overnight workflows
- Poll workflow status every 5 minutes
- Wait up to 8 hours for completion
- Report completion status

### 4. `collect_and_report`
- **Runs When:** Always (even if previous jobs fail)
- **Runner:** ubuntu-latest
- **Permissions:** Requires `contents: read` for script access

**Steps:**
- Checkout repository
- Install Python dependencies (requests, pandas, tabulate)
- Collect workflow summaries from GitHub API
- Create consolidated HTML report
- Send email report
- Upload report artifacts
- Display summary in job output

## Required Secrets

The workflow requires the following GitHub Secrets to be configured:

| Secret | Description | Used For |
|--------|-------------|----------|
| `GEN_PAT` | GitHub Personal Access Token | Tag creation and API access |
| `MAIL_SERVER` | SMTP server address | Email sending (default: smtp.gmail.com) |
| `MAIL_PORT` | SMTP server port | Email sending (default: 587) |
| `MAIL_USERNAME` | SMTP username/email | Email authentication |
| `MAIL_PASSWORD` | SMTP password/app password | Email authentication |

### Setting Up Secrets

1. **GEN_PAT:** 
   - Already exists in the repository
   - Must have `repo` and `actions: read` scopes

2. **Email Secrets:**
   - Navigate to: Settings → Secrets and variables → Actions
   - Click "New repository secret"
   - Add each email secret with appropriate values

## Artifacts

The workflow produces the following artifacts:

| Artifact Name | Description | Retention |
|---------------|-------------|-----------|
| `tag-info` | Tag name and creation timestamp | 7 days |
| `daily-agent-summary` | Consolidated HTML report and workflow summaries | 30 days |

## Email Report Contents

The consolidated email report includes:

1. **Header Section:**
   - Release tag
   - Report date

2. **Workflow Execution Status Table:**
   - All 5 overnight workflows
   - Status (completed, in progress, failed)
   - Conclusion (success, failure, cancelled)
   - Duration
   - Links to workflow runs

3. **L3 Test Results:**
   - Nightly integration test results
   - Link to detailed L3_DailyRun workflow

4. **L3 Failure Analysis (6-Day Trend):**
   - Continuous failures (≥80% failure rate)
   - Intermittent failures (<80% failure rate)
   - Trend analysis from agent_evpl3_reportcheck

5. **PR Analysis Summary:**
   - Merged PRs in last 24 hours
   - Categorization and documentation compliance

6. **CodeQL Security Alerts:**
   - Security vulnerability scanning results
   - Alert severity breakdown

7. **Documentation Generation:**
   - Documentation updates status
   - Verification results

## Workflow Execution Flow

```
┌─────────────────────────────────────┐
│  Scheduled Trigger                  │
│  (11:00 PM IST Daily)               │
│  OR Development Branch Push         │
└───────────┬─────────────────────────┘
            │
            ▼
┌─────────────────────────────────────┐
│  Create Daily Tag                   │
│  daily-YYYY-MM-DD                   │
│  (11:00 PM IST / 17:30 UTC)         │
└───────────┬─────────────────────────┘
            │
            ▼
┌─────────────────────────────────────┐
│  L3_DailyRun Starts Automatically   │
│  (11:30 PM IST / 18:00 UTC)         │
│  Uses tag created 30 min earlier    │
└─────────────────────────────────────┘

            [Overnight - workflows run independently]

┌─────────────────────────────────────┐
│  agent_doc_generation               │
│  (3:00 AM IST / 21:30 UTC)          │
└─────────────────────────────────────┘

┌─────────────────────────────────────┐
│  agent_codeQL_alert                 │
│  (3:30 AM IST / 22:00 UTC)          │
└─────────────────────────────────────┘

┌─────────────────────────────────────┐
│  agent_pr_analysis                  │
│  (4:00 AM IST / 22:30 UTC)          │
└─────────────────────────────────────┘

┌─────────────────────────────────────┐
│  agent_evpl3_reportcheck            │
│  (4:30 AM IST / 23:00 UTC)          │
└─────────────────────────────────────┘

            [Agent Release Tag resumes]

            ▼
┌─────────────────────────────────────┐
│  Wait Until 5:00 AM IST             │
│  (23:30 UTC)                        │
└───────────┬─────────────────────────┘
            │
            ▼
┌─────────────────────────────────────┐
│  Discover Workflow Run IDs          │
│  (All 5 overnight workflows)        │
└───────────┬─────────────────────────┘
            │
            ▼
┌─────────────────────────────────────┐
│  Wait for All Workflows to Complete │
│  (Poll every 5 min, max 8 hours)    │
└───────────┬─────────────────────────┘
            │
            ▼
┌─────────────────────────────────────┐
│  Collect Workflow Summaries         │
│  (Via GitHub API)                   │
└───────────┬─────────────────────────┘
            │
            ▼
┌─────────────────────────────────────┐
│  Generate Consolidated HTML Report  │
└───────────┬─────────────────────────┘
            │
            ▼
┌─────────────────────────────────────┐
│  Send Email Report                  │
│  (to latramai@synamedia.com)        │
└─────────────────────────────────────┘
```

## Key Differences from Previous Design

### What Changed:
1. **Workflow Name:** "Daily Release and L3 Automation" → "Agent Release Tag"
2. **L3 Triggering:** Removed manual triggering of L3_DailyRun 3 times
3. **L3_DailyRun Schedule:** Changed from 11:00 PM IST to 11:30 PM IST (runs 30 min after tag creation)
4. **L3_DailyRun Input:** Added `release_tag` parameter, uses tag automatically
5. **Workflow Monitoring:** Added monitoring of 5 overnight agent workflows
6. **Report:** Changed from L3-only to consolidated report of all agents
7. **Branch Support:** Added dev/* and feature/* branch triggers

### What Stayed the Same:
1. **Tag Creation Time:** Still 11:00 PM IST (17:30 UTC)
2. **Tag Format:** Still `daily-YYYY-MM-DD`
3. **Email Recipient:** Still latramai@synamedia.com
4. **Manual Dispatch:** Still supported with skip_tag_creation option

## Troubleshooting

### Issue: Workflow fails to create tag
**Cause:** Missing or insufficient permissions on `GEN_PAT`
**Solution:** Ensure `GEN_PAT` has `repo` scope

### Issue: Cannot find workflow runs
**Cause:** Workflows haven't started yet or different date
**Solution:** 
- Wait until after scheduled times
- Check workflow schedules in their respective files
- Verify date filtering in API calls

### Issue: Email not sent
**Cause:** Missing or incorrect email secrets
**Solution:** 
- Verify all email secrets are set: `MAIL_SERVER`, `MAIL_PORT`, `MAIL_USERNAME`, `MAIL_PASSWORD`
- For Gmail, use an App Password instead of regular password

### Issue: Wait timeout reached
**Cause:** Workflows taking longer than 8 hours
**Solution:** 
- Review workflow run logs for performance issues
- Consider increasing `MAX_WAIT` in the workflow if necessary

### Issue: Missing workflow summaries
**Cause:** Workflow didn't run or API access issues
**Solution:**
- Verify workflows are scheduled and enabled
- Check GitHub API rate limits
- Ensure `GEN_PAT` is valid and has `actions: read` permission

## Monitoring

### Workflow Run Status
- Navigate to: Actions → Agent Release Tag
- View recent workflow runs
- Check job summaries for detailed output

### Email Delivery
- Check inbox for latramai@synamedia.com
- If not received, review workflow logs for email sending step
- Verify SMTP credentials and server settings

### Artifacts
- Download artifacts from workflow run page
- Review consolidated HTML report locally
- Check tag-info for reference

## Maintenance

### Updating Email Recipients
Edit line in workflow:
```yaml
to: latramai@synamedia.com
```

### Adjusting Wait Times
Edit values in `wait_for_workflows` job:
```bash
TARGET_HOUR=23       # 23:30 UTC = 5:00 AM IST
TARGET_MINUTE=30
MAX_WAIT=28800       # 8 hours max wait
CHECK_INTERVAL=300   # 5 minutes check interval
```

## Related Workflows

- **L3_DailyRun.yml:** L3 integration testing (runs at 11:30 PM IST with release tag)
- **agent_pr_analysis.yml:** PR analysis (runs at 4:00 AM IST)
- **agent_codeQL_alert.yml:** Security analysis (runs at 3:30 AM IST)
- **agent_doc_generation.yml:** Documentation verification (runs at 3:00 AM IST)
- **agent_evpl3_reportcheck.yml:** L3 failure trend analysis (runs at 4:30 AM IST)

## Best Practices

1. **Monitor First Few Runs:** Watch the first few scheduled runs to ensure everything works correctly
2. **Review Email Reports:** Check that email formatting is correct and content is complete
3. **Check Artifacts:** Verify artifacts are being uploaded and retained
4. **Update Secrets Regularly:** Rotate SMTP passwords and GitHub tokens periodically
5. **Test Manual Dispatch:** Use manual dispatch to test changes before relying on scheduled runs
6. **Verify Overnight Workflows:** Ensure all 5 agent workflows are enabled and running on schedule

## Support

For issues or questions:
- Review workflow logs in GitHub Actions
- Check this documentation
- Contact DevOps team for secret management
- Review agent workflow documentation for related issues
