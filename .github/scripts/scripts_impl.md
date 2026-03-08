# Scripts Implementation Guide

This document consolidates all implementation details, improvements, and best practices for automation scripts in the evo_middleware repository.

---

## Overview

The `.github/scripts/` directory contains Python scripts for workflow automation, analysis, and reporting. These scripts support CI/CD pipelines, failure analysis, report generation, and cost monitoring.

## Script Categories

### 1. Workflow Validation
- **validate_workflows.py** - YAML workflow validation
- **Purpose:** Ensure workflow files are syntactically correct
- **Usage:** `python3 validate_workflows.py [--pattern "L4*.yml"] [--file file.yml]`

### 2. L3 Failure Analysis
- **analyze_l3_workflow_failures.py** - Comprehensive L3 failure analysis
- **Purpose:** Analyze test failures with trend analysis and classification
- **Features:**
  - Failure classification (New, Continuous, Intermittent)
  - Chart generation (bar charts, line charts)
  - Markdown and HTML report generation
  - Historical trend analysis
- **Usage:** `python3 analyze_l3_workflow_failures.py --days 7 --workflow L3_DailyRun.yml`
- **Documentation:** `README_L3_FAILURE_ANALYSIS.md`

### 3. Report Generation
- **parse_agent_reports.py** - Convert markdown to HTML with embedded charts
- **Purpose:** Generate email-friendly HTML reports
- **Features:**
  - PNG to base64 encoding
  - Chart embedding
  - HTML styling
- **Usage:** `python3 parse_agent_reports.py --input report.md --output report.html`

- **send_email_report.py** - Email delivery
- **Purpose:** Send HTML reports via SMTP
- **Features:**
  - TLS/SSL support
  - Multiple recipients
  - Attachment support
- **Usage:** `python3 send_email_report.py --html-file report.html --subject "Report" --recipients email@example.com`

### 4. PR Analysis
- **pr_analysis.py** - Pull request analysis
- **Purpose:** Analyze PR patterns and metrics
- **Documentation:** `README_PR_ANALYSIS.md`

### 5. Agent Usage Tracking
- **agent_usage_tracking.py** - Track agent usage in PRs
- **Purpose:** Analyze GitHub Copilot agent adoption
- **Features:**
  - Agent type categorization
  - Conversation metrics
  - Token usage estimation
  - Merge timeline analysis

### 6. Workflow Summary
- **workflow_summary_generator.py** - Generate workflow summaries
- **Purpose:** Create comprehensive workflow status reports
- **Documentation:** `README_WORKFLOW_SUMMARY.md`

### 7. Test Reference
- **generate_test_reference.py** - Generate test documentation
- **Purpose:** Create test reference documentation
- **Documentation:** `README_TEST_REFERENCE.md`

### 8. Wiki Management
- **delete_wiki_pages.py** - Delete obsolete wiki pages
- **Purpose:** Clean up wiki content
- **Documentation:** `DELETE_WIKI_PAGES_GUIDE.md`

- **wiki_cleanup.py** - Wiki maintenance
- **Documentation:** `WIKI_CLEANUP_README.md`

- **upload_graph_to_wiki.py** - Upload graphs to wiki
- **Purpose:** Update wiki with generated graphs

### 9. Documentation Generation
- **generate_component_docs.py** - Generate component documentation
- **Purpose:** Auto-generate API and component docs
- **Documentation:** `DOC_GENERATOR_INTEGRATION.md`

### 10. Cost Monitoring
- **check_runner_cost.py** - Check workflow runner costs
- **Purpose:** Detect GitHub-hosted runner usage
- **Features:**
  - Scan all workflow files
  - Identify cost-incurring runners
  - Generate cost reports
- **Usage:** `python3 check_runner_cost.py`

## Script Standards

### Python Version
- Python 3.8+ required
- Use type hints where appropriate
- Follow PEP 8 style guidelines

### Dependencies
- **requests** - HTTP requests to GitHub API
- **PyYAML** - YAML parsing
- **matplotlib** - Chart generation
- **Pillow** - Image processing
- **beautifulsoup4** - HTML parsing (if needed)

### Error Handling
```python
try:
    # Script logic
except Exception as e:
    print(f"Error: {e}", file=sys.stderr)
    sys.exit(1)
```

### Logging
- Use clear, descriptive messages
- Include timestamps for long-running operations
- Log to stdout for normal output, stderr for errors

### Configuration
- Use command-line arguments for flexibility
- Provide sensible defaults
- Document all options in `--help`

## Chart Generation

### Standard Chart Types
1. **Project Summary** - Vertical stacked bar (Pass/Fail)
2. **Test Failure Ranking** - Horizontal stacked bar
3. **Failure Type Analysis** - Vertical grouped bar
4. **Target-wise Failure Type** - Horizontal stacked bar
5. **Target Summary** - Vertical stacked per project
6. **Target Line Chart** - Multi-line trends

### Color Scheme
- **Pass:** #28a745 (green)
- **Fail:** #dc3545 (red)
- **New:** #9b59b6 (purple)
- **Continuous:** #dc3545 (red)
- **Intermittent:** #ffc107 (yellow)

### Chart Configuration
```python
import matplotlib.pyplot as plt

plt.figure(figsize=(12, 8))
plt.bar(x_data, y_data, color='#28a745')
plt.title('Chart Title', fontsize=14, fontweight='bold')
plt.xlabel('X Label', fontsize=12)
plt.ylabel('Y Label', fontsize=12)
plt.tight_layout()
plt.savefig('chart.png', dpi=150, bbox_inches='tight')
plt.close()
```

## Report Formats

### Markdown
- Primary format for GitHub artifacts
- Human-readable
- Supports tables and code blocks

### HTML
- Email-friendly format
- Embedded charts (base64)
- Styled for readability

### PNG
- Chart images
- Embedded in HTML reports
- Stored as artifacts

## Integration with Workflows

### Workflow Call Pattern
```yaml
- name: Run Analysis
  run: |
    python3 .github/scripts/analyze_l3_workflow_failures.py \
      --days 7 \
      --workflow L3_DailyRun.yml \
      --output-dir reports/

- name: Generate HTML Report
  run: |
    python3 .github/scripts/parse_agent_reports.py \
      --input reports/analysis.md \
      --output reports/analysis.html

- name: Send Email
  run: |
    python3 .github/scripts/send_email_report.py \
      --html-file reports/analysis.html \
      --subject "L3 Analysis Report" \
      --recipients team@example.com
```

### Artifact Upload
```yaml
- name: Upload Reports
  uses: actions/upload-artifact@v3
  with:
    name: analysis-reports
    path: reports/
    retention-days: 30
```

## L3 Failure Analysis Details

### Failure Classification

**Three-tier classification system:**

1. **New Failures (Purple #9b59b6)**
   - First occurrence in analysis period
   - Latest run failed, all previous runs passed
   - High priority for investigation

2. **Continuous Failures (Red #dc3545)**
   - ≥3 consecutive failures OR ≥80% failure rate
   - Persistent issues requiring immediate attention
   - Critical priority

3. **Intermittent Failures (Yellow #ffc107)**
   - All other failure patterns
   - Flaky tests, environment issues
   - Medium priority

### Analysis Levels

1. **Executive Summary**
   - Total runs analyzed
   - Continuous vs intermittent counts
   - Time period

2. **Project-Level Analysis**
   - Failures per project (Tataplay, Bein, Airtel)
   - Breakdown by failure type
   - Trend analysis

3. **Target-Level Analysis**
   - Individual test details
   - Run-by-run history
   - Failure classification per test

### Chart Order (PR #1299)
1. Test Failure Ranking
2. Target-wise Failure Type
3. Failure Type by Project
4. Project Summary
5. Target Summary

**Important:** Must match in both `analyze_l3_workflow_failures.py` and `parse_agent_reports.py`

### Usage Example
```bash
# Analyze last 7 days
python3 .github/scripts/analyze_l3_workflow_failures.py \
  --days 7 \
  --workflow L3_DailyRun.yml \
  --top-tests 20

# Analyze with sanity matrix
python3 .github/scripts/analyze_l3_workflow_failures.py \
  --days 7 \
  --sanity-matrix \
  --sanity-requirement 277
```

## Agent Scripts Analysis

### Script Interactions
**Documentation:** `AGENT_SCRIPTS_ANALYSIS.md`

Scripts interact in pipelines:
1. **Analysis** → `analyze_l3_workflow_failures.py`
2. **Conversion** → `parse_agent_reports.py`
3. **Delivery** → `send_email_report.py`

### Example Output
**Documentation:** `EXAMPLE_OUTPUT.md`
- Sample report formats
- Chart examples
- Email templates

## Best Practices

### 1. Script Design
- Single responsibility principle
- Clear input/output
- Comprehensive error handling
- Helpful usage messages

### 2. Performance
- Minimize API calls
- Cache results when appropriate
- Use efficient data structures
- Optimize chart generation

### 3. Maintainability
- Clear variable names
- Logical function organization
- Inline comments for complex logic
- Update documentation with changes

### 4. Security
- Never hardcode credentials
- Use environment variables for secrets
- Validate all inputs
- Handle file paths safely

### 5. Testing
- Test with sample data
- Validate output formats
- Check error conditions
- Verify chart generation

## Troubleshooting

### Common Issues

1. **Import Errors**
   ```bash
   pip3 install -r requirements.txt
   ```

2. **Chart Generation Failures**
   - Check matplotlib backend
   - Verify data format
   - Ensure output directory exists

3. **API Rate Limits**
   - Use authentication tokens
   - Implement retry logic
   - Cache responses

4. **Email Delivery Issues**
   - Verify SMTP settings
   - Check TLS/SSL configuration
   - Validate recipient addresses

## Related Documentation

- **Workflows:** See `.github/workflows/workflows_impl.md`
- **Agents:** See `.github/agents/agents_impl.md`

---

## Latest Update: Scripts Documentation Consolidation (2026-03-08)

### Changes Applied
- Created unified scripts implementation guide
- Consolidated script documentation
- Documented all script categories
- Established script standards and best practices
- Clarified L3 failure analysis details

### Key Improvements
- Clear script categorization
- Comprehensive usage examples
- Integration patterns documented
- Best practices established
- Troubleshooting guidance added

---

---

## Historical Implementation Details (Consolidated 2026-03-08)

This section consolidates historical implementation details related to scripts from various root-level markdown files.

### L3 Analysis Script Improvements

The L3 failure analysis scripts have undergone extensive improvements documented across multiple files. All improvements are now integrated into `analyze_l3_workflow_failures.py`.

**Chart Generation Enhancements:**
- Stacked bar charts for project summaries
- Failure type classification charts (New/Continuous/Intermittent)
- Target summary charts with trend lines
- Test failure ranking visualizations
- All charts use consistent color scheme: Pass #28a745, Fail #dc3545, New #9b59b6, Continuous #dc3545, Intermittent #ffc107

**HTML Report Generation:**
- PNG to base64 conversion for email compatibility
- Embedded charts in HTML reports
- Enhanced styling and formatting
- Multi-section reports with navigation
- Implemented in `parse_agent_reports.py`

**Analysis Features:**
- Configurable time periods (7-30 days default)
- Three-tier failure classification
- Project and target-level analysis
- Historical trend tracking
- Sanity test matrix visualization

### Test Enablement Scripts

Test enablement tracking and matrix generation scripts:
- Automated test status detection
- JSON format validation and alignment
- Heatmap generation with matplotlib
- Wiki content integration
- Summary statistics calculation

### Email Report Delivery

Enhanced email delivery script (`send_email_report.py`):
- TLS/SSL support (ports 587/465)
- Multiple recipient handling
- HTML content with embedded images
- Secure credential management via GitHub Secrets
- Graceful error handling and fallback

### Script Standards

All scripts follow these standards:
- Python 3.8+ compatibility
- Type hints where applicable
- Comprehensive error handling
- Logging for debugging
- Command-line argument parsing
- Requirements.txt for dependencies
- Documentation strings

---

