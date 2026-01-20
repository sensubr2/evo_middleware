#!/usr/bin/env python3
"""
Analyze L3 Workflow Failures with Test-Level Details

This script analyzes L3 test workflow runs for a configurable time period (minimum 5 days)
and generates a failure report grouped by:
1. Project (Tataplay, Bein, Beinc, Airtel)
2. Target Type (HW, vSTB)
3. Individual test failures (Intermittent vs Continuous)

The script supports analyzing runs from:
- agent_release_tag_report.yml (current integrated workflow)
- L3_DailyRun.yml (legacy separate workflow)

Features:
- Job-level failure tracking
- Test-level failure analysis from artifacts
- Executive summary with statistics
- Project vs Target structured report
- Intermittent vs Continuous failure classification

Usage:
    python analyze_l3_workflow_failures.py [--token GITHUB_TOKEN] [--days DAYS] [--workflow WORKFLOW]
    
    DAYS should be at least 5 for meaningful trend analysis (default: 10)
    WORKFLOW can be comma-separated list of workflows to search (default: both agent_release_tag_report.yml and L3_DailyRun.yml)
"""

import argparse
import csv
import glob
import io
import os
import re
import sys
import zipfile
from collections import defaultdict
from datetime import datetime, timedelta
from typing import Dict, List, Optional, Tuple
from datetime import timezone

import requests

# Standard library imports for data handling
import json
from pathlib import Path

# Import shared L3 CSV utilities
from l3_csv_utils import parse_build_status, safe_int, is_build_failed

# Try to import xml.etree.ElementTree for XML parsing
try:
    import xml.etree.ElementTree as ET
    XML_AVAILABLE = True
except ImportError:
    XML_AVAILABLE = False
    print("Warning: xml.etree.ElementTree not available for XML parsing", file=sys.stderr)

# Try to import matplotlib for graph generation
try:
    import matplotlib
    matplotlib.use('Agg')  # Use non-interactive backend
    import matplotlib.pyplot as plt
    import matplotlib.dates as mdates
    MATPLOTLIB_AVAILABLE = True
except ImportError:
    MATPLOTLIB_AVAILABLE = False
    print("Warning: matplotlib not available, graphs will not be generated", file=sys.stderr)


# Graph layout constants
TARGET_BAR_WIDTH_MULTIPLIER = 0.8  # Width multiplier for target bars based on number of targets
TARGET_MIN_FIGURE_WIDTH = 12  # Minimum figure width in inches
DATE_LABEL_Y_OFFSET = 0.05  # Y-axis offset (5% below baseline) for date labels in Project Summary chart

# Data table styling constants
TABLE_HEADER_COLOR = '#3498db'  # Consistent header color for all data tables in graphs
TABLE_FONT_SIZE = 8  # Default/recommended font size for table text (tables may adjust based on content and space)

# Chart scaling and label positioning constants
MIN_Y_RANGE_THRESHOLD = 20  # Minimum y-axis range threshold for detecting compressed data
MIN_PADDING = 20  # Minimum padding in units when expanding compressed y-axis
PADDING_PERCENTAGE = 0.2  # Padding percentage (20%) of max value for y-axis expansion
LABEL_OFFSET_PERCENTAGE = 0.05  # Label offset percentage (5%) for creating gap between labels and lines

# Sanity test requirements (constant values for reference - fallback when dynamic count unavailable)
# NOTE: These are fallback values. The actual test count should be read from test_enablement_stats.json
# which is generated from DAILY_RUN_Link.xml configuration for each target
SANITY_TOTAL_REQUIREMENT = 277  # Fallback: Required number of sanity tests per target
CAN_AUTOMATE_REQUIREMENT = 157  # Fallback: Required number of automatable tests per target

# Project health assessment thresholds
HEALTH_PASS_RATE_EXCELLENT = 95.0  # Pass rate threshold for healthy status (%)
HEALTH_PASS_RATE_GOOD = 90.0  # Pass rate threshold for moderate status (%)
HEALTH_CONTINUOUS_FAILURES_MAX = 5  # Maximum continuous failures for conditional approval

# Configuration: Target names that are classified as vSTB
# Update this list when new vSTB targets are added to the test infrastructure
# Tataplay vSTB targets: zap, pvr, leo, nova, phoenix, panna, jupiter, jade
# Airtel vSTB targets (1): bizkb1_v (Kaon 7325 only)
VSTB_TARGET_NAMES = [
    # Tataplay vSTB
    "zap", "pvr", "leo", "nova", "phoenix", "panna", "jupiter", "jade",
    # Airtel vSTB (1 target - Kaon 7325 only)
    "bizkb1_v",   # vSTB_Kaon_7325
]


def parse_config_xml_for_enabled_tests(config_link_file: str, base_config_path: str) -> int:
    """
    Parse a main configuration XML file (e.g., Master_RUN_LINK.xml or DAILY_RUN_Link.xml)
    to extract and count all enabled tests from TestRuns XML files.
    
    This function:
    1. Parses all <link> entries from the main configuration XML
    2. For each link with enable="true" that references config/TestRuns/*.xml:
       - Opens the referenced XML file
       - Counts enabled testcases (enable="true") within enabled suites (enable="true")
    
    Args:
        config_link_file: Path to the main configuration XML file (e.g., Master_RUN_LINK.xml)
        base_config_path: Base path to resolve relative config file paths 
                         (e.g., /path/to/evo_tools/droid/application/java/bin/asset/)
    
    Returns:
        Total count of enabled tests across all enabled TestRuns XML files
    """
    if not XML_AVAILABLE:
        return 0
    
    if not os.path.exists(config_link_file):
        print(f"Warning: Config link file not found: {config_link_file}", file=sys.stderr)
        return 0
    
    total_enabled_tests = 0
    
    try:
        # Parse the main config link file
        tree = ET.parse(config_link_file)
        root = tree.getroot()
        
        # Find all <link> elements with enable="true" and name containing "config/TestRuns"
        for link in root.findall('.//link'):
            link_name = link.get('name', '')
            link_enabled = link.get('enable', 'false').lower() == 'true'
            
            # Only process enabled links that reference TestRuns
            if link_enabled and 'config/TestRuns' in link_name:
                # Construct full path to the test XML file
                test_xml_path = os.path.join(base_config_path, link_name)
                
                if not os.path.exists(test_xml_path):
                    print(f"  Warning: TestRun XML not found: {test_xml_path}", file=sys.stderr)
                    continue
                
                # Parse the test XML file to count enabled tests
                try:
                    test_tree = ET.parse(test_xml_path)
                    test_root = test_tree.getroot()
                    
                    # Count enabled tests in this file
                    file_test_count = 0
                    
                    # Find all enabled test cases within enabled suites
                    for suite in test_root.findall('.//suite'):
                        suite_enabled = suite.get('enable', 'false').lower() == 'true'
                        
                        if suite_enabled:
                            # Use './testcase' to find only direct children, not nested testcases
                            for testcase in suite.findall('./testcase'):
                                testcase_enabled = testcase.get('enable', 'false').lower() == 'true'
                                if testcase_enabled:
                                    file_test_count += 1
                    
                    if file_test_count > 0:
                        total_enabled_tests += file_test_count
                        print(f"  Parsed {os.path.basename(test_xml_path)}: found {file_test_count} enabled tests", file=sys.stderr)
                    
                except Exception as e:
                    print(f"  Warning: Failed to parse {test_xml_path}: {e}", file=sys.stderr)
        
        return total_enabled_tests
        
    except Exception as e:
        print(f"Warning: Failed to parse config link file {config_link_file}: {e}", file=sys.stderr)
        return 0


def get_workflow_runs(owner: str, repo: str, workflow_id: str, token: str, days: int = 10, branch: Optional[str] = None) -> Tuple[List[Dict], str, str]:
    """
    Fetch L3 workflow runs for the specified number of days.
    Supports both L3_DailyRun.yml and agent_release_tag_report.yml workflows.
    
    Args:
        owner: Repository owner
        repo: Repository name
        workflow_id: Workflow ID or filename (can be a single workflow or comma-separated list)
        token: GitHub API token
        days: Number of days to look back (default: 10 - minimum 5 recommended for trend analysis)
        branch: Branch to filter runs (optional)
    
    Returns:
        Tuple of (workflow runs list, start_date string, end_date string)
    """
    headers = {
        "Authorization": f"Bearer {token}",
        "Accept": "application/vnd.github+json",
        "X-GitHub-Api-Version": "2022-11-28"
    }
    
    # Use current date as the end date to ensure we always analyze the last N days
    # from today, including the current day's run if it exists
    end_date = datetime.now(timezone.utc).replace(hour=23, minute=59, second=59)
    print(f"Using current date as end date: {end_date.strftime('%Y-%m-%d')}", file=sys.stderr)
    
    # Calculate start date based on the end date
    start_date = end_date - timedelta(days=days-1)  # -1 because end date is inclusive
    
    # Support multiple workflows (comma-separated)
    workflow_ids = [wf.strip() for wf in workflow_id.split(',')]
    all_runs = []
    
    for wf_id in workflow_ids:
        print(f"Fetching runs from workflow: {wf_id}", file=sys.stderr)
        
        # Fetch all runs in the date range for this workflow
        url = f"https://api.github.com/repos/{owner}/{repo}/actions/workflows/{wf_id}/runs"
        params = {
            "per_page": 100,
            "created": f">={start_date.isoformat()}"
        }
        
        # Add branch filter if specified
        if branch:
            params["branch"] = branch
        
        page = 1
        
        while True:
            params["page"] = page
            response = requests.get(url, headers=headers, params=params)
            response.raise_for_status()
            data = response.json()
            
            if not data.get("workflow_runs"):
                break
            
            all_runs.extend(data["workflow_runs"])
            
            # Stop if we have enough or no more pages
            if len(data["workflow_runs"]) < params["per_page"] or page >= 3:
                break
            
            page += 1
        
        print(f"  Found {len([r for r in all_runs if r.get('path', '').endswith(wf_id)])} runs from {wf_id}", file=sys.stderr)
    
    # Filter to only completed runs within the date range
    filtered_runs = [
        run for run in all_runs
        if run["status"] == "completed" and 
           datetime.fromisoformat(run["created_at"].replace("Z", "+00:00")) >= start_date.replace(tzinfo=timezone.utc)
    ]
    
    # Sort by created_at descending (most recent first)
    filtered_runs.sort(key=lambda x: x["created_at"], reverse=True)
    
    print(f"Found {len(filtered_runs)} total completed runs between {start_date.strftime('%Y-%m-%d')} and {end_date.strftime('%Y-%m-%d')}", file=sys.stderr)
    
    # Return ALL runs within the date range (not limited to 'days' count)
    # This ensures we analyze all runs that occurred in the last N days
    # Also return the actual date range for reporting
    return filtered_runs, start_date.strftime("%Y-%m-%d"), end_date.strftime("%Y-%m-%d")


def get_workflow_jobs(owner: str, repo: str, run_id: int, token: str) -> List[Dict]:
    """
    Fetch jobs for a specific workflow run.
    
    Args:
        owner: Repository owner
        repo: Repository name
        run_id: Workflow run ID
        token: GitHub API token
    
    Returns:
        List of job dictionaries
    """
    headers = {
        "Authorization": f"Bearer {token}",
        "Accept": "application/vnd.github+json",
        "X-GitHub-Api-Version": "2022-11-28"
    }
    
    url = f"https://api.github.com/repos/{owner}/{repo}/actions/runs/{run_id}/jobs"
    params = {"per_page": 100}
    
    all_jobs = []
    page = 1
    
    while True:
        params["page"] = page
        response = requests.get(url, headers=headers, params=params)
        response.raise_for_status()
        data = response.json()
        
        if not data.get("jobs"):
            break
        
        all_jobs.extend(data["jobs"])
        
        if len(data["jobs"]) < params["per_page"]:
            break
        
        page += 1
    
    return all_jobs


def get_workflow_artifacts(owner: str, repo: str, run_id: int, token: str) -> List[Dict]:
    """
    Fetch artifacts for a specific workflow run.
    
    Args:
        owner: Repository owner
        repo: Repository name
        run_id: Workflow run ID
        token: GitHub API token
    
    Returns:
        List of artifact dictionaries
    """
    headers = {
        "Authorization": f"Bearer {token}",
        "Accept": "application/vnd.github+json",
        "X-GitHub-Api-Version": "2022-11-28"
    }
    
    url = f"https://api.github.com/repos/{owner}/{repo}/actions/runs/{run_id}/artifacts"
    params = {"per_page": 100}
    
    try:
        response = requests.get(url, headers=headers, params=params)
        response.raise_for_status()
        data = response.json()
        return data.get("artifacts", [])
    except Exception as e:
        print(f"  Warning: Could not fetch artifacts for run {run_id}: {e}", file=sys.stderr)
        return []


def download_artifact(artifact_url: str, token: str) -> Optional[bytes]:
    """
    Download an artifact as bytes.
    
    Args:
        artifact_url: URL to download the artifact
        token: GitHub API token
    
    Returns:
        Artifact content as bytes, or None if download failed
    """
    headers = {
        "Authorization": f"Bearer {token}",
        "Accept": "application/vnd.github+json",
        "X-GitHub-Api-Version": "2022-11-28"
    }
    
    try:
        response = requests.get(artifact_url, headers=headers, stream=True)
        response.raise_for_status()
        return response.content
    except Exception as e:
        print(f"  Warning: Could not download artifact: {e}", file=sys.stderr)
        return None


def parse_csv_from_artifact(artifact_content: bytes, csv_filename: str) -> Optional[List[Dict[str, str]]]:
    """
    Parse CSV file from artifact zip.
    
    Args:
        artifact_content: Artifact zip file content as bytes
        csv_filename: Name of the CSV file to extract
    
    Returns:
        List of dictionaries representing CSV rows, or None if parsing failed
    """
    try:
        with zipfile.ZipFile(io.BytesIO(artifact_content)) as zf:
            # Prefer exact match to csv_filename, fallback to any _summary.csv file, then any .csv file
            exact_match = [f for f in zf.namelist() if os.path.basename(f) == csv_filename]
            summary_matches = [f for f in zf.namelist() if f.endswith('_summary.csv')]
            any_csv_matches = [f for f in zf.namelist() if f.endswith('.csv') and not f.startswith('__MACOSX')]

            if exact_match:
                selected_file = exact_match[0]
                print(f"  Info: Found exact CSV match: {selected_file}", file=sys.stderr)
            elif summary_matches:
                selected_file = summary_matches[0]
                print(f"  Info: Using fallback summary CSV: {selected_file}", file=sys.stderr)
            elif any_csv_matches:
                selected_file = any_csv_matches[0]
                print(f"  Info: Using first CSV file found: {selected_file}", file=sys.stderr)
            else:
                print(f"  Warning: No CSV file found in artifact (searched for '{csv_filename}', '_summary.csv', or any '.csv' file)", file=sys.stderr)
                return None

            # Read the selected CSV
            with zf.open(selected_file) as f:
                content = f.read().decode('utf-8')
                reader = csv.DictReader(io.StringIO(content))
                return list(reader)
    except Exception as e:
        print(f"  Warning: Could not parse CSV from artifact: {e}", file=sys.stderr)
        return None


def parse_all_csvs_from_artifact(artifact_content: bytes) -> List[Dict[str, str]]:
    """
    Parse ALL CSV files from artifact zip and combine them.
    
    Args:
        artifact_content: Artifact zip file content as bytes
    
    Returns:
        Combined list of dictionaries representing CSV rows from all CSV files
    """
    all_csv_data = []
    try:
        with zipfile.ZipFile(io.BytesIO(artifact_content)) as zf:
            # Find all summary CSV files (excluding macOS metadata)
            summary_matches = [f for f in zf.namelist() 
                             if f.endswith('_summary.csv') and not f.startswith('__MACOSX')]
            
            if not summary_matches:
                # Fallback to any CSV file
                summary_matches = [f for f in zf.namelist() 
                                 if f.endswith('.csv') and not f.startswith('__MACOSX')]
            
            if not summary_matches:
                print(f"  Warning: No CSV files found in artifact", file=sys.stderr)
                return []
            
            print(f"  Info: Found {len(summary_matches)} CSV file(s) in artifact", file=sys.stderr)
            
            # Parse each CSV file
            for csv_file in summary_matches:
                try:
                    print(f"    Parsing: {os.path.basename(csv_file)}", file=sys.stderr)
                    with zf.open(csv_file) as f:
                        content = f.read().decode('utf-8')
                        reader = csv.DictReader(io.StringIO(content))
                        csv_rows = list(reader)
                        all_csv_data.extend(csv_rows)
                        print(f"      Added {len(csv_rows)} row(s)", file=sys.stderr)
                except Exception as e:
                    print(f"  Warning: Could not parse CSV file '{csv_file}': {e}", file=sys.stderr)
                    continue
                    
    except Exception as e:
        print(f"  Warning: Could not process artifact: {e}", file=sys.stderr)
        return []
    
    return all_csv_data


def extract_project_and_target(job_name: str) -> Tuple[str, str]:
    """
    Extract project name and target type from job name.
    
    Args:
        job_name: Job name from workflow
    
    Returns:
        Tuple of (project_name, target_type)
    """
    job_name_lower = job_name.lower()
    
    # Extract project
    if "tataplay" in job_name_lower or "tata" in job_name_lower:
        project = "Tataplay"
    elif "beinc" in job_name_lower:
        project = "Beinc"
    elif "bein" in job_name_lower:
        project = "Bein"
    elif "airtel" in job_name_lower:
        project = "Airtel"
    else:
        project = "Unknown"
    
    # Extract target type
    if "vstb" in job_name_lower or "_v" in job_name_lower:
        target_type = "vSTB"
    elif "hw_" in job_name_lower or job_name_lower.startswith("hw"):
        target_type = "HW"
    else:
        # Try to infer from job name patterns using configured vSTB target names
        # Note: This inference is used when explicit markers (vstb, hw_) are not found
        if any(x in job_name_lower for x in VSTB_TARGET_NAMES):
            target_type = "vSTB"  # Most test targets in the list are vSTB
            print(f"  Info: Inferred target type 'vSTB' for job '{job_name}' based on pattern matching", file=sys.stderr)
        else:
            target_type = "Unknown"
    
    return project, target_type


def shorten_target_name(target_name: str) -> str:
    """
    Shorten long target names for better display in graphs.
    Keeps the last part after the final '/' if present, otherwise returns full name.
    
    Args:
        target_name: Full target name (e.g., "L3_Tataplay / HW / HW_PVRHD_Leo")
    
    Returns:
        Shortened target name (e.g., "HW_PVRHD_Leo")
    """
    # Keep last part after last '/' or full name if no '/'
    return target_name.split('/')[-1].strip() if '/' in target_name else target_name


def sanitize_filename_component(name: str) -> str:
    """
    Sanitize a string for use as a filename component.
    Removes or replaces characters that could cause file system issues.
    
    Args:
        name: String to sanitize (e.g., project name)
    
    Returns:
        Sanitized string safe for use in filenames
    """
    # Replace forward slashes with underscores (commonly used as separators)
    name = name.replace('/', '_')
    # Remove or replace other potentially problematic characters
    # Keep alphanumeric, underscores, hyphens, and periods
    name = re.sub(r'[^\w\-\.]', '_', name)
    # Collapse multiple underscores to single underscore
    name = re.sub(r'_+', '_', name)
    # Remove leading/trailing underscores
    name = name.strip('_')
    return name


def parse_test_failures_from_csv(csv_data: List[Dict[str, str]]) -> Dict[str, Dict]:
    """
    Parse test-level failure information from CSV data.
    
    Args:
        csv_data: List of dictionaries from CSV
    
    Returns:
        Dictionary mapping target names to their test statistics
    """
    test_info = {}
    
    if not csv_data:
        print("  Warning: Empty CSV data provided to parse_test_failures_from_csv", file=sys.stderr)
        return test_info
    
    # Debug: Print CSV columns from first row
    if csv_data:
        print(f"  Debug: CSV columns found: {list(csv_data[0].keys())}", file=sys.stderr)
    
    for row in csv_data:
        target_name = row.get('Target Name', '')
        if not target_name:
            continue
        
        # Extract failure details
        # Note: 'Build failed' and 'Cancelled' are excluded as they represent
        # infrastructure/workflow failures rather than test failures
        failure_details = row.get('Failure Details', '')
        
        # Safely parse numeric fields (handles older reports with placeholder strings)
        total_tests = safe_int(row.get('Total', '0'))
        failed_count = safe_int(row.get('Failed', '0'))
        
        # Calculate passed count (new CSV format doesn't have Passed column)
        # For backward compatibility, check if Passed column exists
        if 'Passed' in row:
            passed_count = safe_int(row.get('Passed', '0'))
        else:
            # Calculate from Total - Failed
            passed_count = max(0, total_tests - failed_count)
        
        # Debug: Print failure details for targets with failures
        if failed_count > 0:
            print(f"  Debug: Target '{target_name}' has {failed_count} failures, Failure Details: '{failure_details}'", file=sys.stderr)
        
        if failure_details and failure_details not in ['-', 'N/A', 'nan', 'Build failed', 'Cancelled', '']:
            # Parse semicolon-separated test failures
            failed_tests = [f.strip() for f in failure_details.split(';') if f.strip()]
            if failed_tests:
                print(f"  Debug: Parsed {len(failed_tests)} failed tests from '{target_name}': {failed_tests[:3]}...", file=sys.stderr)
        else:
            failed_tests = []
        
        # Parse build status from Build column (handles both old and new formats)
        build_raw = row.get('Build', '-')
        build_status = parse_build_status(build_raw)
        
        test_info[target_name] = {
            'project': row.get('Project', ''),
            'target_type': row.get('Target Type', ''),
            'total': total_tests,
            'passed': passed_count,
            'failed': failed_count,
            'failed_tests': failed_tests,
            'build_status': build_status
        }
    
    return test_info


def analyze_failures(runs: List[Dict], owner: str, repo: str, token: str, start_date: str, end_date: str) -> Dict:
    """
    Analyze failures across workflow runs with test-level details.
    
    Args:
        runs: List of workflow runs
        owner: Repository owner
        repo: Repository name
        token: GitHub API token
        start_date: Start date of analysis period (YYYY-MM-DD)
        end_date: End date of analysis period (YYYY-MM-DD)
    
    Returns:
        Dictionary containing comprehensive failure analysis
    """
    # DEDUPLICATION: When same tag/commit is used for multiple runs (e.g., re-runs on same day),
    # keep only the LATEST run per tag to avoid counting the same test results multiple times.
    # This prevents inflated pass/fail counts in Project Summary and Target Summary bar charts.
    print("Deduplicating runs by head_sha (tag/commit)...")
    print(f"  Input: {len(runs)} workflow runs")
    
    # Group runs by head_sha (represents the release tag or commit)
    runs_by_sha = defaultdict(list)
    for run in runs:
        head_sha = run.get('head_sha', 'unknown')
        runs_by_sha[head_sha].append(run)
    
    # For each sha, keep only the most recent run (highest run_id, latest created_at)
    deduplicated_runs = []
    for head_sha, sha_runs in runs_by_sha.items():
        # Sort by created_at descending (most recent first), then by run_id descending
        sha_runs_sorted = sorted(sha_runs, key=lambda r: (r['created_at'], r['id']), reverse=True)
        latest_run = sha_runs_sorted[0]
        deduplicated_runs.append(latest_run)
        
        if len(sha_runs) > 1:
            # Log when deduplication occurs
            run_ids = [r['id'] for r in sha_runs]
            print(f"  ⚠ Multiple runs found for sha {head_sha[:8]}: {run_ids}")
            print(f"    → Keeping latest run {latest_run['id']} (created: {latest_run['created_at'][:10]})")
    
    # Replace the original runs list with deduplicated runs
    runs = sorted(deduplicated_runs, key=lambda x: x["created_at"], reverse=True)
    print(f"  Output: {len(runs)} deduplicated workflow runs (latest per tag)")
    print()
    
    # Track failures per job across runs
    job_failures = defaultdict(list)  # job_name -> [(run_id, run_date, conclusion, test_info)]
    
    # Track test-level failures
    test_failures = defaultdict(lambda: defaultdict(list))  # project -> target -> [(test_name, run_id, run_date)]
    
    # Track daily failures by project for graphing
    project_daily_failures = defaultdict(lambda: defaultdict(int))  # project -> date -> failure_count
    # Track daily passes by project for stacked bar chart
    project_daily_passes = defaultdict(lambda: defaultdict(int))  # project -> date -> pass_count
    # Track daily passes and failures by target for target-level daily charts
    target_daily_data = defaultdict(lambda: defaultdict(lambda: defaultdict(lambda: {'passes': 0, 'failures': 0})))  # project -> target -> date -> {passes, failures}
    
    print(f"Analyzing {len(runs)} workflow runs...")
    
    for run in runs:
        run_id = run["id"]
        run_date = run["created_at"][:10]  # Extract date
        
        print(f"  Processing run {run_id} from {run_date}...")
        
        # Get jobs for this run
        jobs = get_workflow_jobs(owner, repo, run_id, token)
        
        # Get artifacts for test-level data
        artifacts = get_workflow_artifacts(owner, repo, run_id, token)
        test_data_by_target = {}
        
        # Debug: Log artifact discovery
        print(f"    Found {len(artifacts)} artifact(s) for run {run_id}", file=sys.stderr)
        
        # Try to find and parse CSV summary artifacts
        # Look for artifacts that contain both 'summary' AND 'csv', or artifacts ending with '-reports' (e.g., l3-daily-run-reports)
        csv_artifacts_found = 0
        csv_artifacts_downloaded = 0
        csv_artifacts_parsed = 0
        
        for artifact in artifacts:
            artifact_name_lower = artifact['name'].lower()
            if ('summary' in artifact_name_lower and 'csv' in artifact_name_lower) or artifact_name_lower.endswith('-reports'):
                csv_artifacts_found += 1
                print(f"    ✓ Found CSV artifact: {artifact['name']} (ID: {artifact['id']}) for date: {run_date}", file=sys.stderr)
                artifact_content = download_artifact(artifact['archive_download_url'], token)
                if artifact_content:
                    csv_artifacts_downloaded += 1
                    print(f"      ✓ Downloaded artifact {artifact['name']} ({len(artifact_content)} bytes) for date: {run_date}", file=sys.stderr)
                    # Parse ALL CSV files from the artifact, not just one
                    csv_data = parse_all_csvs_from_artifact(artifact_content)
                    if csv_data:
                        csv_artifacts_parsed += 1
                        parsed_test_data = parse_test_failures_from_csv(csv_data)
                        print(f"      ✓ Parsed {len(csv_data)} CSV row(s) from artifact {artifact['name']} for date: {run_date}", file=sys.stderr)
                        # Merge test data instead of overwriting to handle multiple artifacts per run
                        for target_name, new_data in parsed_test_data.items():
                            if target_name in test_data_by_target:
                                # Target exists - merge the data
                                existing_data = test_data_by_target[target_name]
                                # Keep max values for counts
                                existing_data['total'] = max(existing_data['total'], new_data['total'])
                                existing_data['passed'] = max(existing_data['passed'], new_data['passed'])
                                existing_data['failed'] = max(existing_data['failed'], new_data['failed'])
                                # Merge failed_tests lists (union of all failures)
                                existing_failed = set(existing_data['failed_tests'])
                                new_failed = set(new_data['failed_tests'])
                                existing_data['failed_tests'] = list(existing_failed.union(new_failed))
                                # Prefer non-empty values for metadata
                                if new_data['project'] and not existing_data['project']:
                                    existing_data['project'] = new_data['project']
                                if new_data['target_type'] and not existing_data['target_type']:
                                    existing_data['target_type'] = new_data['target_type']
                                if new_data['build_status'] not in ['-', '', None] and existing_data['build_status'] == '-':
                                    existing_data['build_status'] = new_data['build_status']
                            else:
                                # New target - add it
                                test_data_by_target[target_name] = new_data
                        print(f"      ✓ Parsed {len(parsed_test_data)} target test results", file=sys.stderr)
                    else:
                        print(f"      ✗ Failed to parse CSV data from artifact {artifact['name']} for date: {run_date}", file=sys.stderr)
                else:
                    print(f"      ✗ Failed to download artifact {artifact['name']} for date: {run_date}", file=sys.stderr)
        
        # Summary logging for this run
        if csv_artifacts_found == 0:
            print(f"    ⚠ No CSV artifacts found for run {run_id} (date: {run_date})", file=sys.stderr)
        else:
            print(f"    Summary for run {run_id}: {csv_artifacts_found} CSV artifact(s) found, {csv_artifacts_downloaded} downloaded, {csv_artifacts_parsed} parsed", file=sys.stderr)
        
        # Process jobs
        print(f"    Processing {len(jobs)} jobs from this run...")
        jobs_processed = 0
        jobs_skipped = 0
        
        for job in jobs:
            # Skip the summary job
            if "summary" in job["name"].lower() or "generate" in job["name"].lower():
                jobs_skipped += 1
                continue
            
            job_name = job["name"]
            conclusion = job["conclusion"]
            jobs_processed += 1
            
            # Extract project and target type
            project, target_type = extract_project_and_target(job_name)
            
            # Extract the target name from job name (last part after final "/")
            # Job names are like "L3_Tataplay / HW / HW_PVRHD_Leo"
            # Target names in CSV are like "HW_PVRHD_Leo"
            target_name = job_name.split('/')[-1].strip() if '/' in job_name else job_name
            
            # Get test info for this job if available
            test_info = test_data_by_target.get(target_name, {})
            
            # Record all runs (success and failure) for this job
            job_failures[job_name].append({
                "run_id": run_id,
                "run_date": run_date,
                "conclusion": conclusion,
                "status": "Failed" if conclusion in ["failure", "cancelled", "timed_out"] else "Passed",
                "project": project,
                "target_type": target_type,
                "test_info": test_info
            })
            
            # Track individual test failures and passes
            if test_info:
                if test_info.get('failed_tests'):
                    for test_name in test_info['failed_tests']:
                        test_failures[project][job_name].append({
                            "test_name": test_name,
                            "run_id": run_id,
                            "run_date": run_date
                        })
                        # Track daily failures by project
                        project_daily_failures[project][run_date] += 1
                    # Track target-level daily failures
                    target_daily_data[project][target_name][run_date]['failures'] += len(test_info.get('failed_tests', []))
                
                # Track daily passes by project (passed tests = total - failed)
                total_tests = test_info.get('total', 0)
                failed_tests = test_info.get('failed', 0)
                passed_tests = total_tests - failed_tests
                if passed_tests > 0:
                    project_daily_passes[project][run_date] += passed_tests
                # Track target-level daily passes
                target_daily_data[project][target_name][run_date]['passes'] += passed_tests
        
        print(f"    Processed {jobs_processed} jobs, skipped {jobs_skipped} summary/generate jobs")
    
    # Classify failures at job level and test level
    job_analysis = defaultdict(lambda: defaultdict(list))  # project -> target_type -> [job_info]
    test_analysis = defaultdict(lambda: defaultdict(lambda: defaultdict(list)))  # project -> target -> test_name -> [failure_info]
    
    total_runs = len(runs)
    
    # Analyze job-level failures
    for job_name, run_history in job_failures.items():
        if not run_history:
            continue
        
        project = run_history[0]["project"]
        # Collect all non-empty project values from test_info
        project_values = [r['test_info']['project'] for r in run_history if r.get('test_info', {}).get('project')]
        if project_values:
            # Use the most recent project value (last in list, since sorted by date desc)
            project = project_values[-1]
            if len(set(project_values)) > 1:
                print(f"Warning: Inconsistent project values for job '{job_name}': {set(project_values)}. Using most recent: {project}", file=sys.stderr)
        
        target_type = run_history[0]["target_type"]
        # Prefer target_type from test_info if available (more accurate)
        for r in run_history:
            if r.get('test_info', {}).get('target_type'):
                target_type = r['test_info']['target_type']
                break
        
        
        # Count failures
        failure_count = sum(1 for r in run_history if r["status"] == "Failed")
        has_test_failures = any(r.get("test_info", {}).get("failed_tests") for r in run_history)
        
        if failure_count == 0:
            if has_test_failures:
                print(
                    f"WARNING: Inconsistent data for job '{job_name}': "
                    f"no job-level failures but test-level failures present. "
                    f"Run IDs: {[r.get('run_id') for r in run_history if r.get('test_info', {}).get('failed_tests')]}",
                    file=sys.stderr
                )
            else:
                continue  # No failures for this job
        
        # Calculate failure rate
        failure_rate = (failure_count / len(run_history)) * 100 if run_history else 0
        
        # Classify as continuous or intermittent
        is_continuous = failure_rate >= 80
        
        # Determine failure type: Build vs Test vs Not Run
        # Check the most recent failed run to see if it's a build failure or test failure
        failure_type = "Unknown"
        for r in run_history:
            if r["status"] == "Failed":
                test_info = r.get("test_info", {})
                build_status = test_info.get("build_status", "-")
                failed_tests = test_info.get("failed_tests", [])
                total_tests = test_info.get("total", 0)
                failed_count = test_info.get("failed", 0)
                
                # Prioritize: Build failure takes precedence
                # Use shared utility function for consistent failure detection
                if is_build_failed(build_status):
                    failure_type = "Build"
                    break
                # Check if tests didn't run (Total=0, Failed=0)
                elif total_tests == 0 and failed_count == 0:
                    failure_type = "Not Run"
                    break
                elif failed_tests:
                    failure_type = "Tests"
                    break
                elif r["conclusion"] in ["failure", "timed_out"]:
                    # Job failed but no specific info - check if we have test data
                    if total_tests > 0:
                        failure_type = "Tests"
                    else:
                        failure_type = "Not Run"
                    break
        
        job_info = {
            "job_name": job_name,
            "target_type": target_type,
            "failure_count": failure_count,
            "total_runs": len(run_history),
            "failure_rate": failure_rate,
            "is_continuous": is_continuous,
            "failure_type": failure_type,
            "run_history": run_history
        }
        
        job_analysis[project][target_type].append(job_info)
    
    # Analyze test-level failures
    for project, targets in test_failures.items():
        for target_name, test_failure_list in targets.items():
            # Group by test name
            test_groups = defaultdict(list)
            for failure in test_failure_list:
                test_groups[failure["test_name"]].append(failure)
            
            for test_name, failures in test_groups.items():
                # Count how many runs this test appeared in
                # A test appears in a run if it failed in that run
                failure_count = len(failures)
                
                # Estimate total appearances (this is tricky without knowing when test ran successfully)
                # We'll use the job's total runs as approximation
                # NOTE: This is an estimation - the actual failure rate may differ if:
                #   - The test was recently added/removed
                #   - The test was skipped in some runs
                #   - Different test suites ran in different jobs
                job_runs = len(job_failures.get(target_name, []))
                
                # Minimum threshold for classification - need at least 3 runs for reliable classification
                min_runs_for_classification = 3
                
                if job_runs > 0:
                    test_failure_rate = (failure_count / job_runs) * 100
                else:
                    test_failure_rate = 100.0
                
                # Build failure trend: 🟢 for pass, 🔴 for fail (latest to oldest)
                # Get all runs for this target and check if this test failed in each
                failure_run_ids = {f["run_id"] for f in failures}
                all_runs = sorted(job_failures.get(target_name, []), key=lambda x: x["run_date"], reverse=True)
                
                # Build individual trend symbols and run identifiers (date + run_id)
                trend_symbols = []
                trend_run_keys = []  # Format: "YYYY-MM-DD|run_id" for unique identification
                trend_dates = []  # Keep for backward compatibility
                for run in all_runs:
                    if run["run_id"] in failure_run_ids:
                        trend_symbols.append("🔴")
                    else:
                        trend_symbols.append("🟢")
                    # Store both run key (date|run_id) and date
                    run_key = f"{run['run_date']}|{run['run_id']}"
                    trend_run_keys.append(run_key)
                    trend_dates.append(run["run_date"])
                
                failure_trend = " ".join(trend_symbols)
                
                # Check if this is a new failure (failed in latest run but not in any previous runs)
                is_new_failure = False
                if len(all_runs) > 1:
                    latest_run = all_runs[0]
                    if latest_run["run_id"] in failure_run_ids:
                        # Latest run has this failure, check if any previous runs had it
                        previous_runs_with_failure = any(
                            run["run_id"] in failure_run_ids 
                            for run in all_runs[1:]
                        )
                        is_new_failure = not previous_runs_with_failure
                elif len(all_runs) == 1 and all_runs[0]["run_id"] in failure_run_ids:
                    # Only one run and it has the failure
                    is_new_failure = True
                
                # Check for continuous failures: if test failed consecutively 3 or more times
                # Count consecutive failures from the most recent run
                consecutive_failures = 0
                for run in all_runs:
                    if run["run_id"] in failure_run_ids:
                        consecutive_failures += 1
                    else:
                        break  # Stop counting when we hit a passing run
                
                # Mark as continuous if we have enough data and:
                # 1. Test has failed consecutively 3 or more times, OR
                # 2. Failure rate is >= 80%
                if job_runs >= min_runs_for_classification:
                    is_continuous = consecutive_failures >= 3 or test_failure_rate >= 80
                else:
                    # Insufficient data - mark as intermittent with a flag
                    is_continuous = False
                
                # Skip tests that passed in the last 2 consecutive runs (recovered tests)
                # This filters out tests that are no longer actively failing
                # Note: trend_symbols[0] is the most recent run, [1] is the second most recent
                if len(trend_symbols) >= 2 and trend_symbols[0] == "🟢" and trend_symbols[1] == "🟢":
                    continue
                
                test_analysis[project][target_name][test_name] = {
                    "failure_count": failure_count,
                    "total_runs": job_runs,
                    "failure_rate": test_failure_rate,
                    "is_continuous": is_continuous,
                    "insufficient_data": job_runs < min_runs_for_classification,
                    "failures": failures,
                    "failure_trend": failure_trend,
                    "trend_symbols": trend_symbols,
                    "trend_run_keys": trend_run_keys,  # New: unique run identifiers
                    "trend_dates": trend_dates,
                    "is_new_failure": is_new_failure
                }
    
    # Print analysis summary - Test-Level Only
    print(f"\n{'='*60}")
    print(f"Analysis Summary:")
    print(f"{'='*60}")
    
    # Test-level failure summary with three categories: New, Continuous, Intermittent
    total_tests_tracked = sum(
        sum(len(tests) for tests in targets.values())
        for targets in test_analysis.values()
    )
    total_new_tests = sum(
        sum(1 for test_info in tests.values() if test_info.get("is_new_failure", False))
        for targets in test_analysis.values()
        for tests in targets.values()
    )
    total_continuous_tests = sum(
        sum(1 for test_info in tests.values() 
            if test_info["is_continuous"] and not test_info.get("is_new_failure", False))
        for targets in test_analysis.values()
        for tests in targets.values()
    )
    total_intermittent_tests = total_tests_tracked - total_new_tests - total_continuous_tests
    
    print(f"Test-level failures tracked: {total_tests_tracked} unique test failures across all targets")
    print(f"  - New test failures: {total_new_tests} (failed in latest run, not in previous runs)")
    print(f"  - Continuous test failures: {total_continuous_tests} (failed ≥3 consecutive times or ≥80% rate)")
    print(f"  - Intermittent test failures: {total_intermittent_tests} (other failures)")
    
    # Calculate total tests and passed tests per project from job_failures
    # Use the most recent run data per target to avoid double-counting
    project_stats = {}
    target_seen = set()  # Track which targets we've processed to avoid duplicates
    
    for job_name, run_history in job_failures.items():
        if not run_history:
            continue
        
        # Extract target name from job name for deduplication
        # Job names are like "L3_Tataplay / HW / HW_PVRHD_Leo"
        # Target name is the last part after the final "/"
        # Handle trailing slashes by stripping them first
        target_name = job_name.rstrip('/').split('/')[-1].strip() if '/' in job_name else job_name
        
        # Validate target name is not empty
        if not target_name:
            print(f"Warning: Could not extract target name from job '{job_name}', skipping", file=sys.stderr)
            continue
        
        project = None
        total_tests = 0
        passed_tests = 0
        
        # Find the first (most recent) run with valid test_info
        # Note: run_history is expected to be sorted by date descending (most recent first)
        # from upstream processing in analyze_failures()
        for r in run_history:
            test_info = r.get('test_info', {})
            if test_info and test_info.get('total', 0) > 0:
                # Use project from test_info if available, otherwise from job
                if test_info.get('project'):
                    project = test_info['project']
                elif r.get('project'):
                    project = r['project']
                
                # Use the most recent run's data (first one with valid data)
                total_tests = test_info.get('total', 0)
                passed_tests = test_info.get('passed', 0)
                break  # Use first valid run, don't process older runs
        
        # Aggregate per project, avoiding duplicates by target name
        # Only count when we have valid total_tests (passed_tests without total is meaningless)
        if project and total_tests > 0:
            # Create a unique key for this target within the project
            target_key = f"{project}:{target_name}"
            
            # Only count this target if we haven't seen it before
            if target_key not in target_seen:
                if project not in project_stats:
                    project_stats[project] = {'total': 0, 'passed': 0}
                project_stats[project]['total'] += total_tests
                project_stats[project]['passed'] += passed_tests
                target_seen.add(target_key)
    
    if total_tests_tracked > 0:
        print(f"\nBreakdown by project:")
        for project in sorted(test_analysis.keys()):
            project_test_count = sum(len(tests) for tests in test_analysis[project].values())
            if project_test_count > 0:
                project_new = sum(
                    1 for tests in test_analysis[project].values()
                    for test_info in tests.values() if test_info.get("is_new_failure", False)
                )
                project_continuous = sum(
                    1 for tests in test_analysis[project].values()
                    for test_info in tests.values() 
                    if test_info["is_continuous"] and not test_info.get("is_new_failure", False)
                )
                project_intermittent = project_test_count - project_new - project_continuous
                
                # Get total tests and passed tests for this project
                proj_total = project_stats.get(project, {}).get('total', 0)
                proj_passed = project_stats.get(project, {}).get('passed', 0)
                # Calculate total failures as: Total Tests - Total Pass
                proj_failed = proj_total - proj_passed
                
                print(f"  - {project}: Total Tests: {proj_total}, Passed: {proj_passed}, "
                      f"Failed: {proj_failed}, {project_test_count} unique test failures "
                      f"(New: {project_new}, Continuous: {project_continuous}, Intermittent: {project_intermittent})")
        
        # Add summary table
        print(f"\n{'='*125}")
        print("PROJECT SUMMARY TABLE")
        print(f"{'='*125}")
        print(f"{'Project':<20} {'Total Tests':<15} {'Total Pass':<15} {'Total Failures':<15} {'New':<15} {'Continuous':<15} {'Intermittent':<15}")
        print(f"{'-'*125}")
        
        # Calculate totals across all projects
        all_projects_total_tests = 0
        all_projects_total_pass = 0
        all_projects_total_fail = 0
        
        for project in sorted(test_analysis.keys()):
            project_test_count = sum(len(tests) for tests in test_analysis[project].values())
            if project_test_count > 0:
                project_new = sum(
                    1 for tests in test_analysis[project].values()
                    for test_info in tests.values() if test_info.get("is_new_failure", False)
                )
                project_continuous = sum(
                    1 for tests in test_analysis[project].values()
                    for test_info in tests.values() 
                    if test_info["is_continuous"] and not test_info.get("is_new_failure", False)
                )
                project_intermittent = project_test_count - project_new - project_continuous
                
                # Get total tests and passed tests for this project
                proj_total = project_stats.get(project, {}).get('total', 0)
                proj_passed = project_stats.get(project, {}).get('passed', 0)
                # Calculate total failures as: Total Tests - Total Pass
                proj_failed = proj_total - proj_passed
                
                all_projects_total_tests += proj_total
                all_projects_total_pass += proj_passed
                all_projects_total_fail += proj_failed
                
                print(f"{project:<20} {proj_total:<15} {proj_passed:<15} {proj_failed:<15} {project_new:<15} {project_continuous:<15} {project_intermittent:<15}")
        print(f"{'-'*125}")
        print(f"{'TOTAL':<20} {all_projects_total_tests:<15} {all_projects_total_pass:<15} {all_projects_total_fail:<15} {total_new_tests:<15} {total_continuous_tests:<15} {total_intermittent_tests:<15}")
        print(f"{'='*125}")
        
        # Add FAILURE TYPE ANALYSIS TABLE (console output)
        print(f"\n{'='*80}")
        print("FAILURE TYPE ANALYSIS TABLE")
        print(f"{'='*80}")
        print(f"{'Project':<20} {'New':<15} {'Continuous':<15} {'Intermittent':<15} {'Total':<15}")
        print(f"{'-'*80}")
        for project in sorted(test_analysis.keys()):
            project_test_count = sum(len(tests) for tests in test_analysis[project].values())
            if project_test_count > 0:
                project_new = sum(
                    1 for tests in test_analysis[project].values()
                    for test_info in tests.values() if test_info.get("is_new_failure", False)
                )
                project_continuous = sum(
                    1 for tests in test_analysis[project].values()
                    for test_info in tests.values() 
                    if test_info["is_continuous"] and not test_info.get("is_new_failure", False)
                )
                project_intermittent = project_test_count - project_new - project_continuous
                print(f"{project:<20} {project_new:<15} {project_continuous:<15} {project_intermittent:<15} {project_test_count:<15}")
        print(f"{'-'*80}")
        print(f"{'TOTAL':<20} {total_new_tests:<15} {total_continuous_tests:<15} {total_intermittent_tests:<15} {total_tests_tracked:<15}")
        print(f"{'='*80}")
        
        # Add TEST FAILURE RANKING TABLE (console output - top 20)
        print(f"\n{'='*80}")
        print("TEST FAILURE RANKING TABLE (Top 20)")
        print(f"{'='*80}")
        print(f"{'Rank':<6} {'Test Name':<50} {'Failures':<15}")
        print(f"{'-'*80}")
        
        # Collect and rank all tests by total failure count
        test_failure_counts = {}
        for project, targets in test_analysis.items():
            for target_name, tests in targets.items():
                for test_name, test_info in tests.items():
                    if test_name not in test_failure_counts:
                        test_failure_counts[test_name] = 0
                    test_failure_counts[test_name] += test_info.get("failure_count", 0)
        
        # Sort by failure count descending
        ranked_tests = sorted(test_failure_counts.items(), key=lambda x: x[1], reverse=True)
        
        # Show top 20
        for rank, (test_name, count) in enumerate(ranked_tests[:20], 1):
            # Truncate long test names
            display_name = test_name[:47] + "..." if len(test_name) > 50 else test_name
            print(f"{rank:<6} {display_name:<50} {count:<15}")
        print(f"{'='*80}")
        
        # Add TARGET-WISE FAILURE TYPE TABLE (console output - top 15)
        print(f"\n{'='*100}")
        print("TARGET-WISE FAILURE TYPE ANALYSIS TABLE (Top 15 by Total Failures)")
        print(f"{'='*100}")
        print(f"{'Rank':<6} {'Target':<35} {'New':<10} {'Continuous':<12} {'Intermittent':<12} {'Total':<10}")
        print(f"{'-'*100}")
        
        # Collect target-level failure type counts
        target_failure_types = {}
        for project, targets in test_analysis.items():
            for target_name, tests in targets.items():
                if target_name not in target_failure_types:
                    target_failure_types[target_name] = {'new': 0, 'continuous': 0, 'intermittent': 0}
                
                for test_name, test_info in tests.items():
                    if test_info.get("is_new_failure", False):
                        target_failure_types[target_name]['new'] += 1
                    elif test_info.get("is_continuous", False):
                        target_failure_types[target_name]['continuous'] += 1
                    else:
                        target_failure_types[target_name]['intermittent'] += 1
        
        # Sort targets by total failures descending
        ranked_targets = sorted(
            target_failure_types.items(),
            key=lambda x: x[1]['new'] + x[1]['continuous'] + x[1]['intermittent'],
            reverse=True
        )
        
        # Show top 15
        for rank, (target_name, counts) in enumerate(ranked_targets[:15], 1):
            total = counts['new'] + counts['continuous'] + counts['intermittent']
            # Truncate long target names
            display_name = target_name[:32] + "..." if len(target_name) > 35 else target_name
            print(f"{rank:<6} {display_name:<35} {counts['new']:<10} {counts['continuous']:<12} {counts['intermittent']:<12} {total:<10}")
        print(f"{'='*100}")
        
        # Add TARGET SUMMARY TABLE (console output - showing latest run data per target)
        print(f"\n{'='*110}")
        print("TARGET SUMMARY TABLE (Latest Run Data per Target)")
        print(f"{'='*110}")
        print(f"{'Project':<15} {'Target':<30} {'Total Tests':<13} {'Pass':<10} {'Fail':<10} {'Pass %':<10}")
        print(f"{'-'*110}")
        
        # Collect target-level data from target_daily_data (latest run per target)
        for project in sorted(target_daily_data.keys()):
            if project and project != "Unknown":
                project_targets = target_daily_data[project]
                for target_name in sorted(project_targets.keys()):
                    target_dates = project_targets[target_name]
                    if target_dates:
                        # Get latest date's data
                        latest_date = max(target_dates.keys())
                        latest_data = target_dates[latest_date]
                        passes = latest_data.get('passes', 0)
                        failures = latest_data.get('failures', 0)
                        total = passes + failures
                        pass_pct = (passes / total * 100) if total > 0 else 0
                        
                        # Truncate long target names
                        display_name = target_name[:27] + "..." if len(target_name) > 30 else target_name
                        print(f"{project:<15} {display_name:<30} {total:<13} {passes:<10} {failures:<10} {pass_pct:<10.1f}")
        print(f"{'='*110}")
        
        # Add SANITY TEST MATRIX TABLE (console output - showing tests enabled vs requirements)
        print(f"\n{'='*110}")
        print("SANITY TEST MATRIX TABLE (Tests Enabled vs Sanity Requirements)")
        print(f"{'='*110}")
        print(f"{'Project':<15} {'Target':<30} {'Sanity Req':<12} {'Can Auto':<12} {'Enabled':<10} {'Failed':<10}")
        print(f"{'-'*110}")
        
        # Show data per target (latest run)
        for project in sorted(target_daily_data.keys()):
            if project and project != "Unknown":
                project_targets = target_daily_data[project]
                for target_name in sorted(project_targets.keys()):
                    target_dates = project_targets[target_name]
                    if target_dates:
                        # Get latest date's data
                        latest_date = max(target_dates.keys())
                        latest_data = target_dates[latest_date]
                        passes = latest_data.get('passes', 0)
                        failures = latest_data.get('failures', 0)
                        enabled = passes + failures
                        
                        # Truncate long target names
                        display_name = target_name[:27] + "..." if len(target_name) > 30 else target_name
                        print(f"{project:<15} {display_name:<30} {SANITY_TOTAL_REQUIREMENT:<12} {CAN_AUTOMATE_REQUIREMENT:<12} {enabled:<10} {failures:<10}")
        print(f"{'='*110}")
    print(f"\n")
    
    return {
        "total_runs": total_runs,
        "start_date": start_date,
        "end_date": end_date,
        "job_analysis": dict(job_analysis),
        "test_analysis": dict(test_analysis),
        "runs": runs,
        "project_daily_failures": dict(project_daily_failures),
        "project_daily_passes": dict(project_daily_passes),
        "target_daily_data": dict(target_daily_data),
        "project_stats": project_stats
    }


def generate_ascii_bar_chart(data: Dict[str, int], title: str, max_width: int = 50, start_date: str = None, end_date: str = None) -> List[str]:
    """
    Generate a vertical bar chart using plotext library.
    
    Args:
        data: Dictionary mapping labels (dates) to values (failure counts)
        title: Chart title
        max_width: Maximum height of chart in lines (used for plotext height)
        start_date: Start date of the period (YYYY-MM-DD) to ensure all dates are shown
        end_date: End date of the period (YYYY-MM-DD) to ensure all dates are shown
    
    Returns:
        List of strings representing the chart lines
    """
    chart_lines = []
    
    if not data and not (start_date and end_date):
        chart_lines.append("No data available")
        return chart_lines
    
    # Debug: Show which dates have data
    print(f"  Debug: Chart data for {title}:", file=sys.stderr)
    for date, count in sorted(data.items()):
        if count > 0:
            print(f"    {date}: {count} failures", file=sys.stderr)
    
    # If start_date and end_date are provided, ensure all dates in range are included
    if start_date and end_date:
        from datetime import datetime, timedelta
        start = datetime.strptime(start_date, "%Y-%m-%d")
        end = datetime.strptime(end_date, "%Y-%m-%d")
        
        # Create a complete dict with all dates in range
        complete_data = {}
        current = start
        while current <= end:
            date_str = current.strftime("%Y-%m-%d")
            complete_data[date_str] = data.get(date_str, 0)
            current += timedelta(days=1)
        
        # Debug: Show complete data range
        print(f"  Debug: Date range for {title}: {start_date} to {end_date}", file=sys.stderr)
        zero_dates = [d for d, c in complete_data.items() if c == 0]
        if zero_dates:
            print(f"  Debug: Dates with 0 failures: {zero_dates}", file=sys.stderr)
        
        data = complete_data
    
    # Sort data by date (keys)
    sorted_items = sorted(data.items())
    
    if not sorted_items:
        chart_lines.append("No data available")
        return chart_lines
    
    # Use plotext for better graphing
    try:
        import plotext as plt
        
        # Prepare data for plotext
        dates = [item[0] for item in sorted_items]
        counts = [item[1] for item in sorted_items]
        
        # Format dates as MM-DD for x-axis labels
        date_labels = [date[5:] for date in dates]  # Extract MM-DD
        
        # Clear any previous plot
        plt.clear_figure()
        
        # Create vertical bar chart
        plt.simple_bar(date_labels, counts, width=100, title=title)
        plt.xlabel("Date (MM-DD)")
        plt.ylabel("Failure Count")
        
        # Set plot size (height based on max_width parameter)
        plt.plotsize(100, max_width)
        
        # Build the plot and capture output
        plot_output = plt.build()
        
        # Remove ANSI color codes from output
        import re
        # Pattern to match ANSI escape sequences
        ansi_escape = re.compile(r'\x1b\[[0-9;]*m')
        plot_output = ansi_escape.sub('', plot_output)
        
        # Split into lines
        chart_lines = plot_output.split('\n')
        
        # Clear the plot
        plt.clear_figure()
        
    except ImportError:
        # Fallback to simple text-based chart if plotext is not available
        print(f"  Warning: plotext not available, using simple chart", file=sys.stderr)
        
        # Find max value for scaling
        max_value = max(data.values()) if data.values() else 1
        if max_value == 0:
            max_value = 1
        
        # Simple text representation
        for date, count in sorted_items:
            bar = "█" * int((count / max_value) * 40) if count > 0 else ""
            chart_lines.append(f"{date[5:]:>5} | {bar} {count}")
    
    return chart_lines


def _extract_latest_project_data(project_daily_passes: Dict[str, Dict[str, int]],
                                 project_daily_failures: Dict[str, Dict[str, int]]) -> Dict[str, Dict]:
    """
    Helper function to extract the latest run data for each project.
    
    Args:
        project_daily_passes: Dictionary mapping project -> date -> pass_count
        project_daily_failures: Dictionary mapping project -> date -> failure_count
    
    Returns:
        Dictionary mapping project -> {date, passes, failures} for the latest run
    """
    latest_project_data = {}
    
    for project in set(project_daily_passes.keys()) | set(project_daily_failures.keys()):
        if project and project != "Unknown":
            # Get all dates with data for this project
            dates_with_data = set(project_daily_passes.get(project, {}).keys()) | \
                            set(project_daily_failures.get(project, {}).keys())
            
            if dates_with_data:
                # Get the latest date (max)
                latest_date = max(dates_with_data)
                latest_project_data[project] = {
                    'date': latest_date,
                    'passes': project_daily_passes.get(project, {}).get(latest_date, 0),
                    'failures': project_daily_failures.get(project, {}).get(latest_date, 0)
                }
    
    return latest_project_data


def generate_project_summary_bar_chart(project_daily_passes: Dict[str, Dict[str, int]], 
                                       project_daily_failures: Dict[str, Dict[str, int]], 
                                       start_date: str, 
                                       end_date: str,
                                       save_to_file: str = None,
                                       title: str = "Project Summary - Pass/Fail by Day",
                                       latest_only: bool = True) -> Optional[str]:
    """
    Generate a line chart showing pass/fail counts for each project over time using matplotlib.
    Each line represents Total, Pass, and Fail trends over the analysis period.
    Shows Total (blue solid), Pass (green dashed), and Fail (red dotted) lines with data point labels.
    
    Args:
        project_daily_passes: Dictionary mapping project -> date -> pass_count
        project_daily_failures: Dictionary mapping project -> date -> failure_count
        start_date: Start date of the period (YYYY-MM-DD)
        end_date: End date of the period (YYYY-MM-DD)
        save_to_file: Optional file path to save the graph image
        title: Chart title
        latest_only: If True, use only latest run's data per project (default: True)
    
    Returns:
        Filename of the saved graph, or None if matplotlib is not available
    """
    if not MATPLOTLIB_AVAILABLE:
        print("Warning: matplotlib not available, skipping line chart generation", file=sys.stderr)
        return None
    
    if not project_daily_passes and not project_daily_failures:
        print("Warning: No data available for line chart", file=sys.stderr)
        return None
    
    # Get all unique projects
    all_projects = set(project_daily_passes.keys()) | set(project_daily_failures.keys())
    all_projects = sorted([p for p in all_projects if p and p != "Unknown"])
    
    if not all_projects:
        print("Warning: No project data available for bar chart", file=sys.stderr)
        return None
    
    try:
        # If latest_only is True, use only the latest date's data for each project
        if latest_only:
            # Extract latest run data for each project using helper function
            latest_project_data = _extract_latest_project_data(project_daily_passes, project_daily_failures)
            
            if not latest_project_data:
                print("Warning: No data available for bar chart", file=sys.stderr)
                return None
            
            # Create a simple bar chart with one bar per project (latest data only)
            all_projects = sorted(latest_project_data.keys())
            
            # Create figure with increased size for better clarity
            fig, ax = plt.subplots(figsize=(14, 9))  # Increased height from 7 to 9 for better clarity
            
            # Prepare data
            passes_data = [latest_project_data[p]['passes'] for p in all_projects]
            failures_data = [latest_project_data[p]['failures'] for p in all_projects]
            totals_data = [passes_data[i] + failures_data[i] for i in range(len(all_projects))]
            dates_used = [latest_project_data[p]['date'] for p in all_projects]
            
            # Set up bar positions
            x = range(len(all_projects))
            width = 0.5
            
            # Create stacked bars - Pass at bottom, Fail on top
            bars_pass = ax.bar(x, passes_data, width, label='Pass', color='#28a745')
            _ = ax.bar(x, failures_data, width, bottom=passes_data, label='Fail', color='#dc3545')
            
            # Add value labels on bars
            # Total count on top of bar
            for i in x:
                total = totals_data[i]
                if total > 0:
                    ax.text(i, total, f'Total: {total}',
                           ha='center', va='bottom', fontsize=9, fontweight='bold')
            
            # Pass count in the pass section (green)
            for i, bar in enumerate(bars_pass):
                height = bar.get_height()
                if height > 0:
                    ax.text(bar.get_x() + bar.get_width()/2., height/2,
                           f'{int(height)}',
                           ha='center', va='center', fontsize=8, color='white', fontweight='bold')
            
            # Fail count in the fail section (red)
            for i in x:
                fail_count = failures_data[i]
                pass_count = passes_data[i]
                if fail_count > 0:
                    # Position text in the middle of the fail section
                    y_position = pass_count + (fail_count / 2)
                    ax.text(i, y_position, f'{fail_count}',
                           ha='center', va='center', fontsize=8, color='white', fontweight='bold')
            
            # Format x-axis with project names
            ax.set_xticks(x)
            ax.set_xticklabels(all_projects, fontsize=11, fontweight='bold')
            
            # Labels and title with increased font sizes for better clarity
            ax.set_xlabel('Project', fontsize=13, fontweight='bold', labelpad=15)
            ax.set_ylabel('Test Count', fontsize=13, fontweight='bold')
            ax.set_title(title + ' (Latest Run)', fontsize=15, fontweight='bold', pad=15)
            ax.legend(loc='upper right', fontsize=10)
            ax.grid(True, alpha=0.3, axis='y')
            
            # Add dates info below x-axis labels (using module-level constant)
            max_total = max(totals_data) if totals_data else 0
            if max_total > 0:
                date_label_y = -max_total * DATE_LABEL_Y_OFFSET
            else:
                # Fallback: avoid placing labels exactly on the x-axis when all totals are zero
                date_label_y = -DATE_LABEL_Y_OFFSET

            for i, (project, date) in enumerate(zip(all_projects, dates_used)):
                ax.text(i, date_label_y, f'({date})',
                       ha='center', va='top', fontsize=7, style='italic')
            
            # Add data table below the chart
            table_data = []
            table_data.append(['Project', 'Pass', 'Fail', 'Total', 'Date'])
            for i, project in enumerate(all_projects):
                table_data.append([
                    project,
                    str(passes_data[i]),
                    str(failures_data[i]),
                    str(totals_data[i]),
                    dates_used[i]
                ])
            
            # Create table much further below the chart to prevent overlap with x-axis labels
            table = ax.table(cellText=table_data, cellLoc='center', loc='bottom',
                            bbox=[0.0, -0.60, 1.0, 0.38])  # Moved much further down to -0.60 to prevent overlap
            table.auto_set_font_size(False)
            table.set_fontsize(11)
            table.scale(1, 1.7)  # Increased vertical spacing for better readability
            
            # Style the header row
            for j in range(len(table_data[0])):
                cell = table[(0, j)]
                cell.set_facecolor(TABLE_HEADER_COLOR)
                cell.set_text_props(weight='bold', color='white')
            
            # Auto-size columns to fit content (not uniform width)
            for i in range(len(table_data)):
                for j in range(len(table_data[0])):
                    cell = table[(i, j)]
                    # Calculate width based on content length
                    text_len = len(str(table_data[i][j]))
                    # Set relative width: shorter for numbers, wider for text
                    if j in [1, 2, 3]:  # Pass, Fail, Total columns (numeric)
                        cell_width = max(0.06, text_len * 0.012)
                    else:  # Project and Date columns (text)
                        cell_width = max(0.10, text_len * 0.015)
                    cell.set_width(cell_width)
            
            # Tight layout with increased bottom margin to accommodate table positioned further down
            plt.tight_layout(rect=[0, 0.30, 1, 1])  # Increased bottom margin to 0.30 for proper spacing
            
            # Save to file
            if save_to_file:
                plt.savefig(save_to_file, format='png', dpi=100, bbox_inches='tight')
                print(f"  → Saved Project Summary bar chart (latest run only) with data table to: {save_to_file}", file=sys.stderr)
            
            plt.close(fig)
            return save_to_file
        
        # Original behavior: show all dates (when latest_only=False)
        # Generate all dates in range as datetime objects
        start = datetime.strptime(start_date, "%Y-%m-%d")
        end = datetime.strptime(end_date, "%Y-%m-%d")
        dates = []
        current = start
        while current <= end:
            dates.append(current)
            current += timedelta(days=1)
        
        # Generate date strings for data lookup
        date_strings = [d.strftime("%Y-%m-%d") for d in dates]
        
        # Create figure with subplots - one for each project
        num_projects = len(all_projects)
        fig, axes = plt.subplots(num_projects, 1, figsize=(14, 4 * num_projects), squeeze=False)
        
        # If only one project, axes will be 2D, flatten it
        axes = axes.flatten()
        
        for idx, project in enumerate(all_projects):
            ax = axes[idx]
            
            # Collect pass/fail data for this project
            passes_data = [project_daily_passes.get(project, {}).get(date_str, 0) for date_str in date_strings]
            failures_data = [project_daily_failures.get(project, {}).get(date_str, 0) for date_str in date_strings]
            
            # Calculate total for each day
            totals_data = [passes_data[i] + failures_data[i] for i in range(len(dates))]
            
            # Set up x positions for line plot
            x = range(len(dates))
            
            # Create line plots - Total, Pass, and Fail (all solid lines)
            ax.plot(x, totals_data, marker='o', linewidth=2.5, markersize=7, 
                   label='Total', color='#007bff', linestyle='-')
            ax.plot(x, passes_data, marker='s', linewidth=2.5, markersize=6, 
                   label='Pass', color='#28a745', linestyle='-')
            ax.plot(x, failures_data, marker='^', linewidth=2.5, markersize=6, 
                   label='Fail', color='#dc3545', linestyle='-')
            
            # Add value labels on data points for Total
            for i in x:
                total = totals_data[i]
                if total > 0:
                    ax.text(i, total, f'{total}',
                           ha='center', va='bottom', fontsize=10, fontweight='bold',
                           bbox=dict(boxstyle='round,pad=0.3', facecolor='white', edgecolor='#007bff', alpha=0.7))
            
            # Add value labels on data points for Pass (offset to avoid overlap)
            for i in x:
                pass_count = passes_data[i]
                if pass_count > 0:
                    # Offset label slightly to the left to avoid overlap with Total
                    ax.text(i - 0.15, pass_count, f'{pass_count}',
                           ha='center', va='center', fontsize=9, color='#28a745', fontweight='bold',
                           bbox=dict(boxstyle='round,pad=0.2', facecolor='white', edgecolor='#28a745', alpha=0.6))
            
            # Add value labels on data points for Fail (offset to avoid overlap)
            for i in x:
                fail_count = failures_data[i]
                if fail_count > 0:
                    # Offset label slightly to the right to avoid overlap
                    ax.text(i + 0.15, fail_count, f'{fail_count}',
                           ha='center', va='center', fontsize=9, color='#dc3545', fontweight='bold',
                           bbox=dict(boxstyle='round,pad=0.2', facecolor='white', edgecolor='#dc3545', alpha=0.6))
            
            # Format x-axis
            ax.set_xticks(x)
            ax.set_xticklabels([d.strftime('%m-%d') for d in dates], rotation=45, ha='right')
            
            # Labels and title
            ax.set_xlabel('Date (MM-DD)', fontsize=10, fontweight='bold')
            ax.set_ylabel('Test Count', fontsize=10, fontweight='bold')
            ax.set_title(f'{project} - Daily Test Results (Line Graph)', fontsize=12, fontweight='bold')
            ax.legend(loc='upper left', fontsize=9)
            ax.grid(True, alpha=0.3, axis='both', linestyle='--')
        
        # Main title
        fig.suptitle(title, fontsize=14, fontweight='bold', y=0.995)
        
        # Tight layout
        plt.tight_layout(rect=[0, 0, 1, 0.99])
        
        # Save to file
        if save_to_file:
            plt.savefig(save_to_file, format='png', dpi=100, bbox_inches='tight')
            print(f"  → Saved Project Summary line chart to: {save_to_file}", file=sys.stderr)
        
        plt.close(fig)
        
        return save_to_file
        
    except Exception as e:
        print(f"Error generating bar chart: {e}", file=sys.stderr)
        import traceback
        traceback.print_exc()
        return None


def generate_project_target_daily_chart(target_daily_data: Dict, 
                                        start_date: str, 
                                        end_date: str,
                                        save_to_file: str = None,
                                        title: str = "Target Daily Summary") -> Optional[str]:
    """
    Generate daily pass/fail charts for each project showing all targets over time.
    Creates ONE GRAPH PER PROJECT where:
    - X-axis: Dates (10 days)
    - Y-axis: Test counts
    - One bar per target per day (grouped by date)
    - Stacked bars: Pass (green) at bottom, Fail (red) on top
    
    Args:
        target_daily_data: Dictionary mapping project -> target -> date -> {passes, failures}
        start_date: Start date of the period (YYYY-MM-DD)
        end_date: End date of the period (YYYY-MM-DD)
        save_to_file: Optional file path to save the graph images (will be used as base name)
        title: Base chart title
    
    Returns:
        Filename of the first saved graph, or None if matplotlib is not available
        Multiple files are created with naming pattern: {base}_{project}.png
    """
    if not MATPLOTLIB_AVAILABLE:
        print("Warning: matplotlib not available, skipping target daily chart generation", file=sys.stderr)
        return None
    
    if not target_daily_data:
        print("Warning: No target daily data available for chart", file=sys.stderr)
        return None
    
    try:
        # Generate all dates in range
        start = datetime.strptime(start_date, "%Y-%m-%d")
        end = datetime.strptime(end_date, "%Y-%m-%d")
        dates = []
        current = start
        while current <= end:
            dates.append(current)
            current += timedelta(days=1)
        
        date_strings = [d.strftime("%Y-%m-%d") for d in dates]
        
        saved_files = []
        
        # Create one graph per project
        for project in sorted(target_daily_data.keys()):
            if project == "Unknown":
                continue
                
            targets_data = target_daily_data[project]
            if not targets_data:
                continue
            
            # Get all targets for this project
            all_targets = sorted(targets_data.keys())
            num_targets = len(all_targets)
            
            if num_targets == 0:
                continue
            
            # Create figure - height scales with number of targets
            fig_height = max(8, num_targets * 0.6)
            fig, ax = plt.subplots(figsize=(14, fig_height))
            
            # Prepare data: for each date, collect all targets' pass/fail counts
            # We'll create grouped bars by date, with one group per date containing bars for all targets
            bar_width = 0.6 / num_targets  # Increased from 0.35 to 0.6 for better visibility
            
            # Color palette for targets (cycling if more targets than colors)
            # Define base color palette - 8 distinct colors
            BASE_COLOR_PALETTE = ['#1f77b4', '#ff7f0e', '#2ca02c', '#d62728', '#9467bd', '#8c564b', '#e377c2', '#7f7f7f']
            
            # Use distinct colors for pass bars, darker shades for fail sections
            target_colors_pass = []
            target_colors_fail = []
            for i, target in enumerate(all_targets):
                base_color = BASE_COLOR_PALETTE[i % len(BASE_COLOR_PALETTE)]
                target_colors_pass.append(base_color)
                # Convert hex to RGB, darken it, and convert back for fail bars
                # This creates a visually distinct darker shade of the same color
                rgb = tuple(int(base_color[j:j+2], 16) for j in (1, 3, 5))
                darker_rgb = tuple(int(c * 0.6) for c in rgb)  # 40% darker
                darker_hex = '#' + ''.join(f'{c:02x}' for c in darker_rgb)
                target_colors_fail.append(darker_hex)
            
            x_positions = list(range(len(dates)))
            
            # Plot bars for each target
            for target_idx, target in enumerate(all_targets):
                target_data = targets_data[target]
                
                # Collect pass/fail data for this target across all dates
                passes = [target_data.get(date_str, {}).get('passes', 0) for date_str in date_strings]
                failures = [target_data.get(date_str, {}).get('failures', 0) for date_str in date_strings]
                
                # Calculate x positions for this target's bars (offset within each date group)
                x_offset = target_idx * bar_width - (num_targets * bar_width / 2) + bar_width / 2
                x_bars = [x + x_offset for x in x_positions]
                
                # Shortened target name for legend
                short_name = shorten_target_name(target)
                if len(short_name) > 15:
                    short_name = short_name[:12] + '..'
                
                # Use unique color for each target for better identification
                target_color_pass = target_colors_pass[target_idx]
                target_color_fail = target_colors_fail[target_idx]
                
                # Create stacked bars - Pass at bottom (lighter), Fail on top (darker)
                # Only add pass bars to legend, as the color already identifies the target
                bars_pass = ax.bar(x_bars, passes, bar_width * 0.9, 
                                  label=f'{short_name}',
                                  color=target_color_pass, alpha=0.8, edgecolor='white', linewidth=0.3)
                bars_fail = ax.bar(x_bars, failures, bar_width * 0.9, bottom=passes,
                                  color=target_color_fail, alpha=0.95, edgecolor='black', linewidth=0.3)
                
                # Add pass/fail count labels on top of bars
                for i, (x_bar, pass_count, fail_count) in enumerate(zip(x_bars, passes, failures)):
                    total = pass_count + fail_count
                    if total > 0:  # Only add labels if there are tests
                        # Position label on top of the bar
                        y_position = total
                        # Format label: "P:X\nF:Y" (multiline) or "P:X" if no failures
                        if fail_count > 0:
                            label_text = f"P:{pass_count}\nF:{fail_count}"
                        else:
                            label_text = f"P:{pass_count}"
                        # Add text label with white background for better visibility
                        ax.text(x_bar, y_position, label_text, 
                               ha='center', va='bottom', fontsize=7, fontweight='bold',
                               bbox=dict(boxstyle='round,pad=0.3', facecolor='white', 
                                        edgecolor='gray', alpha=0.8, linewidth=0.5))
            
            # Format x-axis
            ax.set_xticks(x_positions)
            ax.set_xticklabels([d.strftime('%m-%d') for d in dates], rotation=45, ha='right')
            
            # Labels and title
            ax.set_xlabel('Date (MM-DD)', fontsize=11, fontweight='bold')
            ax.set_ylabel('Test Count', fontsize=11, fontweight='bold')
            ax.set_title(f'{project} - Target Daily Summary (All Targets, 10 Days)', 
                        fontsize=13, fontweight='bold')
            
            # Create legend with target names - each target has unique color
            # Note: Lighter shade represents Pass counts, darker shade represents Fail counts
            ax.text(0.5, 0.98, 'Color Scheme: Lighter shade = Pass  |  Darker shade = Fail', 
                   transform=ax.transAxes, ha='center', va='top', fontsize=9, 
                   style='italic', bbox=dict(boxstyle='round,pad=0.5', facecolor='lightyellow', alpha=0.8))
            ax.legend(title='Targets', loc='upper left', fontsize=8, ncol=2, framealpha=0.9)
            ax.grid(True, alpha=0.3, axis='y')
            
            # Add period info
            period_text = f"Analysis Period: {start_date} to {end_date} | {num_targets} targets"
            fig.text(0.5, 0.02, period_text, ha='center', fontsize=9, style='italic')
            
            # Tight layout
            plt.tight_layout(rect=[0, 0.05, 1, 1])
            
            # Save to file with sanitized project name
            if save_to_file:
                base_name, ext = os.path.splitext(save_to_file)
                safe_project_name = sanitize_filename_component(project)
                project_file = f"{base_name}_{safe_project_name}.png"
                plt.savefig(project_file, format='png', dpi=100, bbox_inches='tight')
                print(f"  → Saved Target Daily Summary chart for {project} to: {project_file}", file=sys.stderr)
                saved_files.append(project_file)
            
            plt.close(fig)
        
        # Return the first saved file (or None if no files were saved)
        return saved_files[0] if saved_files else None
        
    except Exception as e:
        print(f"Error generating target daily chart: {e}", file=sys.stderr)
        import traceback
        traceback.print_exc()
        return None


def generate_target_pass_count_line_chart(target_daily_data: Dict, 
                                          start_date: str, 
                                          end_date: str,
                                          save_to_file: str = None) -> Optional[str]:
    """
    Generate line charts showing pass count trends for each target per project.
    Creates ONE GRAPH PER PROJECT where:
    - X-axis: Dates
    - Y-axis: Pass count
    - One line per target showing daily pass counts
    - All lines are solid format with different colors and markers
    
    Args:
        target_daily_data: Dictionary mapping project -> target -> date -> {passes, failures}
        start_date: Start date of the period (YYYY-MM-DD)
        end_date: End date of the period (YYYY-MM-DD)
        save_to_file: Optional file path to save the graph images (will be used as base name)
    
    Returns:
        Filename of the first saved graph, or None if matplotlib is not available
        Multiple files are created with naming pattern: {base}_{project}.png
    """
    if not MATPLOTLIB_AVAILABLE:
        print("Warning: matplotlib not available, skipping target pass count line chart generation", file=sys.stderr)
        return None
    
    if not target_daily_data:
        print("Warning: No target daily data available for pass count line chart", file=sys.stderr)
        return None
    
    try:
        # Generate all dates in range
        start = datetime.strptime(start_date, "%Y-%m-%d")
        end = datetime.strptime(end_date, "%Y-%m-%d")
        dates = []
        current = start
        while current <= end:
            dates.append(current)
            current += timedelta(days=1)
        
        date_strings = [d.strftime("%Y-%m-%d") for d in dates]
        
        saved_files = []
        
        # Define color palette and marker styles for targets
        COLOR_PALETTE = ['#1f77b4', '#ff7f0e', '#2ca02c', '#d62728', '#9467bd', 
                        '#8c564b', '#e377c2', '#7f7f7f', '#bcbd22', '#17becf']
        MARKER_STYLES = ['o', 's', '^', 'D', 'v', '<', '>', 'p', '*', 'h']
        
        # Create one graph per project
        for project in sorted(target_daily_data.keys()):
            if project == "Unknown":
                continue
                
            targets_data = target_daily_data[project]
            if not targets_data:
                continue
            
            # Get all targets for this project
            all_targets = sorted(targets_data.keys())
            num_targets = len(all_targets)
            
            if num_targets == 0:
                continue
            
            # Create figure with adequate height for proper spacing
            fig_height = max(9, num_targets * 0.5 + 1)  # Added +1 inch to overall height for better spacing
            fig, ax = plt.subplots(figsize=(14, fig_height))
            
            x_positions = list(range(len(dates)))
            
            # Plot line for each target
            for target_idx, target in enumerate(all_targets):
                target_data = targets_data[target]
                
                # Collect pass data for this target across all dates
                passes = [target_data.get(date_str, {}).get('passes', 0) for date_str in date_strings]
                
                # Get color and marker for this target
                color = COLOR_PALETTE[target_idx % len(COLOR_PALETTE)]
                marker = MARKER_STYLES[target_idx % len(MARKER_STYLES)]
                
                # Shortened target name for legend
                short_name = shorten_target_name(target)
                if len(short_name) > 20:
                    short_name = short_name[:17] + '...'
                
                # Plot line with markers
                ax.plot(x_positions, passes, marker=marker, linewidth=2.5, markersize=7,
                       label=short_name, color=color, linestyle='-', alpha=0.9)
                
                # Add value labels on data points with background boxes
                for i, pass_count in enumerate(passes):
                    if pass_count > 0:  # Only label non-zero values
                        ax.text(x_positions[i], pass_count, f'{pass_count}',
                               ha='center', va='bottom', fontsize=9, fontweight='bold',
                               color=color,
                               bbox=dict(boxstyle='round,pad=0.3', facecolor='white', 
                                       edgecolor=color, alpha=0.7, linewidth=1.5))
            
            # Format x-axis with adequate space for rotated labels
            ax.set_xticks(x_positions)
            ax.set_xticklabels([d.strftime('%m-%d') for d in dates], rotation=45, ha='right')
            
            # Labels and title with proper padding to prevent overlap
            ax.set_xlabel('Date (MM-DD)', fontsize=11, fontweight='bold', labelpad=10)
            ax.set_ylabel('Pass Count', fontsize=11, fontweight='bold')
            ax.set_title(f'{project} - Target Pass Count Trends (Line Graph)', 
                        fontsize=13, fontweight='bold', pad=15)
            
            # Create legend with target names
            ax.legend(title='Targets', loc='upper left', fontsize=9, ncol=2, framealpha=0.9)
            ax.grid(True, alpha=0.3, axis='both', linestyle='--')
            
            # Add period info at top to keep bottom clear for x-axis labels
            period_text = f"Analysis Period: {start_date} to {end_date} | {num_targets} targets | Pass Counts Only"
            fig.text(0.5, 0.97, period_text, ha='center', fontsize=9, style='italic')
            
            # Tight layout with more bottom space for x-axis labels
            plt.tight_layout(rect=[0, 0.08, 1, 0.96])  # Increased bottom from 0.05 to 0.08, added top margin
            
            # Save to file with sanitized project name
            if save_to_file:
                base_name, ext = os.path.splitext(save_to_file)
                safe_project_name = sanitize_filename_component(project)
                project_file = f"{base_name}_{safe_project_name}.png"
                plt.savefig(project_file, format='png', dpi=100, bbox_inches='tight')
                print(f"  → Saved Target Pass Count line chart for {project} to: {project_file}", file=sys.stderr)
                saved_files.append(project_file)
            
            plt.close(fig)
        
        # Return the first saved file (or None if no files were saved)
        return saved_files[0] if saved_files else None
        
    except Exception as e:
        print(f"Error generating target pass count line chart: {e}", file=sys.stderr)
        import traceback
        traceback.print_exc()
        return None


def generate_failure_type_bar_chart(test_analysis: Dict, 
                                    start_date: str, 
                                    end_date: str,
                                    save_to_file: str = None,
                                    title: str = "Test Failure Types - New, Continuous, and Intermittent") -> Optional[str]:
    """
    Generate a STACKED bar chart showing New, Continuous, and Intermittent test failures by project.
    Each project has ONE bar with three colored segments stacked on top of each other.
    
    Args:
        test_analysis: Test analysis dictionary from analyze_failures()
        start_date: Start date of the period (YYYY-MM-DD)
        end_date: End date of the period (YYYY-MM-DD)
        save_to_file: Optional file path to save the graph image
        title: Chart title
    
    Returns:
        Filename of the saved graph, or None if matplotlib is not available
    """
    if not MATPLOTLIB_AVAILABLE:
        print("Warning: matplotlib not available, skipping failure type chart generation", file=sys.stderr)
        return None
    
    if not test_analysis:
        print("Warning: No test analysis data available for failure type chart", file=sys.stderr)
        return None
    
    try:
        # Collect failure type counts by project
        project_failure_types = {}
        
        for project, targets in test_analysis.items():
            if project and project != "Unknown":
                new_count = 0
                continuous_count = 0
                intermittent_count = 0
                
                for target_name, tests in targets.items():
                    for test_name, test_info in tests.items():
                        # Validate that this is actually a failure record with required fields
                        # test_info structure from analyze_failures():
                        # {
                        #   "failure_count": int,     # Number of times this test failed
                        #   "total_runs": int,        # Total runs where this test executed
                        #   "failure_rate": float,    # Percentage of failures
                        #   "is_continuous": bool,    # True if ≥3 consecutive or ≥80% rate
                        #   "is_new_failure": bool,   # True if failed in latest run only
                        #   ...
                        # }
                        # Only count tests with actual failures (failure_count > 0)
                        if not test_info or test_info.get('failure_count', 0) == 0:
                            continue
                        
                        if test_info.get("is_new_failure", False):
                            new_count += 1
                        elif test_info.get("is_continuous", False):
                            continuous_count += 1
                        else:
                            # Only count as intermittent if it's a genuine failure
                            intermittent_count += 1
                
                if new_count > 0 or continuous_count > 0 or intermittent_count > 0:
                    project_failure_types[project] = {
                        'new': new_count,
                        'continuous': continuous_count,
                        'intermittent': intermittent_count
                    }
        
        if not project_failure_types:
            print("Warning: No failure type data to chart", file=sys.stderr)
            return None
        
        # Sort projects alphabetically
        sorted_projects = sorted(project_failure_types.keys())
        
        # Prepare data for STACKED plotting
        new_counts = [project_failure_types[p]['new'] for p in sorted_projects]
        continuous_counts = [project_failure_types[p]['continuous'] for p in sorted_projects]
        intermittent_counts = [project_failure_types[p]['intermittent'] for p in sorted_projects]
        
        # Create figure with increased size for better clarity
        fig, ax = plt.subplots(figsize=(12, 8))  # Increased height from 6 to 8 for better clarity
        
        # Set up bar positions
        x = range(len(sorted_projects))
        width = 0.35  # Smaller bars for better readability
        
        # Create STACKED bars (bottom to top: New, Continuous, Intermittent)
        bars_new = ax.bar(x, new_counts, width, label='New', color='#9b59b6')
        bars_continuous = ax.bar(x, continuous_counts, width, bottom=new_counts, 
                                label='Continuous', color='#dc3545')
        # Calculate bottom for intermittent (new + continuous)
        intermittent_bottom = [new_counts[i] + continuous_counts[i] for i in range(len(sorted_projects))]
        bars_intermittent = ax.bar(x, intermittent_counts, width, bottom=intermittent_bottom,
                                  label='Intermittent', color='#ffc107')
        
        # Add value labels on each segment
        # New segment (bottom)
        for i, bar in enumerate(bars_new):
            height = bar.get_height()
            if height > 0:
                ax.text(bar.get_x() + bar.get_width()/2., height/2,
                       f'{int(height)}',
                       ha='center', va='center', fontsize=9, fontweight='bold', color='white')
        
        # Continuous segment (middle)
        for i in x:
            height = continuous_counts[i]
            if height > 0:
                y_position = new_counts[i] + (height / 2)
                ax.text(i, y_position, f'{int(height)}',
                       ha='center', va='center', fontsize=9, fontweight='bold', color='white')
        
        # Intermittent segment (top)
        for i in x:
            height = intermittent_counts[i]
            if height > 0:
                y_position = new_counts[i] + continuous_counts[i] + (height / 2)
                ax.text(i, y_position, f'{int(height)}',
                       ha='center', va='center', fontsize=9, fontweight='bold', color='black')
        
        # Add total count on top of each bar
        for i in x:
            total = new_counts[i] + continuous_counts[i] + intermittent_counts[i]
            if total > 0:
                ax.text(i, total, f'Total: {int(total)}',
                       ha='center', va='bottom', fontsize=9, fontweight='bold')
        
        # Format x-axis
        ax.set_xticks(x)
        ax.set_xticklabels(sorted_projects, fontsize=11, fontweight='bold')
        
        # Labels and title with increased font sizes and padding for better clarity
        ax.set_xlabel('Project', fontsize=13, fontweight='bold', labelpad=15)
        ax.set_ylabel('Number of Test Failures', fontsize=13, fontweight='bold')
        ax.set_title(title, fontsize=15, fontweight='bold', pad=15)
        ax.legend(loc='upper right', fontsize=10)
        ax.grid(True, alpha=0.3, axis='y')
        
        # Add analysis period info at top to avoid overlap with table
        period_text = f"Analysis Period: {start_date} to {end_date}"
        fig.text(0.5, 0.97, period_text, ha='center', fontsize=10, style='italic')
        
        # Data table removed from PNG as per requirements (table alignment issues)
        # Table data is shown in console output instead
        
        # Tight layout without bottom margin for table
        plt.tight_layout(rect=[0, 0.05, 1, 0.96])
        
        # Save to file
        if save_to_file:
            plt.savefig(save_to_file, format='png', dpi=100, bbox_inches='tight')
            print(f"  → Saved Failure Type bar chart (STACKED) to: {save_to_file}", file=sys.stderr)
        
        plt.close(fig)
        
        return save_to_file
        
    except Exception as e:
        print(f"Error generating failure type chart: {e}", file=sys.stderr)
        import traceback
        traceback.print_exc()
        return None


def generate_test_failure_ranking_chart(test_analysis: Dict,
                                        start_date: str,
                                        end_date: str,
                                        save_to_file: str = None,
                                        title: str = "Test Failure Ranking - By Total Failure Count",
                                        top_n: Optional[int] = 20) -> Optional[str]:
    """
    Generate a stacked bar chart showing test failures ranked by total count (highest to lowest).
    Each bar represents one test, with stacked segments showing failure count per project.
    
    Example: If "Test_Playback_Basic" failed 10 times in Bein and 15 times in Tataplay,
    it will show as one bar with two colored segments (Bein: 10, Tataplay: 15) for a total of 25.
    
    Args:
        test_analysis: Test analysis dictionary from analyze_failures()
        start_date: Start date of the period (YYYY-MM-DD)
        end_date: End date of the period (YYYY-MM-DD)
        save_to_file: Optional file path to save the graph image
        title: Chart title
        top_n: Number of top failing tests to show (default: 20, None: show all)
    
    Returns:
        Filename of the saved graph, or None if matplotlib is not available
    """
    if not MATPLOTLIB_AVAILABLE:
        print("Warning: matplotlib not available, skipping test failure ranking chart generation", file=sys.stderr)
        return None
    
    if not test_analysis:
        print("Warning: No test analysis data available for test failure ranking chart", file=sys.stderr)
        return None
    
    try:
        # Collect test failures across all projects
        # Structure: test_name -> {project -> failure_count}
        test_failures_by_project = defaultdict(lambda: defaultdict(int))
        
        for project, targets in test_analysis.items():
            if project and project != "Unknown":
                for target_name, tests in targets.items():
                    for test_name, test_info in tests.items():
                        # Only count tests with actual failures
                        failure_count = test_info.get('failure_count', 0)
                        if failure_count > 0:
                            test_failures_by_project[test_name][project] += failure_count
        
        if not test_failures_by_project:
            print("Warning: No test failure data to chart", file=sys.stderr)
            return None
        
        # Calculate total failures per test and sort by total (highest to lowest)
        test_totals = []
        for test_name, project_counts in test_failures_by_project.items():
            total_failures = sum(project_counts.values())
            test_totals.append((test_name, total_failures, project_counts))
        
        # Sort by total failures (descending) and take top N (or all if top_n is None)
        test_totals.sort(key=lambda x: x[1], reverse=True)
        top_tests = test_totals[:top_n] if top_n is not None else test_totals
        
        if not top_tests:
            print("Warning: No test failures found for ranking chart", file=sys.stderr)
            return None
        
        # Prepare data for stacked bar chart
        test_names = [test[0] for test in top_tests]
        
        # Get all unique projects
        all_projects = set()
        for _, _, project_counts in top_tests:
            all_projects.update(project_counts.keys())
        sorted_projects = sorted(all_projects)
        
        # Define colors for projects (use a colormap for variety)
        project_colors = {
            'Tataplay': '#1f77b4',
            'Bein': '#ff7f0e',
            'Beinc': '#2ca02c',
            'Airtel': '#d62728',
        }
        # Fallback colors for any additional projects
        fallback_colors = ['#9467bd', '#8c564b', '#e377c2', '#7f7f7f', '#bcbd22', '#17becf']
        for idx, proj in enumerate(sorted_projects):
            if proj not in project_colors:
                project_colors[proj] = fallback_colors[idx % len(fallback_colors)]
        
        # Constants for chart layout
        HEIGHT_PER_TEST = 0.4  # Height allocation per test in the chart
        MIN_CHART_HEIGHT = 8   # Minimum chart height in inches
        MAX_TEST_NAME_LENGTH = 50  # Maximum test name length before truncation
        KEEP_LAST_PARTS = 3    # Number of test name parts to keep when truncating
        
        # Create figure with appropriate height based on number of tests
        fig_height = max(MIN_CHART_HEIGHT, len(test_names) * HEIGHT_PER_TEST)
        fig, ax = plt.subplots(figsize=(14, fig_height))
        
        # Set up bar positions (horizontal bars)
        y = range(len(test_names))
        height = 0.7
        
        # Create stacked horizontal bars
        # Track the left edge for stacking
        left_edges = [0] * len(test_names)
        
        for project in sorted_projects:
            widths = []
            for test_name, _, project_counts in top_tests:
                widths.append(project_counts.get(project, 0))
            
            bars = ax.barh(y, widths, height, left=left_edges,
                          label=project, color=project_colors[project])
            
            # Add count labels on each segment (only if width > 0)
            for i, (bar, width) in enumerate(zip(bars, widths)):
                if width > 0:
                    # Position text in center of segment
                    x_position = left_edges[i] + (width / 2)
                    ax.text(x_position, bar.get_y() + bar.get_height()/2,
                           f'{int(width)}',
                           ha='center', va='center', fontsize=8,
                           fontweight='bold', color='white')
            
            # Update left edges for next project
            left_edges = [left_edges[i] + widths[i] for i in range(len(widths))]
        
        # Add total count at the end of each bar
        for i, (test_name, total_failures, _) in enumerate(top_tests):
            ax.text(left_edges[i], i, f' {int(total_failures)}',
                   ha='left', va='center', fontsize=9, fontweight='bold')
        
        # Shorten test names if too long (keep last part after last underscore if long)
        display_names = []
        for name in test_names:
            if len(name) > MAX_TEST_NAME_LENGTH:
                # Try to show the most meaningful part
                parts = name.split('_')
                if len(parts) > 1:
                    display_name = '...' + '_'.join(parts[-KEEP_LAST_PARTS:])
                else:
                    # Truncate and add ellipsis
                    truncate_length = MAX_TEST_NAME_LENGTH - 3  # Account for '...'
                    display_name = name[:truncate_length] + '...'
            else:
                display_name = name
            display_names.append(display_name)
        
        # Format y-axis
        ax.set_yticks(y)
        ax.set_yticklabels(display_names, fontsize=9)
        
        # Labels and title
        ax.set_xlabel('Total Failure Count', fontsize=12, fontweight='bold')
        ax.set_ylabel('Test Name', fontsize=12, fontweight='bold')
        ax.set_title(title, fontsize=14, fontweight='bold', pad=20)
        ax.legend(loc='lower right', fontsize=10, title='Project')
        ax.grid(True, alpha=0.3, axis='x')
        
        # Invert y-axis so highest failures are at top
        ax.invert_yaxis()
        
        # Add analysis period info
        period_text = f"Analysis Period: {start_date} to {end_date} | Top {len(top_tests)} failing tests"
        fig.text(0.5, 0.01, period_text, ha='center', fontsize=9, style='italic')
        
        # Data table removed from PNG as per requirements (table alignment issues)
        # Table data is shown in console output instead
        
        # Tight layout without table spacing
        plt.tight_layout(rect=[0, 0.02, 1, 1])
        
        # Save to file
        if save_to_file:
            plt.savefig(save_to_file, format='png', dpi=100, bbox_inches='tight')
            print(f"  → Saved Test Failure Ranking chart to: {save_to_file}", file=sys.stderr)
        
        plt.close(fig)
        
        return save_to_file
        
    except Exception as e:
        print(f"Error generating test failure ranking chart: {e}", file=sys.stderr)
        import traceback
        traceback.print_exc()
        return None


def generate_target_summary_bar_chart(project_daily_passes: Dict[str, Dict[str, int]], 
                                      project_daily_failures: Dict[str, Dict[str, int]],
                                      test_analysis: Dict,
                                      start_date: str, 
                                      end_date: str,
                                      save_to_file: str = None,
                                      title: str = "Target Summary - Test Counts by Target") -> Optional[str]:
    """
    Generate a SINGLE stacked bar chart showing pass/fail test counts for ALL TARGETS across ALL PROJECTS.
    All projects are consolidated into ONE PNG file with targets grouped by project.
    
    Args:
        project_daily_passes: Dictionary mapping project -> date -> pass_count
        project_daily_failures: Dictionary mapping project -> date -> failure_count
        test_analysis: Test analysis dictionary to get target names per project
        start_date: Start date of the period (YYYY-MM-DD)
        end_date: End date of the period (YYYY-MM-DD)
        save_to_file: Optional file path to save the graph image (single PNG file)
        title: Chart title
    
    Returns:
        Filename of the saved graph, or None if matplotlib is not available or no graph was generated.
        Single PNG file containing all projects and their targets.
    """
    if not MATPLOTLIB_AVAILABLE:
        print("Warning: matplotlib not available, skipping target summary chart generation", file=sys.stderr)
        return None
    
    if not test_analysis:
        print("Warning: No test analysis data available for target summary chart", file=sys.stderr)
        return None
    
    try:
        # Collect target data grouped by project
        # Structure: project -> target_name -> {passes: int, failures: int}
        project_target_data = defaultdict(lambda: defaultdict(lambda: {'passes': 0, 'failures': 0}))
        
        # Get all projects that have test run data (from daily passes/failures)
        all_projects_with_data = set(project_daily_passes.keys()) | set(project_daily_failures.keys())
        all_projects_with_data = {p for p in all_projects_with_data if p and p != "Unknown"}
        
        # Process test_analysis to get target-level data aggregated across all dates
        for project, targets in test_analysis.items():
            if project and project != "Unknown":
                # Get project data
                project_passes = project_daily_passes.get(project, {})
                project_failures = project_daily_failures.get(project, {})
                
                # Calculate total passes and failures for this project across all dates
                total_project_passes = sum(project_passes.values())
                total_project_failures = sum(project_failures.values())
                
                # Distribute proportionally to targets based on number of targets in project
                project_target_count = len(targets)
                
                if project_target_count > 0:
                    # Equal distribution across targets (approximation)
                    # NOTE: This is an approximation since we don't have per-target daily data.
                    # We distribute the total passes/failures equally among targets, with
                    # any remainder distributed to maintain accurate totals. This means
                    # the first few targets may show counts 1 higher than others.
                    # The actual per-target counts would require parsing detailed test logs.
                    base_passes, remainder_passes = divmod(total_project_passes, project_target_count)
                    base_failures, remainder_failures = divmod(total_project_failures, project_target_count)
                    
                    # Distribute base amounts to all targets, then add remainder to first N targets
                    target_idx = 0
                    for target_name, tests in targets.items():
                        project_target_data[project][target_name]['passes'] = base_passes
                        project_target_data[project][target_name]['failures'] = base_failures
                        
                        # Add remainder to first N targets to preserve total counts
                        # (slight unevenness across targets)
                        if target_idx < remainder_passes:
                            project_target_data[project][target_name]['passes'] += 1
                        if target_idx < remainder_failures:
                            project_target_data[project][target_name]['failures'] += 1
                        
                        target_idx += 1
        
        # Process projects that have test run data but are not in test_analysis
        # These are projects where all test failures have recovered or had no failures
        projects_in_test_analysis = set(test_analysis.keys())
        projects_missing_from_test_analysis = all_projects_with_data - projects_in_test_analysis
        
        if projects_missing_from_test_analysis:
            print(f"  Info: Adding projects with test data but no active failures to Target Summary chart: {sorted(projects_missing_from_test_analysis)}", file=sys.stderr)
        
        for project in projects_missing_from_test_analysis:
            # Get project data
            project_passes = project_daily_passes.get(project, {})
            project_failures = project_daily_failures.get(project, {})
            
            # Calculate total passes and failures for this project across all dates
            total_project_passes = sum(project_passes.values())
            total_project_failures = sum(project_failures.values())
            
            # For projects without test_analysis data, create an aggregate target entry
            # This ensures ALL projects with test data appear in the chart
            if total_project_passes > 0 or total_project_failures > 0:
                aggregate_target_name = f"{project}_All_Targets"
                project_target_data[project][aggregate_target_name]['passes'] = total_project_passes
                project_target_data[project][aggregate_target_name]['failures'] = total_project_failures
        
        if not project_target_data:
            print("Warning: No target data available for chart", file=sys.stderr)
            return None
        
        # Create ONE SINGLE CONSOLIDATED GRAPH with all projects and their targets
        # Collect all targets across all projects with project labels
        all_target_data = []  # List of (project, target, passes, failures) tuples
        
        for project in sorted(project_target_data.keys()):
            project_targets = project_target_data[project]
            
            for target_name, counts in project_targets.items():
                total = counts['passes'] + counts['failures']
                if total > 0:  # Only include targets with data
                    all_target_data.append((project, target_name, counts['passes'], counts['failures']))
        
        if not all_target_data:
            print("Warning: No target data to display in chart", file=sys.stderr)
            return None
        
        # Sort by project first, then by total test count within project (descending)
        all_target_data.sort(key=lambda x: (x[0], -(x[2] + x[3])))
        
        # Calculate figure size based on total number of targets
        num_targets = len(all_target_data)
        fig_width = max(16, num_targets * 0.5)  # Wider figure to accommodate all targets
        fig, ax = plt.subplots(figsize=(fig_width, 10))
        
        # Prepare data for stacked bars
        target_labels = []
        passes_data = []
        failures_data = []
        project_boundaries = []  # Track where each project section ends
        
        current_project = None
        for idx, (project, target, passes, failures) in enumerate(all_target_data):
            # Track project boundaries for visual separators
            if current_project != project:
                if current_project is not None:
                    project_boundaries.append(idx - 0.5)
                current_project = project
            
            # Create label with project prefix for clarity, with length limit
            short_target = shorten_target_name(target)
            # Use abbreviated project name for label brevity
            project_abbr = project[:4] if len(project) > 4 else project
            label = f"{project_abbr}: {short_target}"
            
            # Further truncate if combined label is still too long (max 25 chars)
            if len(label) > 25:
                # Keep project prefix and shorten target further
                max_target_len = 25 - len(project_abbr) - 2  # 2 for ": "
                if len(short_target) > max_target_len:
                    short_target = short_target[:max_target_len-2] + '..'
                label = f"{project_abbr}: {short_target}"
            
            target_labels.append(label)
            passes_data.append(passes)
            failures_data.append(failures)
        
        totals_data = [passes_data[i] + failures_data[i] for i in range(num_targets)]
        
        # Set up bar positions
        x = range(num_targets)
        width = 0.7  # Bar width
        
        # Create stacked bars - Pass at bottom (green), Fail on top (red)
        bars_pass = ax.bar(x, passes_data, width, label='Pass', color='#28a745', edgecolor='white', linewidth=0.5)
        _ = ax.bar(x, failures_data, width, bottom=passes_data, label='Fail', color='#dc3545', edgecolor='white', linewidth=0.5)
        
        # Add value labels on bars (only for significant values to avoid clutter)
        # Total count on top of bar
        for i in x:
            total = totals_data[i]
            if total > 10:  # Only show total for bars with enough height
                ax.text(i, total, f'{total}',
                       ha='center', va='bottom', fontsize=6, fontweight='bold')
        
        # Pass count in the pass section (green) - only for visible bars
        for i, bar in enumerate(bars_pass):
            height = bar.get_height()
            if height > 8:  # Only show if bar is tall enough
                ax.text(bar.get_x() + bar.get_width()/2., height/2,
                       f'{int(height)}',
                       ha='center', va='center', fontsize=6, color='white', fontweight='bold')
        
        # Fail count in the fail section (red) - only for visible bars
        for i in x:
            fail_count = failures_data[i]
            pass_count = passes_data[i]
            if fail_count > 5:  # Only show if fail count is significant
                # Position text in the middle of the fail section
                y_position = pass_count + (fail_count / 2)
                ax.text(i, y_position, f'{fail_count}',
                       ha='center', va='center', fontsize=6, color='white', fontweight='bold')
        
        # Add vertical separators between projects
        for boundary in project_boundaries:
            ax.axvline(x=boundary, color='gray', linestyle='--', linewidth=1.5, alpha=0.5)
        
        # Format x-axis with target names
        ax.set_xticks(x)
        ax.set_xticklabels(target_labels, rotation=90, ha='right', fontsize=7)
        
        # Labels and title
        ax.set_xlabel('Target (grouped by Project)', fontsize=13, fontweight='bold')
        ax.set_ylabel('Test Count', fontsize=13, fontweight='bold')
        ax.set_title('Target Summary - All Projects (Pass/Fail by Target)', fontsize=15, fontweight='bold')
        ax.legend(loc='upper right', fontsize=12)
        ax.grid(True, alpha=0.3, axis='y')
        
        # Add analysis period info
        period_text = f"Analysis Period: {start_date} to {end_date} | {len(project_target_data)} projects, {num_targets} targets"
        fig.text(0.5, 0.02, period_text, ha='center', fontsize=10, style='italic')
        
        # Tight layout
        plt.tight_layout(rect=[0, 0.04, 1, 1])
        
        # Save to single file
        if save_to_file:
            plt.savefig(save_to_file, format='png', dpi=100, bbox_inches='tight')
            print(f"  → Saved consolidated Target Summary bar chart (all projects) to: {save_to_file}", file=sys.stderr)
            plt.close(fig)
            return save_to_file
        
        plt.close(fig)
        return None
        
    except Exception as e:
        print(f"Error generating target summary chart: {e}", file=sys.stderr)
        import traceback
        traceback.print_exc()
        return None


def generate_target_summary_line_chart(project_daily_passes: Dict[str, Dict[str, int]], 
                                       project_daily_failures: Dict[str, Dict[str, int]],
                                       test_analysis: Dict,
                                       start_date: str, 
                                       end_date: str,
                                       save_to_file: str = None,
                                       test_enablement_stats: Optional[Dict] = None) -> Optional[str]:
    """
    Generate line charts showing Total, Pass, Fail, and Test Enabled count trends for each project.
    Creates ONE GRAPH PER PROJECT where:
    - X-axis: Dates
    - Y-axis: Test count
    - Four lines per project: Total (blue), Pass (green), Fail (red), Test Enabled (yellow)
    
    Args:
        project_daily_passes: Dictionary mapping project -> date -> pass_count
        project_daily_failures: Dictionary mapping project -> date -> failure_count
        test_analysis: Test analysis dictionary to determine which projects to include
        start_date: Start date of the period (YYYY-MM-DD)
        end_date: End date of the period (YYYY-MM-DD)
        save_to_file: Optional file path to save the graph images (will be used as base name)
        test_enablement_stats: Optional dictionary with test enablement data from test configuration.
                               If provided, uses expected test count from codebase instead of actual run data.
                               Format: {'targets': {target_name: {'enabled': int, ...}}, 'projects': {project: total_enabled}}
    
    Returns:
        Filename of the first saved graph, or None if matplotlib is not available
        Multiple files are created with naming pattern: {base}_{project}.png
    """
    if not MATPLOTLIB_AVAILABLE:
        print("Warning: matplotlib not available, skipping target summary line chart generation", file=sys.stderr)
        return None
    
    if not project_daily_passes and not project_daily_failures:
        print("Warning: No daily pass/fail data available for target summary line chart", file=sys.stderr)
        return None
    
    try:
        # Generate all dates in range
        start = datetime.strptime(start_date, "%Y-%m-%d")
        end = datetime.strptime(end_date, "%Y-%m-%d")
        dates = []
        current = start
        while current <= end:
            dates.append(current)
            current += timedelta(days=1)
        
        date_strings = [d.strftime("%Y-%m-%d") for d in dates]
        
        # Get all projects that have test run data
        all_projects_with_data = set(project_daily_passes.keys()) | set(project_daily_failures.keys())
        all_projects_with_data = {p for p in all_projects_with_data if p and p != "Unknown"}
        
        if not all_projects_with_data:
            print("Warning: No project data available for target summary line chart", file=sys.stderr)
            return None
        
        saved_files = []
        
        # Create one graph per project
        for project in sorted(all_projects_with_data):
            # Get project data
            project_passes = project_daily_passes.get(project, {})
            project_failures = project_daily_failures.get(project, {})
            
            # Collect data for each date
            passes_data = []
            failures_data = []
            totals_data = []
            
            for date_str in date_strings:
                pass_count = project_passes.get(date_str, 0)
                fail_count = project_failures.get(date_str, 0)
                total_count = pass_count + fail_count
                
                passes_data.append(pass_count)
                failures_data.append(fail_count)
                totals_data.append(total_count)
            
            # Calculate expected test count from test_enablement_stats if available
            expected_test_count = None
            if test_enablement_stats and 'projects' in test_enablement_stats:
                expected_test_count = test_enablement_stats['projects'].get(project, 0)
                print(f"  Using expected test count for {project}: {expected_test_count}", file=sys.stderr)
            elif test_enablement_stats and 'targets' in test_enablement_stats:
                # Calculate expected count by summing all targets for this project
                expected_test_count = 0
                for target_name, target_stats in test_enablement_stats['targets'].items():
                    # Check if this target belongs to this project
                    if project in test_analysis and target_name in test_analysis[project]:
                        expected_test_count += target_stats.get('enabled', 0)
                if expected_test_count > 0:
                    print(f"  Calculated expected test count for {project}: {expected_test_count} (from targets)", file=sys.stderr)
                else:
                    expected_test_count = None
            
            # Create test_enabled_data based on expected or actual
            if expected_test_count and expected_test_count > 0:
                # Use expected test count as flat line (from codebase configuration)
                test_enabled_data = [expected_test_count] * len(dates)
            else:
                # Fallback: use actual total (pass + fail) from runs
                test_enabled_data = totals_data
            
            # Skip if no data for this project
            if sum(totals_data) == 0:
                continue
            
            # Create figure
            # Increased figure height for better clarity and to prevent overlap
            # Further increased to 20x14 for even better visibility of all data points
            fig, ax = plt.subplots(figsize=(20, 14))  # Increased width to 20 and height to 14 for better clarity
            
            x_positions = list(range(len(dates)))
            
            # Plot four lines: Total, Pass, Fail, Test Enabled
            # Total line (blue)
            ax.plot(x_positions, totals_data, marker='o', linewidth=2.5, markersize=7,
                   label='Total', color='#1f77b4', linestyle='-', alpha=0.9)
            
            # Pass line (green)
            ax.plot(x_positions, passes_data, marker='s', linewidth=2.5, markersize=7,
                   label='Pass', color='#28a745', linestyle='-', alpha=0.9)
            
            # Fail line (red)
            ax.plot(x_positions, failures_data, marker='^', linewidth=2.5, markersize=7,
                   label='Fail', color='#dc3545', linestyle='-', alpha=0.9)
            
            # Test Enabled line (yellow) - from codebase config if available, otherwise same as Total
            ax.plot(x_positions, test_enabled_data, marker='D', linewidth=2.5, markersize=6,
                   label='Test Enabled (Expected)' if expected_test_count else 'Test Enabled', 
                   color='#ffc107', linestyle='--', alpha=0.9)
            
            # Add value labels on data points with background boxes and proper spacing
            # Calculate y-axis range for better label positioning
            all_values = [v for v in totals_data + passes_data + failures_data if v > 0]
            y_range = max(all_values) - min(all_values) if all_values else 1
            label_offset = max(3, y_range * 0.03)  # Dynamic offset based on data range, minimum 3 units
            
            for i in x_positions:
                # Total count label - place above the point with offset
                total = totals_data[i]
                if total > 0:
                    ax.text(x_positions[i], total + label_offset, f'{total}',
                           ha='center', va='bottom', fontsize=9, fontweight='bold',
                           color='#1f77b4',
                           bbox=dict(boxstyle='round,pad=0.3', facecolor='white', 
                                   edgecolor='#1f77b4', alpha=0.7, linewidth=1.5))
                
                # Pass count label - place above the point with offset
                pass_count = passes_data[i]
                if pass_count > 0:
                    ax.text(x_positions[i], pass_count + label_offset * 0.7, f'{pass_count}',
                           ha='center', va='bottom', fontsize=8, fontweight='bold',
                           color='#28a745',
                           bbox=dict(boxstyle='round,pad=0.3', facecolor='white', 
                                   edgecolor='#28a745', alpha=0.7, linewidth=1.2))
                
                # Fail count label - place below the point with offset
                fail_count = failures_data[i]
                if fail_count > 0:
                    ax.text(x_positions[i], fail_count - label_offset * 0.5, f'{fail_count}',
                           ha='center', va='top', fontsize=8, fontweight='bold',
                           color='#dc3545',
                           bbox=dict(boxstyle='round,pad=0.3', facecolor='white', 
                                   edgecolor='#dc3545', alpha=0.7, linewidth=1.2))
            
            # Format x-axis with adequate space for rotated labels
            ax.set_xticks(x_positions)
            ax.set_xticklabels([d.strftime('%m-%d') for d in dates], rotation=45, ha='right', fontsize=9)
            
            # Labels and title with increased padding to avoid overlap
            ax.set_xlabel('Date (MM-DD)', fontsize=14, fontweight='bold', labelpad=20)
            ax.set_ylabel('Test Count', fontsize=14, fontweight='bold')
            ax.set_title(f'{project} - Target Summary (Total/Pass/Fail/Test Enabled Trends)', 
                        fontsize=16, fontweight='bold', pad=20)
            
            # Create legend
            ax.legend(title='Test Results', loc='upper left', fontsize=12, framealpha=0.9)
            ax.grid(True, alpha=0.3, axis='both', linestyle='--')
            
            # Set y-axis limits to ensure proper scaling and prevent compression
            # This prevents the chart from being too compressed when data values are close together
            if all_values:
                min_val = min(all_values)
                max_val = max(all_values)
                # Ensure reasonable range even when data is clustered
                y_range_val = max_val - min_val
                if y_range_val < MIN_Y_RANGE_THRESHOLD:  # If range is too small, expand it
                    # Add padding to show data clearly
                    padding = max(MIN_PADDING, max_val * PADDING_PERCENTAGE)
                    ax.set_ylim(max(0, min_val - padding), max_val + padding)
                else:
                    # Normal case: add 15% margin above and start from 0
                    ax.set_ylim(0, max_val * 1.15)
            
            # Add period info at top to avoid overlap with table
            period_text = f"Analysis Period: {start_date} to {end_date}"
            fig.text(0.5, 0.96, period_text, ha='center', fontsize=11, style='italic')
            
            # Data table removed from PNG as per requirements (table alignment issues)
            # Table data is shown in console output instead
            
            # Tight layout without bottom margin for table
            plt.tight_layout(rect=[0, 0.05, 1, 0.96])
            
            # Save to file with sanitized project name
            if save_to_file:
                base_name, ext = os.path.splitext(save_to_file)
                safe_project_name = sanitize_filename_component(project)
                project_file = f"{base_name}_{safe_project_name}.png"
                plt.savefig(project_file, format='png', dpi=100, bbox_inches='tight')
                print(f"  → Saved Target Summary line chart for {project} to: {project_file}", file=sys.stderr)
                saved_files.append(project_file)
            
            plt.close(fig)
        
        # Return the first saved file (or None if no files were saved)
        return saved_files[0] if saved_files else None
        
    except Exception as e:
        print(f"Error generating target summary line chart: {e}", file=sys.stderr)
        import traceback
        traceback.print_exc()
        return None


def generate_target_failure_type_bar_chart(test_analysis: Dict, 
                                          start_date: str, 
                                          end_date: str,
                                          save_to_file: str = None,
                                          title: str = "Target-wise Failure Type Analysis") -> Optional[str]:
    """
    Generate a STACKED bar chart showing New, Continuous, and Intermittent test failures by TARGET.
    Targets are grouped by project and sorted within each project by total failure count (highest to lowest).
    Projects are displayed in order: Airtel, Bein, Tataplay, then others alphabetically.
    Each target has ONE bar with three colored segments stacked on top of each other.
    
    Args:
        test_analysis: Test analysis dictionary from analyze_failures()
        start_date: Start date of the period (YYYY-MM-DD)
        end_date: End date of the period (YYYY-MM-DD)
        save_to_file: Optional file path to save the graph image
        title: Chart title
    
    Returns:
        Filename of the saved graph, or None if matplotlib is not available
    """
    if not MATPLOTLIB_AVAILABLE:
        print("Warning: matplotlib not available, skipping target failure type chart generation", file=sys.stderr)
        return None
    
    if not test_analysis:
        print("Warning: No test analysis data available for target failure type chart", file=sys.stderr)
        return None
    
    try:
        # Collect failure type counts by target with project mapping
        target_failure_types = {}
        target_to_project = {}  # Track which project each target belongs to
        
        for project, targets in test_analysis.items():
            if project and project != "Unknown":
                for target_name, tests in targets.items():
                    if target_name not in target_failure_types:
                        target_failure_types[target_name] = {
                            'new': 0,
                            'continuous': 0,
                            'intermittent': 0
                        }
                        target_to_project[target_name] = project
                    
                    for test_name, test_info in tests.items():
                        # Only count tests with actual failures
                        if not test_info or test_info.get('failure_count', 0) == 0:
                            continue
                        
                        if test_info.get("is_new_failure", False):
                            target_failure_types[target_name]['new'] += 1
                        elif test_info.get("is_continuous", False):
                            target_failure_types[target_name]['continuous'] += 1
                        else:
                            target_failure_types[target_name]['intermittent'] += 1
        
        if not target_failure_types:
            print("Warning: No target failure type data to chart", file=sys.stderr)
            return None
        
        # Group targets by project and sort within each project by total failures
        project_targets = defaultdict(list)
        for target_name, counts in target_failure_types.items():
            total = counts['new'] + counts['continuous'] + counts['intermittent']
            if total > 0:
                project = target_to_project[target_name]
                project_targets[project].append((target_name, total))
        
        # Sort targets within each project by total failures (highest to lowest)
        for project in project_targets:
            project_targets[project].sort(key=lambda x: x[1], reverse=True)
        
        # Define project display order: Airtel first, then Bein, then Tataplay, then others
        project_order = ['Airtel', 'Bein', 'Tataplay']
        other_projects = sorted([p for p in project_targets.keys() if p not in project_order])
        ordered_projects = [p for p in project_order if p in project_targets] + other_projects
        
        # Build sorted targets list grouped by project
        sorted_targets = []
        for project in ordered_projects:
            for target_name, _ in project_targets[project]:
                sorted_targets.append(target_name)
        
        if not sorted_targets:
            print("Warning: No target failures to chart", file=sys.stderr)
            return None
        
        # Prepare data for STACKED plotting
        new_counts = [target_failure_types[t]['new'] for t in sorted_targets]
        continuous_counts = [target_failure_types[t]['continuous'] for t in sorted_targets]
        intermittent_counts = [target_failure_types[t]['intermittent'] for t in sorted_targets]
        
        # Create figure with wider width for table space on the right
        fig, ax = plt.subplots(figsize=(16, max(8, len(sorted_targets) * 0.4)))  # Increased width from 14 to 16
        
        # Set up bar positions (horizontal bars)
        y = range(len(sorted_targets))
        height = 0.35  # Smaller bars for better readability
        
        # Create HORIZONTAL STACKED bars (left to right: New, Continuous, Intermittent)
        bars_new = ax.barh(y, new_counts, height, label='New', color='#9b59b6')
        bars_continuous = ax.barh(y, continuous_counts, height, left=new_counts, 
                                 label='Continuous', color='#dc3545')
        # Calculate left for intermittent (new + continuous)
        intermittent_left = [new_counts[i] + continuous_counts[i] for i in range(len(sorted_targets))]
        bars_intermittent = ax.barh(y, intermittent_counts, height, left=intermittent_left,
                                   label='Intermittent', color='#ffc107')
        
        # Add value labels on each segment
        # New segment (left)
        for i, bar in enumerate(bars_new):
            width = bar.get_width()
            if width > 0:
                ax.text(width/2, bar.get_y() + bar.get_height()/2.,
                       f'{int(width)}',
                       ha='center', va='center', fontsize=8, fontweight='bold', color='white')
        
        # Continuous segment (middle)
        for i in y:
            width = continuous_counts[i]
            if width > 0:
                x_position = new_counts[i] + (width / 2)
                ax.text(x_position, i, f'{int(width)}',
                       ha='center', va='center', fontsize=8, fontweight='bold', color='white')
        
        # Intermittent segment (right)
        for i in y:
            width = intermittent_counts[i]
            if width > 0:
                x_position = new_counts[i] + continuous_counts[i] + (width / 2)
                ax.text(x_position, i, f'{int(width)}',
                       ha='center', va='center', fontsize=8, fontweight='bold', color='black')
        
        # Add total count at the end of each bar
        for i in y:
            total = new_counts[i] + continuous_counts[i] + intermittent_counts[i]
            if total > 0:
                ax.text(total, i, f'  Total: {int(total)}',
                       ha='left', va='center', fontsize=8, fontweight='bold')
        
        # Format y-axis with project labels
        ax.set_yticks(y)
        # Add project name prefix to target labels for clarity
        y_labels = []
        for target in sorted_targets:
            project = target_to_project[target]
            # Shorten target name if it contains project info already
            short_target = shorten_target_name(target)
            y_labels.append(f"{project}: {short_target}")
        ax.set_yticklabels(y_labels, fontsize=9)
        
        # Add horizontal lines to separate projects
        current_project = None
        for i, target in enumerate(sorted_targets):
            project = target_to_project[target]
            if current_project is not None and project != current_project:
                # Add separator line between projects
                ax.axhline(y=i - 0.5, color='gray', linestyle='--', linewidth=1, alpha=0.5)
            current_project = project
        
        # Labels and title
        ax.set_xlabel('Number of Test Failures', fontsize=12, fontweight='bold')
        ax.set_ylabel('Target (grouped by Project)', fontsize=12, fontweight='bold')
        ax.set_title(title, fontsize=14, fontweight='bold')
        ax.legend(loc='lower right', fontsize=10)
        ax.grid(True, alpha=0.3, axis='x')
        
        # Invert y-axis so highest failures are at top
        ax.invert_yaxis()
        
        # Add analysis period info
        period_text = f"Analysis Period: {start_date} to {end_date} | Grouped by Project (Airtel → Bein → Tataplay), Sorted by Failures"
        fig.text(0.5, 0.02, period_text, ha='center', fontsize=9, style='italic')
        
        # Data table removed from PNG as per requirements (table alignment issues)
        # Table data is shown in console output instead
        
        # Tight layout without table spacing
        plt.tight_layout(rect=[0, 0.05, 1, 1])
        
        # Save to file
        if save_to_file:
            plt.savefig(save_to_file, format='png', dpi=100, bbox_inches='tight')
            print(f"  → Saved Target Failure Type bar chart to: {save_to_file}", file=sys.stderr)
        
        plt.close(fig)
        
        return save_to_file
        
    except Exception as e:
        print(f"Error generating target failure type chart: {e}", file=sys.stderr)
        import traceback
        traceback.print_exc()
        return None


def generate_sanity_test_matrix(project_daily_passes: Dict[str, Dict[str, int]],
                                 project_daily_failures: Dict[str, Dict[str, int]],
                                 test_analysis: Dict,
                                 target_daily_data: Dict,
                                 start_date: str,
                                 end_date: str,
                                 save_to_file: str = None,
                                 title: str = "Sanity Test Matrix - Total vs Total Enabled vs Executed",
                                 test_enablement_stats: Optional[Dict] = None) -> Optional[str]:
    """
    Generate line graphs showing:
    - Total Possible (277) as yellow horizontal line (constant reference for all targets)
    - Total Enabled from configuration (dynamic per target parsed from DAILY_RUN_Link.xml) as blue horizontal line
    - Tests Executed (actual from L3 runs) as green line
    - Failed test count as red dots
    Creates separate charts for each project.
    
    Args:
        project_daily_passes: Dictionary mapping project -> date -> pass_count
        project_daily_failures: Dictionary mapping project -> date -> failure_count
        test_analysis: Test analysis dictionary to get target names per project
        target_daily_data: Dictionary mapping project -> target -> date -> {passes, failures}
        start_date: Start date of the period (YYYY-MM-DD)
        end_date: End date of the period (YYYY-MM-DD)
        save_to_file: Optional file path base to save the graph images
        title: Chart title
        test_enablement_stats: Optional dictionary with test enablement data from test_list CSV files.
                               If provided, uses 'enabled' field for dynamic test count per target.
                               Format: {'targets': {target_name: {'enabled': int, 'disabled': int, 'total': int, ...}}}
    
    Returns:
        Base filename of the saved graphs, or None if matplotlib is not available
    """
    if not MATPLOTLIB_AVAILABLE:
        print("Warning: matplotlib not available, skipping sanity matrix generation", file=sys.stderr)
        return None
    
    if not test_analysis:
        print("Warning: No test analysis data available for sanity matrix", file=sys.stderr)
        return None
    
    try:
        # Use constants for sanity requirements
        SANITY_TOTAL = SANITY_TOTAL_REQUIREMENT
        CAN_AUTOMATE_TOTAL = CAN_AUTOMATE_REQUIREMENT
        
        # Get all projects that have test run data
        all_projects_with_data = set(project_daily_passes.keys()) | set(project_daily_failures.keys())
        all_projects_with_data = {p for p in all_projects_with_data if p and p != "Unknown"}
        
        if not all_projects_with_data:
            print("Warning: No project data available for sanity matrix", file=sys.stderr)
            return None
        
        # Generate one chart per project
        saved_files = []
        
        for project in sorted(all_projects_with_data):
            # Get target data for this project
            project_targets = test_analysis.get(project, {})
            project_target_daily = target_daily_data.get(project, {})
            
            if not project_targets and not project_target_daily:
                continue
            
            # Get all target names for this project
            all_target_names = set(project_targets.keys()) | set(project_target_daily.keys())
            if not all_target_names:
                continue
            
            # Calculate figure size based on number of targets
            # Reduced height due to more compact table spacing
            num_targets = len(all_target_names)
            fig_width = max(12, num_targets * 1.2)
            fig_height = max(10, 8 + len(all_target_names) * 0.3)  # Reduced multiplier from 0.4 to 0.3 for more compact layout
            fig, ax = plt.subplots(figsize=(fig_width, fig_height))
            
            # Set up target positions on x-axis
            target_names = sorted(all_target_names)
            x = range(len(target_names))
            
            # Prepare data arrays
            sanity_total_values = [SANITY_TOTAL] * len(target_names)  # Total available tests (277) - constant
            enabled_config_values = []  # Enabled tests from config - varies per target
            tests_enabled = []  # Actual tests executed from L3 runs (green line)
            failed_counts = []
            
            # Get the latest date's data for each target
            for target_name in target_names:
                # Get enabled tests count from test_enablement_stats (test matrix/codebase)
                # This shows which tests are configured to be enabled in DAILY_RUN_Link.xml
                enabled_test_count = None  # Will be None if not available
                
                if test_enablement_stats and 'targets' in test_enablement_stats:
                    target_stats = test_enablement_stats['targets'].get(target_name)
                    if target_stats and 'enabled' in target_stats:
                        enabled_test_count = target_stats['enabled']
                        print(f"  Using test matrix data for {target_name}: {enabled_test_count} tests enabled in config", file=sys.stderr)
                
                # Add the enabled config value (or 0 if not available)
                enabled_config_values.append(enabled_test_count if enabled_test_count is not None else 0)
                
                # Get target's daily data from L3 runs (actual execution)
                target_dates_data = project_target_daily.get(target_name, {})
                
                if target_dates_data:
                    # Get the latest date's data
                    latest_date = max(target_dates_data.keys())
                    latest_data = target_dates_data[latest_date]
                    
                    # Tests enabled = passes + failures (from L3 run - actual execution)
                    passes = latest_data.get('passes', 0)
                    failures = latest_data.get('failures', 0)
                    tests_enabled.append(passes + failures)
                    failed_counts.append(failures)
                    print(f"  Using L3 run data for {target_name}: {passes + failures} tests executed", file=sys.stderr)
                else:
                    # No L3 run data for this target
                    tests_enabled.append(0)
                    failed_counts.append(0)
                    print(f"  No L3 run data for {target_name}", file=sys.stderr)
            
            # Plot Total (277) as yellow horizontal line - constant reference for total possible tests
            ax.plot(x, sanity_total_values, color='#ffc107', linewidth=3.5, marker='o', 
                   markersize=8, label='Total Possible (277)', zorder=3)
            
            # Plot Total Enabled (from configuration) as blue horizontal line - varies per target
            # This is the dynamic count parsed from XML configuration files
            # Only plot if we have data from test_enablement_stats
            if any(count > 0 for count in enabled_config_values):
                ax.plot(x, enabled_config_values, color='#0066cc', linewidth=3.5, marker='D', 
                       markersize=8, label='Total Enabled (Config)', zorder=3, linestyle='-')
            
            # Plot Tests Enabled (actual from L3 runs) as green line
            ax.plot(x, tests_enabled, color='#28a745', linewidth=3.5, marker='s', 
                   markersize=8, label='Tests Executed', zorder=4)
            
            # Plot Failed count as red dots (larger size) - only for targets with test runs
            failed_x = []
            failed_y = []
            for i, (target_idx, failed_count) in enumerate(zip(x, failed_counts)):
                if failed_count > 0:
                    failed_x.append(target_idx)
                    failed_y.append(failed_count)
            
            if failed_x:
                ax.scatter(failed_x, failed_y, color='#dc3545', s=200, marker='o', 
                          label='Failed Count', zorder=5, edgecolors='darkred', linewidths=2)
            
            # Format x-axis with target names (increased font size)
            ax.set_xticks(x)
            ax.set_xticklabels(target_names, fontsize=11, rotation=45, ha='right', fontweight='bold')
            
            # Labels and title (increased font sizes)
            ax.set_xlabel('Target', fontsize=14, fontweight='bold')
            ax.set_ylabel('Test Count', fontsize=14, fontweight='bold')
            ax.set_title(f'{title}\n{project}', fontsize=16, fontweight='bold', pad=20)
            ax.grid(True, alpha=0.3, linestyle='--', linewidth=0.5)
            
            # Set y-axis to start from 0 and have some margin at top
            max_value = max(max(sanity_total_values), max(tests_enabled) if tests_enabled else 0)
            if enabled_config_values and any(count > 0 for count in enabled_config_values):
                max_value = max(max_value, max(enabled_config_values))
            if failed_counts:
                max_value = max(max_value, max(failed_counts))
            ax.set_ylim(0, max_value * 1.15)
            
            # Increase y-axis tick label font size
            ax.tick_params(axis='y', labelsize=11)
            
            # Calculate label offset to create clear gap between numbers and lines
            # Use a percentage of the y-axis range to make offset proportional to data scale
            label_offset = max_value * LABEL_OFFSET_PERCENTAGE
            
            # Add data labels with bold font for Tests Enabled (green line - actual executed)
            # Labels are placed ABOVE the line with clear gap
            for i, (xi, yi) in enumerate(zip(x, tests_enabled)):
                if yi > 0:  # Only show labels for targets with data
                    ax.text(xi, yi + label_offset, str(yi), 
                           fontsize=10, fontweight='bold', 
                           ha='center', va='bottom',
                           color='#1e7e34',  # Darker green for better visibility
                           bbox=dict(boxstyle='round,pad=0.3', 
                                   facecolor='white', 
                                   edgecolor='#28a745', 
                                   alpha=0.8))
            
            # Add data labels with bold font for Failed Count (red dots)
            # Labels are placed ABOVE the dots with clear gap
            for xi, yi in zip(failed_x, failed_y):
                ax.text(xi, yi + label_offset, str(yi), 
                       fontsize=11, fontweight='bold', 
                       ha='center', va='bottom',
                       color='#a71d2a',  # Darker red for better visibility
                       bbox=dict(boxstyle='round,pad=0.3', 
                               facecolor='white', 
                               edgecolor='#dc3545', 
                               alpha=0.9))
            
            # Add legend with larger font
            ax.legend(loc='upper right', fontsize=12, framealpha=0.9, edgecolor='black')
            
            # Data table removed as per requirements (improves graph visibility)
            # Table data can be viewed in console output or in the detailed test report
            
            # Tight layout without extra bottom margin (no table)
            plt.tight_layout()
            
            # Save to file
            if save_to_file:
                # Generate project-specific filename
                base_name = save_to_file.replace('.png', '')
                project_file = f"{base_name}_{project}.png"
                plt.savefig(project_file, format='png', dpi=150, bbox_inches='tight')
                print(f"  → Saved Sanity Matrix for {project} to: {project_file}", file=sys.stderr)
                saved_files.append(project_file)
            
            plt.close(fig)
        
        # Return the base filename if any files were saved
        return save_to_file if saved_files else None
        
    except Exception as e:
        print(f"Error generating sanity test matrix: {e}", file=sys.stderr)
        import traceback
        traceback.print_exc()
        return None


def generate_project_health_summary(project: str, test_analysis: Dict, project_stats: Dict, 
                                    target_daily_data: Dict, project_daily_passes: Dict, 
                                    project_daily_failures: Dict) -> str:
    """
    Generate executive summary for a project's health status and release recommendation.
    
    Args:
        project: Project name (Tataplay, Airtel, Bein, Beinc)
        test_analysis: Test analysis dictionary
        project_stats: Project-level statistics
        target_daily_data: Target daily pass/fail data
        project_daily_passes: Project daily passes
        project_daily_failures: Project daily failures
    
    Returns:
        Markdown formatted executive summary string
    """
    summary_lines = []
    summary_lines.append(f"**Executive Summary - {project} Project Health**")
    summary_lines.append("")
    
    # Get project-level stats
    proj_total = project_stats.get(project, {}).get('total', 0)
    proj_passed = project_stats.get(project, {}).get('passed', 0)
    proj_failed = proj_total - proj_passed
    
    # Calculate pass rate
    pass_rate = (proj_passed / proj_total * 100) if proj_total > 0 else 0
    
    # Count failures by type
    project_targets = test_analysis.get(project, {})
    project_new = sum(
        1 for tests in project_targets.values()
        for test_info in tests.values() if test_info.get("is_new_failure", False)
    )
    project_continuous = sum(
        1 for tests in project_targets.values()
        for test_info in tests.values() 
        if test_info["is_continuous"] and not test_info.get("is_new_failure", False)
    )
    project_intermittent = sum(len(tests) for tests in project_targets.values()) - project_new - project_continuous
    
    # Overall health assessment using configurable thresholds
    if pass_rate >= HEALTH_PASS_RATE_EXCELLENT and project_continuous == 0:
        health_status = "🟢 **HEALTHY**"
        recommendation = "✅ **RECOMMENDED FOR RELEASE** - All targets are performing well with minimal issues."
    elif pass_rate >= HEALTH_PASS_RATE_GOOD and project_continuous < HEALTH_CONTINUOUS_FAILURES_MAX:
        health_status = "🟡 **MODERATE**"
        recommendation = "⚠️ **CONDITIONAL APPROVAL** - Consider investigating continuous failures before release."
    else:
        health_status = "🔴 **NEEDS ATTENTION**"
        recommendation = "❌ **NOT RECOMMENDED FOR RELEASE** - Significant failures require resolution."
    
    summary_lines.append(f"**Overall Status:** {health_status}")
    summary_lines.append(f"**Pass Rate:** {pass_rate:.1f}% ({proj_passed}/{proj_total} tests)")
    summary_lines.append(f"**Failure Breakdown:** New: {project_new}, Continuous: {project_continuous}, Intermittent: {project_intermittent}")
    summary_lines.append("")
    summary_lines.append(f"**Release Recommendation:** {recommendation}")
    summary_lines.append("")
    
    # Target-level recommendations
    if project_targets:
        summary_lines.append("**Target-Level Assessment:**")
        summary_lines.append("")
        
        project_target_daily = target_daily_data.get(project, {})
        for target_name in sorted(project_targets.keys()):
            target_tests = project_targets[target_name]
            target_failures = len(target_tests)
            target_continuous = sum(1 for t in target_tests.values() if t["is_continuous"])
            
            # Get latest pass/fail data
            target_dates_data = project_target_daily.get(target_name, {})
            if target_dates_data:
                latest_date = max(target_dates_data.keys())
                latest_data = target_dates_data[latest_date]
                passes = latest_data.get('passes', 0)
                failures = latest_data.get('failures', 0)
                total = passes + failures
                target_pass_rate = (passes / total * 100) if total > 0 else 0
            else:
                target_pass_rate = 0
                total = 0
            
            # Target recommendation using configurable thresholds
            if target_pass_rate >= HEALTH_PASS_RATE_EXCELLENT and target_continuous == 0:
                status_icon = "✅"
                rec = "Ready for release"
            elif target_pass_rate >= HEALTH_PASS_RATE_GOOD:
                status_icon = "⚠️"
                rec = "Acceptable with monitoring"
            else:
                status_icon = "❌"
                rec = "Requires fixes"
            
            summary_lines.append(f"- **{target_name}:** {status_icon} {target_pass_rate:.1f}% pass rate - {rec}")
        
        summary_lines.append("")
    
    return '\n'.join(summary_lines)


def generate_report(analysis: Dict, output_file: str = None) -> str:
    """
    Generate a comprehensive markdown report from the analysis.
    
    Args:
        analysis: Analysis dictionary
        output_file: Optional file path to write the report
    
    Returns:
        Markdown report string
    """
    report_lines = []
    
    # Header
    report_lines.append("# L3 Workflow Failure Analysis Report")
    report_lines.append("")
    report_lines.append(f"**Analysis Period:** {analysis['start_date']} to {analysis['end_date']}")
    report_lines.append(f"**Total Workflow Runs Analyzed:** {analysis['total_runs']}")
    report_lines.append("")
    
    # List analyzed workflow runs
    if analysis['runs']:
        report_lines.append("**Analyzed Workflow Runs:**")
        for idx, run in enumerate(analysis['runs'], 1):
            run_id = run['id']
            run_date = run['created_at'][:10]
            run_conclusion = run.get('conclusion', 'N/A').replace('_', ' ').title()
            run_url = run['html_url']
            report_lines.append(f"{idx}. [{run_date} - Run #{run_id}]({run_url}) - {run_conclusion}")
        report_lines.append("")
    
    # Get test analysis data, date range, and project stats
    test_analysis = analysis["test_analysis"]
    start_date = analysis["start_date"]
    end_date = analysis["end_date"]
    project_stats = analysis.get("project_stats", {})
    # Extract project_daily_passes and project_daily_failures early to avoid reference before assignment
    project_daily_passes = analysis.get("project_daily_passes", {})
    project_daily_failures = analysis.get("project_daily_failures", {})
    
    # Calculate test-level statistics with three categories: New, Continuous, Intermittent
    total_tests_with_failures = sum(
        sum(len(tests) for tests in targets.values())
        for targets in test_analysis.values()
    )
    total_new_tests = sum(
        sum(1 for test_info in tests.values() if test_info.get("is_new_failure", False))
        for targets in test_analysis.values()
        for tests in targets.values()
    )
    total_continuous_tests = sum(
        sum(1 for test_info in tests.values() 
            if test_info["is_continuous"] and not test_info.get("is_new_failure", False))
        for targets in test_analysis.values()
        for tests in targets.values()
    )
    total_intermittent_tests = total_tests_with_failures - total_new_tests - total_continuous_tests
    
    # Executive Summary - Test-Level Only
    report_lines.append("## 📊 Executive Summary")
    report_lines.append("")
    report_lines.append(f"- **Total Tests with Failures:** {total_tests_with_failures}")
    report_lines.append(f"- **New Test Failures:** {total_new_tests} (failed in latest run, not in previous runs)")
    report_lines.append(f"- **Continuous Test Failures:** {total_continuous_tests} (failed ≥3 consecutive times or ≥80% rate)")
    report_lines.append(f"- **Intermittent Test Failures:** {total_intermittent_tests} (other failures)")
    report_lines.append("")
    
    # Add breakdown by project
    if total_tests_with_failures > 0:
        report_lines.append("**Breakdown by project:**")
        for project in sorted(test_analysis.keys()):
            project_test_count = sum(len(tests) for tests in test_analysis[project].values())
            if project_test_count > 0:
                project_new = sum(
                    1 for tests in test_analysis[project].values()
                    for test_info in tests.values() if test_info.get("is_new_failure", False)
                )
                project_continuous = sum(
                    1 for tests in test_analysis[project].values()
                    for test_info in tests.values() 
                    if test_info["is_continuous"] and not test_info.get("is_new_failure", False)
                )
                project_intermittent = project_test_count - project_new - project_continuous
                
                # Get total tests and passed tests for this project
                proj_total = project_stats.get(project, {}).get('total', 0)
                proj_passed = project_stats.get(project, {}).get('passed', 0)
                # Calculate total failures as: Total Tests - Total Pass
                proj_failed = proj_total - proj_passed
                
                report_lines.append(f"  - {project}: Total Tests: {proj_total}, Passed: {proj_passed}, "
                                  f"Failed: {proj_failed}, {project_test_count} unique test failures "
                                  f"(New: {project_new}, Continuous: {project_continuous}, Intermittent: {project_intermittent})")
        report_lines.append("")
        
        # Add project summary table
        report_lines.append("### Project Summary Table")
        report_lines.append("")
        report_lines.append("| Project | Total Tests | Total Pass | Total Failures | New | Continuous | Intermittent |")
        report_lines.append("|---------|-------------|------------|----------------|-----|------------|--------------|")
        
        # Calculate totals across all projects
        all_projects_total_tests = 0
        all_projects_total_pass = 0
        all_projects_total_fail = 0
        
        for project in sorted(test_analysis.keys()):
            project_test_count = sum(len(tests) for tests in test_analysis[project].values())
            if project_test_count > 0:
                project_new = sum(
                    1 for tests in test_analysis[project].values()
                    for test_info in tests.values() if test_info.get("is_new_failure", False)
                )
                project_continuous = sum(
                    1 for tests in test_analysis[project].values()
                    for test_info in tests.values() 
                    if test_info["is_continuous"] and not test_info.get("is_new_failure", False)
                )
                project_intermittent = project_test_count - project_new - project_continuous
                
                # Get total tests and passed tests for this project
                proj_total = project_stats.get(project, {}).get('total', 0)
                proj_passed = project_stats.get(project, {}).get('passed', 0)
                # Calculate total failures as: Total Tests - Total Pass
                proj_failed = proj_total - proj_passed
                
                all_projects_total_tests += proj_total
                all_projects_total_pass += proj_passed
                all_projects_total_fail += proj_failed
                
                report_lines.append(f"| {project} | {proj_total} | {proj_passed} | {proj_failed} | {project_new} | {project_continuous} | {project_intermittent} |")
        report_lines.append(f"| **TOTAL** | **{all_projects_total_tests}** | **{all_projects_total_pass}** | **{all_projects_total_fail}** | **{total_new_tests}** | **{total_continuous_tests}** | **{total_intermittent_tests}** |")
        report_lines.append("")
        
        # REORDERED CHARTS SECTION - As per requirements (Problem Statement)
        # START OF SECTION (in order):
        # 1. Test Failure Ranking Chart
        # 2. Target-wise Failure Type Analysis Bar Chart  
        # 3. Failure Type Analysis Bar Chart
        # 4. Failure Type Bar Chart (appears to be same as #3, will include both)
        #
        # THEN BY PROJECT (Tataplay, Bein, Beinc, Airtel) with graphs in order:
        # - Sanity Test Matrix
        # - Target Summary Line Charts
        # - Target Pass Count Trend Line Charts
        
        # Extract target_daily_data early for use throughout
        target_daily_data = analysis.get("target_daily_data", {})
        
        # Try to load or parse test enablement stats (needed for multiple charts)
        # These stats show which tests are enabled in the configuration, independent of L3 runs
        test_enablement_stats = None
        nfs_path = os.environ.get('NFS_PATH', '')
        
        # First, try to parse XML configuration files directly if available
        # This gives us the most accurate representation of configuration
        xml_base_path = os.path.join(os.path.dirname(__file__), '..', '..', 
                                     'evo_tools', 'droid', 'application', 'java', 'bin', 'asset')
        xml_config_dir = os.path.join(xml_base_path, 'config')
        
        # Check if we can access the XML configuration
        if os.path.exists(xml_config_dir):
            print(f"  Found XML configuration directory: {xml_config_dir}", file=sys.stderr)
            test_enablement_stats = {'targets': {}}
            
            # Look for target-specific configuration files (DAILY_RUN_Link.xml or Master_RUN_LINK.xml)
            # These would be in CI subdirectories per target or in the main config directory
            
            # First, check for Master_RUN_LINK.xml in build directory (if available)
            # This provides a default count that can be used for targets without specific configs
            master_enabled_count = 0
            master_link_candidates = [
                os.path.join(os.path.dirname(xml_config_dir), '..', 'build', 'Master_RUN_LINK.xml'),
                os.path.join(xml_config_dir, 'Master_RUN_LINK.xml'),
            ]
            
            for master_link_file in master_link_candidates:
                if os.path.exists(master_link_file):
                    print(f"  Parsing master config: {master_link_file}", file=sys.stderr)
                    master_enabled_count = parse_config_xml_for_enabled_tests(master_link_file, xml_base_path)
                    if master_enabled_count > 0:
                        print(f"  Found {master_enabled_count} enabled tests in master configuration", file=sys.stderr)
                        print(f"  This will be used as default for targets without specific configurations", file=sys.stderr)
                    break
            
            # Look for target-specific configurations in Archived/asset/config/CI/<target>/DAILY_RUN_Link.xml
            archived_ci_dir = os.path.join(os.path.dirname(xml_config_dir), 'Archived', 'asset', 'config', 'CI')
            if os.path.exists(archived_ci_dir):
                print(f"  Scanning for target-specific configs in: {archived_ci_dir}", file=sys.stderr)
                for target_dir in os.listdir(archived_ci_dir):
                    target_path = os.path.join(archived_ci_dir, target_dir)
                    if os.path.isdir(target_path):
                        daily_run_link = os.path.join(target_path, 'DAILY_RUN_Link.xml')
                        if os.path.exists(daily_run_link):
                            print(f"  Parsing config for target {target_dir}: {daily_run_link}", file=sys.stderr)
                            target_enabled_count = parse_config_xml_for_enabled_tests(daily_run_link, 
                                                                               os.path.join(os.path.dirname(xml_config_dir), 'Archived', 'asset'))
                            if target_enabled_count > 0:
                                # Use target-specific count
                                test_enablement_stats['targets'][target_dir] = {
                                    'enabled': target_enabled_count,
                                    'disabled': 0,  # Not calculating disabled count from XML
                                    'total': target_enabled_count
                                }
                                print(f"  Target {target_dir}: {target_enabled_count} enabled tests", file=sys.stderr)
                            elif master_enabled_count > 0:
                                # Fall back to master config count if target-specific parsing failed
                                test_enablement_stats['targets'][target_dir] = {
                                    'enabled': master_enabled_count,
                                    'disabled': 0,
                                    'total': master_enabled_count
                                }
                                print(f"  Target {target_dir}: using master config count ({master_enabled_count} tests)", file=sys.stderr)
        
        # If XML parsing didn't work or found no data, try loading from JSON (fallback)
        if not test_enablement_stats or not test_enablement_stats.get('targets'):
            print("  XML parsing did not provide stats, trying JSON file as fallback", file=sys.stderr)
            if nfs_path:
                # The test_enablement_stats.json is created by l3_daily_summary job
                # Try current run first
                stats_file = Path(nfs_path) / "summaries" / "test_enablement_stats.json"
                if stats_file.exists():
                    try:
                        with open(stats_file, 'r') as f:
                            test_enablement_stats = json.load(f)
                        print(f"  Loaded test enablement stats from {stats_file}", file=sys.stderr)
                        print(f"  Found {len(test_enablement_stats.get('targets', {}))} targets in test matrix", file=sys.stderr)
                    except Exception as e:
                        print(f"  Warning: Failed to load test enablement stats: {e}", file=sys.stderr)
                else:
                    print(f"  Info: Test enablement stats not found at {stats_file}", file=sys.stderr)
        else:
            print(f"  Successfully parsed XML config for {len(test_enablement_stats.get('targets', {}))} targets", file=sys.stderr)
        
        # 1. Add test failure ranking chart (test-wise highest failure count to lowest)
        if test_analysis:
            report_lines.append("### 📊 Test Failure Ranking Chart")
            report_lines.append("")
            
            # Determine the graph file path
            if output_file:
                # Save graph in same directory as the report
                report_dir = os.path.dirname(output_file) or "."
                report_basename = os.path.basename(output_file).replace('.md', '')
                ranking_graph_file = f"{report_dir}/test_failure_ranking_chart_{report_basename}.png"
            else:
                # Default to current directory
                report_date = datetime.now().strftime('%Y%m%d')
                ranking_graph_file = f"test_failure_ranking_chart_{report_date}.png"
            
            # Generate the test failure ranking chart
            saved_ranking_file = generate_test_failure_ranking_chart(
                test_analysis,
                start_date,
                end_date,
                save_to_file=ranking_graph_file,
                title="Test Failure Ranking - By Total Failure Count",
                top_n=None  # Show all failing tests
            )
            
            if saved_ranking_file:
                # Reference the image in markdown
                report_lines.append(f"![Test Failure Ranking Chart]({os.path.basename(saved_ranking_file)})")
                report_lines.append("")
            else:
                report_lines.append("_Graph generation failed or matplotlib not available_")
                report_lines.append("")
        
        # 2. Add TARGET-WISE failure type bar chart
        if test_analysis:
            report_lines.append("### 📊 Target-wise Failure Type Analysis Bar Chart")
            report_lines.append("")
            
            # Determine the graph file path
            if output_file:
                # Save graph in same directory as the report
                report_dir = os.path.dirname(output_file) or "."
                report_basename = os.path.basename(output_file).replace('.md', '')
                target_failure_type_file = f"{report_dir}/target_failure_type_bar_chart_{report_basename}.png"
            else:
                # Default to current directory
                report_date = datetime.now().strftime('%Y%m%d')
                target_failure_type_file = f"target_failure_type_bar_chart_{report_date}.png"
            
            # Generate the target failure type chart
            saved_target_failure_file = generate_target_failure_type_bar_chart(
                test_analysis,
                start_date,
                end_date,
                save_to_file=target_failure_type_file,
                title="Target-wise Failure Type Analysis"
            )
            
            if saved_target_failure_file:
                # Reference the image in markdown
                report_lines.append(f"![Target Failure Type Bar Chart]({os.path.basename(saved_target_failure_file)})")
                report_lines.append("")
            else:
                report_lines.append("_Graph generation failed or matplotlib not available_")
                report_lines.append("")
        
        # 3. Add failure type bar chart (Intermittent vs Continuous)
        if test_analysis:
            report_lines.append("### 📊 Failure Type Analysis Bar Chart")
            report_lines.append("")
            
            # Determine the graph file path
            if output_file:
                # Save graph in same directory as the report
                report_dir = os.path.dirname(output_file) or "."
                report_basename = os.path.basename(output_file).replace('.md', '')
                failure_graph_file = f"{report_dir}/failure_type_bar_chart_{report_basename}.png"
            else:
                # Default to current directory
                report_date = datetime.now().strftime('%Y%m%d')
                failure_graph_file = f"failure_type_bar_chart_{report_date}.png"
            
            # Generate the failure type chart
            saved_failure_file = generate_failure_type_bar_chart(
                test_analysis,
                start_date,
                end_date,
                save_to_file=failure_graph_file,
                title="Test Failure Types - New, Continuous, and Intermittent"
            )
            
            if saved_failure_file:
                # Reference the image in markdown
                report_lines.append(f"![Failure Type Bar Chart]({os.path.basename(saved_failure_file)})")
                report_lines.append("")
            else:
                report_lines.append("_Graph generation failed or matplotlib not available_")
                report_lines.append("")
        
        # 4. Add failure type bar chart (same as #3 but included per requirements)
        # This appears to be a duplicate in the requirements but including for completeness
        if test_analysis:
            report_lines.append("### 📊 Failure Type Bar Chart")
            report_lines.append("")
            report_lines.append("Test failures by type showing distribution across projects.")
            report_lines.append("")
            # Reuse the same graph from #3
            if saved_failure_file:
                report_lines.append(f"![Failure Type Bar Chart]({os.path.basename(saved_failure_file)})")
                report_lines.append("")
            else:
                report_lines.append("_Graph generation failed or matplotlib not available_")
                report_lines.append("")
        
        # NOW ORGANIZE BY PROJECT: Tataplay, Bein, Beinc, Airtel
        # For each project, show: Sanity Test Matrix, Target Summary Line Charts, Target Pass Count Trend Line Charts
        
        # Define project order as per requirements
        project_order = ['Tataplay', 'Bein', 'Beinc', 'Airtel']
        
        # Get all projects that have data
        projects_with_data = set(test_analysis.keys()) | set(project_daily_passes.keys()) | set(project_daily_failures.keys())
        projects_with_data = {p for p in projects_with_data if p and p != "Unknown"}
        
        # Sort projects according to the specified order, then alphabetically for any extras
        def project_sort_key(proj):
            proj_lower = proj.lower()
            # Map to canonical names for ordering
            for idx, ordered_proj in enumerate(project_order):
                if ordered_proj.lower() in proj_lower or proj_lower in ordered_proj.lower():
                    return (0, idx, proj)
            # Unknown projects go last
            return (1, 0, proj)
        
        sorted_projects = sorted(projects_with_data, key=project_sort_key)
        
        for project in sorted_projects:
            # Add project header
            report_lines.append(f"## 📊 {project} Project Analysis")
            report_lines.append("")
            
            # Add executive summary for this project
            if project in test_analysis and (project in project_daily_passes or project in project_daily_failures):
                project_summary = generate_project_health_summary(
                    project, test_analysis, project_stats,
                    target_daily_data, project_daily_passes, project_daily_failures
                )
                report_lines.append(project_summary)
                report_lines.append("")
            
            # A. Sanity Test Matrix for this project
            if project_daily_passes or project_daily_failures:
                report_lines.append(f"### 📊 {project} - Sanity Test Matrix")
                report_lines.append("")
                
                # Determine the graph file path base
                if output_file:
                    report_dir = os.path.dirname(output_file) or "."
                    report_basename = os.path.basename(output_file).replace('.md', '')
                    sanity_matrix_file = f"{report_dir}/sanity_test_matrix_{report_basename}_{project}.png"
                else:
                    report_date = datetime.now().strftime('%Y%m%d')
                    sanity_matrix_file = f"sanity_test_matrix_{report_date}_{project}.png"
                
                # Check if chart exists (would have been generated earlier)
                if os.path.exists(sanity_matrix_file):
                    report_lines.append(f"![{project} Sanity Matrix]({os.path.basename(sanity_matrix_file)})")
                    report_lines.append("")
                else:
                    report_lines.append(f"_Sanity matrix chart for {project} not available_")
                    report_lines.append("")
            
            # B. Target Summary Line Chart for this project
            if project_daily_passes or project_daily_failures:
                report_lines.append(f"### 📊 {project} - Target Summary Line Charts")
                report_lines.append("")
                
                # Determine the graph file path
                if output_file:
                    report_dir = os.path.dirname(output_file) or "."
                    report_basename = os.path.basename(output_file).replace('.md', '')
                    target_summary_file = f"{report_dir}/target_summary_line_chart_{report_basename}_{project}.png"
                else:
                    report_date = datetime.now().strftime('%Y%m%d')
                    target_summary_file = f"target_summary_line_chart_{report_date}_{project}.png"
                
                # Check if chart exists (would have been generated earlier)
                if os.path.exists(target_summary_file):
                    report_lines.append(f"![{project} Target Summary]({os.path.basename(target_summary_file)})")
                    report_lines.append("")
                else:
                    report_lines.append(f"_Target summary chart for {project} not available_")
                    report_lines.append("")
            
            # C. Target Pass Count Trend Line Chart for this project
            if target_daily_data and project in target_daily_data:
                report_lines.append(f"### 📊 {project} - Target Pass Count Trend Line Charts")
                report_lines.append("")
                
                # Determine the graph file path
                if output_file:
                    report_dir = os.path.dirname(output_file) or "."
                    report_basename = os.path.basename(output_file).replace('.md', '')
                    pass_count_file = f"{report_dir}/target_pass_count_line_chart_{report_basename}_{project}.png"
                else:
                    report_date = datetime.now().strftime('%Y%m%d')
                    pass_count_file = f"target_pass_count_line_chart_{report_date}_{project}.png"
                
                # Check if chart exists (would have been generated earlier)
                if os.path.exists(pass_count_file):
                    report_lines.append(f"![{project} Target Pass Count Trends]({os.path.basename(pass_count_file)})")
                    report_lines.append("")
                else:
                    report_lines.append(f"_Pass count trend chart for {project} not available_")
                    report_lines.append("")
        
        # Generate all charts that haven't been generated yet
        # (Since we changed the report structure, we need to generate charts for all projects)
        if project_daily_passes or project_daily_failures:
            # Determine base paths for chart generation
            if output_file:
                report_dir = os.path.dirname(output_file) or "."
                report_basename = os.path.basename(output_file).replace('.md', '')
                sanity_matrix_base = f"{report_dir}/sanity_test_matrix_{report_basename}"
                target_summary_base = f"{report_dir}/target_summary_line_chart_{report_basename}"
                pass_count_base = f"{report_dir}/target_pass_count_line_chart_{report_basename}"
            else:
                report_date = datetime.now().strftime('%Y%m%d')
                sanity_matrix_base = f"sanity_test_matrix_{report_date}"
                target_summary_base = f"target_summary_line_chart_{report_date}"
                pass_count_base = f"target_pass_count_line_chart_{report_date}"
            
            # Generate Sanity Test Matrix charts (one per project)
            generate_sanity_test_matrix(
                project_daily_passes,
                project_daily_failures,
                test_analysis,
                target_daily_data,
                start_date,
                end_date,
                save_to_file=f"{sanity_matrix_base}.png",
                test_enablement_stats=test_enablement_stats
            )
            
            # Generate Target Summary Line charts (one per project)
            generate_target_summary_line_chart(
                project_daily_passes,
                project_daily_failures,
                test_analysis,
                start_date,
                end_date,
                save_to_file=f"{target_summary_base}.png",
                test_enablement_stats=test_enablement_stats
            )
            
            # Generate Target Pass Count Line charts (one per project)
            if target_daily_data:
                generate_target_pass_count_line_chart(
                    target_daily_data,
                    start_date,
                    end_date,
                    save_to_file=f"{pass_count_base}.png"
                )
    
    # Project Failure Trends section removed as per previous requirements
    # All details are already shown in PNG graphs
            report_lines.append("### 📊 Sanity Test Matrix")
            report_lines.append("")
            
            # Try to load or parse test enablement stats
            # These stats show which tests are enabled in the configuration, independent of L3 runs
            test_enablement_stats = None
            nfs_path = os.environ.get('NFS_PATH', '')
            
            # First, try to parse XML configuration files directly if available
            # This gives us the most accurate representation of configuration
            xml_base_path = os.path.join(os.path.dirname(__file__), '..', '..', 
                                         'evo_tools', 'droid', 'application', 'java', 'bin', 'asset')
            xml_config_dir = os.path.join(xml_base_path, 'config')
            
            # Check if we can access the XML configuration
            if os.path.exists(xml_config_dir):
                print(f"  Found XML configuration directory: {xml_config_dir}", file=sys.stderr)
                test_enablement_stats = {'targets': {}}
                
                # Look for target-specific configuration files (DAILY_RUN_Link.xml or Master_RUN_LINK.xml)
                # These would be in CI subdirectories per target or in the main config directory
                
                # First, check for Master_RUN_LINK.xml in build directory (if available)
                # This provides a default count that can be used for targets without specific configs
                master_enabled_count = 0
                master_link_candidates = [
                    os.path.join(os.path.dirname(xml_config_dir), '..', 'build', 'Master_RUN_LINK.xml'),
                    os.path.join(xml_config_dir, 'Master_RUN_LINK.xml'),
                ]
                
                for master_link_file in master_link_candidates:
                    if os.path.exists(master_link_file):
                        print(f"  Parsing master config: {master_link_file}", file=sys.stderr)
                        master_enabled_count = parse_config_xml_for_enabled_tests(master_link_file, xml_base_path)
                        if master_enabled_count > 0:
                            print(f"  Found {master_enabled_count} enabled tests in master configuration", file=sys.stderr)
                            print(f"  This will be used as default for targets without specific configurations", file=sys.stderr)
                        break
                
                # Look for target-specific configurations in Archived/asset/config/CI/<target>/DAILY_RUN_Link.xml
                archived_ci_dir = os.path.join(os.path.dirname(xml_config_dir), 'Archived', 'asset', 'config', 'CI')
                if os.path.exists(archived_ci_dir):
                    print(f"  Scanning for target-specific configs in: {archived_ci_dir}", file=sys.stderr)
                    for target_dir in os.listdir(archived_ci_dir):
                        target_path = os.path.join(archived_ci_dir, target_dir)
                        if os.path.isdir(target_path):
                            daily_run_link = os.path.join(target_path, 'DAILY_RUN_Link.xml')
                            if os.path.exists(daily_run_link):
                                print(f"  Parsing config for target {target_dir}: {daily_run_link}", file=sys.stderr)
                                target_enabled_count = parse_config_xml_for_enabled_tests(daily_run_link, 
                                                                                   os.path.join(os.path.dirname(xml_config_dir), 'Archived', 'asset'))
                                if target_enabled_count > 0:
                                    # Use target-specific count
                                    test_enablement_stats['targets'][target_dir] = {
                                        'enabled': target_enabled_count,
                                        'disabled': 0,  # Not calculating disabled count from XML
                                        'total': target_enabled_count
                                    }
                                    print(f"  Target {target_dir}: {target_enabled_count} enabled tests", file=sys.stderr)
                                elif master_enabled_count > 0:
                                    # Fall back to master config count if target-specific parsing failed
                                    test_enablement_stats['targets'][target_dir] = {
                                        'enabled': master_enabled_count,
                                        'disabled': 0,
                                        'total': master_enabled_count
                                    }
                                    print(f"  Target {target_dir}: using master config count ({master_enabled_count} tests)", file=sys.stderr)
            
            # If XML parsing didn't work or found no data, try loading from JSON (fallback)
            if not test_enablement_stats or not test_enablement_stats.get('targets'):
                print("  XML parsing did not provide stats, trying JSON file as fallback", file=sys.stderr)
                if nfs_path:
                    # The test_enablement_stats.json is created by l3_daily_summary job
                    # Try current run first
                    stats_file = Path(nfs_path) / "summaries" / "test_enablement_stats.json"
                    if stats_file.exists():
                        try:
                            with open(stats_file, 'r') as f:
                                test_enablement_stats = json.load(f)
                            print(f"  Loaded test enablement stats from {stats_file}", file=sys.stderr)
                            print(f"  Found {len(test_enablement_stats.get('targets', {}))} targets in test matrix", file=sys.stderr)
                        except Exception as e:
                            print(f"  Warning: Failed to load test enablement stats: {e}", file=sys.stderr)
                    else:
                        print(f"  Info: Test enablement stats not found at {stats_file}", file=sys.stderr)
            else:
                print(f"  Successfully parsed XML config for {len(test_enablement_stats.get('targets', {}))} targets", file=sys.stderr)
            
            # Determine the graph file path base
            if output_file:
                report_dir = os.path.dirname(output_file) or "."
                report_basename = os.path.basename(output_file).replace('.md', '')
                sanity_matrix_base = f"{report_dir}/sanity_test_matrix_{report_basename}"
            else:
                report_date = datetime.now().strftime('%Y%m%d')
                sanity_matrix_base = f"sanity_test_matrix_{report_date}"
            
            # Generate the sanity matrix charts
            saved_file = generate_sanity_test_matrix(
                project_daily_passes,
                project_daily_failures,
                test_analysis,
                target_daily_data,
                start_date,
                end_date,
                save_to_file=f"{sanity_matrix_base}.png",
                test_enablement_stats=test_enablement_stats
            )
            
            if saved_file:
                # Reference all generated images in markdown (one per project)
                pattern = f"{sanity_matrix_base}_*.png"
                chart_files = sorted(glob.glob(pattern))
                
                if chart_files:
                    for chart_file in chart_files:
                        # Extract project name from filename
                        basename = os.path.basename(chart_file)
                        base_filename = os.path.basename(sanity_matrix_base)
                        
                        # Use splitext for proper extension handling
                        name_without_ext, ext = os.path.splitext(basename)
                        
                        if name_without_ext.startswith(base_filename + "_"):
                            # Extract project name
                            project_name = name_without_ext[len(base_filename)+1:]
                        else:
                            project_name = name_without_ext
                        
                        report_lines.append(f"#### {project_name}")
                        report_lines.append("")
                        
                        # Add executive summary for this project
                        project_summary = generate_project_health_summary(
                            project_name, test_analysis, project_stats,
                            target_daily_data, project_daily_passes, project_daily_failures
                        )
                        report_lines.append(project_summary)
                        report_lines.append("")
                        
                        report_lines.append(f"![{project_name} Sanity Matrix]({os.path.basename(chart_file)})")
                        report_lines.append("")
                else:
                    # Fallback: just show the first file
                    report_lines.append(f"![Sanity Test Matrix]({os.path.basename(saved_file)})")
                    report_lines.append("")
            else:
                report_lines.append("_Graph generation failed or matplotlib not available_")
                report_lines.append("")
        
        # 2. Add test failure ranking chart (test-wise highest failure count to lowest)
        if test_analysis:
            report_lines.append("### 📊 Test Failure Ranking Chart")
            report_lines.append("")
            
            # Determine the graph file path
            if output_file:
                # Save graph in same directory as the report
                report_dir = os.path.dirname(output_file) or "."
                report_basename = os.path.basename(output_file).replace('.md', '')
                ranking_graph_file = f"{report_dir}/test_failure_ranking_chart_{report_basename}.png"
            else:
                # Default to current directory
                report_date = datetime.now().strftime('%Y%m%d')
                ranking_graph_file = f"test_failure_ranking_chart_{report_date}.png"
            
            # Generate the test failure ranking chart
            saved_ranking_file = generate_test_failure_ranking_chart(
                test_analysis,
                start_date,
                end_date,
                save_to_file=ranking_graph_file,
                title="Test Failure Ranking - By Total Failure Count",
                top_n=None  # Show all failing tests
            )
            
            if saved_ranking_file:
                # Reference the image in markdown
                report_lines.append(f"![Test Failure Ranking Chart]({os.path.basename(saved_ranking_file)})")
                report_lines.append("")
            else:
                report_lines.append("_Graph generation failed or matplotlib not available_")
                report_lines.append("")
        
        # 3. Add TARGET-WISE failure type bar chart
        if test_analysis:
            report_lines.append("### 📊 Target-wise Failure Type Analysis Bar Chart")
            report_lines.append("")
            
            # Determine the graph file path
            if output_file:
                # Save graph in same directory as the report
                report_dir = os.path.dirname(output_file) or "."
                report_basename = os.path.basename(output_file).replace('.md', '')
                target_failure_type_file = f"{report_dir}/target_failure_type_bar_chart_{report_basename}.png"
            else:
                # Default to current directory
                report_date = datetime.now().strftime('%Y%m%d')
                target_failure_type_file = f"target_failure_type_bar_chart_{report_date}.png"
            
            # Generate the target failure type chart
            saved_target_failure_file = generate_target_failure_type_bar_chart(
                test_analysis,
                start_date,
                end_date,
                save_to_file=target_failure_type_file,
                title="Target-wise Failure Type Analysis"
            )
            
            if saved_target_failure_file:
                # Reference the image in markdown
                report_lines.append(f"![Target Failure Type Bar Chart]({os.path.basename(saved_target_failure_file)})")
                report_lines.append("")
            else:
                report_lines.append("_Graph generation failed or matplotlib not available_")
                report_lines.append("")
        
        # 4. Add failure type bar chart (Intermittent vs Continuous)
        if test_analysis:
            report_lines.append("### 📊 Failure Type Analysis Bar Chart")
            report_lines.append("")
            
            # Determine the graph file path
            if output_file:
                # Save graph in same directory as the report
                report_dir = os.path.dirname(output_file) or "."
                report_basename = os.path.basename(output_file).replace('.md', '')
                failure_graph_file = f"{report_dir}/failure_type_bar_chart_{report_basename}.png"
            else:
                # Default to current directory
                report_date = datetime.now().strftime('%Y%m%d')
                failure_graph_file = f"failure_type_bar_chart_{report_date}.png"
            
            # Generate the failure type chart
            saved_failure_file = generate_failure_type_bar_chart(
                test_analysis,
                start_date,
                end_date,
                save_to_file=failure_graph_file,
                title="Test Failure Types - New, Continuous, and Intermittent"
            )
            
            if saved_failure_file:
                # Reference the image in markdown
                report_lines.append(f"![Failure Type Bar Chart]({os.path.basename(saved_failure_file)})")
                report_lines.append("")
            else:
                report_lines.append("_Graph generation failed or matplotlib not available_")
                report_lines.append("")
        
        # 5. Add bar chart visualization for Project Summary
        # project_daily_passes and project_daily_failures already extracted at the beginning of function
        if project_daily_passes or project_daily_failures:
            report_lines.append("### 📊 Project Summary Line Chart")
            report_lines.append("")
            
            # Determine the graph file path
            if output_file:
                # Save graph in same directory as the report
                report_dir = os.path.dirname(output_file) or "."
                report_basename = os.path.basename(output_file).replace('.md', '')
                graph_file = f"{report_dir}/project_summary_line_chart_{report_basename}.png"
            else:
                # Default to current directory
                report_date = datetime.now().strftime('%Y%m%d')
                graph_file = f"project_summary_line_chart_{report_date}.png"
            
            # Generate the chart
            saved_file = generate_project_summary_bar_chart(
                project_daily_passes, 
                project_daily_failures, 
                start_date, 
                end_date,
                save_to_file=graph_file,
                title="Project Summary - Pass/Fail",
                latest_only=False  # Show all days data for all projects
            )
            
            if saved_file:
                # Reference the image in markdown
                report_lines.append(f"![Project Summary Line Chart]({os.path.basename(saved_file)})")
                report_lines.append("")
            else:
                report_lines.append("_Graph generation failed or matplotlib not available_")
                report_lines.append("")
        
        # 6. Add TARGET summary line charts (one graph per project showing Total/Pass/Fail trends)
        if project_daily_passes or project_daily_failures:
            report_lines.append("### 📊 Target Summary Line Charts")
            report_lines.append("")
            
            # Determine the graph file path base
            if output_file:
                # Save graph in same directory as the report
                report_dir = os.path.dirname(output_file) or "."
                report_basename = os.path.basename(output_file).replace('.md', '')
                target_summary_line_base = f"{report_dir}/target_summary_line_chart_{report_basename}"
            else:
                # Default to current directory
                report_date = datetime.now().strftime('%Y%m%d')
                target_summary_line_base = f"target_summary_line_chart_{report_date}"
            
            # Generate the line charts (one per project)
            first_file = generate_target_summary_line_chart(
                project_daily_passes,
                project_daily_failures,
                test_analysis,
                start_date,
                end_date,
                save_to_file=f"{target_summary_line_base}.png",
                test_enablement_stats=test_enablement_stats
            )
            
            if first_file:
                # Reference all generated images in markdown (one per project)
                pattern = f"{target_summary_line_base}_*.png"
                chart_files = sorted(glob.glob(pattern))
                
                if chart_files:
                    for chart_file in chart_files:
                        # Extract project name from filename
                        basename = os.path.basename(chart_file)
                        base_filename = os.path.basename(target_summary_line_base)
                        
                        # Use splitext for proper extension handling
                        name_without_ext, ext = os.path.splitext(basename)
                        
                        if name_without_ext.startswith(base_filename + "_"):
                            # Extract project name
                            project_name = name_without_ext[len(base_filename)+1:]
                        else:
                            project_name = name_without_ext
                        
                        report_lines.append(f"#### {project_name}")
                        report_lines.append("")
                        report_lines.append(f"![{project_name} Target Summary]({os.path.basename(chart_file)})")
                        report_lines.append("")
                else:
                    # Fallback: just show the first file
                    report_lines.append(f"![Target Summary Line Chart]({os.path.basename(first_file)})")
                    report_lines.append("")
            else:
                report_lines.append("_Graph generation failed or matplotlib not available_")
                report_lines.append("")
        
        # Add Target Pass Count Line Charts (NEW: one line per target showing pass counts only)
        if target_daily_data:
            report_lines.append("### 📊 Target Pass Count Trend Line Charts")
            report_lines.append("")
            
            # Determine the graph file path base
            if output_file:
                report_dir = os.path.dirname(output_file) or "."
                report_basename = os.path.basename(output_file).replace('.md', '')
                target_pass_line_base = f"{report_dir}/target_pass_count_line_chart_{report_basename}"
            else:
                report_date = datetime.now().strftime('%Y%m%d')
                target_pass_line_base = f"target_pass_count_line_chart_{report_date}"
            
            # Generate the charts (one per project)
            first_pass_file = generate_target_pass_count_line_chart(
                target_daily_data,
                start_date,
                end_date,
                save_to_file=f"{target_pass_line_base}.png"
            )
            
            if first_pass_file:
                # Reference all generated images in markdown (one per project)
                pattern = f"{target_pass_line_base}_*.png"
                chart_files = sorted(glob.glob(pattern))
                
                if chart_files:
                    for chart_file in chart_files:
                        # Extract project name from filename
                        basename = os.path.basename(chart_file)
                        base_filename = os.path.basename(target_pass_line_base)
                        
                        # Use splitext for proper extension handling
                        name_without_ext, ext = os.path.splitext(basename)
                        
                        if name_without_ext.startswith(base_filename + "_"):
                            # Extract project name
                            project_name = name_without_ext[len(base_filename)+1:]
                        else:
                            project_name = name_without_ext
                        
                        report_lines.append(f"#### {project_name}")
                        report_lines.append("")
                        report_lines.append(f"![{project_name} Target Pass Count Trends]({os.path.basename(chart_file)})")
                        report_lines.append("")
                else:
                    # Fallback: just show the first file
                    report_lines.append(f"![Target Pass Count Trends]({os.path.basename(first_pass_file)})")
                    report_lines.append("")
            else:
                report_lines.append("_Graph generation failed or matplotlib not available_")
                report_lines.append("")
    
    # Project Failure Trends section removed as per requirements
    # All details are already shown in PNG graphs
    
    # Test-Level Failure Summary Table (if test failures exist)
    if test_analysis:
        report_lines.append("## Test-Level Failure Summary")
        report_lines.append("")
        report_lines.append("Individual test failures consolidated across all targets, sorted by total failure count.")
        report_lines.append("")
        
        # Build a list of all test-target combinations for the table
        # Each entry: (test_name, target_name, failure_count, total_runs, failure_rate, trend data)
        test_target_rows = []
        test_totals = {}  # Track total failures per test for sorting
        
        # Collect all unique run keys (date|run_id) across all tests for column headers
        all_run_keys = set()
        
        for project in test_analysis.values():
            for target_name, tests in project.items():
                for test_name, test_info in tests.items():
                    test_target_rows.append({
                        "test_name": test_name,
                        "target_name": target_name,
                        "failure_count": test_info["failure_count"],
                        "total_runs": test_info["total_runs"],
                        "failure_rate": test_info["failure_rate"],
                        "trend_symbols": test_info.get("trend_symbols", []),
                        "trend_run_keys": test_info.get("trend_run_keys", []),
                        "trend_dates": test_info.get("trend_dates", []),
                        "is_new_failure": test_info.get("is_new_failure", False)
                    })
                    
                    # Accumulate total failures per test
                    if test_name not in test_totals:
                        test_totals[test_name] = 0
                    test_totals[test_name] += test_info["failure_count"]
                    
                    # Collect all unique run keys (date|run_id combinations)
                    all_run_keys.update(test_info.get("trend_run_keys", []))
        
        if test_target_rows:
            # Sort rows: first by total failures per test (desc), then by test name, then by target name
            test_target_rows.sort(key=lambda x: (-test_totals[x["test_name"]], x["test_name"], x["target_name"]))
            
            # Sort run keys by date (latest to oldest)
            # Run keys are in format "YYYY-MM-DD|run_id"
            sorted_run_keys = sorted(list(all_run_keys), reverse=True)
            
            # Build table header with individual run columns
            header_parts = ["Test Name", "Total Failures", "Target", "Failure Count", "Failure Rate", "New"]
            # Add run columns with format: MM-DD - Run #run_id
            for run_key in sorted_run_keys:
                date_part, run_id = run_key.split('|')
                # Format as "MM-DD - Run #run_id"
                header_parts.append(f"{date_part[5:]} - Run #{run_id}")
            
            # Generate markdown table header
            report_lines.append("| " + " | ".join(header_parts) + " |")
            report_lines.append("|" + "|".join(["---"] * len(header_parts)) + "|")
            
            prev_test_name = None
            for row in test_target_rows:
                # Show test name and total only on first row for each test
                if row['test_name'] != prev_test_name:
                    # Format test name with line breaks on delimiters (. and :)
                    test_name_formatted = row['test_name'].replace('.', '<br>').replace(' : ', '<br>')
                    test_name_display = test_name_formatted
                    total_failures_display = str(test_totals[row['test_name']])
                    prev_test_name = row['test_name']
                else:
                    test_name_display = ""
                    total_failures_display = ""
                
                # Build run_key-to-symbol mapping for this test
                run_key_symbol_map = {}
                for run_key, symbol in zip(row['trend_run_keys'], row['trend_symbols']):
                    run_key_symbol_map[run_key] = symbol
                
                # Build row data
                row_data = [
                    test_name_display,
                    total_failures_display,
                    row['target_name'],
                    f"{row['failure_count']}/{row['total_runs']}",
                    f"{row['failure_rate']:.0f}%",
                    "🆕" if row['is_new_failure'] else ""
                ]
                
                # Add symbols for each run column
                for run_key in sorted_run_keys:
                    row_data.append(run_key_symbol_map.get(run_key, ""))
                
                report_lines.append("| " + " | ".join(row_data) + " |")
            
            report_lines.append("")
    else:
        report_lines.append("## Test-Level Failure Summary")
        report_lines.append("")
        report_lines.append("✅ No test-level failures detected in the analyzed period.")
        report_lines.append("")
    

    
    report = "\n".join(report_lines)
    
    if output_file:
        with open(output_file, "w") as f:
            f.write(report)
        print(f"\nReport written to: {output_file}")
    
    return report


def main():
    parser = argparse.ArgumentParser(
        description="Analyze L3 Workflow failures with test-level details for the last N days"
    )
    parser.add_argument(
        "--token",
        default=os.environ.get("GITHUB_TOKEN"),
        help="GitHub API token (default: $GITHUB_TOKEN)"
    )
    parser.add_argument(
        "--owner",
        default="synamedia-evo-sw",
        help="Repository owner (default: synamedia-evo-sw)"
    )
    parser.add_argument(
        "--repo",
        default="evo_middleware",
        help="Repository name (default: evo_middleware)"
    )
    parser.add_argument(
        "--workflow",
        default="agent_release_tag_report.yml,L3_DailyRun.yml",
        help="Workflow file name(s), comma-separated (default: agent_release_tag_report.yml,L3_DailyRun.yml - searches both new and legacy workflows)"
    )
    parser.add_argument(
        "--days",
        type=int,
        default=10,
        help="Number of days to analyze (default: 10 - for meaningful test failure trends)"
    )
    parser.add_argument(
        "--branch",
        default=None,
        help="Branch to filter workflow runs (optional, default: all branches)"
    )
    parser.add_argument(
        "--output",
        default=None,
        help="Output file path for the report (default: print to stdout)"
    )
    
    args = parser.parse_args()
    
    if not args.token:
        print("Error: GitHub token is required. Set GITHUB_TOKEN environment variable or use --token")
        sys.exit(1)
    
    try:
        branch_info = f" on branch '{args.branch}'" if args.branch else ""
        print(f"Fetching L3 workflow runs for the last {args.days} days{branch_info}...")
        runs, start_date, end_date = get_workflow_runs(args.owner, args.repo, args.workflow, args.token, args.days, args.branch)
        
        if not runs:
            print("No workflow runs found in the specified time period.")
            # Create a minimal report even when no runs are found
            no_runs_report = (
                f"# L3 Workflow Failure Analysis Report\n\n"
                f"**Analysis Period:** {start_date} to {end_date}\n"
                f"**Branch:** {args.branch or 'all branches'}\n\n"
                f"## Summary\n\n"
                f"No workflow runs found in the specified time period.\n"
            )
            if args.output:
                with open(args.output, "w") as f:
                    f.write(no_runs_report)
                print(f"\nReport written to: {args.output}")
            else:
                print("\n" + no_runs_report)
            print("\n✅ Analysis complete!")
            sys.exit(0)
        
        print(f"Found {len(runs)} workflow runs in period {start_date} to {end_date}")
        
        analysis = analyze_failures(runs, args.owner, args.repo, args.token, start_date, end_date)
        
        report = generate_report(analysis, args.output)
        
        if not args.output:
            print("\n" + report)
        
        print("\n✅ Analysis complete!")
        
    except requests.exceptions.RequestException as e:
        print(f"Error: Failed to fetch data from GitHub API: {e}")
        sys.exit(1)
    except Exception as e:
        print(f"Error: {e}")
        import traceback
        traceback.print_exc()
        sys.exit(1)


if __name__ == "__main__":
    main()
