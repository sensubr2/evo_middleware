# Testing the Project Summary Bar Chart

This guide explains how to validate the bar chart generation without running the full L3 workflow.

## Quick Test

The easiest way to test the bar chart generation is to use the provided test script:

```bash
cd .github/scripts
python3 test_bar_chart.py
```

This will:
1. Check if matplotlib is installed
2. Create sample pass/fail data for 7 days
3. Generate a bar chart PNG file in the current directory
4. Display the file path

## Test Options

### Custom output directory
```bash
python3 test_bar_chart.py --output-dir /tmp
```

### Custom number of days
```bash
python3 test_bar_chart.py --days 10
```

### Custom start date
```bash
python3 test_bar_chart.py --start-date 2025-12-20
```

### Combined options
```bash
python3 test_bar_chart.py --days 10 --start-date 2025-12-20 --output-dir ./test_output
```

## Running the Full Script with Test Data

You can also run the full `analyze_l3_workflow_failures.py` script against real workflow data:

```bash
# Set your GitHub token
export GITHUB_TOKEN="your_github_token_here"

# Run with last 7 days of data
python3 analyze_l3_workflow_failures.py --days 7 --output test_report.md

# The bar chart will be saved as: project_summary_bar_chart_test_report.png
```

## Prerequisites

Make sure matplotlib is installed:

```bash
pip install matplotlib
```

Or install from the requirements file:

```bash
pip install -r requirements.txt
```

## Expected Output

When you run the test script, you should see:

```
================================================================================
Project Summary Bar Chart Test
================================================================================

✅ matplotlib is available

Creating sample data for 7 days starting from 2025-12-31...
  Start date: 2025-12-31
  End date: 2026-01-06

Sample data summary:
  Airtel    :  678 passed,  59 failed (92.0% pass rate)
  Bein      :  581 passed,  62 failed (90.4% pass rate)
  Beinc     :  531 passed,  59 failed (90.0% pass rate)
  Tataplay  :  846 passed,  40 failed (95.5% pass rate)

Generating bar chart: ./test_project_summary_bar_chart_20251231_120000.png
✅ Bar chart generated successfully!
   File: /path/to/test_project_summary_bar_chart_20251231_120000.png

To view the chart:
  - Open: /path/to/test_project_summary_bar_chart_20251231_120000.png
  - Or use: open/xdg-open/start depending on your OS

If the chart looks good, the implementation is working correctly!

================================================================================
Test complete!
================================================================================
```

## What to Look For

The generated PNG should show:
- Multiple subplots (one per project: Tataplay, Bein, Beinc, Airtel)
- Side-by-side bars for each day
- Green bars (#28a745) for passed tests
- Red bars (#dc3545) for failed tests
- Value labels on top of each bar
- X-axis labels showing dates in MM-DD format
- Y-axis labels showing test counts
- Title for each subplot
- Grid lines for easy reading

## Troubleshooting

### matplotlib not found
```
pip install matplotlib
```

### Permission denied
```
chmod +x test_bar_chart.py
```

### Import errors
Make sure you're running from the `.github/scripts` directory:
```bash
cd .github/scripts
python3 test_bar_chart.py
```

## Integration with Workflows

The bar chart is automatically generated when:
1. The `agent_release_tag_report.yml` workflow runs
2. The `analyze_l3_workflow_failures.py` script is executed with an `--output` parameter

The graph is saved in the same directory as the markdown report with the filename pattern:
```
project_summary_bar_chart_{report_name}.png
```

And referenced in the markdown report as:
```markdown
![Project Summary Bar Chart](project_summary_bar_chart_{report_name}.png)
```
