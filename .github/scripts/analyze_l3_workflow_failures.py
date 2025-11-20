#!/usr/bin/env python3
"""
Analyze L3 Workflow Failures with Test-Level Details

This script analyzes the L3_DailyRun workflow runs for a configurable time period (minimum 5 days)
and generates a failure report grouped by:
1. Project (Tataplay, Bein, Beinc, Airtel)
2. Target Type (HW, vSTB)
3. Individual test failures (Intermittent vs Continuous)

Features:
- Job-level failure tracking
- Test-level failure analysis from artifacts
- Executive summary with statistics
- Project vs Target structured report
- Intermittent vs Continuous failure classification

Usage:
    python analyze_l3_workflow_failures.py [--token GITHUB_TOKEN] [--days DAYS]
    
    DAYS should be at least 5 for meaningful trend analysis (default: 10)
"""

import argparse
import csv
import io
import os
import sys
import zipfile
from collections import defaultdict
from datetime import datetime, timedelta
from typing import Dict, List, Optional, Tuple
from datetime import timezone

import requests


# Configuration: Target names that are classified as vSTB
# Update this list when new vSTB targets are added to the test infrastructure
VSTB_TARGET_NAMES = ["zap", "pvr", "leo", "nova", "phoenix", "panna", "jupiter", "jade"]


def get_workflow_runs(owner: str, repo: str, workflow_id: str, token: str, days: int = 10) -> Tuple[List[Dict], str, str]:
    """
    Fetch L3_DailyRun workflow runs for the specified number of days.
    
    Args:
        owner: Repository owner
        repo: Repository name
        workflow_id: Workflow ID or filename
        token: GitHub API token
        days: Number of days to look back (default: 10 - minimum 5 recommended for trend analysis)
    
    Returns:
        Tuple of (workflow runs list, start_date string, end_date string)
    """
    headers = {
        "Authorization": f"Bearer {token}",
        "Accept": "application/vnd.github+json",
        "X-GitHub-Api-Version": "2022-11-28"
    }
    
    # Calculate date range
    end_date = datetime.now()
    start_date = end_date - timedelta(days=days)
    
    url = f"https://api.github.com/repos/{owner}/{repo}/actions/workflows/{workflow_id}/runs"
    params = {
        "per_page": 100,
        "created": f">={start_date.isoformat()}"
    }
    
    all_runs = []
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
    
    # Filter to only completed runs within the date range
    filtered_runs = [
        run for run in all_runs
        if run["status"] == "completed" and 
           datetime.fromisoformat(run["created_at"].replace("Z", "+00:00")) >= start_date.replace(tzinfo=timezone.utc)
    ]
    
    # Sort by created_at descending (most recent first)
    filtered_runs.sort(key=lambda x: x["created_at"], reverse=True)
    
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
        
        # Debug: Print failure details for targets with failures
        failed_count = int(row.get('Failed', '0') or '0')
        if failed_count > 0:
            print(f"  Debug: Target '{target_name}' has {failed_count} failures, Failure Details: '{failure_details}'", file=sys.stderr)
        
        if failure_details and failure_details not in ['-', 'N/A', 'nan', 'Build failed', 'Cancelled', '']:
            # Parse semicolon-separated test failures
            failed_tests = [f.strip() for f in failure_details.split(';') if f.strip()]
            if failed_tests:
                print(f"  Debug: Parsed {len(failed_tests)} failed tests from '{target_name}': {failed_tests[:3]}...", file=sys.stderr)
        else:
            failed_tests = []
        
        test_info[target_name] = {
            'project': row.get('Project', ''),
            'target_type': row.get('Target Type', ''),
            'total': int(row.get('Total', '0') or '0'),
            'passed': int(row.get('Passed', '0') or '0'),
            'failed': int(row.get('Failed', '0') or '0'),
            'failed_tests': failed_tests,
            'build_status': row.get('Build', '-')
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
    # Track failures per job across runs
    job_failures = defaultdict(list)  # job_name -> [(run_id, run_date, conclusion, test_info)]
    
    # Track test-level failures
    test_failures = defaultdict(lambda: defaultdict(list))  # project -> target -> [(test_name, run_id, run_date)]
    
    # Track daily failures by project for graphing
    project_daily_failures = defaultdict(lambda: defaultdict(int))  # project -> date -> failure_count
    
    print(f"\nAnalyzing {len(runs)} workflow runs...")
    
    for run in runs:
        run_id = run["id"]
        run_date = run["created_at"][:10]  # Extract date
        
        print(f"  Processing run {run_id} from {run_date}...")
        
        # Get jobs for this run
        jobs = get_workflow_jobs(owner, repo, run_id, token)
        
        # Get artifacts for test-level data
        artifacts = get_workflow_artifacts(owner, repo, run_id, token)
        test_data_by_target = {}
        
        # Try to find and parse CSV summary artifacts
        # Look for artifacts that contain both 'summary' AND 'csv', or artifacts ending with '-reports' (e.g., l3-daily-run-reports)
        for artifact in artifacts:
            artifact_name_lower = artifact['name'].lower()
            if ('summary' in artifact_name_lower and 'csv' in artifact_name_lower) or artifact_name_lower.endswith('-reports'):
                print(f"    Found artifact: {artifact['name']}")
                artifact_content = download_artifact(artifact['archive_download_url'], token)
                if artifact_content:
                    # Parse ALL CSV files from the artifact, not just one
                    csv_data = parse_all_csvs_from_artifact(artifact_content)
                    if csv_data:
                        parsed_test_data = parse_test_failures_from_csv(csv_data)
                        test_data_by_target.update(parsed_test_data)
                        print(f"      Parsed {len(parsed_test_data)} target test results")
        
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
            
            # Track individual test failures
            if test_info and test_info.get('failed_tests'):
                for test_name in test_info['failed_tests']:
                    test_failures[project][job_name].append({
                        "test_name": test_name,
                        "run_id": run_id,
                        "run_date": run_date
                    })
                    # Track daily failures by project
                    project_daily_failures[project][run_date] += 1
        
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
        
        # Determine failure type: Build vs Test
        # Check the most recent failed run to see if it's a build failure or test failure
        failure_type = "Unknown"
        for r in run_history:
            if r["status"] == "Failed":
                test_info = r.get("test_info", {})
                build_status = test_info.get("build_status", "-")
                failed_tests = test_info.get("failed_tests", [])
                
                # Prioritize: Build failure takes precedence
                if build_status in ["Build failed", "❌", "✗"]:
                    failure_type = "Build"
                    break
                elif failed_tests:
                    failure_type = "Tests"
                    break
                elif r["conclusion"] in ["failure", "timed_out"]:
                    # Job failed but no specific info - check if we have test data
                    if test_info.get("total", 0) > 0:
                        failure_type = "Tests"
                    else:
                        failure_type = "Job"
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
                
                trend_symbols = []
                for run in all_runs:
                    if run["run_id"] in failure_run_ids:
                        trend_symbols.append("🔴")
                    else:
                        trend_symbols.append("🟢")
                
                failure_trend = " ".join(trend_symbols)
                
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
                
                test_analysis[project][target_name][test_name] = {
                    "failure_count": failure_count,
                    "total_runs": job_runs,
                    "failure_rate": test_failure_rate,
                    "is_continuous": is_continuous,
                    "insufficient_data": job_runs < min_runs_for_classification,
                    "failures": failures,
                    "failure_trend": failure_trend
                }
    
    # Print analysis summary - Test-Level Only
    print(f"\n{'='*60}")
    print(f"Analysis Summary:")
    print(f"{'='*60}")
    
    # Test-level failure summary
    total_tests_tracked = sum(
        sum(len(tests) for tests in targets.values())
        for targets in test_analysis.values()
    )
    total_continuous_tests = sum(
        sum(1 for test_info in tests.values() if test_info["is_continuous"])
        for targets in test_analysis.values()
        for tests in targets.values()
    )
    total_intermittent_tests = total_tests_tracked - total_continuous_tests
    
    print(f"Test-level failures tracked: {total_tests_tracked} unique test failures across all targets")
    print(f"  - Continuous test failures: {total_continuous_tests} (≥80% failure rate)")
    print(f"  - Intermittent test failures: {total_intermittent_tests} (<80% failure rate)")
    
    if total_tests_tracked > 0:
        print(f"\nBreakdown by project:")
        for project in sorted(test_analysis.keys()):
            project_test_count = sum(len(tests) for tests in test_analysis[project].values())
            if project_test_count > 0:
                project_continuous = sum(
                    1 for tests in test_analysis[project].values()
                    for test_info in tests.values() if test_info["is_continuous"]
                )
                project_intermittent = project_test_count - project_continuous
                print(f"  - {project}: {project_test_count} test failures "
                      f"(Continuous: {project_continuous}, Intermittent: {project_intermittent})")
        
        # Add summary table
        print(f"\n{'='*80}")
        print("PROJECT SUMMARY TABLE")
        print(f"{'='*80}")
        print(f"{'Project':<20} {'Total Failures':<20} {'Continuous':<20} {'Intermittent':<20}")
        print(f"{'-'*80}")
        for project in sorted(test_analysis.keys()):
            project_test_count = sum(len(tests) for tests in test_analysis[project].values())
            if project_test_count > 0:
                project_continuous = sum(
                    1 for tests in test_analysis[project].values()
                    for test_info in tests.values() if test_info["is_continuous"]
                )
                project_intermittent = project_test_count - project_continuous
                print(f"{project:<20} {project_test_count:<20} {project_continuous:<20} {project_intermittent:<20}")
        print(f"{'-'*80}")
        print(f"{'TOTAL':<20} {total_tests_tracked:<20} {total_continuous_tests:<20} {total_intermittent_tests:<20}")
        print(f"{'='*80}")
    print(f"\n")
    
    return {
        "total_runs": total_runs,
        "start_date": start_date,
        "end_date": end_date,
        "job_analysis": dict(job_analysis),
        "test_analysis": dict(test_analysis),
        "runs": runs,
        "project_daily_failures": dict(project_daily_failures)
    }


def generate_ascii_bar_chart(data: Dict[str, int], title: str, max_width: int = 50) -> List[str]:
    """
    Generate an ASCII bar chart from data.
    
    Args:
        data: Dictionary mapping labels (dates) to values (failure counts)
        title: Chart title
        max_width: Maximum width of bars in characters
    
    Returns:
        List of strings representing the chart lines
    """
    chart_lines = []
    
    if not data:
        chart_lines.append("No data available")
        return chart_lines
    
    # Sort data by date (keys)
    sorted_items = sorted(data.items())
    
    # Find max value for scaling
    max_value = max(data.values()) if data.values() else 1
    
    # Generate bars
    for date, count in sorted_items:
        # Calculate bar length
        if max_value > 0:
            bar_length = int((count / max_value) * max_width)
        else:
            bar_length = 0
        
        # Create bar
        bar = "█" * bar_length
        
        # Format line: date | bar | count
        chart_lines.append(f"{date} | {bar} {count}")
    
    return chart_lines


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
    
    # Get test analysis data and date range
    test_analysis = analysis["test_analysis"]
    start_date = analysis["start_date"]
    end_date = analysis["end_date"]
    
    # Calculate test-level statistics
    total_tests_with_failures = sum(
        sum(len(tests) for tests in targets.values())
        for targets in test_analysis.values()
    )
    total_continuous_tests = sum(
        sum(1 for test_info in tests.values() if test_info["is_continuous"])
        for targets in test_analysis.values()
        for tests in targets.values()
    )
    total_intermittent_tests = total_tests_with_failures - total_continuous_tests
    
    # Executive Summary - Test-Level Only
    report_lines.append("## 📊 Executive Summary")
    report_lines.append("")
    report_lines.append(f"- **Total Tests with Failures:** {total_tests_with_failures}")
    report_lines.append(f"- **Continuous Test Failures:** {total_continuous_tests} (failed in ≥80% of runs)")
    report_lines.append(f"- **Intermittent Test Failures:** {total_intermittent_tests} (failed in <80% of runs)")
    report_lines.append("")
    
    # Project Failure Trends - Graphs
    project_daily_failures = analysis.get("project_daily_failures", {})
    if project_daily_failures:
        report_lines.append("## 📈 Project Failure Trends")
        report_lines.append("")
        report_lines.append("Daily test failure counts by project over the analysis period.")
        report_lines.append("")
        
        # Generate a graph for each project
        for project in sorted(project_daily_failures.keys()):
            if project and project != "Unknown":
                project_data = project_daily_failures[project]
                report_lines.append(f"### {project}")
                report_lines.append("")
                report_lines.append("```")
                chart = generate_ascii_bar_chart(project_data, f"{project} Failures", max_width=40)
                report_lines.extend(chart)
                report_lines.append("```")
                report_lines.append("")
    
    # Test-Level Failure Summary Table (if test failures exist)
    if test_analysis:
        report_lines.append("## Test-Level Failure Summary")
        report_lines.append("")
        report_lines.append("Individual test failures consolidated across all targets, sorted by total failure count.")
        report_lines.append("")
        
        # Build a list of all test-target combinations for the table
        # Each entry: (test_name, target_name, failure_count, total_runs, failure_rate, failure_trend)
        test_target_rows = []
        test_totals = {}  # Track total failures per test for sorting
        
        for project in test_analysis.values():
            for target_name, tests in project.items():
                for test_name, test_info in tests.items():
                    test_target_rows.append({
                        "test_name": test_name,
                        "target_name": target_name,
                        "failure_count": test_info["failure_count"],
                        "total_runs": test_info["total_runs"],
                        "failure_rate": test_info["failure_rate"],
                        "failure_trend": test_info["failure_trend"]
                    })
                    
                    # Accumulate total failures per test
                    if test_name not in test_totals:
                        test_totals[test_name] = 0
                    test_totals[test_name] += test_info["failure_count"]
        
        if test_target_rows:
            # Sort rows: first by total failures per test (desc), then by test name, then by target name
            test_target_rows.sort(key=lambda x: (-test_totals[x["test_name"]], x["test_name"], x["target_name"]))
            
            # Generate table with grouped test names and date range in header
            # Format: "Failure Trend YYYY-MM-DD to YYYY-MM-DD"
            trend_header = f"Failure Trend {end_date} to {start_date}"
            
            report_lines.append(f"| Test Name | Total Failures | Target | Failure Count | Failure Rate | {trend_header} |")
            report_lines.append("|-----------|----------------|--------|---------------|--------------|---------------|")
            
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
                
                # The symbols are already colored (🔴 for fail, 🟢 for pass)
                colored_trend = row['failure_trend']
                
                report_lines.append(
                    f"| {test_name_display} | {total_failures_display} | {row['target_name']} | "
                    f"{row['failure_count']}/{row['total_runs']} | "
                    f"{row['failure_rate']:.0f}% | "
                    f"{colored_trend} |"
                )
            
            report_lines.append("")
    else:
        report_lines.append("## Test-Level Failure Summary")
        report_lines.append("")
        report_lines.append("✅ No test-level failures detected in the analyzed period.")
        report_lines.append("")
    
    # Add legend
    report_lines.append("## Legend")
    report_lines.append("")
    report_lines.append("### Test-Level Failure Summary")
    report_lines.append("")
    report_lines.append("The test-level summary shows individual test failures with rows grouped by test name:")
    report_lines.append("- **Test Name**: Name of the specific test that failed (shown once per test, formatted with line breaks for readability)")
    report_lines.append("- **Total Failures**: Sum of all failures across all targets for this test")
    report_lines.append("- **Target**: Full target identifier (e.g., L3_Bein / vSTB / vSTB_PVRHD_Leo)")
    report_lines.append("- **Failure Count**: Format `FailureCount/TotalRuns` showing how many times this test failed on this target out of total runs")
    report_lines.append("- **Failure Rate**: Percentage of runs where this test failed on this target")
    report_lines.append(f"- **Failure Trend ({end_date} to {start_date})**: Visual trend showing pass (🟢) and fail (🔴) status for each run, ordered from latest to oldest")
    report_lines.append("")
    report_lines.append("**Note:** Tests are sorted by total failure count (highest to lowest). Target rows for each test are grouped together.")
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
        default="L3_DailyRun.yml",
        help="Workflow file name (default: L3_DailyRun.yml)"
    )
    parser.add_argument(
        "--days",
        type=int,
        default=10,
        help="Number of days to analyze (default: 10 - for meaningful test failure trends)"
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
        print(f"Fetching L3 workflow runs for the last {args.days} days...")
        runs, start_date, end_date = get_workflow_runs(args.owner, args.repo, args.workflow, args.token, args.days)
        
        if not runs:
            print("No workflow runs found in the specified time period.")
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
