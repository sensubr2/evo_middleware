#!/usr/bin/env python3
"""
Consolidate L4 test reports from multiple CSV files into a single markdown summary.
Similar to consolidate_reports.py but tailored for L4 build-only workflows.
"""

import sys
import os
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

def get_status_emoji(pass_pct):
    """
    Returns an emoji based on pass percentage.
    
    Args:
        pass_pct: Pass percentage (0-100)
        
    Returns:
        Emoji string representing the status
    """
    if pass_pct == 100:
        return "🟢"  # Green circle - perfect
    elif pass_pct >= 95:
        return "🟡"  # Yellow circle - good
    elif pass_pct >= 80:
        return "🟠"  # Orange circle - concerning
    else:
        return "🔴"  # Red circle - needs attention

def generate_project_summary_graph(agg_by_project):
    """
    Generates a bar chart showing build pass/fail distribution for each project.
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
    ax.set_ylabel('Number of Builds', fontsize=12, fontweight='bold')
    ax.set_title('L4 Build Results by Project', fontsize=14, fontweight='bold', pad=20)
    ax.set_xticks(x_pos)
    ax.set_xticklabels(projects, rotation=45, ha='right')
    ax.legend(loc='upper right')
    ax.grid(axis='y', alpha=0.3, linestyle='--')
    
    # Add value labels on bars
    for i, project in enumerate(projects):
        total = passed_counts[i] + failed_counts[i]
        if total > 0:
            # Label for passed builds
            if passed_counts[i] > 0:
                ax.text(i, passed_counts[i]/2, str(passed_counts[i]), 
                       ha='center', va='center', fontweight='bold', color='white')
            # Label for failed builds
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
    """Finds all L4 summary CSVs, consolidates them, and prints a markdown table."""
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
        print("### L4 Test Summary")
        print("")
        print("No L4 build results found.")
        return

    # Combine all dataframes
    combined_df = pd.concat(all_dfs, ignore_index=True)
    
    # Remove duplicates - keep the row with valid Build status if available
    combined_df['Build_sort'] = combined_df['Build'].apply(lambda x: 0 if pd.isna(x) or str(x).lower() == 'nan' else 1)
    combined_df = combined_df.sort_values('Build_sort', ascending=False)
    
    # Drop duplicates based on Project, Target Type, and Target Name
    combined_df = combined_df.drop_duplicates(subset=['Project', 'Target Type', 'Target Name'], keep='first')
    combined_df = combined_df.drop(columns=['Build_sort'])

    # Ensure numeric types
    numeric_cols = ['Total', 'Failed', 'Passed']
    for col in numeric_cols:
        if col in combined_df.columns:
            combined_df[col] = pd.to_numeric(combined_df[col], errors='coerce').fillna(0).astype(int)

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

    markdown_lines = ["### L4 Test Summary", ""]

    # Generate project summary graph
    graph_base64 = generate_project_summary_graph(agg_by_project)
    if graph_base64:
        markdown_lines.extend([
            "#### 📈 Build Results Visualization",
            "",
            f"![L4 Build Results by Project](data:image/png;base64,{graph_base64})",
            "",
            "---",
            ""
        ])

    # --- Generate Summary by Project ---
    markdown_lines.extend([
        "#### 📊 Summary by Project",
        "",
        "| Project | Status | Pass % | Targets | Passed | Failed |",
        "|:--------|:-------|-------:|--------:|-------:|-------:|"
    ])
    
    # Add Total row first
    total_targets = sum(data['targets'] for data in agg_by_project.values())
    total_emoji = get_status_emoji(pass_pct)
    total_line = (f"| {total_emoji} **Total** | {pass_pct}% pass | {pass_pct}% | {total_targets} | "
                  f"{grand_total['Passed']} | {grand_total['Failed']} |")
    markdown_lines.append(total_line)
    
    # Then add individual projects
    for project in sorted(agg_by_project.keys()):
        data = agg_by_project[project]
        proj_pass_pct = round((data['Passed'] / data['Total']) * 100) if data['Total'] > 0 else 0
        emoji = get_status_emoji(proj_pass_pct)
        status_text = f"{proj_pass_pct}% pass" if data['Total'] > 0 else "No data"
        line = (f"| {emoji} **{project}** | {status_text} | {proj_pass_pct}% | {data['targets']} | "
                f"{data['Passed']} | {data['Failed']} |")
        markdown_lines.append(line)
    
    markdown_lines.append("")

    # --- Generate Summary by Target Type with Project breakdown ---
    markdown_lines.extend([
        "#### 🎯 Summary by Target Type",
        "",
        "| Project | Target Type | Status | Pass % | Targets | Passed | Failed |",
        "|:--------|:------------|:-------|-------:|--------:|-------:|-------:|"
    ])
    
    for project in sorted(agg_by_project_type.keys()):
        for target_type in sorted(agg_by_project_type[project].keys()):
            data = agg_by_project_type[project][target_type]
            type_pass_pct = round((data['Passed'] / data['Total']) * 100) if data['Total'] > 0 else 0
            emoji = get_status_emoji(type_pass_pct)
            status_text = f"{type_pass_pct}% pass" if data['Total'] > 0 else "No data"
            line = (f"| **{project}** | {emoji} {target_type} | {status_text} | {type_pass_pct}% | {data['targets']} | "
                    f"{data['Passed']} | {data['Failed']} |")
            markdown_lines.append(line)
    
    markdown_lines.extend(["", "---", ""])

    # --- Generate detailed results table ---
    markdown_lines.extend([
        "#### 📋 Detailed Build Results",
        "",
        "| Project | Target Type | Target Name | Build Status | Result |",
        "|:--------|:------------|:------------|:-------------|:-------|"
    ])
    
    last_project, last_target_type = "", ""
    for _, row in combined_df.iterrows():
        project, target_type = row['Project'], row['Target Type']
        
        display_project = f"**{project}**" if project != last_project else ""
        display_target_type = target_type if (target_type != last_target_type or project != last_project) else ""
        
        build_state = row.get('Build', '-')
        
        # Determine result text based on build state
        if 'Passed' in str(build_state):
            result_text = "✅ Success"
        elif 'Failed' in str(build_state):
            result_text = "❌ Failure"
        elif 'Cancelled' in str(build_state):
            result_text = "🟡 Cancelled"
        else:
            result_text = "❓ Unknown"

        line = (f"| {display_project} | {display_target_type} | {row['Target Name']} | {build_state} | {result_text} |")
        markdown_lines.append(line)
        
        last_project, last_target_type = project, target_type

    # Add Grand Total row
    total_line = (f"| **Grand Total** | | | | **{grand_total['Passed']}** Passed / **{grand_total['Failed']}** Failed |")
    markdown_lines.append(total_line)
    
    markdown_lines.extend(["", "**Note:** L4 workflows run build validation only (no functional tests)", ""])

    print("\n".join(markdown_lines))

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("Usage: python consolidate_l4_reports.py <artifacts_directory>", file=sys.stderr)
        sys.exit(1)
    
    main(sys.argv[1])
