# Release Tag Agent Workflow Flow

## Overview

The Release Tag Agent orchestrates a comprehensive daily quality and release process by coordinating multiple automated agents and generating an executive summary.

## Workflow Architecture Diagram

```mermaid
graph TB
    Start([Daily Schedule<br/>11:00 PM IST]) --> CreateTag[Create Release Tag<br/>daily-YYYY-MM-DD]
    CreateTag --> Wait[Wait for Target Time<br/>5:00 AM IST]
    
    Wait --> Monitor{Monitor Overnight<br/>Agent Workflows}
    
    subgraph "Overnight Agent Workflows"
        L3[L3_DailyRun<br/>11:30 PM IST<br/>Integration Testing]
        Doc[agent_doc_generation<br/>3:00 AM IST<br/>Documentation Updates]
        CodeQL[agent_codeQL_alert<br/>3:30 AM IST<br/>Security Analysis]
        PR[agent_pr_analysis<br/>4:00 AM IST<br/>PR Analysis]
        L3Report[agent_evpl3_reportcheck<br/>4:30 AM IST<br/>L3 Failure Analysis]
    end
    
    Monitor --> L3
    Monitor --> Doc
    Monitor --> CodeQL
    Monitor --> PR
    Monitor --> L3Report
    
    L3 --> Collect[Collect Workflow<br/>Results]
    Doc --> Collect
    CodeQL --> Collect
    PR --> Collect
    L3Report --> Collect
    
    Collect --> BuildReport[Build Consolidated<br/>HTML Report]
    
    BuildReport --> SendEmail{Send Email<br/>Notification}
    
    SendEmail -->|Success| EmailSent[✅ Email Sent]
    SendEmail -->|Failure| EmailFail[⚠️ Fallback to<br/>Artifacts Only]
    
    EmailSent --> Upload[Upload Report<br/>Artifacts]
    EmailFail --> Upload
    
    Upload --> End([End])
    
    style Start fill:#e1f5e1
    style CreateTag fill:#b3d9ff
    style Wait fill:#ffe6b3
    style Monitor fill:#ffcccc
    style Collect fill:#d9b3ff
    style BuildReport fill:#b3ffb3
    style SendEmail fill:#ffb3d9
    style EmailSent fill:#90EE90
    style EmailFail fill:#FFD700
    style Upload fill:#b3e6ff
    style End fill:#e1f5e1
    
    style L3 fill:#e6f3ff
    style Doc fill:#e6f3ff
    style CodeQL fill:#e6f3ff
    style PR fill:#e6f3ff
    style L3Report fill:#e6f3ff
```

## Process Flow Details

### Phase 1: Release Tag Creation (11:00 PM IST / 17:30 UTC)

1. **Trigger**: Scheduled cron job or manual workflow dispatch
2. **Action**: Create daily release tag `daily-YYYY-MM-DD`
3. **Purpose**: Mark a specific commit for the daily release cycle

### Phase 2: Overnight Agent Execution (11:30 PM - 5:00 AM IST)

Multiple specialized agents run automatically on schedule:

#### 1. **L3_DailyRun** (11:30 PM IST / 18:00 UTC)
- **Purpose**: Execute comprehensive L3 integration tests
- **Tests**: Tataplay, Bein, Beinc, Airtel targets
- **Output**: Test execution results and CSV summaries

#### 2. **agent_doc_generation** (3:00 AM IST / 21:30 UTC)
- **Purpose**: Automated documentation updates
- **Process**: Verify and generate documentation for recent changes
- **Output**: Updated documentation files

#### 3. **agent_codeQL_alert** (3:30 AM IST / 22:00 UTC)
- **Purpose**: Static security analysis
- **Tool**: GitHub CodeQL
- **Output**: Security vulnerability report organized by severity

#### 4. **agent_pr_analysis** (4:00 AM IST / 22:30 UTC)
- **Purpose**: Analyze merged PRs from last 24 hours
- **Process**: Categorize PRs, generate statistics
- **Output**: PR analysis markdown report

#### 5. **agent_evpl3_reportcheck** (4:30 AM IST / 23:00 UTC)
- **Purpose**: L3 test failure analysis over 6-day trend
- **Process**: Track continuous and intermittent failures
- **Output**: Failure trend analysis report

### Phase 3: Workflow Monitoring (5:00 AM IST / 23:30 UTC)

1. **Wait Period**: Agent waits until 5:00 AM IST (30 min buffer after last workflow)
2. **Discovery**: Find workflow run IDs for all overnight agents
3. **Monitor**: Poll each workflow status until completion or timeout (8 hours max)
4. **Collection**: Gather results from each workflow

### Phase 4: Consolidated Report Generation

1. **Collect Summaries**: Fetch workflow information via GitHub API
2. **Build HTML Report**: Create comprehensive HTML report with:
   - Release tag information
   - Workflow execution status table
   - L3 test results summary
   - L3 failure analysis (6-day trend)
   - PR analysis summary
   - CodeQL security alerts
   - Documentation generation status
3. **Styling**: Professional HTML with inline CSS for email compatibility

### Phase 5: Email Notification

1. **Send Email**: Use Python SMTP script to send HTML report
   - **Recipients**: Configured email addresses
   - **Method**: SMTP with TLS/SSL support
   - **Fallback**: If email fails, report still available in artifacts
2. **Error Handling**: Graceful degradation if mail credentials not configured

### Phase 6: Artifact Storage

1. **Upload**: Store HTML report and JSON summaries
2. **Retention**: 30 days
3. **Access**: Available via GitHub Actions artifacts

## Executive Summary Components

The consolidated report provides a complete quality snapshot:

| Component | Source | Purpose |
|-----------|--------|---------|
| **Release Tag** | Tag Creation Job | Identify release version |
| **Workflow Status** | All Agent Workflows | Overall execution health |
| **L3 Test Results** | L3_DailyRun | Integration test coverage |
| **Failure Trends** | agent_evpl3_reportcheck | Quality regression detection |
| **PR Changes** | agent_pr_analysis | Code change velocity & categorization |
| **Security Alerts** | agent_codeQL_alert | Vulnerability assessment |
| **Documentation** | agent_doc_generation | Documentation compliance |

## Configuration

### Required Secrets

- `GEN_PAT`: GitHub Personal Access Token (for API access)
- `MAIL_USERNAME`: SMTP username (optional for email)
- `MAIL_PASSWORD`: SMTP password (optional for email)

### Optional Secrets

- `MAIL_SERVER`: SMTP server address (default: smtp.gmail.com)
- `MAIL_PORT`: SMTP port (default: 587)
- `MAIL_FROM`: From email address (default: MAIL_USERNAME)

## Manual Trigger Options

The workflow supports manual triggering with options:

1. **skip_tag_creation**: Use existing tag instead of creating new one
2. **tag_name**: Specify which tag to use (when skip_tag_creation=true)

## Error Handling

- **Workflow Failures**: Individual agent failures don't stop the process
- **Email Failures**: Report still generated and available in artifacts
- **Timeout**: 8-hour maximum wait for workflow completion
- **Missing Workflows**: Reported as "not_found" in summary

## Benefits

1. **Single Source of Truth**: One comprehensive report covering all quality aspects
2. **Automated Workflow**: No manual intervention required
3. **Historical Tracking**: Daily snapshots enable trend analysis
4. **Actionable Insights**: Identifies issues requiring attention
5. **Stakeholder Communication**: Email delivery to relevant parties
6. **Audit Trail**: Artifacts retained for 30 days

## Future Enhancements

- Additional email recipients configuration
- Slack/Teams notifications
- Failure threshold alerts
- Historical trend charts
- Integration with issue tracking
