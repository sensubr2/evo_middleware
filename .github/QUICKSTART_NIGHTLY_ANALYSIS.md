# DocAgent - Quick Start Guide

## What is this?

An automated job that runs every night at **8 PM IST** to verify that merged PRs with L1/L3 test changes include proper documentation in the required format.

## What does it do?

### 1. Checks for Documentation
For every PR merged in the last 24 hours:
- 🧪 **L1 Test Changes** - Verifies `evo_tools/L1Tests/docs/L1_testcases_summary.rst` is updated
- 🧪 **L3 Test Changes** - Verifies documentation in `evo_tools/droid/docs/` is included
- ⚠️  **Flags PRs** that modify tests but don't include documentation
- ❌ **Flags PRs** with documentation that doesn't follow proper format

### 2. Verifies Format
**L1 Documentation (Strict RST Format):**
- Must be in RST (reStructuredText) format
- Must include `.. list-table::` directive
- Must have proper headers (=== or ---)
- Must include test count and summary

**L3 Documentation:**
- Markdown or text format accepted
- Must have clear structure/headings
- Must be substantial (>50 chars)
- Must describe tests and usage

### 3. Generates Reports
Creates verification reports in `.github/nightly_analysis/`:
- Shows PRs missing documentation
- Shows PRs with format issues
- Shows PRs with verified documentation
- Provides action items for each issue

## How it helps

✅ **Prevents missing documentation** - Catches PRs without docs
✅ **Enforces format standards** - Ensures L1 RST compliance
✅ **Immediate feedback** - Daily reports on documentation quality
✅ **Reduces review burden** - Automated first-pass verification
✅ **Maintains quality** - Consistent documentation across team

## What if my PR is flagged?

### ⚠️  Missing Documentation

**For L1 Tests:**
1. Update `evo_tools/L1Tests/docs/L1_testcases_summary.rst`
2. Follow the existing RST format
3. Add entry with test file name, count, and summary
4. Use `.. list-table::` directive

**Example:**
```rst
Component L1 Test cases Summary
-------------------------------------------------------

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Cases File Summary
   * - my_new_test.cpp
     - 15
     - Tests for new feature X covering init, error handling, and cleanup
```

**For L3 Tests:**
1. Create/update documentation in `evo_tools/droid/docs/`
2. Use markdown format
3. Include test description and usage
4. Add meaningful content (>50 chars)

### ❌ Format Issues

**L1 RST Format Problems:**
- Missing `.. list-table::` directive → Add it
- Missing headers → Use === or --- underlines
- Missing test count → Add column with count
- Not in RST format → Convert to RST

**L3 Format Problems:**
- Too short → Add more description
- No structure → Add headings
- Missing content → Describe tests properly

## Where to find results?

### Daily Reports
📁 `.github/nightly_analysis/docagent_report_YYYY-MM-DD.md`

### Workflow Status
Actions → DocAgent → View latest run

## Manual Trigger

Need to check your PR now?

1. Go to **Actions** → **DocAgent**
2. Click **Run workflow**
3. Select branch
4. Click **Run workflow**

The workflow will exit with error (❌) if issues are found.

## Schedule

**Runs**: Daily at 8 PM IST (2:30 PM UTC)
**Checks**: PRs merged from yesterday 8 PM to today 8 PM
**Reports**: Saved to `.github/nightly_analysis/`
**Exit**: Error code 1 if issues found (fails workflow)

## Key Points

🎯 **Only checks L1/L3 test changes** - Other changes are skipped
🎯 **If PR has docs, we verify format** - Format must be correct
🎯 **If PR has no docs, we flag it** - Documentation is required
🎯 **Follows existing formats** - L1 uses RST, L3 uses Markdown
🎯 **Daily automated check** - No manual tracking needed

## L1 Documentation Standard

**File**: `evo_tools/L1Tests/docs/L1_testcases_summary.rst`

**Format**: RST (reStructuredText)

**Use AI**: As mentioned in `README.txt`, use Gemini or GitHub Copilot with metaprompts to generate/update the documentation

**Required Elements**:
```rst
Component L1 Test cases Summary
-------------------------------------------------------

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Cases File Summary
```

## Questions?

See full documentation: [README_NIGHTLY_ANALYSIS.md](./.github/README_NIGHTLY_ANALYSIS.md)

## Technical Details

- **Language**: Python 3.8+
- **Dependencies**: `requests`, `pytz`
- **API**: GitHub REST API v3
- **Timeout**: 30 seconds per request
- **Error Handling**: Graceful recovery from failures
- **Security**: Token from environment only
