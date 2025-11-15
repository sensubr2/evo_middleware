# DocAgent - Documentation Verification

## Overview

DocAgent is an automated workflow that runs every day at 8 PM IST (2:30 PM UTC) to verify documentation for merged Pull Requests. It focuses on L1 and L3 test changes to ensure proper documentation is included and follows the required format.

## What It Does

### 1. **PR Verification**
DocAgent analyzes merged PRs from the last 24-hour window (8 PM IST to 8 PM IST) and:
- Identifies PRs with L1 test changes (`evo_tools/L1Tests/`)
- Identifies PRs with L3 test changes (`evo_tools/droid/`, L3 CI scripts)
- Checks if documentation is included in the PR
- Verifies documentation format compliance

### 2. **Documentation Requirements**

#### For L1 Test Changes:
**Required Documentation Format:**
- Must update `evo_tools/L1Tests/docs/L1_testcases_summary.rst`
- Must follow **RST (reStructuredText) format**
- Must include:
  - Proper RST headers with underlines (=== or ---)
  - `.. list-table::` directive for test case tables
  - Test case count and summary
  - Component sections with proper structure

**Example Format:**
```rst
Component L1 Test cases Summary
-------------------------------------------------------

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Cases File Summary
   * - test_example.cpp
     - 10
     - Test suite description
```

#### For L3 Test Changes:
**Required Documentation Format:**
- Must include documentation in `evo_tools/droid/docs/` or test-specific docs
- Markdown or text format accepted
- Must include:
  - Proper headings/structure
  - Test description
  - Usage information
  - Minimum 50 characters of meaningful content

### 3. **Verification Logic**

**If PR has L1/L3 test changes WITHOUT documentation:**
- ⚠️  Issue raised: "Missing Documentation"
- PR is flagged in the report
- Action required to add documentation

**If PR has L1/L3 test changes WITH documentation:**
- ✅ Documentation format is verified
- L1: Checks for RST format compliance
- L3: Checks for proper structure
- If format is valid: PR passes verification
- If format is invalid: Issue raised with specific problem

**If PR has no L1/L3 test changes:**
- ℹ️  Skipped - No verification needed

## Reports Generated

### Daily Report Format
Located at: `.github/nightly_analysis/docagent_report_YYYY-MM-DD.md`

```markdown
# DocAgent Report

## Summary
- ⚠️  PRs with Missing Documentation: X
- ❌ PRs with Format Issues: X
- ✅ PRs with Verified Documentation: X
- ℹ️  PRs without L1/L3 Changes: X

## ⚠️  PRs with Missing Documentation
### PR #XXX: Title
**🚨 ACTION REQUIRED:** This PR modified test files but did not update documentation.

**Expected Documentation:**
- Update evo_tools/L1Tests/docs/L1_testcases_summary.rst with new test cases
- Follow RST format with list-table structure
```

## Schedule

- **Automatic Run**: Every day at 8 PM IST (2:30 PM UTC)
- **Manual Trigger**: Can be triggered manually from GitHub Actions UI

## Workflow File

Located at: `.github/workflows/agent_overnight_doc_generation.yml`

Renamed to: **DocAgent**

## Verification Script

Located at: `.github/scripts/analyze_merged_prs.py`

The script:
- Uses GitHub API to fetch merged PRs in 24-hour IST window
- Categorizes file changes (L1 tests, L1 docs, L3 tests, L3 docs, other)
- Verifies documentation presence
- Validates format compliance
- Generates detailed verification report
- **Exit code 1** if issues found (to mark workflow as failed)

## Key Features

✅ **Automated verification** - Runs daily without manual intervention
✅ **Format compliance** - Ensures L1 RST and L3 docs follow standards
✅ **Missing doc detection** - Flags PRs without required documentation
✅ **Detailed reporting** - Clear action items for each issue
✅ **Per-category verification** - Different rules for L1 vs L3

## Benefits

### For Developers
✅ Immediate feedback on documentation requirements
✅ Clear format guidelines and examples
✅ Prevents documentation debt

### For Reviewers
✅ Automated first-pass verification
✅ Consistent documentation standards
✅ Reduced review time

### For Project
✅ Maintains documentation quality
✅ Complete test documentation
✅ Format consistency across team

## Manual Execution

To run verification manually:

1. Go to Actions tab in GitHub
2. Select "DocAgent" workflow
3. Click "Run workflow"
4. Select branch and click "Run workflow"

Or run locally:
```bash
export GITHUB_TOKEN=<your-token>
export GITHUB_REPOSITORY=synamedia-evo-sw/evo_middleware
python .github/scripts/analyze_merged_prs.py
```

## Exit Codes

- **0**: All PRs have proper documentation
- **1**: One or more PRs have documentation issues (workflow marked as failed)

## Requirements

- Python 3.8+
- Dependencies: `requests`, `pytz`
- GitHub token with `pull-requests:read` permissions
- Repository access to verify file contents

## Troubleshooting

### No PRs Found
- Check if any PRs with L1/L3 changes were merged in the 24-hour window
- Verify the time zone calculation (IST = UTC+5:30)

### False Positives
- Ensure L1 documentation follows exact RST format
- Verify file paths match expected patterns
- Check that documentation files are in correct directories

### Format Verification Issues
- L1: Must use RST format with proper directives
- L3: Must have headings and meaningful content
- Files must be readable and properly encoded

## Documentation Standards

### L1 Tests
**File**: `evo_tools/L1Tests/docs/L1_testcases_summary.rst`
**Format**: RST (reStructuredText)
**Required Elements**:
- Section headers with underlines
- `.. list-table::` directives
- Test count column
- Test summary column
- Proper indentation

**Verification AI Tool**: Use Gemini or GitHub Copilot with metaprompts to generate/update RST documentation

### L3 Tests
**Location**: `evo_tools/droid/docs/` or test-specific directories
**Format**: Markdown or text
**Required Elements**:
- Clear headings
- Test description
- Usage instructions
- Minimum substantive content

## Future Enhancements

Possible improvements:
- Integration with PR review comments
- Automatic documentation template generation
- Links to documentation style guides
- Metrics on documentation compliance over time
- Slack/Teams notifications for issues

