# Daily Agent Workflow Execution Timeline

This diagram shows the execution flow of all automated agents running overnight, with the split workflow design.

```
┌────────────────────────────────────────────────────────────────────────┐
│                      DAILY AUTOMATION TIMELINE                         │
│                         (IST / UTC Times)                              │
└────────────────────────────────────────────────────────────────────────┘

  12:15 AM IST (18:45 UTC)
       │
       ├──► 🏷️  AGENT CREATE RELEASE TAG
       │        ├─ Creates: daily-YYYY-MM-DD
       │        ├─ Duration: ~1 minute
       │        └─ Completes immediately
       │
       ▼
  11:30 PM IST (18:00 UTC)
       │
       ├──► 🧪 L3_DailyRun
       │        ├─ Uses release tag created above
       │        ├─ Nightly integration tests
       │        └─ Duration: ~3-4 hours
       │
       ▼
    ╔═══════════════════════════════════════╗
    ║    OVERNIGHT PROCESSING PERIOD        ║
    ╚═══════════════════════════════════════╝
       │
       ▼
  3:00 AM IST (21:30 UTC)
       │
       ├──► 📚 agent_doc_generation
       │        ├─ Documentation verification
       │        └─ Duration: ~30 minutes
       │
       ▼
  3:30 AM IST (22:00 UTC)
       │
       ├──► 🔒 agent_codeQL_alert
       │        ├─ Security vulnerability scanning
       │        └─ Duration: ~30 minutes
       │
       ▼
  4:00 AM IST (22:30 UTC)
       │
       ├──► 📝 agent_pr_analysis
       │        ├─ Merged PR analysis (last 24 hours)
       │        └─ Duration: ~15 minutes
       │
       ▼
  4:30 AM IST (23:00 UTC)
       │
       ├──► 📈 agent_evpl3_reportcheck
       │        ├─ L3 failure trend analysis (10-day)
       │        └─ Duration: ~30 minutes
       │
       ▼
    ╔═══════════════════════════════════════╗
    ║    ALL AGENTS COMPLETE BY ~5:30 AM    ║
    ╚═══════════════════════════════════════╝
       │
       ▼
  6:00 AM IST (00:30 UTC)
       │
       ├──► 📊 AGENT RELEASE TAG
       │        ├─ Collects all workflow results
       │        ├─ Generates flow diagram
       │        ├─ Creates executive summary
       │        ├─ Builds consolidated HTML report
       │        ├─ Sends email to stakeholders
       │        └─ Duration: ~5-10 minutes
       │
       ▼
    ✅ DAILY AUTOMATION CYCLE COMPLETE


┌────────────────────────────────────────────────────────────────────────┐
│                        WORKFLOW DEPENDENCIES                           │
└────────────────────────────────────────────────────────────────────────┘

  Agent Create Release Tag (12:15 AM)
         │
         │ Creates tag
         ▼
  L3_DailyRun (11:30 PM) ────────┐
         │                       │
  agent_doc_generation (3:00 AM) │
         │                       │
  agent_codeQL_alert (3:30 AM)   │  All run independently
         │                       │  (no dependencies)
  agent_pr_analysis (4:00 AM)    │
         │                       │
  agent_evpl3_reportcheck (4:30) │
         │                       │
         │◄──────────────────────┘
         │
         │ All complete, data available
         ▼
  Agent evo_mw release (6:00 AM)
         │
         │ Collects & reports
         ▼
    📧 Email Report Sent


┌────────────────────────────────────────────────────────────────────────┐
│                      KEY IMPROVEMENTS                                  │
└────────────────────────────────────────────────────────────────────────┘

BEFORE (Single Workflow):
  • Start: 12:15 AM IST
  • Create tag + wait for all agents (8+ hours)
  • Report sent: ~7:00 AM IST (variable)
  • Total duration: 8+ hours

AFTER (Split Workflows):
  • Agent Create Release Tag: 12:15 AM IST (~1 min)
  • Agent evo_mw release: 6:00 AM IST (~5-10 min)
  • No waiting - workflows run independently
  • Predictable report delivery at 6:00 AM IST

BENEFITS:
  ✅ Eliminates 8+ hour wait time
  ✅ Predictable reporting schedule
  ✅ Enhanced report with flow diagram & executive summary
  ✅ Independent workflows easier to maintain
  ✅ Can manually trigger each workflow separately
  ✅ Better separation of concerns


┌────────────────────────────────────────────────────────────────────────┐
│                      REPORT CONTENTS                                   │
└────────────────────────────────────────────────────────────────────────┘

The consolidated email report (sent at 6:00 AM IST) includes:

1. Header Section
   ├─ Release tag (daily-YYYY-MM-DD)
   └─ Report generation date

2. 🔄 Agent Workflow Execution Flow
   └─ Visual timeline of all agent execution times

3. 📋 Executive Summary
   ├─ Overall Status (success/failure counts)
   ├─ Key Highlights (L3 results, security, documentation)
   └─ Recommended Actions

4. 📊 Workflow Execution Status Table
   └─ Status, conclusion, duration, links for each workflow

5. 🧪 L3 Test Results
   └─ Nightly integration test summary

6. 📈 L3 Failure Analysis (10-Day Trend)
   └─ Continuous and intermittent failure tracking

7. 📝 PR Analysis Summary
   └─ Merged PRs in last 24 hours

8. 🔒 CodeQL Security Alerts
   └─ Security vulnerability findings

9. 📚 Documentation Generation
   └─ Documentation update status

10. Footer
    └─ Generation info and contact details
```
