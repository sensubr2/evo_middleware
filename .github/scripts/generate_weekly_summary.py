#!/usr/bin/env python3
"""
Generate weekly summary tables for L3 test increment tracking.
This script creates summary tables showing test count increments on a weekly basis.
"""

import os
import json
import sys
import glob
from datetime import datetime, timezone, timedelta
from typing import Dict, List, Tuple, Optional
from collections import defaultdict

# Try to import pandas for CSV processing
try:
    import pandas as pd
    PANDAS_AVAILABLE = True
except ImportError:
    PANDAS_AVAILABLE = False
    print("⚠️ pandas not available, test results will not be loaded")

# Constants
SANITY_COUNT = 277
CAN_AUTOMATE = 156

def get_week_start_date(date_str: str) -> str:
    """Get the start date (Monday) of the week for a given date."""
    date_obj = datetime.strptime(date_str, '%Y-%m-%d')
    # Get Monday of the week (weekday() returns 0 for Monday)
    start_of_week = date_obj - timedelta(days=date_obj.weekday())
    return start_of_week.strftime('%Y-%m-%d')

def get_month_year(date_str: str) -> str:
    """Get the month and year from a date string."""
    date_obj = datetime.strptime(date_str, '%Y-%m-%d')
    return date_obj.strftime('%b %Y')

def load_test_enablement_data(nfs_path: str) -> Optional[Dict]:
    """Load test enablement statistics from JSON file."""
    stats_file = os.path.join(nfs_path, "summaries", "test_enablement_stats.json")
    if not os.path.exists(stats_file):
        print(f"⚠️ Test enablement stats file not found: {stats_file}")
        return None
    
    try:
        with open(stats_file, 'r') as f:
            return json.load(f)
    except Exception as e:
        print(f"❌ Error loading test enablement stats: {e}")
        return None

def load_test_results_data(nfs_path: str) -> Optional[Dict]:
    """
    Load test results (pass/fail) from CSV files.
    
    Returns:
        Dict with structure: {
            'Tataplay': {'passed': X, 'failed': Y, 'total': Z},
            'Bein': {...},
            ...
        }
    """
    if not PANDAS_AVAILABLE:
        print("⚠️ pandas not available, cannot load test results")
        return None
    
    csv_dir = os.path.join(nfs_path, "summaries", "csv_summaries")
    if not os.path.exists(csv_dir):
        print(f"⚠️ CSV summaries directory not found: {csv_dir}")
        return None
    
    try:
        # Find all CSV files
        csv_files = glob.glob(os.path.join(csv_dir, "*.csv"))
        if not csv_files:
            print(f"⚠️ No CSV files found in {csv_dir}")
            return None
        
        project_results = {}
        
        for csv_file in csv_files:
            try:
                df = pd.read_csv(csv_file)
                
                # Check if required columns exist
                if 'Project' not in df.columns or 'Passed' not in df.columns or 'Failed' not in df.columns:
                    continue
                
                # Aggregate by project
                for project in df['Project'].unique():
                    project_df = df[df['Project'] == project]
                    
                    passed = int(project_df['Passed'].sum())
                    failed = int(project_df['Failed'].sum())
                    total = int(project_df['Total'].sum()) if 'Total' in project_df.columns else passed + failed
                    
                    if project not in project_results:
                        project_results[project] = {'passed': 0, 'failed': 0, 'total': 0}
                    
                    project_results[project]['passed'] += passed
                    project_results[project]['failed'] += failed
                    project_results[project]['total'] += total
            
            except Exception as e:
                print(f"⚠️ Error reading CSV file {csv_file}: {e}")
                continue
        
        return project_results if project_results else None
    
    except Exception as e:
        print(f"❌ Error loading test results: {e}")
        return None

def load_historical_data(wiki_dir: str) -> Dict[str, Dict[str, Dict[str, int]]]:
    """
    Load historical test count data from wiki history file.
    
    Returns:
        Dict with structure: {
            'weekly': {
                'YYYY-MM-DD': {
                    'Tataplay': {'enabled': X, 'total_targets': Y},
                    'Bein': {...},
                    ...
                }
            }
        }
    """
    history_file = os.path.join(wiki_dir, "test_increment_history.json")
    if not os.path.exists(history_file):
        print(f"ℹ️ No historical data file found, will create new one")
        return {'weekly': {}}
    
    try:
        with open(history_file, 'r') as f:
            return json.load(f)
    except Exception as e:
        print(f"⚠️ Error loading historical data: {e}")
        return {'weekly': {}}

def save_historical_data(wiki_dir: str, data: Dict):
    """Save historical test count data to wiki history file."""
    history_file = os.path.join(wiki_dir, "test_increment_history.json")
    try:
        with open(history_file, 'w') as f:
            json.dump(data, f, indent=2)
        print(f"✅ Saved historical data to {history_file}")
    except Exception as e:
        print(f"❌ Error saving historical data: {e}")

def extract_project_from_target(target_name: str) -> str:
    """
    Extract project name from target name.
    
    Args:
        target_name: Target name (e.g., "HW_PVRHD_Leo", "Tataplay_vSTB_1")
    
    Returns:
        Project name (Tataplay, Bein, Airtel, Bein-c, or Other)
    """
    target_lower = target_name.lower()
    if 'tataplay' in target_lower:
        return 'Tataplay'
    elif 'bein-c' in target_lower or 'beinc' in target_lower:
        return 'Bein-c'
    elif 'bein' in target_lower:
        return 'Bein'
    elif 'airtel' in target_lower:
        return 'Airtel'
    else:
        return 'Other'

def calculate_coverage_percentage(enabled: int, sanity_count: int) -> float:
    """Calculate coverage percentage based on sanity requirements."""
    # Coverage is the percentage of sanity requirement met by enabled tests
    return min(100.0, (enabled / sanity_count) * 100)

def generate_project_summary_table(stats: Dict, report_date: str, historical_data: Dict, test_results: Optional[Dict] = None) -> str:
    """
    Generate Table 1: Project-level test increment summary.
    
    Shows current month (e.g., Jan 2026) with current counts for all projects.
    """
    month_year = get_month_year(report_date)
    week_start = get_week_start_date(report_date)
    
    # Get current week data from historical data or stats
    current_week_data = historical_data.get('weekly', {}).get(week_start, {})
    
    # Get previous week data if available
    prev_week_date = (datetime.strptime(week_start, '%Y-%m-%d') - timedelta(days=7)).strftime('%Y-%m-%d')
    prev_week_data = historical_data.get('weekly', {}).get(prev_week_date, {})
    
    table = f'''## 📈 L3 Metrics Summary - {month_year}

**Week Starting:** {week_start}  
**Report Date:** {report_date}

| Project | Sanity Target | Can Automate | Enabled Tests | Targets | Pass | Fail | Total Executed | Pass % |
|---------|--------------|--------------|---------------|---------|------|------|----------------|--------|
'''
    
    # Project order
    projects = ['Tataplay', 'Bein', 'Airtel', 'Bein-c']
    
    for project in projects:
        # Get enabled tests count
        enabled = 0
        targets = 0
        if project in current_week_data:
            data = current_week_data[project]
            enabled = data.get('enabled', 0)
            targets = data.get('total_targets', 0)
        
        # Get pass/fail counts from test results
        passed = 0
        failed = 0
        total_executed = 0
        pass_pct = 0
        
        if test_results and project in test_results:
            passed = test_results[project].get('passed', 0)
            failed = test_results[project].get('failed', 0)
            total_executed = test_results[project].get('total', passed + failed)
            if total_executed > 0:
                pass_pct = round((passed / total_executed) * 100, 1)
        
        # Format values
        enabled_str = str(enabled) if enabled > 0 else "-"
        targets_str = str(targets) if targets > 0 else "-"
        passed_str = str(passed) if passed > 0 else "-"
        failed_str = str(failed) if failed > 0 else "-"
        total_str = str(total_executed) if total_executed > 0 else "-"
        pass_pct_str = f"{pass_pct}%" if total_executed > 0 else "-"
        
        table += f"| {project} | {SANITY_COUNT} | {CAN_AUTOMATE} | {enabled_str} | {targets_str} | {passed_str} | {failed_str} | {total_str} | {pass_pct_str} |\n"
    
    table += '\n'
    table += f'**Legend:**\n'
    table += f'- **Sanity Target**: Required sanity test count per target ({SANITY_COUNT})\n'
    table += f'- **Can Automate**: Maximum automatable tests ({CAN_AUTOMATE})\n'
    table += f'- **Enabled Tests**: Number of tests currently enabled across all targets in the project\n'
    table += f'- **Targets**: Number of targets in the project\n'
    table += f'- **Pass/Fail/Total Executed**: Test execution results from latest run\n'
    table += f'- **Pass %**: Percentage of tests that passed in latest run\n\n'
    
    return table

def generate_target_level_tables(stats: Dict, report_date: str, historical_data: Dict) -> str:
    """
    Generate Table 2: Target-level test increment tables for each project.
    
    Shows one table per project with target-level details.
    """
    month_year = get_month_year(report_date)
    week_start = get_week_start_date(report_date)
    
    # Get target-level stats
    targets_data = stats.get('targets', {})
    if not targets_data:
        return "ℹ️ No target-level data available.\n\n"
    
    # Organize targets by project
    project_targets = defaultdict(list)
    for target_name, target_stats in targets_data.items():
        project = extract_project_from_target(target_name)
        project_targets[project].append((target_name, target_stats))
    
    tables = f'## 🎯 Target-Level Test Increment Details - {month_year}\n\n'
    tables += f'**Week Starting:** {week_start}\n\n'
    
    # Project order
    projects = ['Tataplay', 'Bein', 'Airtel', 'Bein-c']
    
    for project in projects:
        if project not in project_targets:
            continue
        
        tables += f'### {project} Project Targets\n\n'
        tables += f'| Target | Enabled Tests | Disabled Tests | Total | Increment | Sanity Gap | Coverage % |\n'
        tables += f'|--------|--------------|----------------|-------|-----------|------------|------------|\n'
        
        for target_name, target_stats in sorted(project_targets[project]):
            enabled = target_stats.get('enabled', 0)
            disabled = target_stats.get('disabled', 0)
            total = target_stats.get('total', enabled + disabled)
            
            # Calculate increment - would need target-level historical data
            # For now, this is not tracked at target level (only project level)
            # Future enhancement: Add target-level historical tracking
            increment = 0
            increment_str = "-"  # Indicate data not available
            
            # Calculate sanity gap
            sanity_gap = SANITY_COUNT - enabled
            gap_str = f"-{sanity_gap}" if sanity_gap > 0 else "✓"
            
            # Calculate coverage
            coverage = calculate_coverage_percentage(enabled, SANITY_COUNT)
            
            tables += f'| {target_name} | {enabled} | {disabled} | {total} | {increment_str} | {gap_str} | {coverage:.1f}% |\n'
        
        tables += '\n'
    
    tables += f'**Legend:**\n'
    tables += f'- **Increment**: Target-level increment tracking not yet implemented (shows "-")\n'
    tables += f'- **Sanity Gap**: Number of tests needed to reach sanity target ({SANITY_COUNT}), or ✓ if target is met\n'
    tables += f'- **Coverage %**: Percentage of sanity requirement met by enabled tests\n\n'
    
    return tables

def update_historical_data_for_week(stats: Dict, report_date: str, historical_data: Dict) -> Dict:
    """Update historical data with current week's statistics."""
    week_start = get_week_start_date(report_date)
    
    if 'weekly' not in historical_data:
        historical_data['weekly'] = {}
    
    # Calculate project-level summary from target-level data
    targets_data = stats.get('targets', {})
    project_summary = defaultdict(lambda: {'enabled': 0, 'disabled': 0, 'total_targets': 0})
    
    for target_name, target_stats in targets_data.items():
        project = extract_project_from_target(target_name)
        
        if project == 'Other':
            continue  # Skip unknown projects
        
        project_summary[project]['enabled'] += target_stats.get('enabled', 0)
        project_summary[project]['disabled'] += target_stats.get('disabled', 0)
        project_summary[project]['total_targets'] += 1
    
    # Store current week data
    historical_data['weekly'][week_start] = dict(project_summary)
    
    # Keep only last 8 weeks of data
    weeks = sorted(historical_data['weekly'].keys())
    if len(weeks) > 8:
        for old_week in weeks[:-8]:
            del historical_data['weekly'][old_week]
    
    return historical_data

def generate_weekly_summary_tables(nfs_path: str, wiki_dir: str, report_date: str) -> str:
    """
    Main function to generate all weekly summary tables.
    
    Args:
        nfs_path: Path to NFS directory with test enablement stats
        wiki_dir: Path to wiki directory
        report_date: Date for the report (YYYY-MM-DD format)
    
    Returns:
        Markdown content with all summary tables
    """
    # Load test enablement stats
    stats = load_test_enablement_data(nfs_path)
    if not stats:
        return "⚠️ Unable to generate weekly summary tables - test enablement data not available.\n\n"
    
    # Load test results (pass/fail)
    test_results = load_test_results_data(nfs_path)
    if not test_results:
        print("⚠️ Test results data not available, will show only enablement metrics")
    
    # Load historical data
    historical_data = load_historical_data(wiki_dir)
    
    # Update historical data with current week
    historical_data = update_historical_data_for_week(stats, report_date, historical_data)
    
    # Save updated historical data
    save_historical_data(wiki_dir, historical_data)
    
    # Generate tables
    output = "---\n\n"
    output += generate_project_summary_table(stats, report_date, historical_data, test_results)
    output += generate_target_level_tables(stats, report_date, historical_data)
    
    return output

if __name__ == '__main__':
    if len(sys.argv) != 4:
        print("Usage: generate_weekly_summary.py <nfs_path> <wiki_dir> <report_date>")
        sys.exit(1)
    
    nfs_path = sys.argv[1]
    wiki_dir = sys.argv[2]
    report_date = sys.argv[3]
    
    summary = generate_weekly_summary_tables(nfs_path, wiki_dir, report_date)
    print(summary)
