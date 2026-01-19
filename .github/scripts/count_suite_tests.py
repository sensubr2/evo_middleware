#!/usr/bin/env python3
"""
Script to count total test cases from Suite XML files in the build directory.
This provides the expected test count even when DroidStreamFile.xml is not generated.

Usage:
    python3 count_suite_tests.py <build_path>
    
Where build_path points to the NDS directory, e.g.:
    build/bizkb1_v/multiprocess/release/VSTB_X86_32BIT_LINUX_01/fs/NDS/

The script looks for: asset/config/testcases/ within the build path
and counts all *TestCase*.xml files (excluding *Suite.xml files)

Returns:
    Integer count of total test cases, or 0 if path not found
"""

import sys
import os
from pathlib import Path


def count_test_cases(build_path):
    """
    Count total test case XML files in Suite directories.
    
    Args:
        build_path: Path to the NDS build directory
        
    Returns:
        Total count of test case XML files
    """
    # Construct the testcases path
    testcases_path = Path(build_path) / "asset" / "config" / "testcases"
    
    if not testcases_path.exists():
        print(f"Warning: testcases path not found: {testcases_path}", file=sys.stderr)
        return 0
    
    total_count = 0
    
    # Iterate through all suite directories
    for suite_dir in testcases_path.iterdir():
        if not suite_dir.is_dir():
            continue
            
        # Count XML files that are NOT Suite.xml files
        # (TestCase XML files contain the actual test definitions)
        for xml_file in suite_dir.glob("*.xml"):
            # Skip Suite.xml files, count only TestCase XML files
            if not xml_file.name.endswith("Suite.xml"):
                total_count += 1
    
    return total_count


def main():
    """Main function to count and print test cases."""
    if len(sys.argv) < 2:
        print("Usage: python3 count_suite_tests.py <build_path>", file=sys.stderr)
        print("Example: python3 count_suite_tests.py build/bizkb1_v/multiprocess/release/VSTB_X86_32BIT_LINUX_01/fs/NDS/", file=sys.stderr)
        sys.exit(1)
    
    build_path = sys.argv[1]
    
    if not os.path.exists(build_path):
        print(f"Error: Build path does not exist: {build_path}", file=sys.stderr)
        sys.exit(1)
    
    total = count_test_cases(build_path)
    
    # Print only the count (for easy parsing in shell scripts)
    print(total)
    
    return 0


if __name__ == "__main__":
    sys.exit(main())
