# Agent evo_mw release Workflow Flow

## Overview

The Agent evo_mw release workflow orchestrates a comprehensive daily quality and release process by running L3 tests, security analysis, documentation verification, and generating an executive summary - all in a single integrated workflow.

## Workflow Architecture Diagram

```mermaid
graph TB
    Start([Daily Schedule<br/>6:00 AM IST]) --> GetTag[Get/Create Release Tag<br/>daily-YYYY-MM-DD]
    
    GetTag --> Parallel{Run All Tests<br/>& Analyses in Parallel}
    
    subgraph "Integrated Test & Analysis Jobs"
        L3_Tataplay[L3 Tataplay Tests<br/>Integration Testing]
        L3_Bein[L3 Bein Tests<br/>Integration Testing]
        L3_Beinc[L3 Beinc Tests<br/>Integration Testing]
        L3_Airtel[L3 Airtel Tests<br/>Integration Testing]
        PR[PR Analysis<br/>Last 24 hours]
        Doc[Documentation Verification<br/>Recent Changes]
        CodeQL[CodeQL Analysis<br/>Security Scanning]
    end
    
    Parallel --> L3_Tataplay
    L3_Tataplay --> L3_Bein
    L3_Tataplay --> L3_Beinc
    L3_Bein --> L3_Airtel
    L3_Beinc --> L3_Airtel
    
    Parallel --> PR
    Parallel --> Doc
    Parallel --> CodeQL
    
    L3_Airtel --> L3Summary[Generate L3<br/>Daily Summary]
    L3Summary --> L3Failure[L3 Failure<br/>Trend Analysis]
    
    PR --> Collect[Collect All<br/>Results]
    Doc --> Collect
    CodeQL --> Collect
    L3Failure --> Collect
    
    Collect --> BuildReport[Build Consolidated<br/>HTML Report]
    
    BuildReport --> SendEmail{Send Email<br/>Notification}
    
    SendEmail -->|Success| EmailSent[✅ Email Sent]
    SendEmail -->|Failure| EmailFail[⚠️ Fallback to<br/>Artifacts Only]
    
    EmailSent --> Upload[Upload Report<br/>Artifacts]
    EmailFail --> Upload
    
    Upload --> End([End])
    
    style Start fill:#e1f5e1
    style GetTag fill:#b3d9ff
    style Parallel fill:#ffcccc
    style Collect fill:#d9b3ff
    style BuildReport fill:#b3ffb3
    style SendEmail fill:#ffb3d9
    style EmailSent fill:#90EE90
    style EmailFail fill:#FFD700
    style Upload fill:#b3e6ff
    style End fill:#e1f5e1
    
    style L3_Tataplay fill:#e6f3ff
    style L3_Bein fill:#e6f3ff
    style L3_Beinc fill:#e6f3ff
    style L3_Airtel fill:#e6f3ff
    style L3Summary fill:#e6f3ff
    style L3Failure fill:#e6f3ff
    style Doc fill:#e6f3ff
    style CodeQL fill:#e6f3ff
    style PR fill:#e6f3ff
```

## Process Flow Details

### Phase 1: Workflow Initialization (6:00 AM IST / 00:30 UTC)

1. **Trigger**: Scheduled cron job or manual workflow dispatch
2. **Action**: Get or verify daily release tag `daily-YYYY-MM-DD`
3. **Purpose**: Establish baseline for testing and analysis

### Phase 2: Parallel Test & Analysis Execution

Multiple tests and analyses run in parallel for efficiency:

#### 1. **L3 Integration Tests**
- **Tests**: L3_Tataplay → L3_Bein/L3_Beinc (parallel) → L3_Airtel
- **Purpose**: Execute comprehensive L3 integration tests
- **Targets**: Tataplay, Bein, Beinc, Airtel
- **Output**: Test execution results and CSV summaries
- **Summary**: Consolidated L3 test results with enablement matrix

#### 2. **L3 Failure Trend Analysis**
- **Depends on**: L3 test completion
- **Purpose**: Analyze L3 test failures over 10-day trend
- **Process**: Identify continuous and intermittent failures
- **Output**: L3 failure analysis markdown report

#### 3. **PR Analysis**
- **Purpose**: Analyze merged PRs from last 24 hours
- **Process**: Categorize PRs, generate statistics
- **Output**: PR analysis markdown report

#### 4. **Documentation Verification**
- **Purpose**: Verify documentation for recent changes
- **Process**: Check documentation compliance
- **Output**: Documentation verification report

#### 5. **CodeQL Security Analysis**
- **Purpose**: Static security analysis
- **Tool**: GitHub CodeQL
- **Output**: Security vulnerability report organized by severity
- **Process**: Track continuous and intermittent failures
- **Output**: Failure trend analysis report

### Phase 3: Result Collection & Report Generation

1. **Collection**: Gather artifacts from all completed tests and analyses
2. **Consolidation**: Merge results from all jobs
3. **Build HTML Report**: Create comprehensive HTML report with:
   - Release tag information
   - L3 test results summary with enablement matrix
   - L3 failure analysis (10-day trend)
   - PR analysis summary
   - CodeQL security alerts
   - Documentation verification status
4. **Styling**: Professional HTML with inline CSS for email compatibility

### Phase 4: Email Notification

1. **Send Email**: Use Python SMTP script to send HTML report
   - **Recipients**: Configured email addresses
   - **Method**: SMTP with TLS/SSL support
   - **Fallback**: If email fails, report still available in artifacts
2. **Error Handling**: Graceful degradation if mail credentials not configured

### Phase 5: Artifact Storage

1. **Upload**: Store HTML report, test summaries, and analysis reports
2. **Retention**: 7-30 days depending on artifact type
3. **Access**: Available via GitHub Actions artifacts

## Executive Summary Components

The consolidated report provides a complete quality snapshot:

| Component | Source | Purpose |
|-----------|--------|---------|
| **Release Tag** | Tag Verification | Identify release version |
| **L3 Test Results** | Integrated L3 Tests | Integration test coverage |
| **L3 Summary** | l3_daily_summary job | Consolidated test results |
| **Failure Trends** | Integrated L3 Failure Analysis | Quality regression detection |
| **PR Changes** | Integrated PR Analysis | Code change velocity & categorization |
| **Security Alerts** | Integrated CodeQL Analysis | Vulnerability assessment |
| **Documentation** | Integrated Doc Verification | Documentation compliance |

## Configuration

### Required Secrets

- `GEN_PAT`: GitHub Personal Access Token (for API access and tag operations)
- `SMTP_USER`: SMTP username for Office 365 authentication
- `SMTP_USER_TOKEN`: SMTP password for Office 365 authentication

### Optional Secrets

- `MAIL_SERVER`: SMTP server address (default: smtp.office365.com)
- `MAIL_PORT`: SMTP port (default: 587 for Office 365 with STARTTLS)
- `MAIL_FROM`: From email address (default: SMTP_USER)
- `MAIL_RECIPIENTS`: Comma-separated email recipients (default: evoplatformteam@synamedia.com)

## Manual Trigger Options

The workflow supports manual triggering with options:

1. **tag_name**: Specify which tag to use (default: daily-YYYY-MM-DD for current date)

## Error Handling

- **Job Failures**: Individual job failures don't stop the process (if: always())
- **Email Failures**: Report still generated and available in artifacts
- **Missing Tests**: Reported in artifacts with status information
- **Parallel Execution**: Jobs run in parallel where possible for efficiency

## Benefits

1. **Integrated Workflow**: All tests and analyses in a single workflow
2. **Simplified Monitoring**: One workflow run to monitor instead of multiple
3. **Consistent Results**: All tests use the same release tag
4. **Faster Execution**: Parallel job execution where possible
5. **Single Source of Truth**: One comprehensive report covering all quality aspects
6. **Automated Process**: No manual intervention required
7. **Historical Tracking**: Daily snapshots enable trend analysis
8. **Actionable Insights**: Identifies issues requiring attention
5. **Stakeholder Communication**: Email delivery to relevant parties
6. **Audit Trail**: Artifacts retained for 30 days

## Future Enhancements

- Additional email recipients configuration
- Slack/Teams notifications
- Failure threshold alerts
- Historical trend charts
- Integration with issue tracking
