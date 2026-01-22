#!/usr/bin/env python3
"""
Update the wiki page with daily test run results.
This script creates a child page for each day with date as wiki name
and updates the main page with links to daily child pages.
"""

import os
import re
import sys
from datetime import datetime, timezone

def extract_project_name_from_filename(chart_file, chart_prefix):
    """
    Extract project name from chart filename using regex pattern.
    Consistent with parse_agent_reports.py extraction logic.
    
    Args:
        chart_file: Chart filename (e.g., 'target_summary_line_chart_l3_failure_report_20260122_Tataplay.png')
        chart_prefix: Chart type prefix (e.g., 'target_summary_line_chart', 'sanity_test_matrix')
    
    Returns:
        Extracted project name (e.g., 'Tataplay')
    
    Expected formats:
        - {chart_prefix}_{report_basename}_{project}.png
        - Project name is everything after the chart prefix and middle component(s)
    
    Note: Function name differs from parse_agent_reports.py (extract_project_name_from_chart_filename)
          to avoid confusion about input format (full filename with extension vs stem without extension).
          Logic and fallback behavior are consistent.
    """
    if chart_file.endswith('.png'):
        filename_stem = chart_file.replace('.png', '')
        # Pattern: matches "{chart_prefix}_*_{project_name}" where project_name can contain anything
        pattern = f'{chart_prefix}_.*_(.+)$'
        match = re.search(pattern, filename_stem)
        if match:
            return match.group(1)
        else:
            # Fallback: use last part after underscore if pattern doesn't match
            parts = filename_stem.split('_')
            return parts[-1] if len(parts) > 1 else 'Unknown'
    return 'Unknown'

def create_child_page(report_date, run_id, image_dir):
    """
    Create a child page for the given date with all daily content.
    
    Args:
        report_date: Date in YYYY-MM-DD format
        run_id: GitHub Actions run ID
        image_dir: Directory containing the PNG images
    
    Returns:
        Child page filename if successful, None otherwise
    """
    CHILD_PAGE = f"evo_mw-matrics-L3-{report_date}.md"
    DATE_DIR = f"images/l3-metrics/{report_date}"
    RUN_TIME = datetime.now(timezone.utc).strftime('%Y-%m-%d %H:%M:%S UTC')
    
    # Create the child page content
    page_content = f'''# evo_mw L3 Metrics - {report_date}

**Run ID:** #{run_id}  
**Report Date:** {report_date}  
**Last Updated:** {RUN_TIME}  
**Back to:** [Main Metrics Page](evo_mw-matrics-L3)

---

## 📊 Daily Test Results

This page contains the L3 test metrics and visualizations for {report_date}.

'''
    
    # Collect all chart files by project
    project_charts = {}
    if os.path.exists(image_dir):
        all_files = os.listdir(image_dir)
        
        # Collect sanity test matrices by project
        for chart_file in all_files:
            if chart_file.startswith('sanity_test_matrix_') and chart_file.endswith('.png'):
                project_name = extract_project_name_from_filename(chart_file, 'sanity_test_matrix')
                if project_name not in project_charts:
                    project_charts[project_name] = {}
                project_charts[project_name]['sanity'] = chart_file
        
        # Collect target summary line charts by project
        for chart_file in all_files:
            if chart_file.startswith('target_summary_line_chart_') and chart_file.endswith('.png'):
                project_name = extract_project_name_from_filename(chart_file, 'target_summary_line_chart')
                if project_name not in project_charts:
                    project_charts[project_name] = {}
                project_charts[project_name]['target_summary'] = chart_file
        
        # Collect target pass count line charts by project
        for chart_file in all_files:
            if chart_file.startswith('target_pass_count_line_chart_') and chart_file.endswith('.png'):
                project_name = extract_project_name_from_filename(chart_file, 'target_pass_count_line_chart')
                if project_name not in project_charts:
                    project_charts[project_name] = {}
                project_charts[project_name]['target_pass_count'] = chart_file
    
    # Project-specific sections with all their charts
    # Project order: Tataplay, Bein, Bein-c, Airtel (as per requirements)
    project_order = ['Tataplay', 'Bein', 'Bein-c', 'Airtel']
    
    for project_name in project_order:
        if project_name in project_charts:
            charts = project_charts[project_name]
            
            # Add project section header
            page_content += f'\n### 📊 {project_name} Project\n\n'
            
            # Add Sanity Test Matrix
            if 'sanity' in charts:
                page_content += f'**Sanity Test Matrix:**  \n'
                page_content += f'![Sanity Matrix - {project_name}]({DATE_DIR}/{charts["sanity"]})\n\n'
            
            # Add Target Summary Line Chart (one per page for better visibility)
            if 'target_summary' in charts:
                page_content += f'**Target Summary Line Chart:**  \n'
                page_content += f'![Target Summary - {project_name}]({DATE_DIR}/{charts["target_summary"]})\n\n'
            
            # Add Target Pass Count Trend Line Chart
            if 'target_pass_count' in charts:
                page_content += f'**Target Pass Count Trend Line Chart:**  \n'
                page_content += f'![Target Pass Count - {project_name}]({DATE_DIR}/{charts["target_pass_count"]})\n\n'
    
    # Handle any projects not in the standard order
    for project_name in sorted(project_charts.keys()):
        if project_name not in project_order:
            charts = project_charts[project_name]
            
            page_content += f'\n### 📊 {project_name} Project\n\n'
            
            if 'sanity' in charts:
                page_content += f'**Sanity Test Matrix:**  \n'
                page_content += f'![Sanity Matrix - {project_name}]({DATE_DIR}/{charts["sanity"]})\n\n'
            
            if 'target_summary' in charts:
                page_content += f'**Target Summary Line Chart:**  \n'
                page_content += f'![Target Summary - {project_name}]({DATE_DIR}/{charts["target_summary"]})\n\n'
            
            if 'target_pass_count' in charts:
                page_content += f'**Target Pass Count Trend Line Chart:**  \n'
                page_content += f'![Target Pass Count - {project_name}]({DATE_DIR}/{charts["target_pass_count"]})\n\n'
    
    page_content += f'''
---

**Navigation:**  
- [⬅️ Back to Main Metrics Page](evo_mw-matrics-L3)
- [📊 View All Daily Reports](evo_mw-matrics-L3#daily-test-run-results)
- [🔍 Workflow Run Details](../../actions/runs/{run_id})

'''
    
    # Write child page
    with open(CHILD_PAGE, 'w') as f:
        f.write(page_content)
    
    print(f"✅ Created child page: {CHILD_PAGE}")
    return CHILD_PAGE

def update_main_wiki_page(report_date, run_id, child_page):
    """
    Update the main wiki page with a link to the child page for this date.
    
    Args:
        report_date: Date in YYYY-MM-DD format
        run_id: GitHub Actions run ID
        child_page: Filename of the child page
    """
    WIKI_PAGE = "evo_mw-matrics-L3.md"
    SECTION_MARKER = "<!-- AUTO-GENERATED DAILY RUNS - DO NOT EDIT BELOW THIS LINE -->"
    
    # Initialize the wiki page if it doesn't exist
    if not os.path.exists(WIKI_PAGE):
        print(f"Creating new wiki page: {WIKI_PAGE}")
        # Create a new wiki page with the proper structure - only date links as per requirements
        content = f'''# evo_mw matrics L3

## 📅 Daily Test Run Results

{SECTION_MARKER}

'''
        with open(WIKI_PAGE, 'w') as f:
            f.write(content)
    
    with open(WIKI_PAGE, 'r') as f:
        content = f.read()
    
    # Ensure section marker exists for daily runs
    if SECTION_MARKER not in content:
        print("Initializing wiki page with daily runs section...")
        # Replace all content with minimal structure - only date links
        content = f'''# evo_mw matrics L3

## 📅 Daily Test Run Results

{SECTION_MARKER}

'''
    
    # Create link entry for this date - minimal format with just date link
    child_page_name = child_page.replace('.md', '')
    link_entry = f'''### [{report_date}]({child_page_name})

---

'''
    
    # Check if link for this date already exists
    date_pattern = f'### \\[{re.escape(report_date)}\\]\\({re.escape(child_page_name)}\\)'
    if re.search(date_pattern, content):
        print(f"  → Updating existing link for {report_date}")
        # Remove old link for this date (from ### [date] to next --- or end)
        pattern = f'### \\[{re.escape(report_date)}\\]\\({re.escape(child_page_name)}\\).*?(?=---\\n\\n|### \\[|$)'
        content = re.sub(pattern, '', content, flags=re.DOTALL)
    else:
        print(f"  → Adding new link for {report_date}")
    
    # Insert new link entry after marker
    if SECTION_MARKER in content:
        parts = content.split(SECTION_MARKER, 1)
        if len(parts) == 2:
            content = parts[0] + SECTION_MARKER + '\n\n' + link_entry + parts[1]
    
    # Write updated content back to file
    with open(WIKI_PAGE, 'w') as f:
        f.write(content)
    
    print(f"✅ Main wiki page updated with link to {child_page}")
    return True

def update_wiki_page(report_date, run_id, image_dir, nfs_path=None):
    """
    Main function that creates a child page and updates the main wiki page.
    
    Args:
        report_date: Date in YYYY-MM-DD format
        run_id: GitHub Actions run ID
        image_dir: Directory containing the PNG images
        nfs_path: Path to NFS directory with test enablement stats (optional, not used)
    
    Returns:
        True if successful, False otherwise
    """
    # Step 1: Create child page for this date
    child_page = create_child_page(report_date, run_id, image_dir)
    if not child_page:
        print(f"❌ Failed to create child page for {report_date}")
        return False
    
    # Step 2: Update main wiki page with link to child page
    success = update_main_wiki_page(report_date, run_id, child_page)
    if not success:
        print(f"❌ Failed to update main wiki page")
        return False
    
    print(f"✅ Wiki pages updated successfully")
    print(f"   - Child page: {child_page}")
    print(f"   - Main page: evo_mw-matrics-L3.md")
    return True

if __name__ == '__main__':
    if len(sys.argv) < 4:
        print("Usage: update_wiki_page.py <report_date> <run_id> <image_dir> [nfs_path]")
        sys.exit(1)
    
    report_date = sys.argv[1]
    run_id = sys.argv[2]
    image_dir = sys.argv[3]
    nfs_path = sys.argv[4] if len(sys.argv) > 4 else None
    
    success = update_wiki_page(report_date, run_id, image_dir, nfs_path)
    sys.exit(0 if success else 1)
