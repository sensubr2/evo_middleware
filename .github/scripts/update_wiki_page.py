#!/usr/bin/env python3
"""
Update the wiki page with daily test run results.
This script creates a child page for each day with date as wiki name
and updates the main page with links to daily child pages.
"""

import os
import re
import sys
import subprocess
from datetime import datetime, timezone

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
    SUMMARY_MARKER = "<!-- AUTO-GENERATED WEEKLY SUMMARY - DO NOT EDIT BELOW THIS LINE -->"
    SECTION_MARKER = "<!-- AUTO-GENERATED DAILY RUNS - DO NOT EDIT BELOW THIS LINE -->"
    RUN_TIME = datetime.now(timezone.utc).strftime('%Y-%m-%d %H:%M:%S UTC')
    
    # Initialize the wiki page if it doesn't exist
    if not os.path.exists(WIKI_PAGE):
        print(f"Creating new wiki page: {WIKI_PAGE}")
        # Create a new wiki page with the proper structure
        content = f'''# evo_mw matrics L3

This page tracks L3 test metrics and provides links to daily test run results.

## Overview

This page provides:
- **Weekly Test Increment Summary**: Track test count growth across projects (Tataplay, Bein, Bein-c, Airtel)
- **Daily Test Run Links**: Access detailed results for each day's test execution

---

{SUMMARY_MARKER}

---

## 📅 Daily Test Run Results

Daily test results are organized as child pages. Click on a date below to view detailed results for that day.

{SECTION_MARKER}

'''
        with open(WIKI_PAGE, 'w') as f:
            f.write(content)
    
    with open(WIKI_PAGE, 'r') as f:
        content = f.read()
    
    # Ensure markers exist in correct order
    if SUMMARY_MARKER not in content:
        # Add summary marker before daily runs section
        if SECTION_MARKER in content:
            parts = content.split(SECTION_MARKER, 1)
            new_section = (
                f'\n{SUMMARY_MARKER}\n\n---\n\n'
                f'## 📅 Daily Test Run Results\n\n'
                f'Daily test results are organized as child pages. '
                f'Click on a date below to view detailed results for that day.\n\n'
                f'{SECTION_MARKER}'
            )
            content = parts[0] + new_section + parts[1]
        else:
            # Add both markers
            new_section = (
                f'\n\n---\n\n{SUMMARY_MARKER}\n\n---\n\n'
                f'## 📅 Daily Test Run Results\n\n'
                f'Daily test results are organized as child pages. '
                f'Click on a date below to view detailed results for that day.\n\n'
                f'{SECTION_MARKER}\n\n'
            )
            content += new_section
    
    if SECTION_MARKER not in content:
        print("Initializing wiki page with daily runs section...")
        content += '\n\n---\n\n'
        content += '## 📅 Daily Test Run Results\n\n'
        content += 'Daily test results are now organized as child pages. Click on a date below to view detailed results.\n\n'
        content += f'{SECTION_MARKER}\n\n'
    
    # Create link entry for this date
    child_page_name = child_page.replace('.md', '')
    link_entry = f'''### [{report_date}]({child_page_name}) - Run #{run_id}

_Last Updated: {RUN_TIME}_

View detailed test results, metrics, and visualizations for {report_date}.

---

'''
    
    # Check if link for this date already exists
    date_pattern = f'### \\[{re.escape(report_date)}\\]\\({re.escape(child_page_name)}\\) - Run #\\d+'
    if re.search(date_pattern, content):
        print(f"  → Updating existing link for {report_date}")
        # Remove old link for this date (from ### [date] to next --- or end)
        pattern = f'### \\[{re.escape(report_date)}\\]\\({re.escape(child_page_name)}\\) - Run #\\d+.*?(?=---\\n\\n|### \\[|$)'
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

def update_weekly_summary_tables(report_date, nfs_path=None):
    """
    Update the main wiki page with weekly summary tables.
    
    Args:
        report_date: Date in YYYY-MM-DD format
        nfs_path: Path to NFS directory with test enablement stats (optional)
    
    Returns:
        True if successful, False otherwise
    """
    WIKI_PAGE = "evo_mw-matrics-L3.md"
    SUMMARY_MARKER = "<!-- AUTO-GENERATED WEEKLY SUMMARY - DO NOT EDIT BELOW THIS LINE -->"
    
    if not os.path.exists(WIKI_PAGE):
        print(f"⚠️ Wiki page {WIKI_PAGE} does not exist")
        return False
    
    # Try to generate weekly summary tables
    weekly_summary = ""
    if nfs_path and os.path.exists(nfs_path):
        try:
            # Call the weekly summary generator script
            script_path = os.path.join(os.path.dirname(__file__), 'generate_weekly_summary.py')
            wiki_dir = os.getcwd()  # Current directory should be wiki repo
            
            result = subprocess.run(
                ['python3', script_path, nfs_path, wiki_dir, report_date],
                capture_output=True,
                text=True,
                timeout=30
            )
            
            if result.returncode == 0:
                weekly_summary = result.stdout
                print("✅ Generated weekly summary tables")
            else:
                print(f"⚠️ Failed to generate weekly summary: {result.stderr}")
                return True  # Don't fail the whole update
        except Exception as e:
            print(f"⚠️ Error generating weekly summary: {e}")
            return True  # Don't fail the whole update
    else:
        print("ℹ️ NFS path not provided or doesn't exist, skipping weekly summary update")
        return True
    
    if not weekly_summary:
        return True  # Nothing to update
    
    # Read current wiki page content
    with open(WIKI_PAGE, 'r') as f:
        content = f.read()
    
    # Check if marker exists
    if SUMMARY_MARKER not in content:
        # Add marker section before daily runs section
        daily_marker = "<!-- AUTO-GENERATED DAILY RUNS - DO NOT EDIT BELOW THIS LINE -->"
        if daily_marker in content:
            # Insert weekly summary section before daily runs
            parts = content.split(daily_marker, 1)
            content = parts[0] + f'{SUMMARY_MARKER}\n\n' + daily_marker + parts[1]
        else:
            # Add at the end
            content += f'\n\n{SUMMARY_MARKER}\n\n'
    
    # Replace content between marker and daily runs marker
    daily_marker = "<!-- AUTO-GENERATED DAILY RUNS - DO NOT EDIT BELOW THIS LINE -->"
    if daily_marker in content and SUMMARY_MARKER in content:
        # Find the section between weekly summary marker and daily runs marker
        pattern = f'{re.escape(SUMMARY_MARKER)}.*?(?={re.escape(daily_marker)})'
        replacement = f'{SUMMARY_MARKER}\n\n{weekly_summary}\n\n'
        content = re.sub(pattern, replacement, content, flags=re.DOTALL)
    else:
        # Just append after marker
        parts = content.split(SUMMARY_MARKER, 1)
        if len(parts) == 2:
            content = parts[0] + SUMMARY_MARKER + '\n\n' + weekly_summary + '\n\n' + parts[1]
    
    # Write updated content
    with open(WIKI_PAGE, 'w') as f:
        f.write(content)
    
    print(f"✅ Main wiki page updated with weekly summary tables")
    return True

def update_wiki_page(report_date, run_id, image_dir, nfs_path=None):
    """
    Main function that creates a child page and updates the main wiki page.
    
    Args:
        report_date: Date in YYYY-MM-DD format
        run_id: GitHub Actions run ID
        image_dir: Directory containing the PNG images
        nfs_path: Path to NFS directory with test enablement stats (optional)
    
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
    
    # Step 3: Update weekly summary tables if NFS path is provided
    if nfs_path:
        update_weekly_summary_tables(report_date, nfs_path)
    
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
