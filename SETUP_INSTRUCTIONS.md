# Setup Instructions - Agent Release Tag Workflow

## Quick Start

This implementation is **ready to use** but requires one-time email configuration.

## ⚙️ Configuration Required (One-Time Setup)

### Add GitHub Secrets

Before the workflow can send emails, add these secrets to your repository:

1. Go to **Settings** → **Secrets and variables** → **Actions**
2. Add the following secrets:

| Secret Name | Description | Example |
|------------|-------------|---------|
| `MAIL_SERVER` | SMTP server address | `smtp.gmail.com` |
| `MAIL_PORT` | SMTP server port | `587` |
| `MAIL_USERNAME` | Email address to send from | `evo-ci@synamedia.com` |
| `MAIL_PASSWORD` | Email password or app password | `your-app-password` |

**Note:** If using Gmail, you need to create an [App Password](https://support.google.com/accounts/answer/185833).

### Email Provider Examples

#### Gmail
```
MAIL_SERVER: smtp.gmail.com
MAIL_PORT: 587
MAIL_USERNAME: your-email@gmail.com
MAIL_PASSWORD: your-16-char-app-password
```

#### Outlook/Office365
```
MAIL_SERVER: smtp.office365.com
MAIL_PORT: 587
MAIL_USERNAME: your-email@outlook.com
MAIL_PASSWORD: your-password
```

#### Corporate SMTP
```
MAIL_SERVER: smtp.company.com
MAIL_PORT: 587 or 25
MAIL_USERNAME: your-email@company.com
MAIL_PASSWORD: your-password
```

## 🚀 Usage

### Automatic (Scheduled)
- The workflow runs **automatically every day at 11:00 PM IST**
- Creates release tag `daily-YYYY-MM-DD`
- L3_DailyRun runs at 11:30 PM IST using the tag (on its own schedule)
- Overnight agent workflows run automatically (3:00-4:30 AM IST)
- Consolidated email sent around 5:00 AM IST
- No action needed - just wait for the email report

### Manual Trigger
1. Go to **Actions** → **Agent Release Tag**
2. Click **Run workflow**
3. Configure options (optional):
   - **Skip tag creation:** Use existing tag
   - **Tag name:** Specify if using existing tag

### Development Branch Testing
Push to any of these branches to trigger:
- `dev/**`, `dev-*`
- `feature/**`, `feature-*`

## 📧 Email Report

The email will include:

### Header
- Workflow run ID and repository
- Release tag name
- Execution timestamp

### Workflow Status Summary
Table showing all 5 agent workflows:
- L3_DailyRun
- agent_doc_generation
- agent_codeQL_alert
- agent_pr_analysis
- agent_evpl3_reportcheck

### L3 Nightly Test Results
- Test execution summary from L3_DailyRun
- Pass/fail counts
- Project-wise breakdown (Tataplay, Bein, Beinc, Airtel)

### L3 Failure Analysis (6-day trend)
From agent_evpl3_reportcheck:
- Total jobs with failures
- Continuous failures (≥80% failure rate)
- Intermittent failures (<80% failure rate)
- Total tests with failures
- Continuous test failures
- Intermittent test failures

### Additional Reports
- **PR Analysis:** Daily check-in statistics
- **CodeQL Alerts:** Security scan results
- **Documentation Status:** Doc verification results

## 📊 What Happens

```
11:00 PM IST - Create Tag: daily-YYYY-MM-DD
    ↓ (30 minutes)
11:30 PM IST - L3_DailyRun executes (uses tag)
    ↓ (3.5 hours - tests run)
 3:00 AM IST - agent_doc_generation
 3:30 AM IST - agent_codeQL_alert
 4:00 AM IST - agent_pr_analysis
 4:30 AM IST - agent_evpl3_reportcheck
    ↓ (30 minutes - collect summaries)
 5:00 AM IST - Send consolidated email to latramai@synamedia.com
```

## 🔍 Monitoring

### Check Workflow Status
1. Go to **Actions** tab
2. Look for **Agent Release Tag** workflow
3. Click on the latest run to see details
4. Check individual agent workflow runs:
   - L3_DailyRun
   - agent_doc_generation
   - agent_codeQL_alert
   - agent_pr_analysis
   - agent_evpl3_reportcheck

### View Reports
- **Email:** Sent to `latramai@synamedia.com`
- **GitHub Summary:** Available in the workflow run page
- **Artifacts:** Downloadable from the workflow run (30-day retention)

## 🛠️ Troubleshooting

### Email Not Received
1. Check spam/junk folder
2. Verify GitHub secrets are set correctly
3. Check workflow run logs for errors
4. Verify SMTP credentials are valid
5. Check if overnight agent workflows completed successfully

### Workflow Failed
1. Check the workflow run logs in Actions tab
2. Look for errors in specific jobs:
   - `create_daily_tag`: Tag creation issues
   - `wait_for_completion`: Workflow completion timeout
   - `collect_and_report`: Summary collection or email issues

### Agent Workflows Not Running
- Each agent workflow runs on its own schedule
- Check if they're enabled in the repository
- Verify they're not being blocked by concurrency rules
- L3_DailyRun should use the release tag automatically

### L3_DailyRun Not Using Tag
- Verify L3_DailyRun schedule is 18:00 UTC (11:30 PM IST)
- Check if `release_tag` input is being passed correctly
- Tag should be created 30 minutes before L3_DailyRun runs

## 📝 Files Overview

| File | Purpose |
|------|---------|
| `.github/workflows/agent_release_tag_report.yml` | Main workflow orchestration |
| `.github/scripts/convert_l3_report_to_html.py` | Email report formatter |
| `.github/workflows/README_daily_release_and_l3.md` | Detailed documentation |
| `IMPLEMENTATION_SUMMARY.md` | Implementation details |
| `SETUP_INSTRUCTIONS.md` | This file |

## 🔐 Security Notes

- The workflow uses `GEN_PAT` secret for GitHub API access (already configured)
- Email credentials are stored as encrypted GitHub secrets
- Workflow has minimal permissions (contents: write, actions: write)
- Email reports contain only test results (no secrets)

## 🎯 Next Steps

1. ✅ **Add email secrets** (see Configuration section above)
2. ✅ **Test manually** using workflow dispatch
3. ✅ **Wait for first scheduled run** (next 11:00 PM IST)
4. ✅ **Verify email received** and report format
5. ✅ **Monitor regularly** for continuous insights

## 📞 Support

For issues or questions:
1. Check the troubleshooting section above
2. Review workflow run logs in Actions tab
3. Check detailed documentation in `.github/workflows/README_daily_release_and_l3.md`
4. Review implementation notes in `IMPLEMENTATION_SUMMARY.md`

---

**Status:** ✅ Ready to use after email configuration  
**Created:** November 2024  
**Maintained By:** DevOps Team
