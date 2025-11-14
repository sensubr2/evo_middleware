# Nightly PR Analysis Reports

This directory contains automated nightly analysis of merged PRs.

The analysis job runs every day at **8 PM IST (2:30 PM UTC)** and generates reports for all PRs merged in the last 24 hours.

## What's in this directory

### Analysis Reports
- `analysis_YYYY-MM-DD.md` - Daily analysis reports showing all merged PRs categorized by type
- Each report includes PR details, changed files, and links to the PRs

### Example Files
- `EXAMPLE_analysis_2025-11-14.md` - Example of what a daily analysis report looks like
- `EXAMPLE_L1_CHANGELOG.md` - Example of auto-generated L1 test changelog
- `EXAMPLE_SOURCE_CHANGELOG.md` - Example of auto-generated source code changelog

## How it works

The nightly job:
1. Fetches all PRs merged in the last 24 hours (8 PM IST to 8 PM IST)
2. Categorizes changes into:
   - Workflow Updates
   - L1 Test Changes
   - L3 Test Changes
   - Documentation Changes
   - Source Code Changes
3. Generates a detailed report in this directory
4. Updates relevant CHANGELOG.md files in the codebase:
   - `evo_tools/L1Tests/docs/CHANGELOG.md` for L1 test changes
   - `evo_tools/droid/docs/CHANGELOG.md` for L3 test changes
   - `<component>/docs/CHANGELOG.md` for source code changes (per component)

## Reports

*Reports will appear here after the first nightly run*

## More Information

See [README_NIGHTLY_ANALYSIS.md](../README_NIGHTLY_ANALYSIS.md) for complete documentation on the nightly analysis job.
