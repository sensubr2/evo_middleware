#!/usr/bin/env python3
"""
Generate CSV report from DAILY_RUN_Link.xml similar to parse_daily_run.py tables.

The CSV contains three logical sections (with blank separator lines):
  1. Suite Summary (Suite Name, Total Tests, Enabled, Disabled, Notes, Enabled Test Names CSV)
  2. Enabled Tests  (Suite Name, Test Name)
  3. Disabled Tests (Suite Name, Test Name)

Usage:
  python3 parse_daily_run_to_csv.py <path_to_DAILY_RUN_Link.xml> [output_csv_path]
If output_csv_path is omitted, CSV is written to STDOUT.

Notes:
- Resolves linked test XML files using the same logic as parse_daily_run.py.
- Test XMLs are expected to contain <testcase> or <test> elements with an 'enable' attribute.
- A test is considered enabled only if attribute enable="true" (case-insensitive exact match 'true').
- Missing test XML files will be noted in the summary.
"""
import sys
import os
import csv
import xml.etree.ElementTree as ET
from typing import List, Tuple, Dict, Optional

# ---------------- Path & Parsing Helpers ---------------- #

def get_suite_name(link_name: str) -> str:
    return os.path.splitext(os.path.basename(link_name))[0]

def find_test_xml(base_dir: str, link_name: str) -> Optional[str]:
    """Locate the referenced test XML using heuristics.
    1. Relative to repo: ../../evo_tools/droid/application/java/bin/asset/<link_name>
    2. Relative to DAILY_RUN_Link.xml directory
    3. Walk parent directory tree searching for filename
    """
    script_dir = os.path.dirname(os.path.realpath(__file__))
    repo_asset_root = os.path.normpath(os.path.join(script_dir, '..', '..', 'evo_tools', 'droid', 'application', 'java', 'bin', 'asset'))

    candidate = os.path.join(repo_asset_root, link_name)
    if os.path.exists(candidate):
        return candidate

    candidate = os.path.join(base_dir, link_name)
    if os.path.exists(candidate):
        return candidate

    filename = os.path.basename(link_name)
    search_root = os.path.dirname(base_dir)
    for root, _dirs, files in os.walk(search_root):
        if filename in files:
            return os.path.join(root, filename)
    return None

def parse_test_xml(test_xml_path: str) -> Tuple[List[str], List[str]]:
    enabled_tests: List[str] = []
    disabled_tests: List[str] = []
    try:
        tree = ET.parse(test_xml_path)
        root = tree.getroot()
        # Support both <testcase> and <test>
        all_tests = root.findall('.//testcase')
        if not all_tests:
            all_tests = root.findall('.//test')
        for t in all_tests:
            test_name = t.get('name', 'Unnamed Test')
            if t.get('enable') == 'true':  # strict match as in original logic
                enabled_tests.append(test_name)
            else:
                disabled_tests.append(test_name)
    except ET.ParseError as e:
        sys.stderr.write(f"XML parse error in {test_xml_path}: {e}\n")
    except Exception as e:
        sys.stderr.write(f"Error processing {test_xml_path}: {e}\n")
    return enabled_tests, disabled_tests

# ---------------- Main Processing ---------------- #

def build_report(link_xml_path: str):
    if not os.path.exists(link_xml_path):
        raise FileNotFoundError(f"Link XML not found: {link_xml_path}")
    try:
        tree = ET.parse(link_xml_path)
        root = tree.getroot()
    except ET.ParseError as e:
        raise RuntimeError(f"Failed to parse DAILY_RUN_Link.xml: {e}")

    base_dir = os.path.dirname(link_xml_path)

    summary_rows = []  # (suite, total, enabled, disabled, notes, enabled_list_joined)
    enabled_tests_rows = []  # (suite, test_name)
    disabled_tests_rows = []  # (suite, test_name)

    links = root.findall('.//link[@enable="true"]')
    if not links:
        summary_rows.append(("N/A", 0, 0, 0, "No enabled suites found", ""))
        return summary_rows, enabled_tests_rows, disabled_tests_rows

    for link in links:
        link_name = link.get('name', '')
        suite_name = get_suite_name(link_name)
        test_xml_path = find_test_xml(base_dir, link_name)
        if not test_xml_path:
            summary_rows.append((suite_name, 0, 0, 0, f"Test XML not found ({link_name})", ""))
            continue
        enabled_tests, disabled_tests = parse_test_xml(test_xml_path)
        enabled_count = len(enabled_tests)
        disabled_count = len(disabled_tests)
        total_tests = enabled_count + disabled_count
        notes = ''
        summary_rows.append((suite_name, total_tests, enabled_count, disabled_count, notes, ';'.join(enabled_tests)))
        for t in enabled_tests:
            enabled_tests_rows.append((suite_name, t))
        for t in disabled_tests:
            disabled_tests_rows.append((suite_name, t))

    return summary_rows, enabled_tests_rows, disabled_tests_rows

# ---------------- CSV Writer ---------------- #

def write_csv(out_path: Optional[str], summary_rows, enabled_rows, disabled_rows):
    out_file = None
    close_after = False
    if out_path:
        try:
            out_file = open(out_path, 'w', newline='', encoding='utf-8')
            close_after = True
        except PermissionError:
            sys.stderr.write(f"ERROR: Permission denied to write to '{out_path}'.\n")
            sys.stderr.write("Please check directory permissions or try running with elevated privileges,\n")
            sys.stderr.write("for example: 'sudo -u evogen python3 ...' if 'evogen' is the correct user.\n")
            raise  # Re-raise the exception to be caught by the main error handler
    else:
        out_file = sys.stdout

    try:
        w = csv.writer(out_file)
        # Section 1: Summary
        w.writerow(["Suite Summary"])  # header marker
        w.writerow(["Suite Name", "Total Tests", "Enabled", "Disabled", "Notes", "Enabled Test Names (semicolon separated)"])
        for r in summary_rows:
            w.writerow(r)
        if summary_rows and any(r[1] for r in summary_rows):
            agg_total = sum(r[1] for r in summary_rows)
            agg_enabled = sum(r[2] for r in summary_rows)
            agg_disabled = sum(r[3] for r in summary_rows)
            w.writerow(["TOTAL", agg_total, agg_enabled, agg_disabled, '', ''])
        w.writerow([])
        # Section 2: Enabled tests
        w.writerow(["Enabled Tests"])  # header marker
        w.writerow(["Suite Name", "Test Name"])
        if enabled_rows:
            for r in enabled_rows:
                w.writerow(r)
        else:
            w.writerow(["N/A", "<none>"])
        w.writerow([])
        # Section 3: Disabled tests (currently may be empty because original logic does not enumerate them)
        w.writerow(["Disabled Tests"])  # header marker
        w.writerow(["Suite Name", "Test Name"])
        if disabled_rows:
            for r in disabled_rows:
                w.writerow(r)
        else:
            w.writerow(["N/A", "<none>"])
    finally:
        if close_after:
            out_file.close()

# ---------------- Entry Point ---------------- #

def main(argv: List[str]):
    if len(argv) not in (2, 3):
        print("Usage: python3 parse_daily_run_to_csv.py <path_to_DAILY_RUN_Link.xml> [output_csv]", file=sys.stderr)
        return 2
    link_xml = argv[1]
    out_csv = argv[2] if len(argv) == 3 else None
    try:
        summary_rows, enabled_rows, disabled_rows = build_report(link_xml)
    except Exception as e:
        print(f"ERROR: {e}", file=sys.stderr)
        return 1
    write_csv(out_csv, summary_rows, enabled_rows, disabled_rows)
    return 0

if __name__ == '__main__':
    sys.exit(main(sys.argv))
