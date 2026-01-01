#!/usr/bin/env python3
"""
Test script to validate Project Summary bar chart generation
without running the full L3 workflow analysis.

This creates sample data and generates the bar chart visualization
to verify matplotlib is working correctly.

Usage:
    python test_bar_chart.py [--output-dir DIR]
"""

import argparse
import os
import sys
from datetime import datetime, timedelta
from typing import Dict

# Add the scripts directory to path to import the function
script_dir = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, script_dir)

# Import matplotlib
try:
    import matplotlib
    matplotlib.use('Agg')  # Use non-interactive backend
    import matplotlib.pyplot as plt
    MATPLOTLIB_AVAILABLE = True
except ImportError:
    MATPLOTLIB_AVAILABLE = False
    print("ERROR: matplotlib is not available. Please install it:")
    print("  pip install matplotlib")
    sys.exit(1)

# Import the bar chart function from the main script
from analyze_l3_workflow_failures import generate_project_summary_bar_chart


def create_sample_data(start_date: str, num_days: int = 7) -> tuple:
    """
    Create sample pass/fail data for testing.
    
    Returns:
        Tuple of (project_daily_passes, project_daily_failures, start_date, end_date)
    """
    project_daily_passes = {
        'Tataplay': {},
        'Bein': {},
        'Beinc': {},
        'Airtel': {}
    }
    
    project_daily_failures = {
        'Tataplay': {},
        'Bein': {},
        'Beinc': {},
        'Airtel': {}
    }
    
    start = datetime.strptime(start_date, "%Y-%m-%d")
    
    # Generate sample data for each day
    for day_offset in range(num_days):
        current_date = start + timedelta(days=day_offset)
        date_str = current_date.strftime("%Y-%m-%d")
        
        # Tataplay: Generally good with occasional failures
        project_daily_passes['Tataplay'][date_str] = 120 + (day_offset * 2)
        project_daily_failures['Tataplay'][date_str] = 5 + (day_offset % 3)
        
        # Bein: Moderate performance
        project_daily_passes['Bein'][date_str] = 80 + (day_offset * 3)
        project_daily_failures['Bein'][date_str] = 8 + (day_offset % 4)
        
        # Beinc: Similar to Bein
        project_daily_passes['Beinc'][date_str] = 75 + day_offset
        project_daily_failures['Beinc'][date_str] = 10 - (day_offset % 3)
        
        # Airtel: Variable performance
        project_daily_passes['Airtel'][date_str] = 95 + (day_offset * 2)
        project_daily_failures['Airtel'][date_str] = 12 + (day_offset % 5)
    
    end_date = (start + timedelta(days=num_days - 1)).strftime("%Y-%m-%d")
    
    return project_daily_passes, project_daily_failures, start_date, end_date


def main():
    parser = argparse.ArgumentParser(
        description="Test Project Summary bar chart generation with sample data"
    )
    parser.add_argument(
        "--output-dir",
        default=".",
        help="Directory to save the generated graph (default: current directory)"
    )
    parser.add_argument(
        "--days",
        type=int,
        default=7,
        help="Number of days to generate sample data for (default: 7)"
    )
    parser.add_argument(
        "--start-date",
        default=datetime.now().strftime("%Y-%m-%d"),
        help="Start date for sample data (YYYY-MM-DD, default: today)"
    )
    
    args = parser.parse_args()
    
    print("=" * 80)
    print("Project Summary Bar Chart Test")
    print("=" * 80)
    print()
    
    # Check matplotlib availability
    if not MATPLOTLIB_AVAILABLE:
        print("❌ matplotlib is not available!")
        print("   Install it with: pip install matplotlib")
        sys.exit(1)
    
    print("✅ matplotlib is available")
    print()
    
    # Create sample data
    print(f"Creating sample data for {args.days} days starting from {args.start_date}...")
    project_daily_passes, project_daily_failures, start_date, end_date = create_sample_data(
        args.start_date, args.days
    )
    
    print(f"  Start date: {start_date}")
    print(f"  End date: {end_date}")
    print()
    
    # Display sample data summary
    print("Sample data summary:")
    for project in sorted(project_daily_passes.keys()):
        total_passes = sum(project_daily_passes[project].values())
        total_failures = sum(project_daily_failures[project].values())
        total_tests = total_passes + total_failures
        pass_rate = (total_passes / total_tests * 100) if total_tests > 0 else 0
        print(f"  {project:10s}: {total_passes:4d} passed, {total_failures:3d} failed "
              f"({pass_rate:.1f}% pass rate)")
    print()
    
    # Generate the bar chart
    output_file = os.path.join(args.output_dir, f"test_project_summary_bar_chart_{datetime.now().strftime('%Y%m%d_%H%M%S')}.png")
    
    print(f"Generating bar chart: {output_file}")
    saved_file = generate_project_summary_bar_chart(
        project_daily_passes,
        project_daily_failures,
        start_date,
        end_date,
        save_to_file=output_file,
        title="Project Summary - Pass/Fail by Day (Test Data)"
    )
    
    if saved_file:
        print(f"✅ Bar chart generated successfully!")
        print(f"   File: {os.path.abspath(saved_file)}")
        print()
        print("To view the chart:")
        print(f"  - Open: {os.path.abspath(saved_file)}")
        print("  - Or use: open/xdg-open/start depending on your OS")
        print()
        print("If the chart looks good, the implementation is working correctly!")
    else:
        print("❌ Failed to generate bar chart")
        print("   Check error messages above for details")
        sys.exit(1)
    
    print()
    print("=" * 80)
    print("Test complete!")
    print("=" * 80)


if __name__ == "__main__":
    main()
