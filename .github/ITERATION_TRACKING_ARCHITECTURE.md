# Iteration Tracking Agent - Architecture Diagram

## System Overview

```
┌─────────────────────────────────────────────────────────────────┐
│                     GitHub Actions Workflow                      │
│                (agent_iteration_tracking.yml)                    │
│                                                                  │
│  Triggers:                                                       │
│  • Schedule: Daily at 9 AM IST                                  │
│  • Manual: workflow_dispatch                                    │
└────────────────────────┬────────────────────────────────────────┘
                         │
                         ▼
┌─────────────────────────────────────────────────────────────────┐
│              Iteration Tracking Agent Script                     │
│              (iteration_tracking_agent.py)                       │
│                                                                  │
│  Actions:                                                        │
│  ├─ snapshot  : Capture current project state                   │
│  ├─ report    : Generate iteration report                       │
│  ├─ list      : Show tracked iterations                         │
│  └─ summary   : Cross-iteration analysis                        │
└──┬────────────────────────┬─────────────────┬──────────────────┘
   │                        │                 │
   │                        │                 │
   ▼                        ▼                 ▼
┌──────────┐         ┌─────────────┐    ┌──────────┐
│ GitHub   │         │  GitHub     │    │  GitHub  │
│ GraphQL  │◄────────┤  REST API   │◄───┤ Timeline │
│ API      │         │             │    │ API      │
│          │         │             │    │          │
│ Projects │         │   Issues    │    │   PRs    │
│ V2       │         │             │    │          │
└──────────┘         └─────────────┘    └──────────┘
   │                        │                 │
   │                        │                 │
   └────────────────────────┴─────────────────┘
                         │
                         ▼
           ┌──────────────────────────┐
           │   Data Processing        │
           │                          │
           │ • Parse project items    │
           │ • Track iteration fields │
           │ • Count PRs per issue    │
           │ • Calculate statistics   │
           └────────────┬─────────────┘
                        │
                        ▼
           ┌──────────────────────────┐
           │   Storage Layer          │
           │                          │
           │ tracking_data.json       │
           │ {                        │
           │   snapshots: [...]       │
           │   iterations: {          │
           │     "Sprint 1": {...}    │
           │   }                      │
           │ }                        │
           └────────────┬─────────────┘
                        │
                        ▼
           ┌──────────────────────────┐
           │   Report Generation      │
           │                          │
           │ • Markdown reports       │
           │ • ASCII art graphs       │
           │ • Statistics tables      │
           │ • Issue breakdowns       │
           └────────────┬─────────────┘
                        │
                        ▼
           ┌──────────────────────────┐
           │   Output Files           │
           │                          │
           │ • summary.md             │
           │ • iteration_report_*.md  │
           └──────────────────────────┘
```

## Data Flow

### 1. Snapshot Action
```
User/Schedule
     │
     ▼
Workflow Trigger
     │
     ▼
Fetch Project Data (GraphQL)
     │
     ▼
For Each Issue:
  ├─ Get issue details
  ├─ Get project fields (Status, Iteration)
  └─ Get associated PRs (Timeline API)
     │
     ▼
Store Snapshot in tracking_data.json
     │
     ▼
Generate Summary Report
     │
     ▼
Commit & Push to Repository
```

### 2. Report Action
```
User Trigger (with iteration name)
     │
     ▼
Workflow Start
     │
     ▼
Load tracking_data.json
     │
     ▼
Filter by Iteration Name
     │
     ▼
Calculate Statistics:
  ├─ Total issues
  ├─ Completed count
  ├─ Spillover count
  ├─ PRs per issue
  └─ Average PRs
     │
     ▼
Generate Markdown Report:
  ├─ Summary table
  ├─ Issue breakdown table
  ├─ Completion graph
  └─ PR distribution graph
     │
     ▼
Save Report File
     │
     ▼
Commit & Push
```

## Component Interaction

```
┌───────────────────────────────────────────────────────────┐
│                   GitHub Organization                      │
│                  synamedia-evo-sw                          │
│                                                            │
│  ┌──────────────────────────────────────────────────┐    │
│  │            Project Board #1                       │    │
│  │                                                    │    │
│  │  View #7: Issues List                             │    │
│  │  ┌──────────────────────────────────────────┐    │    │
│  │  │ Issue #123: Feature A                    │    │    │
│  │  │   Iteration: Sprint 1                     │    │    │
│  │  │   Status: Done                            │    │    │
│  │  │   PRs: #456, #457                         │    │    │
│  │  └──────────────────────────────────────────┘    │    │
│  │  ┌──────────────────────────────────────────┐    │    │
│  │  │ Issue #124: Feature B                    │    │    │
│  │  │   Iteration: Sprint 1                     │    │    │
│  │  │   Status: In Progress                     │    │    │
│  │  │   PRs: #458                               │    │    │
│  │  └──────────────────────────────────────────┘    │    │
│  └──────────────────────────────────────────────────┘    │
└───────────────────────┬───────────────────────────────────┘
                        │
                        │ GraphQL Query
                        │
                        ▼
         ┌──────────────────────────────┐
         │  Iteration Tracking Agent    │
         │                              │
         │  Collects, Processes,        │
         │  Stores, Reports             │
         └──────────────┬───────────────┘
                        │
                        │ Git Commit
                        │
                        ▼
         ┌──────────────────────────────┐
         │    evo_middleware Repo       │
         │                              │
         │  .github/iteration_tracking/ │
         │  ├─ tracking_data.json       │
         │  ├─ summary.md               │
         │  └─ iteration_report_*.md    │
         └──────────────────────────────┘
```

## Report Structure

```
Iteration Report: Sprint 1
├─ Metadata
│  ├─ Generated timestamp
│  ├─ Start date
│  └─ Duration
├─ Summary Statistics
│  ├─ Total issues
│  ├─ Completed (count & %)
│  ├─ Spillover (count & %)
│  ├─ Total PRs
│  └─ Average PRs per issue
├─ Issue Status Breakdown
│  └─ Table: Issue | Status | PR Count | State
├─ Completion Graph
│  └─ ASCII bar chart
└─ PRs per Feature Distribution
   └─ ASCII horizontal bar chart
```

## Key Technologies

- **Python 3.11+**: Core scripting language
- **requests**: HTTP/GraphQL API calls
- **pytz**: Timezone handling (IST)
- **GitHub Actions**: Workflow automation
- **GitHub GraphQL API**: Projects V2 data access
- **GitHub REST API**: Issue/PR details
- **Git**: Data persistence and version control

## Security Model

```
GitHub Token (GITHUB_TOKEN)
     │
     ├─ Read: Projects, Issues, PRs
     │
     └─ Write: Repository contents
         └─ Limited to: .github/iteration_tracking/
```

## Scalability Considerations

- **Current**: Handles up to 100 issues per snapshot
- **Storage**: JSON format, scales linearly with snapshots
- **Performance**: GraphQL reduces API calls vs REST
- **Future**: Pagination can extend to unlimited issues
