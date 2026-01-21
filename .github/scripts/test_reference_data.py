#!/usr/bin/env python3
"""
Generate test reference data Excel file for trend generation.

This script creates an Excel file containing baseline test count data
for various target platforms. This data is used as a reference for
tracking test enablement trends over time in the evo_mw release agent.

The file includes:
- Target Name: Platform/device identifier
- Total Tests: Total number of tests for the target
- Total Enabled: Number of enabled tests
- Total Disabled: Number of disabled tests

Note: Hardware targets (HW_*) with zero test counts are placeholders for
future test development or indicate platforms without current test coverage.

Usage:
    python3 test_reference_data.py [output_path]
    
If output_path is not provided, defaults to 'test_reference_baseline.xlsx'
in the current directory.
"""

import sys
import os
from openpyxl import Workbook
from openpyxl.styles import Font, Alignment, PatternFill
from openpyxl.utils import get_column_letter

# Test reference data - baseline test counts for each target
# Format: (target_name, total_tests, total_enabled, total_disabled)
# Note: Hardware targets (HW_*) currently have no tests defined
TEST_REFERENCE_DATA = [
    ("HW_PVRHD_Leo", 0, 0, 0),
    ("HW_ZapHD_Nova", 0, 0, 0),
    ("HW_ZapHDHEVC_IVY", 0, 0, 0),
    ("vSTB_DvrliteType1.5HD_Humax", 103, 65, 38),
    ("vSTB_DvrliteType1.5HD_Tch", 103, 65, 38),
    ("vSTB_DvrliteType2HD_Tch", 103, 65, 38),
    ("vSTB_Kaon_7325", 100, 62, 38),
    ("vSTB_PVRHD_Leo", 102, 64, 38),
    ("vSTB_PVRHD_Pace", 103, 65, 38),
    ("vSTB_PVRHD_Tch", 103, 65, 38),
    ("vSTB_ZapHD_Jade", 59, 53, 6),
    ("vSTB_ZapHD_Jupiter", 59, 53, 6),
    ("vSTB_ZapHD_Kaon", 59, 53, 6),
    ("vSTB_ZapHD_Nova", 59, 53, 6),
    ("vSTB_ZapHD_Pace", 59, 53, 6),
    ("vSTB_ZapHD_Panna", 60, 54, 6),
    ("vSTB_ZapHD_Phoenix1", 60, 54, 6),
    ("vSTB_ZapHD_T51", 60, 54, 6),
    ("vSTB_ZapHD_T52", 60, 54, 6),
    ("vSTB_ZapHD_Tch", 59, 53, 6),
    ("vSTB_ZapHD_Zoran", 59, 53, 6),
    ("vSTB_ZapHDHEVC_IVY", 60, 54, 6),
]

def validate_test_data():
    """
    Validate test reference data for consistency.
    
    Checks:
    1. Total tests equals enabled + disabled for each target
    2. No negative values
    
    Raises:
        ValueError: If data validation fails
    """
    errors = []
    
    for idx, (target_name, total_tests, total_enabled, total_disabled) in enumerate(TEST_REFERENCE_DATA, 1):
        # Check that total equals sum of enabled and disabled
        expected_total = total_enabled + total_disabled
        if total_tests != expected_total:
            errors.append(
                f"Row {idx} ({target_name}): Total tests ({total_tests}) != "
                f"Enabled ({total_enabled}) + Disabled ({total_disabled}) = {expected_total}"
            )
        
        # Check for negative values
        if total_tests < 0 or total_enabled < 0 or total_disabled < 0:
            errors.append(
                f"Row {idx} ({target_name}): Contains negative values - "
                f"Total: {total_tests}, Enabled: {total_enabled}, Disabled: {total_disabled}"
            )
    
    if errors:
        error_msg = "Data validation failed:\n" + "\n".join(errors)
        raise ValueError(error_msg)
    
    print("✅ Data validation passed - all test counts are consistent")

def create_test_reference_excel(output_path):
    """
    Create an Excel file with test reference data.
    
    Args:
        output_path: Path where the Excel file should be saved
    """
    # Validate data before creating file
    validate_test_data()
    
    # Create a new workbook and select the active sheet
    wb = Workbook()
    ws = wb.active
    ws.title = "Test Reference Data"
    
    # Define header style
    header_font = Font(bold=True, size=12, color="FFFFFF")
    header_fill = PatternFill(start_color="4472C4", end_color="4472C4", fill_type="solid")
    header_alignment = Alignment(horizontal="center", vertical="center")
    
    # Define data alignment
    data_alignment = Alignment(horizontal="center", vertical="center")
    
    # Write header row
    headers = ["Target Name", "Total Tests", "Total Enabled", "Total Disabled"]
    for col_num, header in enumerate(headers, 1):
        cell = ws.cell(row=1, column=col_num)
        cell.value = header
        cell.font = header_font
        cell.fill = header_fill
        cell.alignment = header_alignment
    
    # Write data rows
    for row_num, (target_name, total_tests, total_enabled, total_disabled) in enumerate(TEST_REFERENCE_DATA, 2):
        ws.cell(row=row_num, column=1, value=target_name)
        ws.cell(row=row_num, column=2, value=total_tests).alignment = data_alignment
        ws.cell(row=row_num, column=3, value=total_enabled).alignment = data_alignment
        ws.cell(row=row_num, column=4, value=total_disabled).alignment = data_alignment
    
    # Auto-adjust column widths
    for col_num in range(1, len(headers) + 1):
        column_letter = get_column_letter(col_num)
        
        # Calculate max length for column
        max_length = len(headers[col_num - 1])
        for row_num in range(2, len(TEST_REFERENCE_DATA) + 2):
            cell_value = ws.cell(row=row_num, column=col_num).value
            if cell_value:
                max_length = max(max_length, len(str(cell_value)))
        
        # Set column width with some padding
        ws.column_dimensions[column_letter].width = max_length + 2
    
    # Freeze the header row
    ws.freeze_panes = "A2"
    
    # Save the workbook
    wb.save(output_path)
    print(f"✅ Test reference data Excel file created: {output_path}")
    print(f"   Total targets: {len(TEST_REFERENCE_DATA)}")
    
    # Calculate and display summary statistics
    total_tests_sum = sum(data[1] for data in TEST_REFERENCE_DATA)
    total_enabled_sum = sum(data[2] for data in TEST_REFERENCE_DATA)
    total_disabled_sum = sum(data[3] for data in TEST_REFERENCE_DATA)
    
    print(f"   Total tests across all targets: {total_tests_sum}")
    print(f"   Total enabled tests: {total_enabled_sum}")
    print(f"   Total disabled tests: {total_disabled_sum}")
    
    # Identify targets with zero tests
    zero_test_targets = [data[0] for data in TEST_REFERENCE_DATA if data[1] == 0]
    if zero_test_targets:
        print(f"   ℹ️  Targets with zero tests ({len(zero_test_targets)}): {', '.join(zero_test_targets)}")

def main():
    """Main entry point for the script."""
    # Determine output path
    if len(sys.argv) > 1:
        output_path = sys.argv[1]
    else:
        # Default to current directory
        output_path = os.path.join(os.path.dirname(__file__), "test_reference_baseline.xlsx")
    
    try:
        create_test_reference_excel(output_path)
        return 0
    except Exception as e:
        print(f"❌ Error creating Excel file: {e}", file=sys.stderr)
        return 1

if __name__ == "__main__":
    sys.exit(main())
