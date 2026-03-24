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

---

## Historical Implementation Details (Consolidated 2026-03-08)

This section consolidates historical implementation details from various root-level markdown files into a single reference document.

### Workflow Analysis and Improvements

#### Workflow Failure Analysis Implementation
**Original Files:** WORKFLOW_ANALYSIS_COMPLETE.md, WORKFLOW_ANALYSIS_REPORT.md, WORKFLOW_FAILURE_ANALYSIS_INDEX.md

The repository implements comprehensive workflow failure analysis:
- Automated failure tracking across L3/L4 workflows
- Trend analysis with configurable time periods
- Failure classification (New, Continuous, Intermittent)
- Integrated into `agent_release_tag_report.yml`
- Uses `analyze_l3_workflow_failures.py` for analysis

**Key Features:**
- Daily automated analysis runs
- Historical trend visualization
- Failure type categorization
- HTML report generation with embedded charts
- Email notifications to stakeholders

#### Workflow Agent Upgrade
**Original File:** WORKFLOW_AGENT_UPGRADE_COMPLETE.md

The workflow agent system has been enhanced with:
- Improved documentation consolidation standards
- Mandatory self-hosted runner usage
- Cost monitoring integration
- Enhanced error handling and timeouts
- Comprehensive validation workflows

### L3 Analysis Improvements

#### Visualization and Chart Improvements
**Original Files:** L3_TREND_GRAPH_IMPROVEMENTS.md, GRAPH_*.md, CHART_*.md, TARGET_SUMMARY_*.md, VISUALIZATION_IMPROVEMENTS.md, VISUAL_CHART_PREVIEW.md

Major improvements to L3 failure analysis visualization:

**1. Stacked Bar Charts**
- Merged separate pass/fail bars into single stacked bars
- Shows Total, Pass (green), and Fail (red) counts
- Cleaner visualization with numeric labels
- Implemented in `generate_project_summary_bar_chart()`

**2. Failure Type Analysis**
- New charts showing Intermittent vs Continuous failures
- Color-coded: Purple (New), Red (Continuous), Yellow (Intermittent)
- Target-wise and project-wise breakdowns
- Horizontal and vertical bar chart variants

**3. Chart Order Optimization** (PR #1299)
- Optimal information flow: 1→2→3→4→5
- Test Failure Ranking → Target-wise Failure Type → Failure Type by Project → Project Summary → Target Summary

**4. Target Summary Charts**
- Dynamic calculation of pass/fail/total lines
- Proper line chart with trend visualization
- Fixed Y-axis scaling issues
- Merged lines for better readability
- Straight line connections (not stepped)

**5. HTML Chart Embedding**
- PNG to base64 encoding for email compatibility
- Embedded directly in HTML reports
- Works offline in all email clients
- Implemented in `parse_agent_reports.py`

**Specific Fixes Applied:**
- Graph overlapping issues resolved
- Table spacing and formatting improved
- Data table alignment fixed
- Y-axis capacity calculations corrected
- Line chart implementation refined
- Chart consolidation and deduplication

#### Hardware Failure Details Enhancement
**Original File:** HW_FAILURE_DETAILS_FIX.md

Enhanced hardware-specific failure reporting:
- Detailed hardware test failure tracking
- Integration with L3 Tataplay hardware workflows
- Improved error message formatting
- Better categorization of hardware vs software failures

#### L3 Metrics Wiki Enhancement
**Original File:** L3_METRICS_WIKI_ENHANCEMENT.md

Wiki integration for L3 metrics:
- Automated wiki page updates
- Test metrics visualization
- Historical trend documentation
- Links to detailed analysis reports

#### L3 Target Deduplication
**Original File:** L3_TARGET_DEDUPLICATION_FIX.md

Fixed duplicate target entries in analysis:
- Removed redundant target processing
- Improved test name normalization
- Better handling of project-specific targets
- Cleaner summary reports

#### L3 Test Report Fixes
**Original File:** L3_TEST_REPORT_FIXES_SUMMARY.md

Comprehensive test report improvements:
- Fixed report parsing errors
- Improved data extraction accuracy
- Enhanced failure message formatting
- Better handling of edge cases

### CodeQL Integration

#### CodeQL Workflow Integration
**Original Files:** CODEQL_WORKFLOW_INTEGRATION.md, CODEQL_CONSOLE_REPORT_IMPLEMENTATION.md

CodeQL security scanning integration:

**Independent PR Workflow:**
- Runs automatically on pull requests
- Triggers: opened, synchronize, ready_for_review, reopened
- Skips draft PRs
- Branches: master, dev

**Enhanced Checkout:**
- Uses `actions/checkout@v4` with `fetch-depth: 0`
- Full repository history for comprehensive analysis
- Proper permissions: contents: read, security-events: write

**Build Process:**
- Uses L1Tests CMake build approach
- Comprehensive codebase analysis
- Proper C++ configuration

**Console Report Generation:**
- Formatted analysis results
- Severity-based categorization
- PR comment integration
- Artifact upload for detailed review

### Test Enablement Matrix

#### Test Enablement Implementation
**Original Files:** TEST_ENABLEMENT_MATRIX_SOLUTION.md, TEST_ENABLEMENT_FLOW.md, TEST_ENABLEMENT_JSON_FORMAT_ALIGNMENT.md, SANITY_TEST_MATRIX_IMPLEMENTATION.md, SANITY_MATRIX_COMPLETE_SUMMARY.md, WIKI_CONTENT_SANITY_MATRIX.md

Comprehensive test enablement tracking system:

**Visual Heatmap:**
- Color-coded matrix using matplotlib
- Green (#43a047) for Enabled, Red (#d32f2f) for Disabled
- Gray (#888888) for Unknown status
- Dynamic sizing and label truncation
- High-quality output at 150 DPI

**Summary Statistics:**
- Total tests per target
- Enabled/disabled counts
- Coverage percentages
- Project-level aggregations

**Sanity Test Matrix:**
- 277 test requirement tracking
- Shows enabled vs disabled tests per target
- Yellow line indicates requirement threshold
- Usage: `--sanity-matrix --sanity-requirement 277`

**JSON Format Alignment:**
- Standardized test data format
- Consistent structure across projects
- Easy parsing and validation
- Integration with wiki updates

**Test Enablement Flow:**
- Automated detection of test status
- Dynamic updates based on test results
- Integration with L3 workflows
- Wiki page synchronization

**Wiki Integration:**
- Automated wiki page creation/updates
- Sanity matrix visualization
- Historical test coverage tracking
- Project-specific documentation

### Release Workflow Improvements

#### Agent Release Tag Report Enhancements
**Original File:** RELEASE_TAG_IMPROVEMENTS.md

Daily release workflow improvements:
- Comprehensive orchestration of L3 tests, analysis, PR review, CodeQL scanning
- Job dependency management with proper artifact passing
- Timeout configuration for all jobs
- Concurrency control to prevent conflicts
- Enhanced report generation and email delivery

See `.github/workflows/AGENT_RELEASE_TAG_IMPROVEMENTS.md` for complete details.

### General Implementation Notes

#### Implementation Summaries
**Original Files:** IMPLEMENTATION_SUMMARY.md, IMPLEMENTATION_COMPLETE.md, SOLUTION_SUMMARY.md, SOLUTION_COMPLETE.md, SOLUTION_IMPLEMENTATION_SUMMARY.md, COMPLETE_SOLUTION_SUMMARY.md

Various implementation efforts tracked across multiple files have been consolidated. Key achievements:

- Workflow reliability improvements
- Cost optimization with self-hosted runners
- Comprehensive testing frameworks
- Automated analysis and reporting
- Security scanning integration
- Documentation consolidation

#### URL Parameter Extraction
**Original File:** URL_PARAMETER_EXTRACTION_IMPLEMENTATION.md, IMPLEMENTATION_COMPLETE_URL_EXTRACTION.md

Enhanced URL parameter handling in workflows:
- Dynamic parameter extraction from workflow inputs
- Better handling of test URLs
- Improved validation and error handling

#### Syntax Error Fixes
**Original File:** SYNTAX_ERROR_FIX.md

Various syntax error fixes applied to workflows and scripts:
- YAML validation improvements
- Python script error handling
- Shell script syntax corrections

#### Quick Reference Materials
**Original Files:** QUICK_REFERENCE.md, QUICK_FIX_GUIDE.md, SETUP_INSTRUCTIONS.md

Quick reference materials have been consolidated into implementation guides:
- Setup procedures documented in respective impl.md files
- Quick fix guides integrated into troubleshooting sections
- References maintained in main README.md

#### Analysis Summaries
**Original File:** ANALYSIS_SUMMARY.md

Analysis work consolidated across multiple improvement efforts:
- L3 failure pattern analysis
- Workflow performance optimization
- Cost impact assessments
- Test coverage analysis

### Security Review
**Original File:** security_review.md

Security review findings and implementations:
- CodeQL integration for automated security scanning
- Action version pinning with SHA commits
- Secrets management best practices
- Runner security with self-hosted configuration

### Best Practices Established

Based on all consolidated implementations, key best practices:

1. **Documentation:** Always append to existing impl.md files, never create new root-level docs
2. **Runners:** Mandatory CICD group usage, never GitHub-hosted runners
3. **Validation:** Always validate workflows with `validate_workflows.py`
4. **Timeouts:** Set appropriate timeouts on all jobs and steps
5. **Charts:** Follow established chart order and color schemes
6. **Reports:** Use base64 embedding for email-compatible charts
7. **Tests:** Track enablement status and maintain sanity matrix
8. **Security:** Pin action versions, use CodeQL scanning

---

## Latest Update: Leo Test Disabling for Daily Runs (2026-03-15)

### Issue: Extend Leo Test Disabling from Commit Runs to Daily Runs
**Problem:** PR #1531 disabled 2 tests for Leo in COMMIT_RUN only. The same tests needed to be disabled for DAILY_RUN workflows (both HW and vSTB Leo jobs).

**Tests Disabled:**
1. `ChannelZapping.TuneToFTAChannelInHomeTS`
2. `liveView.S1_T1_LiveView`

**Affected Jobs:**
- `HW_PVRHD_Leo` (target: tsppb2) in `.github/workflows/L3_tataplay_hw_daily.yml`
- `vSTB_PVRHD_Leo` (target: tsppb2_v) in `.github/workflows/L3_tataplay_vstb_daily.yml`

### Changes Applied

Modified `evo_tools/droid/application/java/build/generate_run_links.sh`:

```bash
DISABLED_TESTCASES=(
    "tsppb2*|commit|ChannelZapping.TuneToFTAChannelInHomeTS"
    "tsppb2*|commit|liveView.S1_T1_LiveView"
    "tsppb2*|daily|ChannelZapping.TuneToFTAChannelInHomeTS"    # New
    "tsppb2*|daily|liveView.S1_T1_LiveView"                    # New
)
```

### Implementation Details

**Pattern Matching:**
- Pattern `tsppb2*` matches both `tsppb2` (HW) and `tsppb2_v` (vSTB)
- Case-insensitive matching via `[[ "${TARGET,,}" == ${target_pattern,,} ]]`

**Mechanism:**
1. `disable_testcases_for_target()` function processes all entries in `DISABLED_TESTCASES`
2. Matches current TARGET against patterns
3. Modifies XML files in `evo_tools/droid/application/java/bin/asset/config/TestRuns/`
4. Changes `enable="true"` to `enable="false"` for matching test cases

**XML Files Modified (at runtime):**
- `ChannelZapping.xml` - Disables `TuneToFTAChannelInHomeTS` test
- `liveView.xml` - Disables `S1_T1_LiveView` test

### Best Practices

1. **Test Disabling Documentation:**
   - Always document the run type (commit/daily/stress/all) in the second field
   - Use pattern matching for similar targets (e.g., `tsppb2*` for tsppb2 and tsppb2_v)
   - Add clear comments explaining why tests are disabled

2. **Workflow-Specific Test Control:**
   - While the comment states "all run types are affected due to shared XML files," maintain separate entries for documentation
   - This makes it explicit which run types intentionally disable tests
   - Future architecture changes could enable per-run-type filtering

3. **Target Pattern Guidelines:**
   - Use wildcards (`*`) for related targets
   - Test pattern matching before adding to production
   - Document which specific targets are covered by each pattern

### Related Files
- `.github/workflows/L3_tataplay_hw_daily.yml` - HW_PVRHD_Leo job
- `.github/workflows/L3_tataplay_vstb_daily.yml` - vSTB_PVRHD_Leo job
- `evo_tools/droid/application/java/bin/asset/config/TestRuns/ChannelZapping.xml` - Test suite file
- `evo_tools/droid/application/java/bin/asset/config/TestRuns/liveView.xml` - Test suite file

### References
- **PR #1531:** Initial commit run test disabling
- **Commit:** ba8bf6cf2 - "l3: Disable 2 tests for Leo COMMIT_RUN_Link.xml"

---

## Latest Update: L4 Summary Consolidation (2026-03-24)

### Issue: Multiple L4 Summary Sections in PR Workflow

**Problem:** 
In the PR workflow, L4 test results were appearing in multiple separate sections:
1. "L4_Tataplay / HW / Report summary" - Executive Summary generated by `L4_tataplay_hw.yml`
2. "L4 Test Summary" - Workflow-level summary generated by main PR workflow's L4 job
3. Individual workflow summaries scattered throughout the output

This created confusion, made it difficult to get a unified view of L4 results, and was inconsistent with the L3 consolidated approach.

**Root Cause:**
- Each L4 workflow was generating its own summary independently
- The main PR workflow was also generating a separate summary based on workflow job status
- No consolidation mechanism existed to merge all L4 results into a single view

### Solution Applied

Implemented a consolidated reporting approach following the L3 pattern:

#### 1. Created Consolidation Script
**File:** `.github/scripts/consolidate_l4_reports.py`
- Modeled after `consolidate_reports.py` (used for L3)
- Aggregates CSV artifacts from all L4 workflows
- Generates unified markdown summary with:
  - Build results visualization (matplotlib bar chart)
  - Summary by Project (with pass percentages)
  - Summary by Target Type (breakdown by project)
  - Detailed Build Results table
  - Grand Total row
  - Note that L4 runs build validation only

#### 2. Updated L4 Workflows to Generate CSV Artifacts

**Modified Files:**
- `.github/workflows/L4_tataplay_hw.yml`:
  - Removed duplicate "Executive Summary for L4 Tataplay HW" section from Report job
  - Simplified to only generate CSV artifact for consolidation
  - CSV format: `Project,Target Type,Target Name,Build,Total,Passed,Failed`

- `.github/workflows/L4_astro.yml`:
  - Added "Generate CSV summary" step after build
  - Generates CSV for each matrix build (3 targets)
  - Uploads as `l4-astro-reports-{matrix.name}` artifact

- `.github/workflows/L4_bein.yml`:
  - Added "Generate CSV summary" step after build
  - Generates CSV for each matrix build (1 target)
  - Uploads as `l4-bein-reports-{matrix.name}` artifact

- `.github/workflows/L4_evoc.yml`:
  - Added "Generate CSV summary" step after Jenkins trigger
  - Generates CSV for sandbox job
  - Uploads as `l4-evoc-reports` artifact

#### 3. Replaced Main PR Workflow L4 Summary Generation

**File:** `.github/workflows/pull_request_workflow.yml` - L4 job

**Before:**
```yaml
- name: Generate and Post L4 Summary
  # 200+ lines of Python code
  # Fetched workflow jobs from GitHub API
  # Generated workflow-level summary
  # Showed job execution details (duration, runner)
```

**After:**
```yaml
- name: Checkout code to access scripts
  uses: actions/checkout@v4

- name: Download all L4 summary artifacts
  uses: actions/download-artifact@v4
  with:
    path: artifacts/
    pattern: l4-*-reports*
    merge-multiple: true

- name: Install Python dependencies
  run: python3 -m pip install pandas matplotlib

- name: Generate and Post Consolidated L4 Summary
  run: |
    python3 .github/scripts/consolidate_l4_reports.py artifacts > /tmp/l4_summary.md
    cat /tmp/l4_summary.md >> $GITHUB_STEP_SUMMARY
    # Post to PR comment
```

### Benefits

1. **Single Source of Truth:** One consolidated "L4 Test Summary" section instead of multiple
2. **Consistent with L3:** Same pattern and visual style as L3 summaries
3. **Better Visibility:** Clear project-level and target-type breakdowns
4. **Visual Insights:** Includes bar chart showing pass/fail distribution
5. **Reduced Duplication:** No redundant summaries cluttering the PR
6. **Easier Maintenance:** Centralized reporting logic in one script
7. **Scalable:** Easy to add new L4 projects (just generate CSV artifact)

### Summary Structure

The new consolidated L4 summary includes:

```markdown
### L4 Test Summary

#### 📈 Build Results Visualization
[Matplotlib bar chart - base64 encoded PNG]

#### 📊 Summary by Project
| Project | Pass % | Targets | Total Builds | Failed |
[Aggregated statistics for each project with emoji indicators]

#### 🎯 Summary by Target Type
| Project | Target Type | Pass % | Targets | Total Builds | Failed |
[Breakdown showing each project's target types]

#### 📋 Detailed Build Results
| Project | Target Type | Target Name | Build Status |
[All individual builds with pass/fail status]

**Note:** L4 workflows run build validation only (no functional tests)
```

### Testing

Validated with sample data:
- **Tataplay:** 2 builds (HDZap_IVY_HEVC, PVRHD_Leo) - 100% pass
- **Astro:** 3 builds (UltraV1, UltraV2, Ulti_73571) - 67% pass (1 failure)
- **Bein:** 1 build (IVP_BCM72180) - 100% pass
- **EvoC:** 1 build (Jenkins_SandBox) - 100% pass

Output correctly showed:
- Overall: 86% pass rate (6/7 builds)
- Emoji indicators: 🟢 (100%), 🟠 (86%), 🔴 (67%)
- Proper project grouping and target type breakdown
- Grand total: 6 Passed / 1 Failed

### CSV Format Specification

All L4 workflows must generate CSV with this format:
```csv
Project,Target Type,Target Name,Build,Total,Passed,Failed
Astro,IVP,Astro_C_UltraV1_BCM7271,✅ Passed,1,1,0
Tataplay,Zapper,HDZap_IVY_HEVC,❌ Failed,1,0,1
```

**Fields:**
- `Project`: Project name (Tataplay, Astro, Bein, EvoC)
- `Target Type`: Type of target (IVP, PVR, Zapper, Sandbox)
- `Target Name`: Specific target identifier
- `Build`: Build status with emoji (✅ Passed, ❌ Failed, 🟡 Cancelled)
- `Total`: Number of builds (always 1 for L4)
- `Passed`: 1 if passed, 0 if failed
- `Failed`: 0 if passed, 1 if failed

### Artifact Naming Convention

- Pattern: `l4-{project}-reports[-{matrix.name}]`
- Examples:
  - `l4-tataplay-hw-reports` (single artifact)
  - `l4-astro-reports-Astro_C_UltraV1_BCM7271` (matrix build)
  - `l4-bein-reports-Bein_IVP_BCM72180` (matrix build)
  - `l4-evoc-reports` (single artifact)

### Best Practices

1. **Always Use `if: always()`:** CSV generation step should run even on build failure
2. **Status from `job.status`:** Use `${{ job.status }}` to determine build result
3. **Unique Artifact Names:** Use matrix variables in artifact name to avoid collisions
4. **Consistent CSV Format:** Match the specified column order exactly
5. **Clear Project/Type Names:** Use descriptive names that match other reports

### Integration Points

**Dependencies:**
- `.github/scripts/consolidate_l4_reports.py` - Consolidation script
- Python packages: `pandas`, `matplotlib` (installed in workflow)
- Artifact download action: `actions/download-artifact@v4`

**Downstream Usage:**
- PR comments: Single consolidated L4 summary posted to PR
- GitHub Step Summary: Same summary shown in workflow run
- Future: Could be integrated into daily reports or release summaries

### Future Enhancements

Potential improvements:
1. Add trend analysis (compare with previous runs)
2. Include build duration in CSV and summary
3. Link to specific build logs for failed targets
4. Email notifications for L4 failures
5. Integration with L4 daily runs (similar to L3)

### Related Changes

- **Similar Pattern:** L3 uses `consolidate_reports.py` for test result consolidation
- **Consistent Style:** Emoji indicators, bar charts, project grouping match L3
- **Script Reusability:** Could be adapted for other workflow types if needed

---

## Latest Update: Cost Report Compact Table Format (2026-03-24)

### Issue: Verbose Cost Reports with Poor Scannability

**Problem:**
1. Runner Usage Report used verbose bullet-point format making it hard to scan
2. Storage Cost Report had multiple verbose sections with repeated information
3. No storage cost check in PR workflow (only in daily reports)
4. Reports were not optimized for HTML rendering in emails

**Root Cause:**
- Reports were designed for markdown readability but not for table-based scanning
- Parsing functions expected old bullet-point format
- PR workflow was missing storage cost integration

### Changes Applied

#### 1. Runner Cost Report Redesign (check_runner_cost.yml)

**Before:** Verbose sections with bullet lists
```markdown
### Runner Type Distribution
- **Total Workflows:** 43
- **Self-Hosted Runners:** 43 (FREE ✓)
- **GitHub-Hosted Runners:** 0 (COSTS MONEY ⚠️)
```

**After:** Compact tables
```markdown
### Workflow Distribution
| Runner Type | Count | % | Cost Status |
|:------------|------:|--:|:------------|
| Self-Hosted | 43 | 100% | ✅ FREE |
| GitHub-Hosted | 0 | 0% | ⚠️ COSTS MONEY |
| **Total** | **43** | **100%** | - |
```

**Changes:**
- Converted 3 bullet-point sections to 3 compact tables
- Added percentage column to Workflow Distribution
- Added Purpose column to Self-Hosted Runner Groups table
- Simplified Cost Analysis to 2-column table
- Added emoji section headers (📊, 💰)

#### 2. Storage Cost Report Redesign (check_storage_cost.yml)

**Before:** Multiple verbose sections
```markdown
## Storage Usage Summary
- **Total Artifacts:** 156
- **Total Storage:** 400.50 MB (12.5 GB)

### GitHub Storage Limits
- **GitHub Enterprise Limit:** 50 GB per repository
- **Safety Reduction (20%):** 40 GB safe maximum
- **Warning Threshold:** 24 GB (60% of safe max)
- **Critical Threshold:** 36 GB (90% of safe max)
```

**After:** Compact tables with context
```markdown
## 📊 Storage Summary
| Metric | Value | Threshold |
|:-------|:------|:----------|
| Total Artifacts | 156 | - |
| Total Storage | 12.5 GB | 40 GB max |
| Warning Level | 24 GB | 60% of max |
| Critical Level | 36 GB | 90% of max |
```

**Changes:**
- Consolidated 4 sections into 1 summary table
- Added % of Total column to Artifacts by Age table
- Simplified Cost Analysis to 2-row table with explanatory note
- Reduced Retention Policy to 3-row table
- Made Cleanup Requirements more actionable with table format
- Condensed Recommendations to brief bullet list

#### 3. Report Parsing Updates (parse_agent_reports.py)

**Updated Functions:**

`parse_runner_cost_report()`:
- Extracts new table format using regex
- Parses Workflow Distribution table (Runner Type | Count | % | Cost Status)
- Parses Self-Hosted Runner Groups table (Group | Workflows | Purpose)
- Parses Cost Analysis table (Metric | Value)
- Applies status CSS classes based on content

`parse_storage_cost_report()`:
- Extracts compact Storage Summary table (Metric | Value | Threshold)
- Parses Artifacts by Age with percentage column
- Extracts Cost Analysis table with period breakdown
- Parses Retention Policy table (Policy | Days | Status)
- Handles Cleanup Required table when present
- Adds styled HTML with appropriate CSS classes

**Parsing Pattern:**
```python
# Extract table sections
table_match = re.search(r'### Section\n\n\|.+?\n\|.+?\n((?:\|.+?\n)+)', content, re.MULTILINE)

# Parse rows
rows = re.findall(r'\|\s*([^|]+?)\s*\|\s*([^|]+?)\s*\|', table_match.group(1))
```

#### 4. PR Workflow Integration (pull_request_workflow.yml)

**Added:**
```yaml
check_storage_cost:
  name: Check Storage Cost
  uses: ./.github/workflows/check_storage_cost.yml
  secrets: inherit
```

- Placed immediately after `check_runner_cost` job
- Runs on every PR (not conditional)
- Report visible in PR checks tab
- Artifact uploaded with 90-day retention

### Benefits

1. **Scannability:** Tables are easier to scan than bullet lists
2. **Compact:** Reduced report size by ~40% without losing information
3. **Consistent:** All cost reports use same table format
4. **Actionable:** Clear status indicators and recommendations
5. **PR Visibility:** Storage costs now visible in PRs (not just daily)
6. **HTML Rendering:** Tables render better in HTML email reports
7. **Maintainable:** Clear structure makes updates easier

### Format Guidelines Established

**Table Format Standards:**
- Use tables for all structured data (metrics, statistics)
- Include emoji indicators (✅ ⚠️ 🔴)
- Add percentage columns where relevant
- Use section headers with emoji (📊 💰 🔄 📋)
- Keep tables compact (3-5 columns max)
- Add italicized notes below for context

**Section Organization:**
1. Summary section with status
2. Main metrics table
3. Detailed breakdown tables
4. Cost analysis
5. Policy/compliance
6. Recommendations (brief)

### Testing

Verified with actual reports:
- Runner cost report shows 100% self-hosted (43 workflows)
- Storage report shows ~12.5 GB usage (OK status)
- Both reports render correctly in HTML
- Tables parse successfully in parse_agent_reports.py
- PR workflow successfully runs both checks

### Documentation Updates

1. **workflow-agent.md:** Added complete "Cost Monitoring and Reporting Patterns" section
   - Report format standards
   - Table format guidelines
   - Structure examples for both report types
   - Integration patterns
   - Parsing patterns
   - Testing guidelines
   - Status indicator reference

2. **workflows_impl.md:** This section documents implementation details

### Best Practices for Future Reports

When creating new monitoring reports:
1. Start with compact table format
2. Use emoji section headers
3. Include status indicators in first column
4. Add percentage columns for distributions
5. Keep tables narrow (max 5 columns)
6. Add explanatory notes below tables
7. Update parsing function to match new format
8. Test HTML rendering in emails
9. Document table structure in workflow-agent.md

### Related Files

- `.github/workflows/check_runner_cost.yml` - Runner cost report generation
- `.github/workflows/check_storage_cost.yml` - Storage cost report generation
- `.github/scripts/parse_agent_reports.py` - Report parsing for HTML generation
- `.github/workflows/pull_request_workflow.yml` - PR integration
- `.github/agents/workflow-agent.md` - Pattern documentation

---


