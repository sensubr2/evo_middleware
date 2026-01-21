#!/usr/bin/env python3
"""
Generate test enablement JSON from test reference baseline Excel file.

This script reads the test_reference_baseline.xlsx file and generates a JSON
file containing test enablement data that can be used by the workflow
for generating test enablement tables and reports.

The JSON output includes:
- Target information (name, total tests, enabled, disabled)
- Overall statistics
- Metadata (generation time, source file)

Usage:
    python3 generate_test_enablement_json.py [excel_file] [output_json]
    
If not provided, defaults are:
    excel_file: test_reference_baseline.xlsx (in same directory)
    output_json: test_enablement_baseline.json (in same directory)
"""

import sys
import os
import json
from datetime import datetime, timezone

try:
    from openpyxl import load_workbook
except ImportError:
    print("Error: openpyxl is required. Install with: pip install openpyxl", file=sys.stderr)
    sys.exit(1)

def read_excel_to_dict(excel_file):
    """
    Read the test reference baseline Excel file and convert to dictionary.
    
    Args:
        excel_file: Path to the Excel file
        
    Returns:
        Dictionary with target names as keys and test data as values
        
    Raises:
        FileNotFoundError: If Excel file doesn't exist
        ValueError: If Excel file format is invalid
    """
    if not os.path.exists(excel_file):
        raise FileNotFoundError(f"Excel file not found: {excel_file}")
    
    try:
        wb = load_workbook(excel_file, read_only=True, data_only=True)
        ws = wb.active
        
        # Read header row (expected: Target Name, Total Tests, Total Enabled, Total Disabled)
        headers = [cell.value for cell in ws[1]]
        expected_headers = ["Target Name", "Total Tests", "Total Enabled", "Total Disabled"]
        
        if headers != expected_headers:
            raise ValueError(
                f"Unexpected header format. Expected {expected_headers}, got {headers}"
            )
        
        # Read data rows into a dictionary keyed by target name
        targets = {}
        for row in ws.iter_rows(min_row=2, values_only=True):
            if row[0] is None:  # Skip empty rows
                continue
            
            target_name = row[0]
            total_tests = int(row[1]) if row[1] is not None else 0
            total_enabled = int(row[2]) if row[2] is not None else 0
            total_disabled = int(row[3]) if row[3] is not None else 0
            
            # Validate data consistency
            if total_tests != total_enabled + total_disabled:
                print(
                    f"Warning: Data inconsistency for {target_name}: "
                    f"Total ({total_tests}) != Enabled ({total_enabled}) + Disabled ({total_disabled})",
                    file=sys.stderr
                )
            
            # Store with target name as key, using 'enabled' and 'total' fields as expected by the script
            targets[target_name] = {
                "enabled": total_enabled,
                "disabled": total_disabled,
                "total": total_tests,
                "enabled_percentage": round(total_enabled / total_tests * 100, 1) if total_tests > 0 else 0.0
            }
        
        wb.close()
        
        if not targets:
            raise ValueError("No data found in Excel file")
        
        return targets
        
    except Exception as e:
        raise ValueError(f"Error reading Excel file: {e}")

def generate_statistics(targets):
    """
    Generate overall statistics from target data.
    
    Args:
        targets: Dictionary of target data (target_name -> stats dict)
        
    Returns:
        Dictionary with overall statistics
    """
    total_tests_sum = sum(t["total"] for t in targets.values())
    total_enabled_sum = sum(t["enabled"] for t in targets.values())
    total_disabled_sum = sum(t["disabled"] for t in targets.values())
    
    # Count targets by category
    hw_targets = [name for name in targets.keys() if name.startswith("HW_")]
    vstb_targets = [name for name in targets.keys() if name.startswith("vSTB_")]
    
    # Find targets with zero tests
    zero_test_targets = [name for name, stats in targets.items() if stats["total"] == 0]
    
    return {
        "total_targets": len(targets),
        "total_tests": total_tests_sum,
        "total_enabled": total_enabled_sum,
        "total_disabled": total_disabled_sum,
        "overall_enabled_percentage": round(total_enabled_sum / total_tests_sum * 100, 1) if total_tests_sum > 0 else 0.0,
        "hw_targets_count": len(hw_targets),
        "vstb_targets_count": len(vstb_targets),
        "targets_with_zero_tests": zero_test_targets
    }

def create_json_output(excel_file, output_file):
    """
    Create JSON output from Excel file.
    
    Args:
        excel_file: Path to input Excel file
        output_file: Path to output JSON file
    """
    print(f"Reading test reference data from: {excel_file}")
    
    # Read Excel data
    targets = read_excel_to_dict(excel_file)
    
    # Generate statistics
    stats = generate_statistics(targets)
    
    # Create JSON structure
    json_data = {
        "metadata": {
            "generated_at": datetime.now(timezone.utc).isoformat(),
            "source_file": os.path.basename(excel_file),
            "description": "Test reference baseline data for trend tracking in evo_mw release workflow"
        },
        "statistics": stats,
        "targets": targets
    }
    
    # Write JSON file
    with open(output_file, 'w', encoding='utf-8') as f:
        json.dump(json_data, f, indent=2, ensure_ascii=False)
    
    print(f"✅ Generated JSON file: {output_file}")
    print(f"   Total targets: {stats['total_targets']}")
    print(f"   Total tests: {stats['total_tests']}")
    print(f"   Total enabled: {stats['total_enabled']} ({stats['overall_enabled_percentage']}%)")
    print(f"   Total disabled: {stats['total_disabled']}")
    
    if stats["targets_with_zero_tests"]:
        print(f"   ℹ️  Targets with zero tests: {', '.join(stats['targets_with_zero_tests'])}")

def main():
    """Main entry point for the script."""
    # Determine file paths
    script_dir = os.path.dirname(os.path.abspath(__file__))
    
    if len(sys.argv) > 1:
        excel_file = sys.argv[1]
    else:
        excel_file = os.path.join(script_dir, "test_reference_baseline.xlsx")
    
    if len(sys.argv) > 2:
        output_file = sys.argv[2]
    else:
        output_file = os.path.join(script_dir, "test_enablement_baseline.json")
    
    try:
        create_json_output(excel_file, output_file)
        return 0
    except Exception as e:
        print(f"❌ Error: {e}", file=sys.stderr)
        return 1

if __name__ == "__main__":
    sys.exit(main())
