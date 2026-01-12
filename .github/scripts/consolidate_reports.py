import sys
import os
import json
import pandas as pd
from pathlib import Path
from collections import defaultdict
import base64
from io import BytesIO

# Try to import matplotlib for graph generation
try:
    import matplotlib
    matplotlib.use('Agg')  # Use non-interactive backend
    import matplotlib.pyplot as plt
    MATPLOTLIB_AVAILABLE = True
except ImportError:
    MATPLOTLIB_AVAILABLE = False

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
    
    if pass_pct == 100:
        return "🟢"  # Green circle - perfect
    elif pass_pct >= 75:
        return "🟡"  # Yellow circle - good
    else:
        return "🔴"  # Red circle - needs attention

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

def generate_project_summary_graph(agg_by_project):
    """
    Generates a bar chart showing pass/fail distribution for each project.
    Returns base64-encoded PNG image string for embedding in markdown.
    
    Args:
        agg_by_project: Dictionary with project statistics
        
    Returns:
        Base64-encoded image string or None if matplotlib is not available
    """
    if not MATPLOTLIB_AVAILABLE:
        return None
    
    # Prepare data for plotting
    projects = sorted(agg_by_project.keys())
    passed_counts = [agg_by_project[p]['Passed'] for p in projects]
    failed_counts = [agg_by_project[p]['Failed'] for p in projects]
    
    # Create figure and axis
    fig, ax = plt.subplots(figsize=(12, 6))
    
    # Set the width of bars and positions
    bar_width = 0.6
    x_pos = range(len(projects))
    
    # Create stacked bars
    bars_pass = ax.bar(x_pos, passed_counts, bar_width, label='Passed', color='#28a745')
    bars_fail = ax.bar(x_pos, failed_counts, bar_width, bottom=passed_counts, label='Failed', color='#dc3545')
    
    # Customize the plot
    ax.set_xlabel('Project', fontsize=12, fontweight='bold')
    ax.set_ylabel('Number of Tests', fontsize=12, fontweight='bold')
    ax.set_title('L3 Test Results by Project', fontsize=14, fontweight='bold', pad=20)
    ax.set_xticks(x_pos)
    ax.set_xticklabels(projects, rotation=45, ha='right')
    ax.legend(loc='upper right')
    ax.grid(axis='y', alpha=0.3, linestyle='--')
    
    # Add value labels on bars
    for i, project in enumerate(projects):
        total = passed_counts[i] + failed_counts[i]
        if total > 0:
            # Label for passed tests
            if passed_counts[i] > 0:
                ax.text(i, passed_counts[i]/2, str(passed_counts[i]), 
                       ha='center', va='center', fontweight='bold', color='white')
            # Label for failed tests
            if failed_counts[i] > 0:
                ax.text(i, passed_counts[i] + failed_counts[i]/2, str(failed_counts[i]), 
                       ha='center', va='center', fontweight='bold', color='white')
            # Total label on top
            ax.text(i, total, str(total), ha='center', va='bottom', fontweight='bold')
    
    # Adjust layout to prevent label cutoff
    plt.tight_layout()
    
    # Convert plot to base64 string
    buffer = BytesIO()
    plt.savefig(buffer, format='png', dpi=100, bbox_inches='tight')
    buffer.seek(0)
    image_base64 = base64.b64encode(buffer.read()).decode()
    plt.close(fig)
    
    return image_base64

def main(artifacts_dir):
    """Finds all summary CSVs, consolidates them, and prints a new markdown table."""
    all_dfs = []
    
    # Load test enablement stats if available
    test_enablement_stats = None
    try:
        # Try to load test enablement stats from the NFS path
        nfs_path = os.environ.get('NFS_PATH', '')
        if nfs_path:
            stats_file = Path(nfs_path) / "summaries" / "test_enablement_stats.json"
            if stats_file.exists():
                with open(stats_file, 'r') as f:
                    test_enablement_stats = json.load(f)
                print(f"Loaded test enablement stats from {stats_file}", file=sys.stderr)
    except Exception as e:
        print(f"Warning: Could not load test enablement stats: {e}", file=sys.stderr)
    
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
    numeric_cols = ['Total', 'Failed']
    for col in numeric_cols:
        combined_df[col] = pd.to_numeric(combined_df[col], errors='coerce').fillna(0).astype(int)
    
    # Calculate Passed column if it doesn't exist (for backward compatibility during transition)
    if 'Passed' not in combined_df.columns:
        combined_df['Passed'] = combined_df['Total'] - combined_df['Failed']
    else:
        combined_df['Passed'] = pd.to_numeric(combined_df['Passed'], errors='coerce').fillna(0).astype(int)
    
    # Check if Build column exists, if not add it with default value
    if 'Build' not in combined_df.columns:
        combined_df['Build'] = '-'
    
    # Add Enabled and Disabled columns from test enablement stats if available
    if test_enablement_stats and 'targets' in test_enablement_stats:
        def get_enabled_count(target_name):
            # Try to find matching target in stats
            # The target name in L3 results may not exactly match the target name in enablement matrix
            # So we'll try different matching strategies
            for target_key, target_data in test_enablement_stats['targets'].items():
                # Direct match
                if target_key == target_name:
                    return target_data['enabled']
                # Case insensitive match
                if target_key.lower() == target_name.lower():
                    return target_data['enabled']
                # Partial match (target name contains the key or vice versa)
                if target_key.lower() in target_name.lower() or target_name.lower() in target_key.lower():
                    return target_data['enabled']
            # No match found
            return '-'
        
        def get_disabled_count(target_name):
            # Try to find matching target in stats
            # The target name in L3 results may not exactly match the target name in enablement matrix
            # So we'll try different matching strategies
            for target_key, target_data in test_enablement_stats['targets'].items():
                # Direct match
                if target_key == target_name:
                    return target_data['disabled']
                # Case insensitive match
                if target_key.lower() == target_name.lower():
                    return target_data['disabled']
                # Partial match (target name contains the key or vice versa)
                if target_key.lower() in target_name.lower() or target_name.lower() in target_key.lower():
                    return target_data['disabled']
            # No match found
            return '-'
        
        combined_df['Disabled'] = combined_df['Target Name'].apply(get_disabled_count)
        combined_df['Enabled'] = combined_df['Target Name'].apply(get_enabled_count)
    else:
        # If no test enablement stats available, set to '-'
        combined_df['Disabled'] = '-'
        combined_df['Enabled'] = '-'

    # Sort the data for grouped display
    combined_df.sort_values(by=['Project', 'Target Type', 'Target Name'], inplace=True)

    # Calculate Grand Total
    grand_total = {
        'Total': combined_df['Total'].sum(),
        'Passed': combined_df['Passed'].sum(),
        'Failed': combined_df['Failed'].sum()
    }
    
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

    # Generate project summary graph
    graph_base64 = generate_project_summary_graph(agg_by_project)
    if graph_base64:
        markdown_lines.extend([
            "#### 📈 Test Results Visualization",
            "",
            f"![L3 Test Results by Project](data:image/png;base64,{graph_base64})",
            "",
            "---",
            ""
        ])

    # --- Generate Summary by Project ---
    markdown_lines.extend([
        "#### 📊 Summary by Project",
        "",
        "| Project | Pass % | Targets | Total Tests | Failed |",
        "|:--------|-------:|--------:|------------:|-------:|"
    ])
    
    # Add Total row first
    total_targets = sum(data['targets'] for data in agg_by_project.values())
    total_emoji = get_status_emoji(pass_pct, grand_total['Total'])
    total_line = (f"| {total_emoji} **Total** | {pass_pct}% | {total_targets} | {grand_total['Total']} | "
                  f"{grand_total['Failed']} |")
    markdown_lines.append(total_line)
    
    # Then add individual projects
    for project in sorted(agg_by_project.keys()):
        data = agg_by_project[project]
        proj_pass_pct = round((data['Passed'] / data['Total']) * 100) if data['Total'] > 0 else 0
        emoji = get_status_emoji(proj_pass_pct, data['Total'])
        line = (f"| {emoji} **{project}** | {proj_pass_pct}% | {data['targets']} | {data['Total']} | "
                f"{data['Failed']} |")
        markdown_lines.append(line)
    
    markdown_lines.append("")

    # --- Generate Summary by Target Type with Project breakdown ---
    markdown_lines.extend([
        "#### 🎯 Summary by Target Type",
        "",
        "| Project | Target Type | Pass % | Targets | Total Tests | Failed |",
        "|:--------|:------------|-------:|--------:|------------:|-------:|"
    ])
    
    for project in sorted(agg_by_project_type.keys()):
        for target_type in sorted(agg_by_project_type[project].keys()):
            data = agg_by_project_type[project][target_type]
            type_pass_pct = round((data['Passed'] / data['Total']) * 100) if data['Total'] > 0 else 0
            emoji = get_status_emoji(type_pass_pct, data['Total'])
            line = (f"| **{project}** | {emoji} {target_type} | {type_pass_pct}% | {data['targets']} | {data['Total']} | "
                    f"{data['Failed']} |")
            markdown_lines.append(line)
    
    markdown_lines.extend(["", "---", ""])

    # Check if Test column exists (new combined format)
    has_test_column = 'Test' in combined_df.columns
    
    # --- Generate detailed results table ---
    markdown_lines.extend([
        "#### 📋 Detailed Results",
        "",
        "| Project | Target Type | Target Name | Build | Test | Disabled | Enabled | Total | Failed | Failure Details |",
        "|:---|:---|:---|:---|:---|---:|---:|---:|---:|:---|"
    ])
    
    last_project, last_target_type = "", ""
    for _, row in combined_df.iterrows():
        project, target_type = row['Project'], row['Target Type']
        
        display_project = f"**{project}**" if project != last_project else ""
        display_target_type = target_type if (target_type != last_target_type or project != last_project) else ""
        
        build_state = row.get('Build', '-')
        test_info = row.get('Test', '-')
        disabled_count = row.get('Disabled', '-')
        enabled_count = row.get('Enabled', '-')
        failure_details = row.get('Failure Details', '-')
        formatted_failure_details = format_failure_details(failure_details)

        line = (f"| {display_project} | {display_target_type} | {row['Target Name']} | {build_state} | "
                f"{test_info} | {disabled_count} | {enabled_count} | {row['Total']} | {row['Failed']} | "
                f"{formatted_failure_details} |")
        markdown_lines.append(line)
        
        last_project, last_target_type = project, target_type

    # Add Grand Total row
    total_line = (f"| **Grand Total** | | | | | | | **{grand_total['Total']}** | "
                  f"**{grand_total['Failed']}** | |")
    markdown_lines.append(total_line)

    print("\n".join(markdown_lines))

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("Usage: python consolidate_reports.py <artifacts_directory>", file=sys.stderr)
        sys.exit(1)
    
    main(sys.argv[1])