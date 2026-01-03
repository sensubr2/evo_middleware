# Agent evo_mw release Workflows

## Overview

The daily release tagging and reporting system is split into two independent workflows:

1. **Agent Create Release Tag** - Creates the daily release tag at 11:00 PM IST
2. **Agent evo_mw release** - Generates consolidated report at 6:00 AM IST

This separation allows the tag creation to happen early (for overnight test runs) while the report generation happens after all overnight agents complete, eliminating long wait times.

## Workflows

### 1. Agent Create Release Tag

**Purpose:** Create daily release tag for nightly test runs

- **Schedule:** 11:00 PM IST (17:30 UTC) daily
- **Workflow File:** `.github/workflows/agent_create_release_tag.yml`
- **Duration:** ~1 minute
- **Outputs:** Creates `daily-YYYY-MM-DD` tag

**Features:**
- Creates daily release tag at consistent time
- Used by L3_DailyRun (starts 30 minutes later)
- Automatic tag recreation if exists
- Supports manual dispatch
- Supports dev/feature branch triggers

### 2. Agent evo_mw release

**Purpose:** Collect overnight agent results and send consolidated report

- **Schedule:** 6:00 AM IST (00:30 UTC) daily
- **Workflow File:** `.github/workflows/agent_release_tag_report.yml`
- **Duration:** ~5-10 minutes
- **Outputs:** Consolidated HTML report via email

**Features:**
- Collects results from all overnight agents
- Generates flow diagram of agent execution
- Creates executive summary
- Sends comprehensive email report
- No waiting - all agents complete by 6 AM

## Schedule

### Daily Execution Timeline

```
┌─────────────────────────────────────┐
│  11:00 PM IST (17:30 UTC)           │
│  🏷️  Agent Create Release Tag       │
│     Creates: daily-YYYY-MM-DD       │
└───────────┬─────────────────────────┘
            │
            ▼
┌─────────────────────────────────────┐
│  11:30 PM IST (18:00 UTC)           │
│  🧪 L3_DailyRun                     │
│     Uses: daily-YYYY-MM-DD tag      │
└─────────────────────────────────────┘

        [Overnight Processing]

┌─────────────────────────────────────┐
│  3:00 AM IST (21:30 UTC)            │
│  📚 agent_doc_generation            │
└─────────────────────────────────────┘

┌─────────────────────────────────────┐
│  3:30 AM IST (22:00 UTC)            │
│  🔒 agent_codeQL_alert              │
└─────────────────────────────────────┘

┌─────────────────────────────────────┐
│  4:00 AM IST (22:30 UTC)            │
│  📝 agent_pr_analysis               │
└─────────────────────────────────────┘

┌─────────────────────────────────────┐
│  4:30 AM IST (23:00 UTC)            │
│  📈 agent_evpl3_reportcheck         │
└─────────────────────────────────────┘

        [All Agents Complete]

┌─────────────────────────────────────┐
│  6:00 AM IST (00:30 UTC)            │
│  📊 Agent evo_mw release               │
│     Collects results & sends report │
└─────────────────────────────────────┘
```

## Monitored Agent Workflows

The consolidated report includes results from:

| Workflow | Schedule (IST / UTC) | Purpose |
|----------|---------------------|---------|
| **L3_DailyRun** | 11:30 PM / 18:00 | Nightly integration testing |
| **agent_doc_generation** | 3:00 AM / 21:30 | Documentation verification |
| **agent_codeQL_alert** | 3:30 AM / 22:00 | Security vulnerability scanning |
| **agent_pr_analysis** | 4:00 AM / 22:30 | Merged PR analysis (24hr) |
| **agent_evpl3_reportcheck** | 4:30 AM / 23:00 | L3 failure trend analysis (10-day) |

## Report Contents

The consolidated email report includes:

### 1. Flow Diagram
Visual representation of all agent execution times and dependencies

### 2. Executive Summary
- Overall workflow status (success/failure counts)
- Key highlights from each agent
- Recommended actions based on results

### 3. Workflow Execution Status Table
- Status and conclusion for each workflow
- Duration and links to workflow runs

### 4. Detailed Sections
- L3 Test Results
- L3 Failure Analysis (10-Day Trend)
- PR Analysis Summary
- CodeQL Security Alerts
- Documentation Generation Status

## Manual Dispatch

Both workflows support manual triggering:

### Agent Create Release Tag

| Input | Description | Type | Default |
|-------|-------------|------|---------|
| None | Creates today's release tag | - | - |

**Usage:**
- Navigate to Actions → Agent Create Release Tag → Run workflow
- Click "Run workflow" to create tag immediately

### Agent evo_mw release

| Input | Description | Type | Default |
|-------|-------------|------|---------|
| `tag_name` | Tag name to use | string | daily-YYYY-MM-DD |

**Usage:**
1. **Use Today's Tag (default):**
   - Leave `tag_name` empty
   - Will use `daily-YYYY-MM-DD` for current date

2. **Use Specific Tag:**
   - Set `tag_name`: daily-2025-11-15
   - Will collect results for that tag's date

## Jobs

### Agent Create Release Tag Workflow

#### `create_daily_tag`
- **Runner:** ubuntu-latest
- **Permissions:** `contents: write` for tag creation
- **Output:** `tag_name` - The created tag name

**Steps:**
1. Checkout repository with full history
2. Create or recreate daily tag (format: `daily-YYYY-MM-DD`)
3. Push tag to origin
4. Save tag info artifact
5. Upload tag artifact (retention: 7 days)
6. Display summary

### Agent evo_mw release Workflow

#### `collect_workflow_info`
- **Runner:** ubuntu-latest
- **Permissions:** `actions: read` for workflow status
- **Outputs:**
  - `tag_name` - The tag used for the report
  - `l3_run_id` - L3_DailyRun workflow run ID
  - `pr_analysis_run_id` - PR analysis workflow run ID
  - `codeql_run_id` - CodeQL workflow run ID
  - `doc_gen_run_id` - Doc generation workflow run ID
  - `l3_report_run_id` - L3 report check workflow run ID

**Steps:**
1. Set tag name (from input or default to today's date)
2. Discover workflow run IDs for all overnight workflows
3. Save run IDs to outputs

#### `collect_and_report`
- **Runs When:** Always (even if previous job has issues)
- **Runner:** ubuntu-latest
- **Permissions:** `contents: read` for script access

**Steps:**
1. Checkout repository
2. Install Python dependencies (requests, pandas, tabulate)
3. Collect workflow summaries from GitHub API
4. Generate flow diagram
5. Generate executive summary
6. Create consolidated HTML report
7. Send email report
8. Upload report artifacts (retention: 30 days)
9. Display summary in job output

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
   - Gradient-styled branding

2. **Agent Workflow Flow Diagram:**
   - Visual timeline of all agent executions
   - Shows schedule (IST and UTC times)
   - Displays dependencies and flow
   - Color-coded by execution phase

3. **Executive Summary:**
   - Overall workflow status (total, successful, failed, pending)
   - Key highlights from each agent
   - Specific findings (L3 results, security status, etc.)
   - Recommended actions based on results

4. **Workflow Execution Status Table:**
   - All 5 overnight workflows
   - Status (completed, in progress, failed)
   - Conclusion (success, failure, cancelled)
   - Duration for each workflow
   - Links to workflow runs

5. **L3 Test Results:**
   - Nightly integration test results
   - Link to detailed L3_DailyRun workflow

6. **L3 Failure Analysis (10-Day Trend):**
   - Continuous failures (≥80% failure rate)
   - Intermittent failures (<80% failure rate)
   - Trend analysis from agent_evpl3_reportcheck

7. **PR Analysis Summary:**
   - Merged PRs in last 24 hours
   - Categorization and documentation compliance

8. **CodeQL Security Alerts:**
   - Security vulnerability scanning results
   - Alert severity breakdown

9. **Documentation Generation:**
   - Documentation updates status
   - Verification results

10. **Footer:**
    - Generation timestamp
    - Repository information
    - Contact information

## Workflow Execution Flow

```
┌─────────────────────────────────────┐
│  Scheduled Trigger                  │
│  (11:00 PM IST Daily)               │
└───────────┬─────────────────────────┘
            │
            ▼
┌─────────────────────────────────────┐
│  Agent Create Release Tag           │
│  Creates: daily-YYYY-MM-DD          │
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

            [All agents complete by ~5:30-5:45 AM IST]

┌─────────────────────────────────────┐
│  Scheduled Trigger                  │
│  (6:00 AM IST Daily)                │
└───────────┬─────────────────────────┘
            │
            ▼
┌─────────────────────────────────────┐
│  Agent evo_mw release                  │
│  (6:00 AM IST / 00:30 UTC)          │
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
│  Collect Workflow Summaries         │
│  (Via GitHub API)                   │
└───────────┬─────────────────────────┘
            │
            ▼
┌─────────────────────────────────────┐
│  Generate Flow Diagram              │
└───────────┬─────────────────────────┘
            │
            ▼
┌─────────────────────────────────────┐
│  Generate Executive Summary         │
└───────────┬─────────────────────────┘
            │
            ▼
┌─────────────────────────────────────┐
│  Create Consolidated HTML Report    │
└───────────┬─────────────────────────┘
            │
            ▼
┌─────────────────────────────────────┐
│  Send Email Report                  │
│  (to latramai@synamedia.com)        │
└─────────────────────────────────────┘
```

## Key Improvements in Current Design

### What Changed:
1. **Workflow Split:** Single workflow split into two independent workflows:
   - "Agent Create Release Tag" - Tag creation only (11:00 PM IST)
   - "Agent evo_mw release" - Reporting only (6:00 AM IST)
2. **No Waiting:** Removed 8-hour wait logic - report runs after agents complete naturally
3. **Flow Diagram:** Added visual timeline of all agent executions
4. **Executive Summary:** Added intelligent summary with highlights and recommended actions
5. **Time Savings:** Tag creation workflow completes in ~1 minute (vs. 8+ hours previously)
6. **Reporting Time:** Changed from variable (after 8-hour wait) to fixed 6:00 AM IST
7. **Simplified Logic:** Removed complex waiting and polling mechanisms

### What Stayed the Same:
1. **Tag Creation Time:** Still 11:00 PM IST (17:30 UTC)
2. **Tag Format:** Still `daily-YYYY-MM-DD`
3. **Email Recipient:** Still latramai@synamedia.com
4. **Monitored Workflows:** Same 5 overnight agent workflows
5. **Report Content:** All original sections preserved + new sections added
6. **Manual Dispatch:** Still supported for both workflows

### Benefits:
1. **Faster Execution:** Tag creation completes immediately instead of waiting hours
2. **Predictable Timing:** Report always sent at 6:00 AM IST (not variable)
3. **Better Separation of Concerns:** Tag creation and reporting are independent
4. **Easier Debugging:** Can manually trigger each workflow separately
5. **Enhanced Reporting:** Flow diagram and executive summary provide better insights

## Troubleshooting

### Agent Create Release Tag Issues

#### Issue: Workflow fails to create tag
**Cause:** Missing or insufficient permissions on `GEN_PAT`
**Solution:** Ensure `GEN_PAT` has `repo` scope

#### Issue: Tag already exists
**Cause:** Previous run didn't complete or manual tag creation
**Solution:** Workflow automatically deletes and recreates tags - check logs for errors

### Agent evo_mw release Issues

#### Issue: Cannot find workflow runs
**Cause:** Workflows haven't run yet or different date
**Solution:** 
- Verify workflows ran overnight (check schedules in respective files)
- Ensure date filtering matches (uses previous day for overnight runs)
- Manually trigger workflows if needed

#### Issue: Empty executive summary
**Cause:** No workflow data collected
**Solution:**
- Check that overnight workflows ran successfully
- Verify GitHub API access with `GEN_PAT`
- Check workflow run IDs in logs

#### Issue: Email not sent
**Cause:** Missing or incorrect email secrets
**Solution:** 
- Verify all email secrets are set: `MAIL_SERVER`, `MAIL_PORT`, `MAIL_USERNAME`, `MAIL_PASSWORD`
- For Gmail, use an App Password instead of regular password

#### Issue: Missing workflow summaries
**Cause:** Workflow didn't run or API access issues
**Solution:**
- Verify workflows are scheduled and enabled
- Check GitHub API rate limits
- Ensure `GEN_PAT` is valid and has `actions: read` permission

### General Issues

#### Issue: Report shows wrong date
**Cause:** Timezone mismatch or date calculation error
**Solution:**
- Verify server time (workflow runs on UTC)
- Check date calculation logic for overnight runs

#### Issue: Flow diagram not appearing
**Cause:** HTML rendering issue
**Solution:**
- Check email client supports HTML
- Download artifact and open in browser

## Monitoring

### Workflow Run Status
- Navigate to: Actions → Agent evo_mw release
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

### Updating Schedules

#### Change Tag Creation Time
Edit in `agent_create_release_tag.yml`:
```yaml
schedule:
  - cron: '30 17 * * *'  # 11:00 PM IST = 17:30 UTC
```

#### Change Report Generation Time
Edit in `agent_release_tag_report.yml`:
```yaml
schedule:
  - cron: '30 0 * * *'  # 6:00 AM IST = 00:30 UTC
```

### Updating Email Recipients
Edit in `agent_release_tag_report.yml`:
```yaml
to: latramai@synamedia.com
```

### Updating Monitored Workflows
To add/remove workflows from the report:

1. Update `collect_workflow_info` job in `agent_release_tag_report.yml`
2. Add/remove workflow in `get_latest_run` calls
3. Update report sections accordingly
4. Update documentation

### Customizing Report Content
Report sections can be modified in the `create_report` step:
- Flow diagram: Edit the ASCII art timeline
- Executive summary: Modify Python script logic
- Detailed sections: Edit the HTML sections

## Related Workflows

- **agent_create_release_tag.yml:** Creates daily release tag (runs at 11:00 PM IST)
- **agent_release_tag_report.yml:** Generates consolidated report (runs at 6:00 AM IST)
- **L3_DailyRun.yml:** L3 integration testing (runs at 11:30 PM IST with release tag)
- **agent_pr_analysis.yml:** PR analysis (runs at 4:00 AM IST)
- **agent_codeQL_alert.yml:** Security analysis (runs at 3:30 AM IST)
- **agent_doc_generation.yml:** Documentation verification (runs at 3:00 AM IST)
- **agent_evpl3_reportcheck.yml:** L3 failure trend analysis (runs at 4:30 AM IST)

## Best Practices

1. **Monitor First Few Runs:** Watch the first few scheduled runs of both workflows to ensure everything works correctly
2. **Review Email Reports:** Check that email formatting is correct and all sections appear properly
3. **Check Artifacts:** Verify artifacts are being uploaded and retained appropriately
4. **Update Secrets Regularly:** Rotate SMTP passwords and GitHub tokens periodically
5. **Test Manual Dispatch:** Use manual dispatch to test changes before relying on scheduled runs
6. **Verify Overnight Workflows:** Ensure all 5 agent workflows are enabled and running on schedule
7. **Review Executive Summary:** Use the executive summary for quick status checks
8. **Check Flow Diagram:** Verify the flow diagram accurately reflects your workflow schedules
9. **Separate Testing:** Test tag creation and reporting workflows independently
10. **Monitor Timing:** Ensure tag creation completes before L3_DailyRun starts (30-minute buffer)

## Support

For issues or questions:
- Review workflow logs in GitHub Actions
- Check this documentation
- Contact DevOps team for secret management
- Review agent workflow documentation for related issues
