#!/usr/bin/env python3
"""
Update the wiki page with daily test run results.
This script adds or updates a section in the wiki page for each day's test run.
"""

import os
import re
import sys
from datetime import datetime

def update_wiki_page(report_date, run_id, image_dir):
    """
    Update the wiki page with a new section for the given date.
    If a section for this date already exists, it will be updated.
    
    Args:
        report_date: Date in YYYY-MM-DD format
        run_id: GitHub Actions run ID
        image_dir: Directory containing the PNG images
    """
    WIKI_PAGE = "evo_mw-matrics-L3.md"
    SECTION_MARKER = "<!-- AUTO-GENERATED DAILY RUNS - DO NOT EDIT BELOW THIS LINE -->"
    DATE_DIR = f"images/l3-metrics/{report_date}"
    RUN_TIME = datetime.utcnow().strftime('%Y-%m-%d %H:%M:%S UTC')
    REPORT_BASENAME = report_date.replace("-", "")
    
    # Initialize the wiki page if it doesn't exist or doesn't have the marker
    if not os.path.exists(WIKI_PAGE):
        print(f"⚠️ Wiki page {WIKI_PAGE} does not exist")
        return False
    
    with open(WIKI_PAGE, 'r') as f:
        content = f.read()
    
    if SECTION_MARKER not in content:
        print("Initializing wiki page with auto-update section...")
        content += '\n\n---\n\n'
        content += '## 📅 Daily Test Run Results\n\n'
        content += f'{SECTION_MARKER}\n\n'
    
    # Create the new section content for this run
    section_content = f'''### {report_date} (Run #{run_id})

_Last Updated: {RUN_TIME}_

'''
    
    # Collect all chart files by project
    project_charts = {}
    if os.path.exists(image_dir):
        all_files = os.listdir(image_dir)
        
        # Collect sanity test matrices by project
        for chart_file in all_files:
            if chart_file.startswith('sanity_test_matrix_') and chart_file.endswith('.png'):
                project_name = chart_file.replace('sanity_test_matrix_', '').replace('.png', '')
                if project_name not in project_charts:
                    project_charts[project_name] = {}
                project_charts[project_name]['sanity'] = chart_file
        
        # Collect target summary line charts by project
        for chart_file in all_files:
            if chart_file.startswith('target_summary_line_chart_') and chart_file.endswith('.png'):
                project_name = chart_file.replace('target_summary_line_chart_', '').replace('.png', '')
                if project_name not in project_charts:
                    project_charts[project_name] = {}
                project_charts[project_name]['target_summary'] = chart_file
        
        # Collect target pass count line charts by project
        for chart_file in all_files:
            if chart_file.startswith('target_pass_count_line_chart_') and chart_file.endswith('.png'):
                project_name = chart_file.replace('target_pass_count_line_chart_', '').replace('.png', '')
                if project_name not in project_charts:
                    project_charts[project_name] = {}
                project_charts[project_name]['target_pass_count'] = chart_file
    
    # Project-specific sections with all their charts
    # Project order: Tataplay, Bein, Airtel, Bein-c
    project_order = ['Tataplay', 'Bein', 'Airtel', 'Bein-c']
    
    for project_name in project_order:
        if project_name in project_charts:
            charts = project_charts[project_name]
            
            # Add project section header
            section_content += f'\n#### 📊 {project_name} Project\n\n'
            
            # Add Sanity Test Matrix
            if 'sanity' in charts:
                section_content += f'**Sanity Test Matrix:**  \n'
                section_content += f'![Sanity Matrix - {project_name}]({DATE_DIR}/{charts["sanity"]})\n\n'
            
            # Add Target Summary Line Chart (one per page for better visibility)
            if 'target_summary' in charts:
                section_content += f'**Target Summary Line Chart:**  \n'
                section_content += f'![Target Summary - {project_name}]({DATE_DIR}/{charts["target_summary"]})\n\n'
            
            # Add Target Pass Count Trend Line Chart
            if 'target_pass_count' in charts:
                section_content += f'**Target Pass Count Trend Line Chart:**  \n'
                section_content += f'![Target Pass Count - {project_name}]({DATE_DIR}/{charts["target_pass_count"]})\n\n'
    
    # Handle any projects not in the standard order
    for project_name in sorted(project_charts.keys()):
        if project_name not in project_order:
            charts = project_charts[project_name]
            
            section_content += f'\n#### 📊 {project_name} Project\n\n'
            
            if 'sanity' in charts:
                section_content += f'**Sanity Test Matrix:**  \n'
                section_content += f'![Sanity Matrix - {project_name}]({DATE_DIR}/{charts["sanity"]})\n\n'
            
            if 'target_summary' in charts:
                section_content += f'**Target Summary Line Chart:**  \n'
                section_content += f'![Target Summary - {project_name}]({DATE_DIR}/{charts["target_summary"]})\n\n'
            
            if 'target_pass_count' in charts:
                section_content += f'**Target Pass Count Trend Line Chart:**  \n'
                section_content += f'![Target Pass Count - {project_name}]({DATE_DIR}/{charts["target_pass_count"]})\n\n'
    
    section_content += '\n---\n\n'
    
    # Check if section for this date already exists
    date_pattern = f'### {re.escape(report_date)} \\(Run #\\d+\\)'
    if re.search(date_pattern, content):
        print(f"  → Updating existing section for {report_date}")
        # Remove old section for this date (from ### date to next --- or end)
        pattern = f'### {re.escape(report_date)} \\(Run #\\d+\\).*?(?=---\\n\\n|$)'
        content = re.sub(pattern, '', content, flags=re.DOTALL)
    else:
        print(f"  → Adding new section for {report_date}")
    
    # Insert new section after marker
    if SECTION_MARKER in content:
        parts = content.split(SECTION_MARKER, 1)
        if len(parts) == 2:
            content = parts[0] + SECTION_MARKER + '\n\n' + section_content + parts[1]
    
    # Write updated content back to file
    with open(WIKI_PAGE, 'w') as f:
        f.write(content)
    
    print(f"✅ Wiki page updated successfully")
    return True

if __name__ == '__main__':
    if len(sys.argv) != 4:
        print("Usage: update_wiki_page.py <report_date> <run_id> <image_dir>")
        sys.exit(1)
    
    report_date = sys.argv[1]
    run_id = sys.argv[2]
    image_dir = sys.argv[3]
    
    success = update_wiki_page(report_date, run_id, image_dir)
    sys.exit(0 if success else 1)
