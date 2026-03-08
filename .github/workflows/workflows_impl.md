# Workflow Implementation Guide

This document consolidates all implementation details, improvements, and best practices for GitHub Actions workflows in the evo_middleware repository.

---

## Overview

This repository uses GitHub Actions workflows for CI/CD, testing, analysis, and reporting. Workflows are organized by purpose and follow consistent standards for reliability, performance, and cost optimization.

## Workflow Categories

### 1. PR Validation Workflows
- **pr_checks.yml** - Pull request validation
- **pull_request_workflow.yml** - Main PR workflow with conditional execution
- **Purpose:** Validate code changes before merge
- **Documentation:** `PR_Workflow_imp.md`

### 2. L2 Component Testing
- **L2*.yml** - Individual component validation
- **Purpose:** Component-level testing
- **Scope:** Individual component validation

### 3. L3 Integration Testing
- **L3_DailyRun.yml** - Daily integration testing
- **L3_airtel.yml**, **L3_airtel_vstb.yml** - Airtel project testing
- **L3_tataplay_hw.yml** - Tataplay hardware testing
- **Tataplay_LiveSuite.yml** - Tataplay live suite testing
- **Purpose:** Multi-component interaction validation

### 4. L4 Stress Testing
- **L4_Genie_soak_Tataplay.yml** - Soak/stress testing
- **L4_astro.yml**, **L4_bein.yml** - Project-specific stress testing
- **Purpose:** Long-running reliability testing

### 5. Quality Workflows
- **Cppcheck.yml** - Static code analysis
- **mcp2_compliance.yml** - Compliance checking
- **workflow_yaml_validation.yml** - Workflow YAML validation
- **check_runner_cost.yml** - Runner cost monitoring

### 6. Analysis Workflows
- **l3_failure_analysis.yml** - Automated failure analysis
- **agent_usage_tracking.yml** - Agent usage statistics
- **workflow_cost_monitor.yml** - Weekly cost monitoring

### 7. Release & Reporting
- **agent_release_tag_report.yml** - Consolidated daily release workflow
- **Purpose:** Orchestrate comprehensive daily quality and release process
- **Documentation:** `AGENT_RELEASE_TAG_IMPROVEMENTS.md`

## Core Standards

### Mandatory Runner Configuration
**CRITICAL:** All workflows MUST use self-hosted runners with CICD group:

```yaml
jobs:
  job_name:
    runs-on:
      group: CICD  # MANDATORY for all jobs
```

**Runner Options:**
- `group: CICD` - Standard for all jobs (MANDATORY)
- `group: CICD_HW` - Hardware-specific testing only
- ❌ NEVER use: `ubuntu-latest`, `windows-latest`, `macos-latest`

**Cost Monitoring:**
- `check_runner_cost.yml` - Reusable cost check workflow
- `workflow_cost_monitor.yml` - Weekly monitoring
- **Documentation:** `WORKFLOW_RUNNER_COST_MONITORING.md`

### Workflow Structure
```yaml
name: Descriptive Workflow Name

on:
  pull_request:
    branches: [main, develop]
  workflow_dispatch:  # Always include for manual testing

concurrency:
  group: workflow-name-${{ github.ref }}
  cancel-in-progress: false

jobs:
  job_name:
    runs-on:
      group: CICD
    timeout-minutes: 30  # Always set timeouts
    steps:
      - uses: actions/checkout@v4
      - name: Clear step description
        run: |
          # Commands
```

### Best Practices

1. **Timeouts:** All jobs and long-running steps must have timeouts
2. **Concurrency Control:** Prevent duplicate runs with concurrency groups
3. **Pinned Actions:** Use commit SHAs for security
4. **Error Handling:** Use conditional steps with `if: failure()` and `if: always()`
5. **Artifacts:** Upload necessary artifacts with appropriate retention
6. **Caching:** Cache dependencies to improve performance

## Conditional Workflow Execution

The repository uses intelligent file change detection to optimize PR workflows:

### Run Mode Decision Logic

1. **YAML-only changes** → `skeleton` mode (skip tests)
2. **Documentation-only changes** → `skeleton` mode (skip tests)
3. **Workflow infrastructure changes** → `skeleton` mode (skip tests)
   - Changes to `.github/scripts/*.py` (validation/test scripts)
4. **Component source code changes** → `full` mode (run ALL tests)
   - Any changes to component directories (HAL, Iris, cmaf, etc.)
5. **Test-specific changes only** → Optimized mode (run affected tests)
   - `l1_only`, `l2_only`, `l3_only`, `l4_only`, or combinations
6. **Fallback** → `full` mode (run all tests)

**Documentation:** `CONDITIONAL_WORKFLOW_EXECUTION.md`

## Workflow Validation

### Automated Validation System
- **Script:** `.github/scripts/validate_workflows.py`
- **Workflow:** `workflow_yaml_validation.yml`
- **Integrated in:** `pr_checks.yml`

**Validation Checks:**
- YAML syntax validation
- Required fields (name, on/triggers, jobs)
- At least one job defined
- Job structure validation
- Trigger configuration

**Common Issues:**
1. **Empty Jobs Section** - Add placeholder job or remove workflow
2. **Invalid YAML Syntax** - Fix indentation/characters
3. **Missing Required Fields** - Ensure name, on, jobs present

## Workflow Improvements

### PR Workflow Improvements
**File:** `PR_Workflow_imp.md`

Key improvements:
- Workflow infrastructure script exclusion
- Enhanced file change detection
- Optimized test execution
- Conditional job execution

### Agent Release Workflow Improvements
**File:** `AGENT_RELEASE_TAG_IMPROVEMENTS.md`

Key improvements:
- Job timeouts added
- Concurrency control
- Pinned action versions
- Enhanced error handling
- Artifact management

### General Workflow Improvements
**File:** `WORKFLOW_IMPROVEMENTS_SUMMARY.md`

Key improvements:
- Performance optimization
- Error handling enhancements
- Security best practices
- Cost optimization
- Monitoring and observability

## Workflow Orchestration

### Agent Release Tag Report
The `agent_release_tag_report.yml` workflow orchestrates:
1. L3 test execution across projects
2. L3 failure analysis with visualizations
3. PR analysis and CodeQL scanning
4. HTML report generation
5. Email notifications

**Dependencies:**
```yaml
jobs:
  job_a:
    runs-on: { group: CICD }
  job_b:
    needs: [job_a]
    runs-on: { group: CICD }
```

**Artifacts:** Passed between jobs for analysis and reporting

## Additional Workflow Implementation Documentation

### Test Enablement Matrix
**File:** `TEST_ENABLEMENT_MATRIX_IMPROVEMENTS.md`
- Sanity test matrix visualization
- Test enablement tracking
- 277-test requirement monitoring

### Child Wiki Pages Implementation
**File:** `CHILD_WIKI_PAGES_IMPLEMENTATION.md`
- Daily wiki page creation (one page per date)
- Child page naming: `evo_mw-matrics-L3-YYYY-MM-DD.md`
- Main page navigation links

### Weekly Summary Tables
**File:** `WEEKLY_SUMMARY_TABLES_IMPLEMENTATION.md`
- Weekly test summary generation
- Performance tracking across weeks
- Trend analysis tables

### Release Tag Agent Flow
**File:** `RELEASE_TAG_AGENT_FLOW.md`
- Agent release workflow orchestration
- Component interaction diagrams
- Release process documentation

### Cost Optimization
**File:** `COST_OPTIMIZATION_SUMMARY.md`
- Runner cost optimization strategies
- Resource usage optimization
- Self-hosted runner best practices

### README Improvements
**File:** `README_IMPROVEMENTS.md`
- Documentation structure improvements
- README organization enhancements

## Troubleshooting

### Release Report Issues
**File:** `TROUBLESHOOTING_RELEASE_REPORT.md`
- Common failure scenarios
- Debug procedures
- Resolution steps

### Workflow YAML Issues
- Run: `python3 .github/scripts/validate_workflows.py`
- Check validation errors
- Fix syntax/structure issues

## Related Documentation

- **Agents:** See `.github/agents/agents_impl.md`
- **Scripts:** See `.github/scripts/scripts_impl.md`
- **Runner Cost Monitoring:** `WORKFLOW_RUNNER_COST_MONITORING.md`

---

## Latest Update: Documentation Consolidation (2026-03-08)

### Changes Applied
- Created unified workflow implementation guide
- Consolidated multiple improvement documents
- Removed redundant quickstart/readme files
- Established clear workflow categories
- Documented all workflow types and standards

### Best Practices Established
- Mandatory CICD runner group usage
- Consistent timeout configuration
- Pinned action versions for security
- Conditional execution patterns
- Cost monitoring integration

---
