import sys
import pandas as pd
from pathlib import Path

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

    # Ensure numeric types
    numeric_cols = ['Total', 'Passed', 'Failed', 'Errors']
    for col in numeric_cols:
        combined_df[col] = pd.to_numeric(combined_df[col], errors='coerce').fillna(0).astype(int)

    # Sort the data for grouped display
    combined_df.sort_values(by=['Project', 'Target Type', 'Target Name'], inplace=True)

    # Calculate Grand Total
    grand_total = combined_df[numeric_cols].sum()
    
    # Calculate total percentages
    if grand_total['Total'] > 0:
        pass_pct = round((grand_total['Passed'] / grand_total['Total']) * 100)
        # Fail % is based on Failures only, not Failures + Errors
        fail_pct = round((grand_total['Failed'] / grand_total['Total']) * 100) 
    else:
        pass_pct = 0
        fail_pct = 0

    # --- Generate the new markdown table ---
    markdown_lines = [
        "### Consolidated L3 Test Summary",
        "| Project | Target Type | Target Name | Total | Passed | Failed | Errors | Pass % | Fail % |",
        "|:---|:---|:---|---:|---:|---:|---:|---:|---:|"
    ]
    
    last_project, last_target_type = "", ""
    for _, row in combined_df.iterrows():
        project, target_type = row['Project'], row['Target Type']
        
        display_project = f"**{project}**" if project != last_project else ""
        display_target_type = target_type if (target_type != last_target_type or project != last_project) else ""
        
        # Recalculate percentages for display
        row_pass_pct = round(float(row['Pass %'].strip('%'))) if isinstance(row['Pass %'], str) else round(row['Pass %'])
        row_fail_pct = round(float(row['Fail %'].strip('%'))) if isinstance(row['Fail %'], str) else round(row['Fail %'])

        line = (f"| {display_project} | {display_target_type} | {row['Target Name']} | "
                f"{row['Total']} | {row['Passed']} | {row['Failed']} | {row['Errors']} | "
                f"{row_pass_pct}% | {row_fail_pct}% |")
        markdown_lines.append(line)
        
        last_project, last_target_type = project, target_type

    # Add Grand Total row
    total_line = (f"| **Grand Total** | | | **{grand_total['Total']}** | "
                  f"**{grand_total['Passed']}** | **{grand_total['Failed']}** | "
                  f"**{grand_total['Errors']}** | **{pass_pct}%** | **{fail_pct}%** |")
    markdown_lines.append(total_line)

    print("\n".join(markdown_lines))

if __name__ == "__main__":
    if len(sys.argv) != 2:
        print("Usage: python consolidate_reports.py <artifacts_directory>", file=sys.stderr)
        sys.exit(1)
    main(sys.argv[1])