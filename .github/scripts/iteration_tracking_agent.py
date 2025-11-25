#!/usr/bin/env python3
"""
Iteration Tracking Agent
Tracks issues from GitHub Projects board throughout an iteration and generates
completion reports with graphs showing:
- Completed issues vs spillover
- PRs created per feature
- Issue status distribution over time
"""

import os
import sys
import argparse
import requests
import json
from datetime import datetime, timedelta
import pytz
from typing import List, Dict, Tuple, Optional
from collections import defaultdict


class IterationTrackingAgent:
    """Tracks issues from GitHub Projects board and generates iteration reports"""
    
    def __init__(self, org_name: str, project_number: int, github_token: str):
        self.org_name = org_name
        self.project_number = project_number
        self.github_token = github_token
        self.graphql_url = "https://api.github.com/graphql"
        self.api_base = "https://api.github.com"
        self.headers = {
            "Authorization": f"bearer {github_token}",
            "Content-Type": "application/json"
        }
        self.tracking_data_file = ".github/iteration_tracking/tracking_data.json"
        self.reports_dir = ".github/iteration_tracking"
    
    def ensure_directories(self):
        """Ensure tracking directories exist"""
        os.makedirs(self.reports_dir, exist_ok=True)
    
    def fetch_project_data(self) -> Optional[Dict]:
        """Fetch project data using GraphQL API"""
        query = """
        query($org: String!, $number: Int!) {
          organization(login: $org) {
            projectV2(number: $number) {
              id
              title
              items(first: 100) {
                nodes {
                  id
                  fieldValues(first: 20) {
                    nodes {
                      ... on ProjectV2ItemFieldTextValue {
                        text
                        field {
                          ... on ProjectV2FieldCommon {
                            name
                          }
                        }
                      }
                      ... on ProjectV2ItemFieldSingleSelectValue {
                        name
                        field {
                          ... on ProjectV2FieldCommon {
                            name
                          }
                        }
                      }
                      ... on ProjectV2ItemFieldIterationValue {
                        title
                        startDate
                        duration
                        field {
                          ... on ProjectV2FieldCommon {
                            name
                          }
                        }
                      }
                    }
                  }
                  content {
                    ... on Issue {
                      number
                      title
                      state
                      createdAt
                      closedAt
                      url
                      repository {
                        name
                        owner {
                          login
                        }
                      }
                      labels(first: 10) {
                        nodes {
                          name
                        }
                      }
                    }
                  }
                }
                pageInfo {
                  hasNextPage
                  endCursor
                }
              }
            }
          }
        }
        """
        
        variables = {
            "org": self.org_name,
            "number": self.project_number
        }
        
        try:
            response = requests.post(
                self.graphql_url,
                headers=self.headers,
                json={"query": query, "variables": variables},
                timeout=30
            )
            response.raise_for_status()
            data = response.json()
            
            if "errors" in data:
                print(f"GraphQL errors: {data['errors']}")
                return None
            
            return data.get("data", {}).get("organization", {}).get("projectV2")
        except requests.exceptions.RequestException as e:
            print(f"Error fetching project data: {e}")
            return None
    
    def fetch_issue_prs(self, repo_owner: str, repo_name: str, issue_number: int) -> List[Dict]:
        """Fetch PRs associated with an issue using timeline API"""
        url = f"{self.api_base}/repos/{repo_owner}/{repo_name}/issues/{issue_number}/timeline"
        headers = {
            "Authorization": f"token {self.github_token}",
            "Accept": "application/vnd.github.mockingbird-preview+json"
        }
        
        prs = []
        try:
            response = requests.get(url, headers=headers, timeout=30)
            response.raise_for_status()
            timeline_events = response.json()
            
            for event in timeline_events:
                if event.get("event") == "cross-referenced":
                    source = event.get("source", {})
                    if source.get("type") == "issue" and source.get("issue", {}).get("pull_request"):
                        pr_data = source.get("issue", {})
                        prs.append({
                            "number": pr_data.get("number"),
                            "title": pr_data.get("title"),
                            "state": pr_data.get("state"),
                            "url": pr_data.get("html_url"),
                            "merged": pr_data.get("pull_request", {}).get("merged_at") is not None
                        })
        except requests.exceptions.RequestException as e:
            print(f"Error fetching PRs for issue {issue_number}: {e}")
        
        return prs
    
    def process_project_items(self, project_data: Dict) -> Dict:
        """Process project items and extract relevant information"""
        if not project_data:
            return {}
        
        items = project_data.get("items", {}).get("nodes", [])
        processed_items = []
        
        for item in items:
            content = item.get("content")
            if not content or content.get("__typename") != "Issue":
                continue
            
            issue = {
                "number": content.get("number"),
                "title": content.get("title"),
                "state": content.get("state"),
                "created_at": content.get("createdAt"),
                "closed_at": content.get("closedAt"),
                "url": content.get("url"),
                "repository": f"{content.get('repository', {}).get('owner', {}).get('login')}/{content.get('repository', {}).get('name')}",
                "labels": [label.get("name") for label in content.get("labels", {}).get("nodes", [])],
                "project_fields": {}
            }
            
            # Extract project field values
            field_values = item.get("fieldValues", {}).get("nodes", [])
            for field_value in field_values:
                field = field_value.get("field", {})
                field_name = field.get("name", "")
                
                if "text" in field_value:
                    issue["project_fields"][field_name] = field_value.get("text")
                elif "name" in field_value:
                    issue["project_fields"][field_name] = field_value.get("name")
                elif "title" in field_value:
                    # Iteration field
                    issue["project_fields"][field_name] = {
                        "title": field_value.get("title"),
                        "startDate": field_value.get("startDate"),
                        "duration": field_value.get("duration")
                    }
            
            # Fetch associated PRs
            repo_parts = issue["repository"].split("/")
            if len(repo_parts) == 2:
                issue["prs"] = self.fetch_issue_prs(repo_parts[0], repo_parts[1], issue["number"])
            else:
                issue["prs"] = []
            
            processed_items.append(issue)
        
        return {
            "project_title": project_data.get("title"),
            "items": processed_items,
            "snapshot_time": datetime.now(pytz.UTC).isoformat()
        }
    
    def load_tracking_data(self) -> Dict:
        """Load historical tracking data"""
        if os.path.exists(self.tracking_data_file):
            try:
                with open(self.tracking_data_file, 'r') as f:
                    return json.load(f)
            except json.JSONDecodeError:
                print("Warning: Could not parse tracking data file. Starting fresh.")
        
        return {
            "snapshots": [],
            "iterations": {}
        }
    
    def save_tracking_data(self, data: Dict):
        """Save tracking data to file"""
        with open(self.tracking_data_file, 'w') as f:
            json.dump(data, f, indent=2)
    
    def add_snapshot(self, snapshot: Dict):
        """Add a new snapshot to tracking data"""
        tracking_data = self.load_tracking_data()
        tracking_data["snapshots"].append(snapshot)
        
        # Organize by iteration
        for item in snapshot.get("items", []):
            iteration_field = item.get("project_fields", {}).get("Iteration")
            if iteration_field and isinstance(iteration_field, dict):
                iteration_name = iteration_field.get("title", "Unknown")
                if iteration_name not in tracking_data["iterations"]:
                    tracking_data["iterations"][iteration_name] = {
                        "start_date": iteration_field.get("startDate"),
                        "duration": iteration_field.get("duration"),
                        "issues": {}
                    }
                
                issue_key = f"{item['repository']}#{item['number']}"
                current_status = item.get("project_fields", {}).get("Status", "Unknown")
                
                # Initialize issue tracking if not exists
                if issue_key not in tracking_data["iterations"][iteration_name]["issues"]:
                    tracking_data["iterations"][iteration_name]["issues"][issue_key] = {
                        "title": item.get("title", ""),
                        "start_date": item.get("created_at"),  # Use issue creation date as start
                        "end_date": None,
                        "history": []
                    }
                
                issue_data = tracking_data["iterations"][iteration_name]["issues"][issue_key]
                
                # Update end_date based on status changes
                # End date is set when status changes to "Done", "Paused", or "Backlog"
                if current_status in ["Done", "Paused", "Backlog"]:
                    # Only update end_date if not already set or if this is a new transition
                    if not issue_data.get("end_date"):
                        issue_data["end_date"] = snapshot["snapshot_time"]
                    # If previously ended but status changed back and forth, update end_date
                    elif issue_data["history"]:
                        last_status = issue_data["history"][-1].get("status")
                        if last_status not in ["Done", "Paused", "Backlog"] and current_status in ["Done", "Paused", "Backlog"]:
                            issue_data["end_date"] = snapshot["snapshot_time"]
                elif issue_data.get("end_date") and current_status not in ["Done", "Paused", "Backlog"]:
                    # If issue was ended but status changed back to active, clear end_date
                    if issue_data["history"] and issue_data["history"][-1].get("status") in ["Done", "Paused", "Backlog"]:
                        issue_data["end_date"] = None
                
                # Add history entry
                issue_data["history"].append({
                    "timestamp": snapshot["snapshot_time"],
                    "state": item["state"],
                    "status": current_status,
                    "pr_count": len(item.get("prs", []))
                })
        
        self.save_tracking_data(tracking_data)
        return tracking_data
    
    def generate_iteration_report(self, iteration_name: str) -> str:
        """Generate a report for a specific iteration"""
        tracking_data = self.load_tracking_data()
        
        if iteration_name not in tracking_data.get("iterations", {}):
            return f"No data found for iteration: {iteration_name}"
        
        iteration_data = tracking_data["iterations"][iteration_name]
        issues = iteration_data.get("issues", {})
        
        # Calculate statistics
        total_issues = len(issues)
        completed_issues = 0
        spillover_issues = 0
        total_prs = 0
        issue_details = []
        completed_items = []
        
        for issue_key, issue_data in issues.items():
            if not issue_data or not issue_data.get("history"):
                continue
            
            latest_state = issue_data["history"][-1]
            pr_count = latest_state.get("pr_count", 0)
            total_prs += pr_count
            current_status = latest_state.get("status", "Unknown")
            
            # Determine if completed or spillover
            if current_status == "Done" or latest_state.get("state") == "CLOSED":
                completed_issues += 1
                status = "Completed"
                # Add to completed items list
                completed_items.append({
                    "issue": issue_key,
                    "title": issue_data.get("title", ""),
                    "start_date": issue_data.get("start_date"),
                    "end_date": issue_data.get("end_date"),
                    "pr_count": pr_count
                })
            else:
                spillover_issues += 1
                status = "Spillover"
            
            issue_details.append({
                "issue": issue_key,
                "title": issue_data.get("title", ""),
                "status": status,
                "pr_count": pr_count,
                "current_state": current_status,
                "start_date": issue_data.get("start_date"),
                "end_date": issue_data.get("end_date")
            })
        
        # Generate markdown report
        report = []
        report.append(f"# Iteration Report: {iteration_name}")
        report.append(f"\n**Generated:** {datetime.now(pytz.UTC).strftime('%Y-%m-%d %H:%M:%S UTC')}\n")
        
        if iteration_data.get("start_date"):
            report.append(f"**Start Date:** {iteration_data['start_date']}")
        if iteration_data.get("duration"):
            report.append(f"**Duration:** {iteration_data['duration']} days\n")
        
        report.append("## Summary Statistics\n")
        report.append(f"- **Total Issues:** {total_issues}")
        report.append(f"- **Completed:** {completed_issues} ({completed_issues*100//total_issues if total_issues > 0 else 0}%)")
        report.append(f"- **Spillover:** {spillover_issues} ({spillover_issues*100//total_issues if total_issues > 0 else 0}%)")
        report.append(f"- **Total PRs Created:** {total_prs}")
        report.append(f"- **Average PRs per Issue:** {total_prs/total_issues:.1f}" if total_issues > 0 else "- **Average PRs per Issue:** 0")
        
        # Add completed items section
        if completed_items:
            report.append("\n## Completed Items\n")
            report.append("| Issue | Title | Start Date | End Date | PRs |")
            report.append("|-------|-------|------------|----------|-----|")
            
            for item in completed_items:
                start_date_str = item['start_date'][:10] if item.get('start_date') else "N/A"
                end_date_str = item['end_date'][:10] if item.get('end_date') else "N/A"
                title_truncated = item['title'][:50] + "..." if len(item.get('title', '')) > 50 else item.get('title', '')
                report.append(f"| {item['issue']} | {title_truncated} | {start_date_str} | {end_date_str} | {item['pr_count']} |")
        
        report.append("\n## Issue Status Breakdown\n")
        report.append("| Issue | Title | Status | PR Count | Start Date | End Date | Current State |")
        report.append("|-------|-------|--------|----------|------------|----------|---------------|")
        
        for detail in sorted(issue_details, key=lambda x: x["status"]):
            title_truncated = detail['title'][:40] + "..." if len(detail.get('title', '')) > 40 else detail.get('title', '')
            start_date_str = detail['start_date'][:10] if detail.get('start_date') else "N/A"
            end_date_str = detail['end_date'][:10] if detail.get('end_date') else "N/A"
            report.append(f"| {detail['issue']} | {title_truncated} | {detail['status']} | {detail['pr_count']} | {start_date_str} | {end_date_str} | {detail['current_state']} |")
        
        report.append("\n## Completion Graph\n")
        report.append("```")
        report.append("Completed: " + "█" * (completed_issues * 20 // max(total_issues, 1)) + f" {completed_issues}")
        report.append("Spillover: " + "░" * (spillover_issues * 20 // max(total_issues, 1)) + f" {spillover_issues}")
        report.append("```")
        
        report.append("\n## PRs per Feature Distribution\n")
        report.append("```")
        for detail in sorted(issue_details, key=lambda x: -x["pr_count"])[:10]:
            bar_length = min(detail['pr_count'] * 2, 40)
            report.append(f"{detail['issue'][:30]:30s} | {'█' * bar_length} {detail['pr_count']}")
        report.append("```")
        
        return "\n".join(report)
    
    def list_iterations(self) -> List[str]:
        """List all tracked iterations"""
        tracking_data = self.load_tracking_data()
        return list(tracking_data.get("iterations", {}).keys())
    
    def generate_summary_report(self) -> str:
        """Generate a summary report of all iterations"""
        tracking_data = self.load_tracking_data()
        iterations = tracking_data.get("iterations", {})
        
        report = []
        report.append("# Iteration Tracking Summary")
        report.append(f"\n**Generated:** {datetime.now(pytz.UTC).strftime('%Y-%m-%d %H:%M:%S UTC')}\n")
        report.append(f"**Total Iterations Tracked:** {len(iterations)}\n")
        
        for iteration_name, iteration_data in sorted(iterations.items()):
            issues = iteration_data.get("issues", {})
            total_issues = len(issues)
            
            if total_issues == 0:
                continue
            
            # Count completed issues based on new data structure
            completed = 0
            for issue_key, issue_data in issues.items():
                if issue_data and issue_data.get("history"):
                    latest_state = issue_data["history"][-1]
                    if latest_state.get("status") == "Done" or latest_state.get("state") == "CLOSED":
                        completed += 1
            
            report.append(f"## {iteration_name}")
            report.append(f"- Total Issues: {total_issues}")
            report.append(f"- Completed: {completed} ({completed*100//total_issues}%)")
            report.append(f"- Spillover: {total_issues - completed} ({(total_issues-completed)*100//total_issues}%)\n")
        
        return "\n".join(report)


def main():
    parser = argparse.ArgumentParser(description="Track GitHub project issues across iterations")
    parser.add_argument("--org", default="synamedia-evo-sw", help="Organization name")
    parser.add_argument("--project-number", type=int, default=1, help="Project number")
    parser.add_argument("--action", choices=["snapshot", "report", "list", "summary"], 
                       default="snapshot", help="Action to perform")
    parser.add_argument("--iteration", help="Iteration name for report generation")
    
    args = parser.parse_args()
    
    # Get GitHub token from environment
    github_token = os.environ.get("GITHUB_TOKEN")
    if not github_token:
        print("Error: GITHUB_TOKEN environment variable not set")
        sys.exit(1)
    
    # Initialize agent
    agent = IterationTrackingAgent(args.org, args.project_number, github_token)
    agent.ensure_directories()
    
    if args.action == "snapshot":
        print(f"Fetching project data for {args.org} project #{args.project_number}...")
        project_data = agent.fetch_project_data()
        
        if not project_data:
            print("Failed to fetch project data")
            sys.exit(1)
        
        print("Processing project items...")
        snapshot = agent.process_project_items(project_data)
        
        print(f"Adding snapshot with {len(snapshot.get('items', []))} items...")
        tracking_data = agent.add_snapshot(snapshot)
        
        print(f"Snapshot saved. Total snapshots: {len(tracking_data.get('snapshots', []))}")
        print(f"Tracked iterations: {', '.join(agent.list_iterations())}")
        
        # Also generate summary
        summary = agent.generate_summary_report()
        summary_file = os.path.join(agent.reports_dir, "summary.md")
        with open(summary_file, 'w') as f:
            f.write(summary)
        print(f"\nSummary report saved to {summary_file}")
        
    elif args.action == "report":
        if not args.iteration:
            print("Error: --iteration required for report action")
            print(f"Available iterations: {', '.join(agent.list_iterations())}")
            sys.exit(1)
        
        report = agent.generate_iteration_report(args.iteration)
        
        # Save report
        safe_name = args.iteration.replace(" ", "_").replace("/", "-")
        report_file = os.path.join(agent.reports_dir, f"iteration_report_{safe_name}.md")
        with open(report_file, 'w') as f:
            f.write(report)
        
        print(report)
        print(f"\nReport saved to {report_file}")
        
    elif args.action == "list":
        iterations = agent.list_iterations()
        print("Tracked iterations:")
        for iteration in iterations:
            print(f"  - {iteration}")
        
    elif args.action == "summary":
        summary = agent.generate_summary_report()
        print(summary)
        
        summary_file = os.path.join(agent.reports_dir, "summary.md")
        with open(summary_file, 'w') as f:
            f.write(summary)
        print(f"\nSummary saved to {summary_file}")


if __name__ == "__main__":
    main()
