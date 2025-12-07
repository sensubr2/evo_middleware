import sys
import pandas as pd
from pathlib import Path
from collections import defaultdict

def get_status_emoji(pass_pct, total_tests=None):
    """
    Returns an emoji based on pass percentage.
    
    Args:
        pass_pct: Pass percentage (0-100)
        total_tests: Total number of tests (if 0 or None, indicates tests didn't run)
        
    Returns:
        Emoji string representing the status
    """
    # If no tests ran (total is 0 or None), return gray circle for "Not Run"
    if total_tests is not None and total_tests == 0:
        return "⚪"  # Gray/White circle - tests not run
    
    if pass_pct >= 95:
        return "🟢"  # Green circle - excellent
    elif pass_pct >= 80:
        return "🟡"  # Yellow circle - good
    elif pass_pct >= 60:
        return "🟠"  # Orange circle - concerning
    else:
        return "🔴"  # Red circle - critical

def format_failure_details(failure_details):
    """
    Formats failure details with numbering and line breaks.
    Converts semicolon-separated failure items into a numbered list.
    
    Args:
        failure_details: String containing failure details separated by semicolons
        
    Returns:
        Formatted string with HTML line breaks and numbering
    """
    # Handle NaN, None, or non-string values
    if pd.isna(failure_details) or not failure_details or str(failure_details) in ['-', 'N/A', 'Build failed', 'Cancelled', 'nan']:
        return str(failure_details) if not pd.isna(failure_details) else '-'
    
    # Convert to string if not already
    failure_details_str = str(failure_details)
    
    # Split by semicolon and filter out empty strings
    failures = [f.strip() for f in failure_details_str.split(';') if f.strip()]
    
    if not failures:
        return failure_details_str
    
    # Format each failure with numbering and HTML line breaks
    formatted_items = [f"{i+1}. {failure}" for i, failure in enumerate(failures)]
    return '<br>'.join(formatted_items)

def format_duration(duration_ms):
    """
    Formats duration in milliseconds to human-readable format (HH:MM:SS).
    Note: Currently workflows format duration before writing to CSV, 
    but this function provides fallback formatting if raw milliseconds are encountered.
    """
    if duration_ms is None or duration_ms == 0 or duration_ms == '-':
        return "00:00:00"
    
    try:
        duration_ms = int(duration_ms)
    except (ValueError, TypeError):
        return "00:00:00"
    
    seconds = duration_ms // 1000
    hours = seconds // 3600
    minutes = (seconds % 3600) // 60
    secs = seconds % 60
    
    return f"{hours:02d}:{minutes:02d}:{secs:02d}"

def main(artifacts_dir):
    """Finds all summary CSVs, consolidates them, and prints a new markdown table."""
    all_dfs = []
    
    # Find and parse all summary CSV files
    for csv_file in Path(artifacts_dir).rglob('*.csv'):
        try:
            df = pd.read_csv(csv_file)
            # Filter out the total rows from individual reports to avoid double-counting
            df = df[~df['Project'].str.contains('Total', na=False)]
            all_dfs.append(df)
        except Exception as e:
            print(f"Warning: Could not process {csv_file}. Error: {e}", file=sys.stderr)

    if not all_dfs:
        print("### No summary CSV data found to consolidate.")
        return

    # Combine all dataframes
    combined_df = pd.concat(all_dfs, ignore_index=True)
    
    # Remove duplicates - keep the row with valid Build status if available
    # Sort by Build column to prioritize rows with non-null/non-nan Build values
    combined_df['Build_sort'] = combined_df['Build'].apply(lambda x: 0 if pd.isna(x) or str(x).lower() == 'nan' else 1)
    combined_df = combined_df.sort_values('Build_sort', ascending=False)
    
    # Drop duplicates based on Project, Target Type, and Target Name, keeping first (best Build value)
    combined_df = combined_df.drop_duplicates(subset=['Project', 'Target Type', 'Target Name'], keep='first')
    combined_df = combined_df.drop(columns=['Build_sort'])


    # Ensure numeric types
    numeric_cols = ['Total', 'Passed', 'Failed']
    for col in numeric_cols:
        combined_df[col] = pd.to_numeric(combined_df[col], errors='coerce').fillna(0).astype(int)
    
    # Check if Build column exists, if not add it with default value
    if 'Build' not in combined_df.columns:
        combined_df['Build'] = '-'

    # Sort the data for grouped display
    combined_df.sort_values(by=['Project', 'Target Type', 'Target Name'], inplace=True)

    # Calculate Grand Total
    grand_total = combined_df[numeric_cols].sum()
    
    # Calculate total percentages
    if grand_total['Total'] > 0:
        pass_pct = round((grand_total['Passed'] / grand_total['Total']) * 100)
    else:
        pass_pct = 0

    # Calculate aggregated statistics by project and target type
    agg_by_project = defaultdict(lambda: {'targets': 0, 'Total': 0, 'Passed': 0, 'Failed': 0})
    agg_by_type = defaultdict(lambda: {'targets': 0, 'Total': 0, 'Passed': 0, 'Failed': 0})
    agg_by_project_type = defaultdict(lambda: defaultdict(lambda: {'targets': 0, 'Total': 0, 'Passed': 0, 'Failed': 0}))
    
    for _, row in combined_df.iterrows():
        project = row['Project']
        target_type = row['Target Type']
        
        agg_by_project[project]['targets'] += 1
        agg_by_project[project]['Total'] += row['Total']
        agg_by_project[project]['Passed'] += row['Passed']
        agg_by_project[project]['Failed'] += row['Failed']
        
        agg_by_type[target_type]['targets'] += 1
        agg_by_type[target_type]['Total'] += row['Total']
        agg_by_type[target_type]['Passed'] += row['Passed']
        agg_by_type[target_type]['Failed'] += row['Failed']
        
        # Aggregate by project and target type combination
        agg_by_project_type[project][target_type]['targets'] += 1
        agg_by_project_type[project][target_type]['Total'] += row['Total']
        agg_by_project_type[project][target_type]['Passed'] += row['Passed']
        agg_by_project_type[project][target_type]['Failed'] += row['Failed']

    markdown_lines = ["### Consolidated L3 Test Summary", ""]

    # --- Generate Summary by Project ---
    markdown_lines.extend([
        "#### 📊 Summary by Project",
        "",
        "| Project | Targets | Total Tests | Passed | Failed | Pass % |",
        "|:--------|--------:|------------:|-------:|-------:|-------:|"
    ])
    
    for project in sorted(agg_by_project.keys()):
        data = agg_by_project[project]
        proj_pass_pct = round((data['Passed'] / data['Total']) * 100) if data['Total'] > 0 else 0
        emoji = get_status_emoji(proj_pass_pct, data['Total'])
        line = (f"| {emoji} **{project}** | {data['targets']} | {data['Total']} | "
                f"{data['Passed']} | {data['Failed']} | {proj_pass_pct}% |")
        markdown_lines.append(line)
    
    markdown_lines.append("")

    # --- Generate Summary by Target Type with Project breakdown ---
    markdown_lines.extend([
        "#### 🎯 Summary by Target Type",
        "",
        "| Project | Target Type | Targets | Total Tests | Passed | Failed | Pass % |",
        "|:--------|:------------|--------:|------------:|-------:|-------:|-------:|"
    ])
    
    for project in sorted(agg_by_project_type.keys()):
        for target_type in sorted(agg_by_project_type[project].keys()):
            data = agg_by_project_type[project][target_type]
            type_pass_pct = round((data['Passed'] / data['Total']) * 100) if data['Total'] > 0 else 0
            emoji = get_status_emoji(type_pass_pct, data['Total'])
            line = (f"| **{project}** | {emoji} {target_type} | {data['targets']} | {data['Total']} | "
                    f"{data['Passed']} | {data['Failed']} | {type_pass_pct}% |")
            markdown_lines.append(line)
    
    markdown_lines.extend(["", "---", ""])

    # Check if Test Duration and Build Duration columns exist in the data
    has_test_duration = 'Test Duration' in combined_df.columns
    has_build_duration = 'Build Duration' in combined_df.columns
    
    # --- Generate detailed results table ---
    if has_build_duration and has_test_duration:
        markdown_lines.extend([
            "#### 📋 Detailed Results",
            "",
            "| Project | Target Type | Target Name | Build | Build Duration | Test Duration | Total | Passed | Failed | Pass % | Status | Failure Details |",
            "|:---|:---|:---|:---|---:|---:|---:|---:|---:|---:|:---:|:---|"
        ])
    elif has_test_duration:
        markdown_lines.extend([
            "#### 📋 Detailed Results",
            "",
            "| Project | Target Type | Target Name | Build | Test Duration | Total | Passed | Failed | Pass % | Status | Failure Details |",
            "|:---|:---|:---|:---|---:|---:|---:|---:|---:|:---:|:---|"
        ])
    else:
        markdown_lines.extend([
            "#### 📋 Detailed Results",
            "",
            "| Project | Target Type | Target Name | Build | Total | Passed | Failed | Pass % | Status | Failure Details |",
            "|:---|:---|:---|:---|---:|---:|---:|---:|:---:|:---|"
        ])
    
    last_project, last_target_type = "", ""
    for _, row in combined_df.iterrows():
        project, target_type = row['Project'], row['Target Type']
        
        display_project = f"**{project}**" if project != last_project else ""
        display_target_type = target_type if (target_type != last_target_type or project != last_project) else ""
        
        # Recalculate percentages for display
        row_pass_pct = round(float(row['Pass %'].strip('%'))) if isinstance(row['Pass %'], str) else round(row['Pass %'])
        
        # Get status emoji for this row
        total_tests = int(row['Total'])
        status_emoji = get_status_emoji(row_pass_pct, total_tests)
        
        build_state = row.get('Build', '-')
        build_duration = row.get('Build Duration', '-') if has_build_duration else None
        test_duration = row.get('Test Duration', '-') if has_test_duration else None
        failure_details = row.get('Failure Details', '-')
        formatted_failure_details = format_failure_details(failure_details)

        if has_build_duration and has_test_duration:
            line = (f"| {display_project} | {display_target_type} | {row['Target Name']} | {build_state} | "
                    f"{build_duration} | {test_duration} | {row['Total']} | {row['Passed']} | {row['Failed']} | "
                    f"{row_pass_pct}% | {status_emoji} | {formatted_failure_details} |")
        elif has_test_duration:
            line = (f"| {display_project} | {display_target_type} | {row['Target Name']} | {build_state} | "
                    f"{test_duration} | {row['Total']} | {row['Passed']} | {row['Failed']} | "
                    f"{row_pass_pct}% | {status_emoji} | {formatted_failure_details} |")
        else:
            line = (f"| {display_project} | {display_target_type} | {row['Target Name']} | {build_state} | "
                    f"{row['Total']} | {row['Passed']} | {row['Failed']} | "
                    f"{row_pass_pct}% | {status_emoji} | {formatted_failure_details} |")
        markdown_lines.append(line)
        
        last_project, last_target_type = project, target_type

    # Add Grand Total row
    if has_build_duration and has_test_duration:
        total_line = (f"| **Grand Total** | | | | **-** | **-** | **{grand_total['Total']}** | "
                      f"**{grand_total['Passed']}** | **{grand_total['Failed']}** | "
                      f"**{pass_pct}%** | | |")
    elif has_test_duration:
        total_line = (f"| **Grand Total** | | | | **-** | **{grand_total['Total']}** | "
                      f"**{grand_total['Passed']}** | **{grand_total['Failed']}** | "
                      f"**{pass_pct}%** | | |")
    else:
        total_line = (f"| **Grand Total** | | | | **{grand_total['Total']}** | "
                      f"**{grand_total['Passed']}** | **{grand_total['Failed']}** | "
                      f"**{pass_pct}%** | | |")
    markdown_lines.append(total_line)

    print("\n".join(markdown_lines))

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("Usage: python consolidate_reports.py <artifacts_directory>", file=sys.stderr)
        sys.exit(1)
    
    main(sys.argv[1])