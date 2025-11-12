#!/usr/bin/env python3
"""
Analyze L3 Workflow Failures

This script analyzes the L3_DailyRun workflow runs for the last 6 days (latest + 5 previous days)
and generates a failure report grouped by:
1. Project (Tataplay, Bein)
2. Failure type (Intermittent vs Continuous)

Usage:
    python analyze_l3_workflow_failures.py [--token GITHUB_TOKEN] [--days DAYS]
"""

import argparse
import os
import sys
from collections import defaultdict
from datetime import datetime, timedelta
from typing import Dict, List
from datetime import timezone

import requests


def get_workflow_runs(owner: str, repo: str, workflow_id: str, token: str, days: int = 6) -> List[Dict]:
    """
    Fetch L3_DailyRun workflow runs for the specified number of days.
    
    Args:
        owner: Repository owner
        repo: Repository name
        workflow_id: Workflow ID or filename
        token: GitHub API token
        days: Number of days to look back (default: 6 - latest + 5 previous days)
    
    Returns:
        List of workflow run dictionaries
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
    
    # Filter to only completed runs and limit to requested days
    filtered_runs = [
        run for run in all_runs
        if run["status"] == "completed" and 
           datetime.fromisoformat(run["created_at"].replace("Z", "+00:00")) >= start_date.replace(tzinfo=timezone.utc)
    ]
    
    # Sort by created_at descending and limit to days
    filtered_runs.sort(key=lambda x: x["created_at"], reverse=True)
    return filtered_runs[:days] if len(filtered_runs) > days else filtered_runs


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


def extract_project_from_job_name(job_name: str) -> str:
    """
    Extract project name from job name.
    
    Args:
        job_name: Job name from workflow
    
    Returns:
        Project name (Tataplay, Bein, or Unknown)
    """
    job_name_lower = job_name.lower()
    
    if "tataplay" in job_name_lower or "tata" in job_name_lower:
        return "Tataplay"
    elif "bein" in job_name_lower:
        return "Bein"
    else:
        return "Unknown"


def analyze_failures(runs: List[Dict], owner: str, repo: str, token: str) -> Dict:
    """
    Analyze failures across workflow runs.
    
    Args:
        runs: List of workflow runs
        owner: Repository owner
        repo: Repository name
        token: GitHub API token
    
    Returns:
        Dictionary containing failure analysis
    """
    # Track failures per job across runs
    job_failures = defaultdict(list)  # job_name -> [(run_id, run_date, conclusion)]
    
    print(f"\nAnalyzing {len(runs)} workflow runs...")
    
    for run in runs:
        run_id = run["id"]
        run_date = run["created_at"][:10]  # Extract date
        
        print(f"  Processing run {run_id} from {run_date}...")
        
        jobs = get_workflow_jobs(owner, repo, run_id, token)
        
        for job in jobs:
            # Skip the summary job
            if "summary" in job["name"].lower():
                continue
            
            job_name = job["name"]
            conclusion = job["conclusion"]
            
            # Record all runs (success and failure) for this job
            job_failures[job_name].append({
                "run_id": run_id,
                "run_date": run_date,
                "conclusion": conclusion,
                "status": "Failed" if conclusion in ["failure", "cancelled", "timed_out"] else "Passed"
            })
    
    # Classify failures
    continuous_failures = defaultdict(list)  # project -> [(job_name, details)]
    intermittent_failures = defaultdict(list)  # project -> [(job_name, details)]
    
    total_runs = len(runs)
    
    for job_name, run_history in job_failures.items():
        project = extract_project_from_job_name(job_name)
        
        # Count failures
        failure_count = sum(1 for r in run_history if r["status"] == "Failed")
        
        if failure_count == 0:
            continue  # No failures for this job
        
        # Calculate failure rate
        failure_rate = (failure_count / len(run_history)) * 100 if run_history else 0
        
        failure_info = {
            "job_name": job_name,
            "failure_count": failure_count,
            "total_runs": len(run_history),
            "failure_rate": failure_rate,
            "run_history": run_history
        }
        
        # Classify as continuous or intermittent
        # Continuous: Failed in 80% or more of the runs
        # Intermittent: Failed in less than 80% of the runs
        if failure_rate >= 80:
            continuous_failures[project].append(failure_info)
        else:
            intermittent_failures[project].append(failure_info)
    
    return {
        "total_runs": total_runs,
        "continuous_failures": dict(continuous_failures),
        "intermittent_failures": dict(intermittent_failures),
        "runs": runs
    }


def generate_report(analysis: Dict, output_file: str = None) -> str:
    """
    Generate a markdown report from the analysis.
    
    Args:
        analysis: Analysis dictionary
        output_file: Optional file path to write the report
    
    Returns:
        Markdown report string
    """
    report_lines = []
    
    report_lines.append("# L3 Workflow Failure Analysis Report")
    report_lines.append("")
    report_lines.append(f"**Analysis Period:** {analysis['runs'][-1]['created_at'][:10]} to {analysis['runs'][0]['created_at'][:10]}")
    report_lines.append(f"**Total Workflow Runs Analyzed:** {analysis['total_runs']}")
    report_lines.append("")
    
    # Summary section
    total_continuous = sum(len(jobs) for jobs in analysis["continuous_failures"].values())
    total_intermittent = sum(len(jobs) for jobs in analysis["intermittent_failures"].values())
    
    report_lines.append("## Summary")
    report_lines.append("")
    report_lines.append(f"- **Continuous Failures:** {total_continuous} jobs (failed in ≥80% of runs)")
    report_lines.append(f"- **Intermittent Failures:** {total_intermittent} jobs (failed in <80% of runs)")
    report_lines.append("")
    
    # Process each project
    projects = set(list(analysis["continuous_failures"].keys()) + list(analysis["intermittent_failures"].keys()))
    
    for project in sorted(projects):
        if project == "Unknown":
            continue
        
        report_lines.append(f"## {project} Project")
        report_lines.append("")
        
        # Continuous failures
        continuous = analysis["continuous_failures"].get(project, [])
        if continuous:
            report_lines.append(f"### Continuous Failures ({len(continuous)} jobs)")
            report_lines.append("")
            report_lines.append("These jobs failed consistently across most runs:")
            report_lines.append("")
            report_lines.append("| Job Name | Failure Count | Total Runs | Failure Rate | Recent History |")
            report_lines.append("|----------|---------------|------------|--------------|----------------|")
            
            for failure in sorted(continuous, key=lambda x: x["failure_rate"], reverse=True):
                # Get last 5 runs status
                recent = failure["run_history"][:5]
                history_str = " → ".join([f"{r['status'][0]}" for r in recent])  # F or P
                
                report_lines.append(
                    f"| {failure['job_name']} | {failure['failure_count']} | "
                    f"{failure['total_runs']} | {failure['failure_rate']:.1f}% | {history_str} |"
                )
            
            report_lines.append("")
        else:
            report_lines.append("### Continuous Failures")
            report_lines.append("")
            report_lines.append("✅ No continuous failures detected.")
            report_lines.append("")
        
        # Intermittent failures
        intermittent = analysis["intermittent_failures"].get(project, [])
        if intermittent:
            report_lines.append(f"### Intermittent Failures ({len(intermittent)} jobs)")
            report_lines.append("")
            report_lines.append("These jobs failed occasionally:")
            report_lines.append("")
            report_lines.append("| Job Name | Failure Count | Total Runs | Failure Rate | Recent History |")
            report_lines.append("|----------|---------------|------------|--------------|----------------|")
            
            for failure in sorted(intermittent, key=lambda x: x["failure_rate"], reverse=True):
                # Get last 5 runs status
                recent = failure["run_history"][:5]
                history_str = " → ".join([f"{r['status'][0]}" for r in recent])  # F or P
                
                report_lines.append(
                    f"| {failure['job_name']} | {failure['failure_count']} | "
                    f"{failure['total_runs']} | {failure['failure_rate']:.1f}% | {history_str} |"
                )
            
            report_lines.append("")
        else:
            report_lines.append("### Intermittent Failures")
            report_lines.append("")
            report_lines.append("✅ No intermittent failures detected.")
            report_lines.append("")
    
    # Add legend
    report_lines.append("---")
    report_lines.append("")
    report_lines.append("### Legend")
    report_lines.append("")
    report_lines.append("- **F**: Failed")
    report_lines.append("- **P**: Passed")
    report_lines.append("- **Recent History**: Shows the last 5 runs from most recent to oldest")
    report_lines.append("- **Continuous Failure**: Job failed in ≥80% of runs")
    report_lines.append("- **Intermittent Failure**: Job failed in <80% of runs")
    report_lines.append("")
    
    report = "\n".join(report_lines)
    
    if output_file:
        with open(output_file, "w") as f:
            f.write(report)
        print(f"\nReport written to: {output_file}")
    
    return report


def main():
    parser = argparse.ArgumentParser(
        description="Analyze L3 Workflow failures for the last N days"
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
        runs = get_workflow_runs(args.owner, args.repo, args.workflow, args.token, args.days)
        
        if not runs:
            print("No workflow runs found in the specified time period.")
            sys.exit(0)
        
        print(f"Found {len(runs)} workflow runs")
        
        analysis = analyze_failures(runs, args.owner, args.repo, args.token)
        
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
