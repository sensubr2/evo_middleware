# PR Report Table Formats

This document shows the table formats used in Pull Request workflow reports after consolidation improvements.

## 📊 1. GitHub Actions Runner Usage Report

### Format
Single consolidated table with 3 columns: **Metric**, **Value**, **Details**

### Example Output

```markdown
## 📊 Runner Usage Summary

**Status:** ✅ All Self-Hosted Runners (Zero Cost)

**Next Steps:** Continue monitoring to maintain zero cost.

| Metric | Value | Details |
|:-------|:------|:--------|
| **Total Workflows** | 45 | All workflow files in repository |
| **Self-Hosted (FREE)** | 45 (100%) | ✅ No cost incurred |
| - CICD Group | 38 | Standard CI/CD jobs |
| - CICD_HW Group | 5 | Hardware testing jobs |
| - EngIT Runner | 2 | Legacy runner |
| **GitHub-Hosted (COSTS $$)** | 0 (0%) | ⚠️ Incurs charges |
| **Monthly Cost** | $0 | 100% self-hosted |
```

### When GitHub-Hosted Runners Found

```markdown
**Status:** ⚠️ GitHub-Hosted Runners Found (COSTS MONEY)

**Next Steps:** Migrate workflows to self-hosted runners to eliminate costs.

| Metric | Value | Details |
|:-------|:------|:--------|
| **Total Workflows** | 47 | All workflow files in repository |
| **Self-Hosted (FREE)** | 45 (96%) | ✅ No cost incurred |
| - CICD Group | 38 | Standard CI/CD jobs |
| - CICD_HW Group | 5 | Hardware testing jobs |
| - EngIT Runner | 2 | Legacy runner |
| **GitHub-Hosted (COSTS $$)** | 2 (4%) | ⚠️ Incurs charges |
| - workflow_name.yml | ⚠️ Needs migration | Change to `runs-on: { group: CICD }` |
| **Est. Monthly Cost** | $20-$40 | Based on $5-20 per workflow |
```

---

## 💾 2. GitHub Actions Storage Cost Report

### Format
Single consolidated table with 3 columns: **Metric**, **Value**, **Details**

### Example Output (OK Status)

```markdown
## 📊 Storage Summary

✅ **Status:** OK

**Next Steps:** Continue regular monitoring to maintain healthy storage levels.

| Metric | Value | Details |
|:-------|:------|:--------|
| **Storage Status** | ✅ OK | |
| **Total Artifacts** | 156 | All artifacts in repository |
| **Total Storage** | 12.50 GB | Safe max: 40 GB |
| **Thresholds** | Warning: 24 GB, Critical: 36 GB | 60% and 90% of safe max |
| - 0-7 days | 45 artifacts (3.20 GB) | 25.6% of total |
| - 8-14 days | 38 artifacts (2.80 GB) | 22.4% of total |
| - 15-30 days | 42 artifacts (3.50 GB) | 28.0% of total |
| - 31-90 days | 31 artifacts (3.00 GB) | 24.0% of total |
| - 90+ days | 0 artifacts (0.00 GB) | 0.0% of total |
| **Retention Compliance** | ✅ All compliant | All artifacts within 90-day policy |
| **Monthly Cost** | $3.13 | Based on $0.008/GB/day (~$0.25/GB/month) |
| **Yearly Cost** | $37.50 | Projected annual cost |
| **Potential Savings** | $0.75/month | By cleaning 31 old artifacts (3.00 GB) |
| **Recommendations** | ✅ Storage management effective | Continue monitoring |

_Automated cleanup runs daily at 2:00 AM UTC via `artifact_cleanup.yml`_
```

### Example Output (Warning Status)

```markdown
## 📊 Storage Summary

⚠️ **Status:** WARNING

**Next Steps:** Consider cleanup soon. Storage has exceeded 24 GB (60% of safe maximum).

| Metric | Value | Details |
|:-------|:------|:--------|
| **Storage Status** | ⚠️ WARNING | |
| **Total Artifacts** | 312 | All artifacts in repository |
| **Total Storage** | 26.80 GB | Safe max: 40 GB |
| **Thresholds** | Warning: 24 GB, Critical: 36 GB | 60% and 90% of safe max |
| - 0-7 days | 78 artifacts (5.20 GB) | 19.4% of total |
| - 8-14 days | 89 artifacts (6.50 GB) | 24.3% of total |
| - 15-30 days | 92 artifacts (7.80 GB) | 29.1% of total |
| - 31-90 days | 53 artifacts (7.30 GB) | 27.2% of total |
| - 90+ days | 0 artifacts (0.00 GB) | 0.0% of total |
| **Retention Compliance** | ✅ All compliant | All artifacts within 90-day policy |
| **Monthly Cost** | $6.70 | Based on $0.008/GB/day (~$0.25/GB/month) |
| **Yearly Cost** | $80.40 | Projected annual cost |
| **Potential Savings** | $1.83/month | By cleaning 53 old artifacts (7.30 GB) |
| **Recommendations** | Reduce retention periods | Compress artifacts, remove unnecessary files |

_Automated cleanup runs daily at 2:00 AM UTC via `artifact_cleanup.yml`_
```

### Example Output (Critical Status)

```markdown
## 📊 Storage Summary

🔴 **Status:** CRITICAL

**Next Steps:** Immediate cleanup required. Storage has exceeded 36 GB (90% of safe maximum).

| Metric | Value | Details |
|:-------|:------|:--------|
| **Storage Status** | 🔴 CRITICAL | |
| **Total Artifacts** | 428 | All artifacts in repository |
| **Total Storage** | 38.50 GB | Safe max: 40 GB |
| **Thresholds** | Warning: 24 GB, Critical: 36 GB | 60% and 90% of safe max |
| - 0-7 days | 95 artifacts (7.20 GB) | 18.7% of total |
| - 8-14 days | 112 artifacts (8.90 GB) | 23.1% of total |
| - 15-30 days | 128 artifacts (11.50 GB) | 29.9% of total |
| - 31-90 days | 88 artifacts (10.30 GB) | 26.8% of total |
| - 90+ days | 5 artifacts (0.60 GB) | 1.6% of total |
| **Cleanup Required** | 🔴 5 artifacts (0.60 GB) | 90+ days old - Auto-delete next cycle (saves $0.15/month) |
| **Retention Compliance** | 🔴 5 artifacts exceed limit | Cleanup scheduled |
| **Monthly Cost** | $9.63 | Based on $0.008/GB/day (~$0.25/GB/month) |
| **Yearly Cost** | $115.50 | Projected annual cost |
| **Potential Savings** | $2.73/month | By cleaning 93 old artifacts (10.90 GB) |
| **Recommendations** | Reduce retention periods | Compress artifacts, remove unnecessary files |

_Automated cleanup runs daily at 2:00 AM UTC via `artifact_cleanup.yml`_
```

---

## 📋 Table Pattern

All reports follow this consistent pattern:

```markdown
## 📊 [Report Type] Summary

[emoji] **Status:** [STATUS_TEXT]

**Next Steps:** [ACTIONABLE_GUIDANCE]

| Metric | Value | Details |
|:-------|:------|:--------|
| **Category 1** | [value] | [description] |
| - Sub-item A | [value] | [description] |
| - Sub-item B | [value] | [description] |
| **Category 2** | [value] | [description] |
| **Cost/Action** | [value] | [description] |
```

### Column Purposes
1. **Metric**: What is being measured (bold for categories, "-" for sub-items)
2. **Value**: The actual number, percentage, or status
3. **Details**: Context, explanations, and actionable information

### Status Indicators
- ✅ **OK/Pass/Success** - Everything is good
- ⚠️ **Warning/Needs Attention** - Action may be needed soon
- 🔴 **Critical/Failure** - Immediate action required

---

## 🔑 Key Features

### Single Consolidated Table
- All information in one place
- Easy to scan and understand
- Reduced cognitive load

### Status First
- Status and emoji at the top
- Next steps clearly stated
- No scrolling needed to understand situation

### Hierarchical Structure
- Main categories in bold
- Sub-items with "-" prefix
- Clear visual organization

### Three-Column Design
- **Metric**: What you're looking at
- **Value**: The numbers/status
- **Details**: Why it matters and what to do

### Visual Indicators
- Emojis for quick status recognition
- Consistent color coding (✅ green, ⚠️ yellow, 🔴 red)
- Clear action items inline

---

## 💡 Benefits

1. **70% Fewer Tables** - Reduced from 10 separate tables/sections to 3 consolidated tables
2. **Status Upfront** - See health status immediately without scrolling
3. **Actionable** - Next steps clearly stated at the top
4. **Scannable** - Hierarchical structure with visual indicators
5. **Complete** - All metrics and context in one place
6. **Consistent** - Same pattern across all reports

---

## 📁 Implementation Files

- **Runner Cost**: `.github/workflows/check_runner_cost.yml`
- **Storage Cost**: `.github/workflows/check_storage_cost.yml`
- **L4 Test Summary**: `.github/scripts/consolidate_l4_reports.py`

---

## 📈 Where Reports Appear

These reports are displayed in:
1. **GitHub Actions Job Summary** - Visible in the Actions tab
2. **Workflow Artifacts** - Downloadable markdown files
3. **Job Logs** - Console output during execution
4. **PR Comments** (for some reports) - Posted directly to PRs

---

**Last Updated:** 2026-03-24  
**PR:** Consolidate PR cost reports into single tables with clearer L4 summary
