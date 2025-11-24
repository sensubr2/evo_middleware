import sys
import os
import csv
import xml.etree.ElementTree as ET
from pathlib import Path
from collections import defaultdict

def format_duration(duration_ms):
    """Formats duration in milliseconds to human-readable format (HH:MM:SS)."""
    if duration_ms is None or duration_ms == 0:
        return "00:00:00"
    
    seconds = duration_ms // 1000
    hours = seconds // 3600
    minutes = (seconds % 3600) // 60
    secs = seconds % 60
    
    return f"{hours:02d}:{minutes:02d}:{secs:02d}"

def parse_droidstream(file_path):
    """Parses DroidStreamFile.xml to get summary stats, handling multiple formats."""
    try:
        tree = ET.parse(file_path)
        root = tree.getroot()

        # Find the EndSummary element, which might not be the root
        end_summary = root.find('.//EndSummary')
        if end_summary is None:
            # Fallback for older formats where the root might be EndSummary
            if root.tag == 'EndSummary':
                end_summary = root
            else:
                print(f"Warning: <EndSummary> tag not found in {file_path}.")
                return None

        # --- Try Format 1: Child elements (e.g., <Total>150</Total>) ---
        total_elem = end_summary.find('Total')
        if total_elem is not None:
            total = int(total_elem.text or '0')
            passed = int(end_summary.find('Pass').text or '0')
            failed = int(end_summary.find('Fail').text or '0')
            errors = int(end_summary.find('Errors').text or '0')
            # Try to get duration from child element
            duration_elem = end_summary.find('TotalExecutionTime')
            duration_ms = int(duration_elem.text or '0') if duration_elem is not None else 0
            return {'total': total, 'passed': passed, 'failed': failed, 'errors': errors, 'duration_ms': duration_ms}

        # --- Try Format 2: Attributes (e.g., <EndSummary TotalTestCaseCount="34">) ---
        if 'TotalTestCaseCount' in end_summary.attrib:
            total = int(end_summary.get('TotalTestCaseCount', '0'))
            passed = int(end_summary.get('TotalPassCount', '0'))
            failed = int(end_summary.get('TotalFailCount', '0'))
            errors = int(end_summary.get('TotalErrorCount', '0'))
            # Get duration from attribute
            duration_ms = int(end_summary.get('TotalExecutionTime', '0'))
            return {'total': total, 'passed': passed, 'failed': failed, 'errors': errors, 'duration_ms': duration_ms}
        
        print(f"Warning: Could not find recognizable summary data in <EndSummary> tag in {file_path}.")
        return None

    except (ET.ParseError, FileNotFoundError, AttributeError, ValueError) as e:
        print(f"Warning: Could not parse {file_path}. Error: {e}")
        return None

def calculate_percentages(stats):
    """Calculates pass and fail percentages as floats."""
    if stats['total'] == 0:
        return 0.0, 0.0
    
    pass_rate = (stats['passed'] / stats['total']) * 100
    fail_rate = (stats['failed'] / stats['total']) * 100
    return pass_rate, fail_rate

def get_status_emoji(pass_pct):
    """Returns an emoji based on pass percentage."""
    if pass_pct >= 95:
        return "🟢"  # Green circle - excellent
    elif pass_pct >= 80:
        return "🟡"  # Yellow circle - good
    elif pass_pct >= 60:
        return "🟠"  # Orange circle - concerning
    else:
        return "🔴"  # Red circle - critical

def main(results_dir, output_csv, project_name, target_type):
    """Main function to generate summary tables."""
    try:
        target_dirs = [d for d in Path(results_dir).iterdir() if d.is_dir()]
    except FileNotFoundError:
        target_dirs = []

    if not target_dirs:
        print(f"Warning: No target directories found in '{results_dir}'.")
        with open('summary.md', 'w') as md_file:
            md_file.write("### No test results found to generate a summary.\n")
        return

    targets_info = [{'Project': project_name, 'Target Type': target_type, 'Target Name': d.name} for d in target_dirs]
    all_stats = [{'Total': 0, 'Passed': 0, 'Failed': 0, 'Errors': 0, 'Pass %': 0.0, 'Fail %': 0.0, 'Test Duration': '00:00:00', **info} for info in targets_info]

    for i, target_info in enumerate(targets_info):
        xml_file = Path(results_dir) / target_info['Target Name'] / 'DroidStreamFile.xml'
        if xml_file.exists():
            stats = parse_droidstream(xml_file)
            if stats:
                pass_percent, fail_percent = calculate_percentages(stats)
                duration_formatted = format_duration(stats.get('duration_ms', 0))
                all_stats[i].update({'Total': stats['total'], 'Passed': stats['passed'], 'Failed': stats['failed'], 'Errors': stats['errors'], 'Pass %': pass_percent, 'Fail %': fail_percent, 'Test Duration': duration_formatted})

    headers = ['Project', 'Target Type', 'Target Name', 'Total', 'Test Duration', 'Passed', 'Failed', 'Errors', 'Pass %', 'Fail %']
    with open(output_csv, 'w', newline='') as csv_file:
        writer = csv.DictWriter(csv_file, fieldnames=headers)
        writer.writeheader()
        csv_stats = [{**row, 'Pass %': f"{row['Pass %']:.2f}%", 'Fail %': f"{row['Fail %']:.2f}%"} for row in all_stats]
        writer.writerows(csv_stats)

    grand_total_stats = {'total': sum(s['Total'] for s in all_stats), 'passed': sum(s['Passed'] for s in all_stats), 'failed': sum(s['Failed'] for s in all_stats), 'errors': sum(s['Errors'] for s in all_stats)}
    grand_total_pass_pct, grand_total_fail_pct = calculate_percentages(grand_total_stats)
    
    # Calculate error percentage
    error_pct = (grand_total_stats['errors'] / grand_total_stats['total'] * 100) if grand_total_stats['total'] > 0 else 0.0
    
    # Get status emoji
    status_emoji = get_status_emoji(grand_total_pass_pct)

    with open('summary.md', 'w') as md_file:
        # Write Executive Summary
        md_file.write(f"### {status_emoji} Summary for {project_name}\n\n")
        md_file.write(f"#### Executive Summary\n\n")
        md_file.write(f"- **Overall Status:** {status_emoji} {round(grand_total_pass_pct)}% Pass Rate\n")
        md_file.write(f"- **Total Targets Tested:** {len(all_stats)}\n")
        md_file.write(f"- **Total Test Cases:** {grand_total_stats['total']}\n")
        md_file.write(f"- **Passed:** ✅ {grand_total_stats['passed']} ({round(grand_total_pass_pct)}%)\n")
        md_file.write(f"- **Failed:** ❌ {grand_total_stats['failed']} ({round(grand_total_fail_pct)}%)\n")
        md_file.write(f"- **Errors:** ⚠️ {grand_total_stats['errors']} ({round(error_pct)}%)\n\n")
        md_file.write("---\n\n")
        
        # Write Detailed Summary
        md_file.write(f"#### Detailed Results\n\n")
        md_file.write("| " + " | ".join(headers) + " |\n")
        md_file.write("|:---|:---|:---|---:|---:|---:|---:|---:|---:|---:|\n")

        all_stats.sort(key=lambda x: (x['Project'], x['Target Type'], x['Target Name']))
        last_project, last_target_type = "", ""
        for row in all_stats:
            project, target_type_val = row['Project'], row['Target Type']
            display_project = f"**{project}**" if project != last_project else ""
            display_target_type = target_type_val if (target_type_val != last_target_type or project != last_project) else ""
            line = (f"| {display_project} | {display_target_type} | {row['Target Name']} | "
                    f"{row['Total']} | {row['Test Duration']} | {row['Passed']} | {row['Failed']} | {row['Errors']} | "
                    f"{round(row['Pass %'])}% | {round(row['Fail %'])}% |")
            md_file.write(line + "\n")
            last_project, last_target_type = project, target_type_val

        total_line = (f"| **Grand Total** | | | **{grand_total_stats['total']}** | "
                      f"**-** | **{grand_total_stats['passed']}** | **{grand_total_stats['failed']}** | "
                      f"**{grand_total_stats['errors']}** | **{round(grand_total_pass_pct)}%** | "
                      f"**{round(grand_total_fail_pct)}%** |")
        md_file.write(total_line + "\n")
        
        md_file.write("\n\n")
        md_file.write("#### Aggregated Summary by Target Type\n\n")
        agg_headers = ['Target Type', 'Total Targets', 'Total', 'Passed', 'Failed', 'Pass %', 'Fail %']
        md_file.write("| " + " | ".join(agg_headers) + " |\n")
        md_file.write("|:---|---:|---:|---:|---:|---:|---:|\n")

        agg_by_type = defaultdict(lambda: defaultdict(int))
        for row in all_stats:
            ttype = row['Target Type']
            agg_by_type[ttype]['Total Targets'] += 1
            agg_by_type[ttype]['Total'] += row['Total']
            agg_by_type[ttype]['Passed'] += row['Passed']
            agg_by_type[ttype]['Failed'] += row['Failed']

        for ttype, data in sorted(agg_by_type.items()):
            pass_pct, fail_pct = calculate_percentages({'total': data['Total'], 'passed': data['Passed'], 'failed': data['Failed']})
            emoji = get_status_emoji(pass_pct)
            line = (f"| {emoji} {ttype} | {data['Total Targets']} | {data['Total']} | {data['Passed']} | "
                    f"{data['Failed']} | {round(pass_pct)}% | {round(fail_pct)}% |")
            md_file.write(line + "\n")

        agg_total_line = (f"| **Total** | **{len(all_stats)}** | **{grand_total_stats['total']}** | "
                          f"**{grand_total_stats['passed']}** | **{grand_total_stats['failed']}** | "
                          f"**{round(grand_total_pass_pct)}%** | **{round(grand_total_fail_pct)}%** |")
        md_file.write(agg_total_line + "\n")

if __name__ == "__main__":
    if len(sys.argv) < 3:
        print("Usage: python generate_summary.py <results_dir> <output_csv> [<project_name>] [<target_type>]")
        sys.exit(1)
    
    results_dir = sys.argv[1]
    output_csv = sys.argv[2]
    project_name = sys.argv[3] if len(sys.argv) > 3 else "Test Summary"
    target_type = sys.argv[4] if len(sys.argv) > 4 else "General"
    
    main(results_dir, output_csv, project_name, target_type)