#!/usr/bin/env python3
"""
Test script to validate Sanity Test Matrix line graph generation
without running the full L3 workflow analysis.

This creates sample data and generates the line graph visualization
to verify matplotlib is working correctly and the chart has the right format:
- Blue line for Total (277) - constant reference
- Purple dashed line for Total Enabled (Config) - dynamic per target from DAILY_RUN_Link.xml
- Yellow line for Can_automate (157)
- Green line for Tests Enabled (Executed)
- Red dots (larger size) for Failed Count

Tests the dynamic test counting feature where each target has its own
enabled test count read from DAILY_RUN_Link.xml configuration in
evo_tools/droid/application/java/bin/asset/config/TestRuns/, while keeping
the total (277) as a constant reference line.

Usage:
    python test_sanity_matrix.py [--output-dir DIR]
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

# Import the sanity matrix function from the main script
from analyze_l3_workflow_failures import generate_sanity_test_matrix


def create_sample_test_enablement_stats() -> Dict:
    """
    Create sample test enablement stats to test dynamic test counting.
    
    Returns:
        Dictionary mimicking test_enablement_stats.json format
    """
    return {
        "total_unique_tests": 300,
        "targets": {
            "HW_PVRHD_Leo": {
                "enabled": 250,
                "disabled": 30,
                "total": 280,
                "enabled_pct": 89.3
            },
            "HW_PVRHD_Nova": {
                "enabled": 260,
                "disabled": 25,
                "total": 285,
                "enabled_pct": 91.2
            },
            "HW_PVRHD_Phoenix": {
                "enabled": 240,
                "disabled": 35,
                "total": 275,
                "enabled_pct": 87.3
            },
            "vSTB_Zap": {
                "enabled": 270,
                "disabled": 15,
                "total": 285,
                "enabled_pct": 94.7
            },
            "vSTB_Pvr": {
                "enabled": 265,
                "disabled": 20,
                "total": 285,
                "enabled_pct": 93.0
            },
            "HW_Kaon_7325": {
                "enabled": 200,
                "disabled": 50,
                "total": 250,
                "enabled_pct": 80.0
            }
        },
        "suites": {
            "ChannelZapping": {"test_count": 10},
            "SignalLock": {"test_count": 15},
            "Graphics": {"test_count": 8}
        }
    }


def create_sample_data(start_date: str, num_days: int = 7) -> tuple:
    """
    Create sample pass/fail data for testing.
    
    Returns:
        Tuple of (project_daily_passes, project_daily_failures, test_analysis, target_daily_data, start_date, end_date)
    """
    project_daily_passes = {
        'Tataplay': {},
        'Airtel': {}
    }
    
    project_daily_failures = {
        'Tataplay': {},
        'Airtel': {}
    }
    
    # Create test_analysis with target names
    test_analysis = {
        'Tataplay': {
            'HW_PVRHD_Leo': {},
            'HW_PVRHD_Nova': {},
            'HW_PVRHD_Phoenix': {},
            'vSTB_Zap': {},
            'vSTB_Pvr': {}
        },
        'Airtel': {
            'HW_Kaon_7325': {}
        }
    }
    
    # Create target_daily_data with passes and failures per target per date
    target_daily_data = {
        'Tataplay': {
            'HW_PVRHD_Leo': {},
            'HW_PVRHD_Nova': {},
            'HW_PVRHD_Phoenix': {},
            'vSTB_Zap': {},
            'vSTB_Pvr': {}
        },
        'Airtel': {
            'HW_Kaon_7325': {}
        }
    }
    
    start = datetime.strptime(start_date, "%Y-%m-%d")
    
    # Generate sample data for each day
    for day_offset in range(num_days):
        current_date = start + timedelta(days=day_offset)
        date_str = current_date.strftime("%Y-%m-%d")
        
        # Tataplay targets
        target_daily_data['Tataplay']['HW_PVRHD_Leo'][date_str] = {'passes': 250, 'failures': 15}
        target_daily_data['Tataplay']['HW_PVRHD_Nova'][date_str] = {'passes': 260, 'failures': 8}
        target_daily_data['Tataplay']['HW_PVRHD_Phoenix'][date_str] = {'passes': 240, 'failures': 20}
        target_daily_data['Tataplay']['vSTB_Zap'][date_str] = {'passes': 270, 'failures': 5}
        target_daily_data['Tataplay']['vSTB_Pvr'][date_str] = {'passes': 265, 'failures': 10}
        
        # Airtel targets (only Kaon 7325)
        target_daily_data['Airtel']['HW_Kaon_7325'][date_str] = {'passes': 255, 'failures': 12}
        
        # Calculate project-level totals
        project_daily_passes['Tataplay'][date_str] = sum([
            target_daily_data['Tataplay'][t][date_str]['passes'] 
            for t in target_daily_data['Tataplay']
        ])
        project_daily_failures['Tataplay'][date_str] = sum([
            target_daily_data['Tataplay'][t][date_str]['failures'] 
            for t in target_daily_data['Tataplay']
        ])
        
        project_daily_passes['Airtel'][date_str] = sum([
            target_daily_data['Airtel'][t][date_str]['passes'] 
            for t in target_daily_data['Airtel']
        ])
        project_daily_failures['Airtel'][date_str] = sum([
            target_daily_data['Airtel'][t][date_str]['failures'] 
            for t in target_daily_data['Airtel']
        ])
    
    end_date = (start + timedelta(days=num_days - 1)).strftime("%Y-%m-%d")
    
    return project_daily_passes, project_daily_failures, test_analysis, target_daily_data, start_date, end_date


def main():
    parser = argparse.ArgumentParser(
        description="Test Sanity Test Matrix line graph generation with sample data"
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
    print("Sanity Test Matrix Line Graph Test")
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
    project_daily_passes, project_daily_failures, test_analysis, target_daily_data, start_date, end_date = create_sample_data(
        args.start_date, args.days
    )
    
    # Create sample test enablement stats (for dynamic test counting)
    print("Creating sample test enablement stats...")
    test_enablement_stats = create_sample_test_enablement_stats()
    
    print(f"  Start date: {start_date}")
    print(f"  End date: {end_date}")
    print()
    
    # Display test enablement stats
    print("Test enablement stats (dynamic test counts):")
    for target_name, stats in sorted(test_enablement_stats['targets'].items()):
        print(f"  {target_name:25s}: Total={stats['total']:3d}, Enabled={stats['enabled']:3d}, Disabled={stats['disabled']:3d}")
    print()
    
    # Display sample data summary
    print("Sample data summary:")
    for project in sorted(test_analysis.keys()):
        print(f"  {project}:")
        for target in sorted(test_analysis[project].keys()):
            # Get latest date data
            latest_date = max(target_daily_data[project][target].keys())
            latest_data = target_daily_data[project][target][latest_date]
            passes = latest_data['passes']
            failures = latest_data['failures']
            total = passes + failures
            print(f"    {target:25s}: {passes:3d} passed, {failures:2d} failed (Total: {total})")
        print()
    
    # Generate the sanity matrix line graph
    output_file = os.path.join(args.output_dir, f"test_sanity_matrix_{datetime.now().strftime('%Y%m%d_%H%M%S')}.png")
    
    print(f"Generating sanity matrix line graphs with dynamic test counts: {output_file}")
    saved_file = generate_sanity_test_matrix(
        project_daily_passes,
        project_daily_failures,
        test_analysis,
        target_daily_data,
        start_date,
        end_date,
        save_to_file=output_file,
        title="Sanity Test Matrix - Total vs Total Enabled vs Executed",
        test_enablement_stats=test_enablement_stats
    )
    
    if saved_file:
        print(f"✅ Sanity matrix line graphs generated successfully!")
        print()
        print("Generated files:")
        # List all generated files (one per project)
        import glob
        base_name = saved_file.replace('.png', '')
        chart_files = sorted(glob.glob(f"{base_name}_*.png"))
        for chart_file in chart_files:
            print(f"  - {os.path.abspath(chart_file)}")
        
        print()
        print("Expected chart features:")
        print("  ✓ Blue line: Total (277) - horizontal reference line (constant)")
        print("  ✓ Purple dashed line: Total Enabled (Config) - varies per target (dynamic from DAILY_RUN_Link.xml)")
        print("  ✓ Yellow line: Can_automate (157) - horizontal reference line")
        print("  ✓ Green line: Tests Enabled (Executed) - shows actual tests executed per target")
        print("  ✓ Red dots: Failed Count - larger dots for targets with failures")
        print()
        print("Dynamic enabled test counts per target (from config):")
        print("  - HW_PVRHD_Leo: 250 enabled tests")
        print("  - HW_PVRHD_Nova: 260 enabled tests")
        print("  - HW_PVRHD_Phoenix: 240 enabled tests")
        print("  - vSTB_Zap: 270 enabled tests")
        print("  - vSTB_Pvr: 265 enabled tests")
        print("  - HW_Kaon_7325: 200 enabled tests")
        print()
        print("To view the charts:")
        print(f"  - Open files listed above")
        print("  - Or use: open/xdg-open/start depending on your OS")
        print()
        print("If the charts look good, the implementation is working correctly!")
    else:
        print("❌ Failed to generate sanity matrix line graphs")
        print("   Check error messages above for details")
        sys.exit(1)
    
    print()
    print("=" * 80)
    print("Test complete!")
    print("=" * 80)


if __name__ == "__main__":
    main()
