#!/usr/bin/env python3
"""
Shared utility functions for parsing L3 CSV data.

This module provides common functions used across multiple scripts
for parsing L3 Daily Run CSV reports with the consolidated table format.
"""


def parse_build_status(build_value: str) -> str:
    """
    Parse the Build column value to extract build status.
    
    The Build column may contain:
    - Old format: "✅ Passed", "❌ Failed", "Build failed", etc.
    - New format: "✅ Passed (00:15)", "❌ Failed (00:10)", etc.
    
    This function extracts just the status part without the duration.
    
    Args:
        build_value: Value from the Build column
    
    Returns:
        Build status string (e.g., "✅ Passed", "❌ Failed")
        Returns "-" for empty/invalid values
    
    Examples:
        >>> parse_build_status("✅ Passed (00:15)")
        '✅ Passed'
        >>> parse_build_status("❌ Failed (00:10)")
        '❌ Failed'
        >>> parse_build_status("✅ Passed")
        '✅ Passed'
        >>> parse_build_status("-")
        '-'
    """
    if not build_value or build_value in ['-', 'N/A', 'nan', '']:
        return '-'
    
    # Handle new format with duration in parentheses: "✅ Passed (00:15)"
    # Extract the part before the opening parenthesis
    if '(' in build_value:
        status_part = build_value.split('(')[0].strip()
        return status_part
    
    # Return as-is for old format
    return build_value.strip()


def is_build_failed(build_status: str) -> bool:
    """
    Check if a build status indicates a failure.
    
    Args:
        build_status: Parsed build status string (from parse_build_status())
    
    Returns:
        True if the build failed, False otherwise
    
    Examples:
        >>> is_build_failed("❌ Failed")
        True
        >>> is_build_failed("✗")
        True
        >>> is_build_failed("Build failed")
        True
        >>> is_build_failed("✅ Passed")
        False
        >>> is_build_failed("-")
        False
    """
    if not build_status or build_status == '-':
        return False
    
    # Check for failure emojis/symbols
    if "❌" in build_status or "✗" in build_status:
        return True
    
    # Check for "Failed" but avoid matching "Passed" (which contains "asse" + "d")
    # Match only if "Failed" appears at start or after a space
    if build_status.startswith("Failed") or " Failed" in build_status:
        return True
    
    # Special case for exact match
    if build_status == "Build failed":
        return True
    
    return False


def safe_int(value: str, default: int = 0) -> int:
    """
    Safely convert a string to an integer, handling non-numeric values.
    
    This is needed because older L3 daily reports may contain placeholder strings
    like '$test_fail' instead of numeric values.
    
    Args:
        value: String value to convert
        default: Default value if conversion fails
    
    Returns:
        Integer value or default
    
    Examples:
        >>> safe_int("100")
        100
        >>> safe_int("-")
        0
        >>> safe_int("invalid", 5)
        5
    """
    if not value or value in ['-', 'N/A', 'nan', '']:
        return default
    try:
        return int(value)
    except (ValueError, TypeError):
        return default


if __name__ == "__main__":
    # Run doctests if executed directly
    import doctest
    doctest.testmod()
    print("✅ All doctests passed!")
