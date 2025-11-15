#!/usr/bin/env python3
"""
DocAgent - Documentation Verification Script
Checks merged PRs from a specified time period (default: last 24 hours, 8 PM IST to 8 PM IST)
and verifies documentation presence and format for L1/L3 test changes.
"""

import os
import sys
import re
import argparse
import requests
from datetime import datetime, timedelta
import pytz
from typing import List, Dict, Set, Tuple
from collections import defaultdict

class DocAgent:
    """Verifies PR documentation and format compliance"""
    
    def __init__(self, repo_owner: str, repo_name: str, github_token: str):
        self.repo_owner = repo_owner
        self.repo_name = repo_name
        self.github_token = github_token
        self.api_base = "https://api.github.com"
        self.headers = {
            "Authorization": f"token {github_token}",
            "Accept": "application/vnd.github.v3+json"
        }
        
    def get_ist_time_range(self, period: str = '1day') -> tuple:
        """Get time range based on period (8 PM IST to 8 PM IST)"""
        ist = pytz.timezone('Asia/Kolkata')
        now_ist = datetime.now(ist)
        
        # Set to 8 PM (20:00) today
        end_time = now_ist.replace(hour=20, minute=0, second=0, microsecond=0)
        
        # If current time is before 8 PM, use yesterday's 8 PM as end
        if now_ist.hour < 20:
            end_time = end_time - timedelta(days=1)
        
        # Calculate start time based on period
        period_map = {
            "1day": timedelta(days=1),
            "1week": timedelta(days=7),
            "1month": timedelta(days=30),
            "3months": timedelta(days=90),
            "6months": timedelta(days=180),
            "1year": timedelta(days=365),
        }
        
        period_key = period.replace(" ", "").lower()
        if period_key not in period_map:
            print(f"Warning: Invalid period '{period}', defaulting to 1day")
            period_key = "1day"
        
        delta = period_map[period_key]
        start_time = end_time - delta
        
        return start_time, end_time
    
    def fetch_merged_prs(self, start_time: datetime, end_time: datetime) -> List[Dict]:
        """Fetch merged PRs in the given time range"""
        url = f"{self.api_base}/repos/{self.repo_owner}/{self.repo_name}/pulls"
        params = {
            "state": "closed",
            "sort": "updated",
            "direction": "desc",
            "per_page": 100
        }
        
        merged_prs = []
        page = 1
        
        while True:
            try:
                params["page"] = page
                response = requests.get(url, headers=self.headers, params=params, timeout=30)
                response.raise_for_status()
                
                prs = response.json()
                if not prs:
                    break
                
                for pr in prs:
                    # Check if PR was merged
                    if not pr.get("merged_at"):
                        continue
                    
                    merged_at = datetime.strptime(pr["merged_at"], "%Y-%m-%dT%H:%M:%SZ")
                    merged_at = merged_at.replace(tzinfo=pytz.UTC).astimezone(pytz.timezone('Asia/Kolkata'))
                    
                    # Check if in our time range
                    if start_time <= merged_at <= end_time:
                        merged_prs.append(pr)
                    elif merged_at < start_time:
                        # PRs are sorted by updated time, so we can stop
                        return merged_prs
                
                page += 1
                
                # Safety limit
                if page > 10:
                    break
            except requests.exceptions.RequestException as e:
                print(f"Error fetching PRs (page {page}): {e}")
                break
        
        return merged_prs
    
    def get_pr_files(self, pr_number: int) -> List[Dict]:
        """Get list of files changed in a PR"""
        url = f"{self.api_base}/repos/{self.repo_owner}/{self.repo_name}/pulls/{pr_number}/files"
        params = {"per_page": 100}
        
        all_files = []
        page = 1
        
        while True:
            try:
                params["page"] = page
                response = requests.get(url, headers=self.headers, params=params, timeout=30)
                response.raise_for_status()
                
                files = response.json()
                if not files:
                    break
                
                all_files.extend(files)
                page += 1
                
                # Safety limit
                if page > 10:
                    break
            except requests.exceptions.RequestException as e:
                print(f"Error fetching files for PR #{pr_number} (page {page}): {e}")
                break
        
        return all_files
    
    def categorize_changes(self, files: List[Dict]) -> Dict[str, List[str]]:
        """Categorize changed files into different types"""
        categories = {
            "l1_tests": [],
            "l1_docs": [],
            "l3_tests": [],
            "l3_docs": [],
            "yml_changes": [],
            "doc_updates": [],
            "source_changes": [],
            "other": []
        }
        
        for file in files:
            filename = file["filename"]
            
            # YML/Workflow changes
            if filename.startswith(".github/workflows/") and filename.endswith(('.yml', '.yaml')):
                categories["yml_changes"].append(filename)
            # L1 test changes
            elif "evo_tools/L1Tests/" in filename:
                if "/docs/" in filename or filename.endswith(('.rst', '.md', '.txt')):
                    categories["l1_docs"].append(filename)
                else:
                    categories["l1_tests"].append(filename)
            # L3 test changes (droid tests and L3 scripts)
            elif ("evo_tools/droid/" in filename or 
                  (".github/scripts/" in filename and any(x in filename for x in 
                   ["trigger_jenkins", "monitor_downstream", "generate_summary", 
                    "parse_daily_run", "vstb_test", "target_build"]))):
                if "/docs/" in filename or filename.endswith(('.rst', '.md', '.txt')):
                    categories["l3_docs"].append(filename)
                else:
                    categories["l3_tests"].append(filename)
            # Documentation updates (general docs)
            elif filename.endswith(('.md', '.rst', '.txt')) or "/docs/" in filename or "/doc/" in filename:
                categories["doc_updates"].append(filename)
            # Source code changes (code in main components)
            elif any(filename.startswith(comp + "/") for comp in 
                    ["engine", "player", "network", "core", "xtv", "helper", 
                     "security", "system", "metadata", "cmaf", "HAL", "Iris"]):
                categories["source_changes"].append(filename)
            else:
                categories["other"].append(filename)
        
        return categories
    
    def verify_l1_doc_format(self, filepath: str) -> Tuple[bool, str]:
        """Verify L1 documentation follows RST format"""
        if not os.path.exists(filepath):
            return False, f"File not found: {filepath}"
        
        try:
            with open(filepath, 'r', encoding='utf-8', errors='ignore') as f:
                content = f.read()
            
            # Check for RST format indicators
            has_rst_header = bool(re.search(r'={3,}|^\-{3,}', content, re.MULTILINE))
            has_rst_directive = bool(re.search(r'\.\. (list-table|contents|_\w+):', content))
            
            # If it's an RST file
            if filepath.endswith('.rst'):
                if not has_rst_header and not has_rst_directive:
                    return False, "RST file missing proper headers or directives"
                
                # Check for required sections (for L1_testcases_summary.rst)
                if 'L1_testcases_summary.rst' in filepath or 'testcases_summary.rst' in filepath:
                    if 'Test cases Summary' not in content and 'Test Cases Summary' not in content:
                        return False, "Missing 'Test cases Summary' section"
                    if '.. list-table::' not in content:
                        return False, "Missing list-table directive for test case documentation"
                
                return True, "RST format is valid"
            
            # For other doc files in L1
            elif filepath.endswith(('.md', '.txt')):
                return True, "Documentation file present"
            
            return True, "File checked"
            
        except Exception as e:
            return False, f"Error reading file: {e}"
    
    def verify_l3_doc_format(self, filepath: str) -> Tuple[bool, str]:
        """Verify L3 documentation format"""
        if not os.path.exists(filepath):
            return False, f"File not found: {filepath}"
        
        try:
            with open(filepath, 'r', encoding='utf-8', errors='ignore') as f:
                content = f.read()
            
            # For L3, we accept markdown or text documentation
            # Just verify it's not empty and has some content
            if len(content.strip()) < 50:
                return False, "Documentation file is too short or empty"
            
            # Check if it has headings or structure
            has_structure = bool(re.search(r'^#{1,6}\s+\w+|^[A-Z][\w\s]+\n[=-]{3,}', content, re.MULTILINE))
            
            if not has_structure:
                return False, "Documentation lacks proper structure (headings/sections)"
            
            return True, "Documentation format is valid"
            
        except Exception as e:
            return False, f"Error reading file: {e}"
    
    def check_pr_documentation(self, pr: Dict, categories: Dict) -> Dict:
        """Check if PR has proper documentation"""
        pr_number = pr['number']
        pr_title = pr['title']
        issues = []
        warnings = []
        
        # Check L1 test changes
        if categories['l1_tests']:
            if not categories['l1_docs']:
                issues.append({
                    'type': 'missing_docs',
                    'category': 'L1',
                    'message': f"PR has L1 test changes but NO documentation updates",
                    'files': categories['l1_tests']
                })
            else:
                # Verify format of L1 docs
                for doc_file in categories['l1_docs']:
                    is_valid, message = self.verify_l1_doc_format(doc_file)
                    if not is_valid:
                        issues.append({
                            'type': 'invalid_format',
                            'category': 'L1',
                            'message': f"L1 doc format issue in {doc_file}: {message}",
                            'files': [doc_file]
                        })
                    else:
                        warnings.append({
                            'type': 'doc_verified',
                            'category': 'L1',
                            'message': f"L1 documentation verified: {doc_file}",
                            'files': [doc_file]
                        })
        
        # Check L3 test changes
        if categories['l3_tests']:
            if not categories['l3_docs']:
                issues.append({
                    'type': 'missing_docs',
                    'category': 'L3',
                    'message': f"PR has L3 test changes but NO documentation updates",
                    'files': categories['l3_tests']
                })
            else:
                # Verify format of L3 docs
                for doc_file in categories['l3_docs']:
                    is_valid, message = self.verify_l3_doc_format(doc_file)
                    if not is_valid:
                        issues.append({
                            'type': 'invalid_format',
                            'category': 'L3',
                            'message': f"L3 doc format issue in {doc_file}: {message}",
                            'files': [doc_file]
                        })
                    else:
                        warnings.append({
                            'type': 'doc_verified',
                            'category': 'L3',
                            'message': f"L3 documentation verified: {doc_file}",
                            'files': [doc_file]
                        })
        
        return {
            'pr_number': pr_number,
            'pr_title': pr_title,
            'pr_url': pr['html_url'],
            'issues': issues,
            'warnings': warnings,
            'has_l1_changes': bool(categories['l1_tests']),
            'has_l3_changes': bool(categories['l3_tests']),
            'has_l1_docs': bool(categories['l1_docs']),
            'has_l3_docs': bool(categories['l3_docs'])
        }
    
    def generate_report(self, all_prs_data: List[Dict], start_time: datetime, end_time: datetime) -> str:
        """Generate markdown report grouped by change category"""
        report = f"""# DocAgent Report

**Analysis Period:** {start_time.strftime('%Y-%m-%d %I:%M %p IST')} to {end_time.strftime('%Y-%m-%d %I:%M %p IST')}

**Total PRs Merged:** {len(all_prs_data)}

---

## Summary by Category

"""
        
        # Group PRs by primary category
        grouped_prs = {
            "Source Changes": [],
            "L1 Changes": [],
            "L3 Changes": [],
            "YML Changes": [],
            "Doc Updates": []
        }
        
        for pr_data in all_prs_data:
            pr = pr_data['pr']
            categories = pr_data['categories']
            
            # Determine primary category
            if categories['source_changes']:
                grouped_prs["Source Changes"].append(pr_data)
            elif categories['l1_tests'] or categories['l1_docs']:
                grouped_prs["L1 Changes"].append(pr_data)
            elif categories['l3_tests'] or categories['l3_docs']:
                grouped_prs["L3 Changes"].append(pr_data)
            elif categories['yml_changes']:
                grouped_prs["YML Changes"].append(pr_data)
            elif categories['doc_updates']:
                grouped_prs["Doc Updates"].append(pr_data)
        
        # Summary counts
        for category, prs in grouped_prs.items():
            report += f"- **{category}:** {len(prs)} PRs\n"
        
        report += "\n---\n\n"
        
        # Detailed breakdown by category
        for category, prs in grouped_prs.items():
            if not prs:
                continue
                
            report += f"## {category}\n\n"
            
            for pr_data in prs:
                pr = pr_data['pr']
                categories = pr_data['categories']
                doc_result = pr_data.get('doc_result')
                
                report += f"### PR #{pr['number']}: {pr['title']}\n\n"
                report += f"**Merged by:** @{pr['user']['login']}\n\n"
                report += f"**Link:** {pr['html_url']}\n\n"
                
                # Show files changed
                all_files = []
                for cat_files in categories.values():
                    all_files.extend(cat_files)
                
                if all_files:
                    report += f"**Files Changed:** {len(all_files)}\n\n"
                    report += "<details>\n<summary>View changed files</summary>\n\n"
                    for f in all_files[:15]:
                        report += f"- `{f}`\n"
                    if len(all_files) > 15:
                        report += f"\n*...and {len(all_files) - 15} more files*\n"
                    report += "\n</details>\n\n"
                
                # Documentation status for L1/L3 changes
                if doc_result:
                    if doc_result['issues']:
                        report += "**Documentation Status:** ⚠️ Issues Found\n\n"
                        for issue in doc_result['issues']:
                            report += f"- {issue['message']}\n"
                        report += "\n"
                    elif doc_result['warnings']:
                        report += "**Documentation Status:** ✅ Verified\n\n"
                
                report += "---\n\n"
        
        return report
    
    def run_verification(self, period: str = '1day'):
        """Main verification workflow"""
        try:
            print("Starting DocAgent verification...")
            
            # Get time range
            start_time, end_time = self.get_ist_time_range(period)
            print(f"Analysis period: {start_time} to {end_time}")
            
            # Fetch merged PRs
            print("Fetching merged PRs...")
            merged_prs = self.fetch_merged_prs(start_time, end_time)
            print(f"Found {len(merged_prs)} merged PRs")
            
            if not merged_prs:
                print("No PRs merged in the time range")
                return
            
            # Analyze each PR and collect data
            all_prs_data = []
            l1_l3_issues = []
            
            for pr in merged_prs:
                try:
                    print(f"\nAnalyzing PR #{pr['number']}: {pr['title']}")
                    files = self.get_pr_files(pr["number"])
                    categories = self.categorize_changes(files)
                    
                    pr_data = {
                        'pr': pr,
                        'categories': categories,
                        'doc_result': None
                    }
                    
                    # Check documentation for L1/L3 changes only
                    if categories['l1_tests'] or categories['l3_tests']:
                        doc_result = self.check_pr_documentation(pr, categories)
                        pr_data['doc_result'] = doc_result
                        
                        # Print immediate feedback
                        if doc_result['issues']:
                            print(f"  ⚠️  Documentation issues found: {len(doc_result['issues'])}")
                            for issue in doc_result['issues']:
                                print(f"    - {issue['message']}")
                            l1_l3_issues.append(doc_result)
                        else:
                            print(f"  ✅ Documentation verified")
                    else:
                        print(f"  ℹ️  No L1/L3 changes")
                    
                    all_prs_data.append(pr_data)
                        
                except Exception as e:
                    print(f"Error analyzing PR #{pr['number']}: {e}")
                    continue
            
            # Generate report
            print("\nGenerating report...")
            report = self.generate_report(all_prs_data, start_time, end_time)
            
            # Save report
            report_dir = ".github/nightly_analysis"
            os.makedirs(report_dir, exist_ok=True)
            
            timestamp = end_time.strftime("%Y-%m-%d")
            report_file = f"{report_dir}/docagent_report_{timestamp}.md"
            
            with open(report_file, "w") as f:
                f.write(report)
            
            print(f"Report saved to: {report_file}")
            
            # Generate documentation links summary
            doc_links = self.generate_doc_links_summary()
            if doc_links:
                links_file = f"{report_dir}/updated_docs_{timestamp}.md"
                with open(links_file, "w") as f:
                    f.write(doc_links)
                print(f"Documentation links saved to: {links_file}")
            
            # Print summary
            print(f"\n{'='*60}")
            print(f"DocAgent Verification Complete")
            print(f"{'='*60}")
            print(f"Total PRs analyzed: {len(all_prs_data)}")
            print(f"PRs with L1/L3 issues: {len(l1_l3_issues)}")
            print(f"PRs verified: {len(all_prs_data) - len(l1_l3_issues)}")
            
            if l1_l3_issues:
                print(f"\n⚠️  ACTION REQUIRED: {len(l1_l3_issues)} PR(s) need documentation attention!")
                sys.exit(1)
            else:
                print(f"\n✅ All PRs have proper documentation!")
                
        except Exception as e:
            print(f"Fatal error in verification: {e}")
            import traceback
            traceback.print_exc()
            sys.exit(1)
    
    def generate_doc_links_summary(self) -> str:
        """Generate summary of documentation files that should be checked/updated"""
        summary = """# Updated Documentation Links

This file lists the documentation locations that should be verified after running DocAgent.

## L1 Test Documentation
- [L1 Test Cases Summary](../../evo_tools/L1Tests/docs/L1_testcases_summary.rst)
- [L1 Tests README](../../evo_tools/L1Tests/docs/README.txt)

## L3 Test Documentation
- [L3 Droid Documentation](../../evo_tools/droid/docs/)
- [L3 Quick Guide](../../evo_tools/droid/application/java/build/QUICK_GUIDE_XML_CONDITIONS.md)

## Workflow Documentation
- [Conditional Workflow Execution](../CONDITIONAL_WORKFLOW_EXECUTION.md)
- [Workflow Analysis](../README_WORKFLOW_ANALYSIS.md)
- [DocAgent Documentation](../README_NIGHTLY_ANALYSIS.md)

## Component Documentation
Common documentation locations for source code changes:
- Engine: `engine/*/docs/` or `engine/*/doc/`
- Player: `player/*/docs/` or `player/*/doc/`
- Network: `network/*/docs/` or `network/*/doc/`
- Core: `core/*/docs/` or `core/*/doc/`
- XTV: `xtv/*/docs/` or `xtv/*/doc/`

## Report Location
- [Today's DocAgent Report](./docagent_report_{datetime.now().strftime('%Y-%m-%d')}.md)
"""
        return summary


def main():
    parser = argparse.ArgumentParser(
        description="DocAgent - Documentation Verification Script"
    )
    parser.add_argument(
        "--period",
        type=str,
        default="1day",
        choices=["1day", "1week", "1month", "3months", "6months", "1year"],
        help="Time period for analysis (default: 1day)"
    )
    
    args = parser.parse_args()
    
    # Get environment variables
    repo_full_name = os.environ.get("GITHUB_REPOSITORY", "synamedia-evo-sw/evo_middleware")
    github_token = os.environ.get("GITHUB_TOKEN")
    
    if not github_token:
        print("Error: GITHUB_TOKEN environment variable not set")
        sys.exit(1)
    
    repo_owner, repo_name = repo_full_name.split("/")
    
    # Run verification
    agent = DocAgent(repo_owner, repo_name, github_token)
    agent.run_verification(args.period)


if __name__ == "__main__":
    main()
