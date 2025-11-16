#!/usr/bin/env python3
"""
Analyze L3 Workflow Failures with Test-Level Details

This script analyzes the L3_DailyRun workflow runs for the last 6 days (latest + 5 previous days)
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


def get_workflow_runs(owner: str, repo: str, workflow_id: str, token: str, days: int = 6) -> Tuple[List[Dict], str, str]:
    """
    Fetch L3_DailyRun workflow runs for the specified number of days.
    
    Args:
        owner: Repository owner
        repo: Repository name
        workflow_id: Workflow ID or filename
        token: GitHub API token
        days: Number of days to look back (default: 6 - latest + 5 previous days)
    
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
    
    for row in csv_data:
        target_name = row.get('Target Name', '')
        if not target_name:
            continue
        
        # Extract failure details
        # Note: 'Build failed' and 'Cancelled' are excluded as they represent
        # infrastructure/workflow failures rather than test failures
        failure_details = row.get('Failure Details', '')
        if failure_details and failure_details not in ['-', 'N/A', 'nan', 'Build failed', 'Cancelled']:
            # Parse semicolon-separated test failures
            failed_tests = [f.strip() for f in failure_details.split(';') if f.strip()]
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
                    csv_data = parse_csv_from_artifact(artifact_content, '_summary.csv')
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
            
            # Get test info for this job if available
            test_info = test_data_by_target.get(job_name, {})
            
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
                
                # Mark as continuous only if we have enough data and failure rate is high
                if job_runs >= min_runs_for_classification:
                    is_continuous = test_failure_rate >= 80
                else:
                    # Insufficient data - mark as intermittent with a flag
                    is_continuous = False
                
                test_analysis[project][target_name][test_name] = {
                    "failure_count": failure_count,
                    "total_runs": job_runs,
                    "failure_rate": test_failure_rate,
                    "is_continuous": is_continuous,
                    "insufficient_data": job_runs < min_runs_for_classification,
                    "failures": failures
                }
    
    # Print analysis summary
    print(f"\n{'='*60}")
    print(f"Analysis Summary:")
    print(f"{'='*60}")
    total_jobs_analyzed = sum(len(jobs) for targets in job_analysis.values() for jobs in targets.values())
    print(f"Total unique jobs tracked: {len(job_failures)}")
    print(f"Jobs with failures: {total_jobs_analyzed}")
    
    projects_analyzed = list(job_analysis.keys())
    print(f"Projects with failures: {', '.join(projects_analyzed) if projects_analyzed else 'None'}")
    
    for project in projects_analyzed:
        project_jobs = sum(len(jobs) for jobs in job_analysis[project].values())
        print(f"  - {project}: {project_jobs} jobs with failures")
    print(f"{'='*60}\n")
    
    return {
        "total_runs": total_runs,
        "start_date": start_date,
        "end_date": end_date,
        "job_analysis": dict(job_analysis),
        "test_analysis": dict(test_analysis),
        "runs": runs
    }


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
    
    # Executive Summary
    job_analysis = analysis["job_analysis"]
    test_analysis = analysis["test_analysis"]
    
    total_jobs_with_failures = sum(
        sum(len(jobs) for jobs in targets.values())
        for targets in job_analysis.values()
    )
    total_continuous_jobs = sum(
        sum(1 for job in jobs if job["is_continuous"])
        for targets in job_analysis.values()
        for jobs in targets.values()
    )
    total_intermittent_jobs = total_jobs_with_failures - total_continuous_jobs
    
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
    
    report_lines.append("## 📊 Executive Summary")
    report_lines.append("")
    report_lines.append("### Job-Level Failures")
    report_lines.append("")
    report_lines.append(f"- **Total Jobs with Failures:** {total_jobs_with_failures}")
    report_lines.append(f"- **Continuous Job Failures:** {total_continuous_jobs} (failed in ≥80% of runs)")
    report_lines.append(f"- **Intermittent Job Failures:** {total_intermittent_jobs} (failed in <80% of runs)")
    report_lines.append("")
    report_lines.append("### Test-Level Failures")
    report_lines.append("")
    report_lines.append(f"- **Total Tests with Failures:** {total_tests_with_failures}")
    report_lines.append(f"- **Continuous Test Failures:** {total_continuous_tests} (failed in ≥80% of runs)")
    report_lines.append(f"- **Intermittent Test Failures:** {total_intermittent_tests} (failed in <80% of runs)")
    report_lines.append("")
    
    # Consolidated Executive Summary Table
    report_lines.append("### Consolidated Project & Target Summary")
    report_lines.append("")
    report_lines.append("| Project | Target Type | Target Name | Failure Count | Total Runs | Failure Rate | Failure Type | Recent History | Status |")
    report_lines.append("|---------|-------------|-------------|---------------|------------|--------------|--------------|----------------|--------|")
    
    # Calculate consolidated statistics per project and target type
    # List each individual target/job
    consolidated_data = []
    for project in job_analysis.keys():
        for target_type in job_analysis[project].keys():
            jobs = job_analysis[project][target_type]
            
            # Add each job/target individually
            for job in jobs:
                # Get recent history for this specific job
                if job.get("run_history"):
                    recent = job["run_history"][:5]
                    history_str = " → ".join([f"{r['status'][0]}" for r in recent])
                else:
                    history_str = "-"
                
                status_icon = "❌" if job["failure_count"] > 0 else "✅"
                
                consolidated_data.append({
                    "project": project,
                    "target_type": target_type,
                    "target_name": job["job_name"],
                    "failure_count": job["failure_count"],
                    "total_runs": job["total_runs"],
                    "failure_rate": job["failure_rate"],
                    "failure_type": job.get("failure_type", "Unknown"),
                    "recent_history": history_str,
                    "is_continuous": job["is_continuous"],
                    "status_icon": status_icon
                })
    
    # Sort: Known projects alphabetically, then by target type, then by failure rate (highest first), Unknown last
    consolidated_data.sort(key=lambda x: (
        x["project"] == "Unknown",  # Unknown projects last
        x["project"],
        x["target_type"],
        -x["failure_rate"]  # Higher failure rate first
    ))
    
    for data in consolidated_data:
        report_lines.append(
            f"| {data['project']} | {data['target_type']} | {data['target_name']} | "
            f"{data['failure_count']} | {data['total_runs']} | {data['failure_rate']:.1f}% | "
            f"{data['failure_type']} | {data['recent_history']} | {data['status_icon']} |"
        )
    
    report_lines.append("")
    
    # Project-wise summary table (keep for backward compatibility)
    report_lines.append("### Project-wise Failure Summary")
    report_lines.append("")
    report_lines.append("| Project | Jobs with Failures | Status |")
    report_lines.append("|---------|-------------------|--------|")
    
    # Calculate per-project job counts
    project_failure_counts = {}
    for project in job_analysis.keys():
        count = sum(len(jobs) for jobs in job_analysis[project].values())
        project_failure_counts[project] = count
    
    # Sort projects with Unknown at the end
    sorted_projects = sorted([p for p in project_failure_counts.keys() if p != "Unknown"])
    if "Unknown" in project_failure_counts:
        sorted_projects.append("Unknown")
    
    for project in sorted_projects:
        count = project_failure_counts[project]
        # Use ❌ for failures, ✅ for success (0 failures)
        status_icon = "❌" if count > 0 else "✅"
        report_lines.append(f"| {project} | {count} | {status_icon} |")
    
    report_lines.append("")
    report_lines.append("---")
    report_lines.append("")
    
    # Process each project
    # Sort projects with "Unknown" at the end
    all_projects = sorted(set(job_analysis.keys()) | set(test_analysis.keys()))
    projects = [p for p in all_projects if p != "Unknown"]
    if "Unknown" in all_projects:
        projects.append("Unknown")
    
    for project in projects:
        if project == "Unknown":
            report_lines.append(f"## {project} / Unclassified Jobs")
            report_lines.append("")
            report_lines.append("*Note: These jobs could not be automatically classified into a project category.*")
            report_lines.append("")
        else:
            report_lines.append(f"## {project} Project")
            report_lines.append("")
        
        # Get job and test data for this project
        project_jobs = job_analysis.get(project, {})
        project_tests = test_analysis.get(project, {})
        
        # Summary by target type
        target_types = sorted(set(project_jobs.keys()))
        
        if target_types:
            report_lines.append("### Summary by Target Type")
            report_lines.append("")
            report_lines.append("| Target Type | Total Targets | Continuous Failures | Intermittent Failures |")
            report_lines.append("|-------------|---------------|---------------------|----------------------|")
            
            for target_type in target_types:
                jobs = project_jobs[target_type]
                continuous = sum(1 for j in jobs if j["is_continuous"])
                intermittent = len(jobs) - continuous
                report_lines.append(
                    f"| {target_type} | {len(jobs)} | {continuous} | {intermittent} |"
                )
            
            report_lines.append("")
        
        # Detailed failures by target type
        for target_type in target_types:
            jobs = project_jobs[target_type]
            
            # Separate continuous and intermittent
            continuous_jobs = [j for j in jobs if j["is_continuous"]]
            intermittent_jobs = [j for j in jobs if not j["is_continuous"]]
            
            report_lines.append(f"### {target_type} Targets")
            report_lines.append("")
            
            # Continuous job failures
            if continuous_jobs:
                report_lines.append(f"#### Continuous Job Failures ({len(continuous_jobs)} targets)")
                report_lines.append("")
                report_lines.append("| Target Name | Failure Count | Total Runs | Failure Rate | Failure Type | Recent History |")
                report_lines.append("|-------------|---------------|------------|--------------|--------------|----------------|")
                
                for job in sorted(continuous_jobs, key=lambda x: x["failure_rate"], reverse=True):
                    recent = job["run_history"][:5]
                    history_str = " → ".join([f"{r['status'][0]}" for r in recent])
                    
                    report_lines.append(
                        f"| {job['job_name']} | {job['failure_count']} | "
                        f"{job['total_runs']} | {job['failure_rate']:.1f}% | {job.get('failure_type', 'Unknown')} | {history_str} |"
                    )
                
                report_lines.append("")
                
                # Show test-level details for continuous job failures
                for job in continuous_jobs:
                    job_name = job["job_name"]
                    if job_name in project_tests:
                        tests = project_tests[job_name]
                        
                        continuous_tests = {name: info for name, info in tests.items() if info["is_continuous"]}
                        intermittent_tests = {name: info for name, info in tests.items() if not info["is_continuous"]}
                        
                        if continuous_tests or intermittent_tests:
                            report_lines.append(f"**Test Failures for {job_name}:**")
                            report_lines.append("")
                            
                            if continuous_tests:
                                report_lines.append(f"*Continuous Test Failures ({len(continuous_tests)}):*")
                                for test_name, info in sorted(continuous_tests.items(), key=lambda x: x[1]["failure_rate"], reverse=True):
                                    report_lines.append(
                                        f"- `{test_name}` - Failed {info['failure_count']}/{info['total_runs']} runs ({info['failure_rate']:.1f}%)"
                                    )
                                report_lines.append("")
                            
                            if intermittent_tests:
                                report_lines.append(f"*Intermittent Test Failures ({len(intermittent_tests)}):*")
                                for test_name, info in sorted(intermittent_tests.items(), key=lambda x: x[1]["failure_rate"], reverse=True):
                                    report_lines.append(
                                        f"- `{test_name}` - Failed {info['failure_count']}/{info['total_runs']} runs ({info['failure_rate']:.1f}%)"
                                    )
                                report_lines.append("")
            else:
                report_lines.append("#### Continuous Job Failures")
                report_lines.append("")
                report_lines.append("✅ No continuous job failures detected.")
                report_lines.append("")
            
            # Intermittent job failures
            if intermittent_jobs:
                report_lines.append(f"#### Intermittent Job Failures ({len(intermittent_jobs)} targets)")
                report_lines.append("")
                report_lines.append("| Target Name | Failure Count | Total Runs | Failure Rate | Failure Type | Recent History |")
                report_lines.append("|-------------|---------------|------------|--------------|--------------|----------------|")
                
                for job in sorted(intermittent_jobs, key=lambda x: x["failure_rate"], reverse=True):
                    recent = job["run_history"][:5]
                    history_str = " → ".join([f"{r['status'][0]}" for r in recent])
                    
                    report_lines.append(
                        f"| {job['job_name']} | {job['failure_count']} | "
                        f"{job['total_runs']} | {job['failure_rate']:.1f}% | {job.get('failure_type', 'Unknown')} | {history_str} |"
                    )
                
                report_lines.append("")
                
                # Show test-level details for intermittent job failures
                for job in intermittent_jobs:
                    job_name = job["job_name"]
                    if job_name in project_tests:
                        tests = project_tests[job_name]
                        
                        if tests:
                            report_lines.append(f"**Test Failures for {job_name}:**")
                            report_lines.append("")
                            
                            for test_name, info in sorted(tests.items(), key=lambda x: x[1]["failure_rate"], reverse=True):
                                status = "Continuous" if info["is_continuous"] else "Intermittent"
                                insufficient_note = " (insufficient data)" if info.get("insufficient_data", False) else ""
                                report_lines.append(
                                    f"- `{test_name}` ({status}{insufficient_note}) - Failed {info['failure_count']}/{info['total_runs']} runs ({info['failure_rate']:.1f}%)"
                                )
                            report_lines.append("")
            else:
                report_lines.append("#### Intermittent Job Failures")
                report_lines.append("")
                report_lines.append("✅ No intermittent job failures detected.")
                report_lines.append("")
            
            report_lines.append("---")
            report_lines.append("")
    
    # Add legend
    report_lines.append("## Legend")
    report_lines.append("")
    report_lines.append("### Consolidated Project & Target Summary Table")
    report_lines.append("")
    report_lines.append("The consolidated summary table lists all targets with failures, grouped by project and target type:")
    report_lines.append("- **Project**: Project name (Tataplay, Bein, Beinc, Airtel, etc.)")
    report_lines.append("- **Target Type**: Hardware (HW) or Virtual STB (vSTB)")
    report_lines.append("- **Target Name**: Specific target/job name (e.g., Tataplay_HW_Target1, Bein_vSTB_leo)")
    report_lines.append("- **Failure Count**: Number of times this target failed")
    report_lines.append("- **Total Runs**: Total number of runs for this target")
    report_lines.append("- **Failure Rate**: Percentage of runs that failed")
    report_lines.append("- **Failure Type**: Build (compilation failed) or Tests (test execution failed)")
    report_lines.append("- **Recent History**: Last 5 runs for this target from most recent to oldest (F=Failed, P=Passed)")
    report_lines.append("- **Status**: ✅ (no failures) or ❌ (has failures)")
    report_lines.append("")
    report_lines.append("### Other Symbols")
    report_lines.append("")
    report_lines.append("- **F**: Failed")
    report_lines.append("- **P**: Passed")
    report_lines.append("- **Recent History**: Shows the last 5 runs from most recent to oldest")
    report_lines.append("- **Continuous Failure**: Failed in ≥80% of runs (job or test level)")
    report_lines.append("- **Intermittent Failure**: Failed in <80% of runs (job or test level)")
    report_lines.append("- **(insufficient data)**: Test has fewer than 3 runs - classification may not be reliable")
    report_lines.append("")
    report_lines.append("### Failure Type Column")
    report_lines.append("")
    report_lines.append("The **Failure Type** column indicates what caused the job to fail:")
    report_lines.append("- **Build**: Build/compilation failure (no tests were run)")
    report_lines.append("- **Tests**: Test execution failures (build succeeded, tests failed)")
    report_lines.append("- **Job**: Job-level failure (infrastructure, timeout, or unknown)")
    report_lines.append("- **Unknown**: Failure type could not be determined")
    report_lines.append("")
    report_lines.append("### Notes on Test-Level Failure Rates")
    report_lines.append("")
    report_lines.append("Test-level failure rates are estimates based on job run counts. The actual rate may differ if:")
    report_lines.append("- The test was recently added or removed")
    report_lines.append("- The test was skipped in some runs")
    report_lines.append("- Different test suites ran in different jobs")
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
        default=6,
        help="Number of days to analyze (default: 6 - latest + 5 previous)"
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
