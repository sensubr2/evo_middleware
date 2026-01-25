#!/usr/bin/env python3
"""
Generate comprehensive GitHub Actions workflow summary with complete tables
for all agent reports in the Agent Release Tag workflow.
"""

import os
import sys
import json
import re
import csv
import subprocess
from pathlib import Path
from datetime import datetime

def fetch_workflow_run_summary(run_id, github_token):
    """
    Fetch the workflow run summary from GitHub API.
    Returns the summary text if available, None otherwise.
    """
    if not run_id or run_id == '' or run_id == 'null':
        return None
    
    try:
        # Use gh CLI to fetch the workflow run
        cmd = [
            'gh', 'api',
            '-H', 'Accept: application/vnd.github+json',
            '-H', 'X-GitHub-Api-Version: 2022-11-28',
            f'/repos/{os.environ.get("GITHUB_REPOSITORY", "")}/actions/runs/{run_id}'
        ]
        
        result = subprocess.run(cmd, capture_output=True, text=True, env={**os.environ, 'GH_TOKEN': github_token})
        
        if result.returncode != 0:
            return None
        
        run_data = json.loads(result.stdout)
        
        # Try to get the job logs which may contain the summary
        # For now, we'll return a basic summary from run data
        return {
            'status': run_data.get('status', 'unknown'),
            'conclusion': run_data.get('conclusion', 'unknown'),
            'html_url': run_data.get('html_url', ''),
            'created_at': run_data.get('created_at', ''),
            'updated_at': run_data.get('updated_at', '')
        }
    except Exception as e:
        print(f"Error fetching workflow run {run_id}: {e}", file=sys.stderr)
        return None

def fetch_workflow_step_summary(run_id, github_token):
    """
    Attempt to fetch the step summary/output from a workflow run.
    This tries to get the actual markdown summary that was generated.
    """
    if not run_id or run_id == '' or run_id == 'null':
        return None
        
    try:
        # Fetch jobs for this run
        cmd = [
            'gh', 'api',
            '-H', 'Accept: application/vnd.github+json',
            '-H', 'X-GitHub-Api-Version: 2022-11-28',
            f'/repos/{os.environ.get("GITHUB_REPOSITORY", "")}/actions/runs/{run_id}/jobs'
        ]
        
        result = subprocess.run(cmd, capture_output=True, text=True, env={**os.environ, 'GH_TOKEN': github_token})
        
        if result.returncode != 0:
            return None
            
        jobs_data = json.loads(result.stdout)
        
        # Look for jobs with summaries
        for job in jobs_data.get('jobs', []):
            # Try to extract summary from job logs
            # This is a simplified approach - GitHub doesn't expose step summaries via API directly
            # We'll return the job status instead
            if job.get('conclusion') == 'success':
                return {
                    'job_name': job.get('name', ''),
                    'conclusion': job.get('conclusion', ''),
                    'html_url': job.get('html_url', '')
                }
        
        return None
    except Exception as e:
        return None

def fetch_l3_consolidated_summary(run_id, github_token):
    """
    Fetch the L3 Consolidated Test Summary from a workflow run.
    Tries to download and parse the consolidated CSV artifacts.
    """
    if not run_id or run_id == '' or run_id == 'null':
        return None
        
    try:
        import tempfile
        import shutil
        
        # Create temp directory for artifacts
        temp_dir = tempfile.mkdtemp()
        
        try:
            # List artifacts for this run
            cmd = [
                'gh', 'api',
                '-H', 'Accept: application/vnd.github+json',
                '-H', 'X-GitHub-Api-Version: 2022-11-28',
                f'/repos/{os.environ.get("GITHUB_REPOSITORY", "")}/actions/runs/{run_id}/artifacts'
            ]
            
            result = subprocess.run(cmd, capture_output=True, text=True, env={**os.environ, 'GH_TOKEN': github_token})
            
            if result.returncode != 0:
                return None
                
            artifacts_data = json.loads(result.stdout)
            
            # Look for l3-daily-run-reports artifact
            csv_files = []
            for artifact in artifacts_data.get('artifacts', []):
                if 'l3-daily-run-reports' in artifact.get('name', '').lower() or 'reports' in artifact.get('name', '').lower():
                    # Download the artifact
                    artifact_id = artifact['id']
                    artifact_file = os.path.join(temp_dir, f'{artifact_id}.zip')
                    
                    download_cmd = [
                        'gh', 'api',
                        '-H', 'Accept: application/vnd.github+json',
                        f'/repos/{os.environ.get("GITHUB_REPOSITORY", "")}/actions/artifacts/{artifact_id}/zip'
                    ]
                    
                    with open(artifact_file, 'wb') as f:
                        result = subprocess.run(download_cmd, stdout=f, env={**os.environ, 'GH_TOKEN': github_token})
                    
                    # Extract ZIP
                    import zipfile
                    if os.path.exists(artifact_file):
                        with zipfile.ZipFile(artifact_file, 'r') as zip_ref:
                            zip_ref.extractall(temp_dir)
                        
                        # Find CSV files
                        csv_files.extend(Path(temp_dir).rglob('*.csv'))
            
            if csv_files:
                # Import the consolidate_reports module logic
                import sys
                sys.path.insert(0, os.path.dirname(__file__))
                
                try:
                    # Use pandas to process CSVs similar to consolidate_reports.py
                    import pandas as pd
                    from collections import defaultdict
                    
                    all_dfs = []
                    for csv_file in csv_files:
                        try:
                            df = pd.read_csv(csv_file)
                            df = df[~df['Project'].str.contains('Total', na=False)]
                            all_dfs.append(df)
                        except:
                            continue
                    
                    if all_dfs:
                        # Combine and process - simplified version
                        combined_df = pd.concat(all_dfs, ignore_index=True)
                        
                        # Calculate basic stats
                        total_tests = combined_df['Total'].sum()
                        total_passed = combined_df['Passed'].sum()
                        total_failed = combined_df['Failed'].sum()
                        pass_pct = round((total_passed / total_tests) * 100) if total_tests > 0 else 0
                        
                        return {
                            'total_tests': int(total_tests),
                            'total_passed': int(total_passed),
                            'total_failed': int(total_failed),
                            'pass_pct': pass_pct,
                            'num_targets': len(combined_df),
                            'projects': combined_df['Project'].unique().tolist() if 'Project' in combined_df.columns else []
                        }
                except ImportError:
                    # pandas not available, return basic info
                    pass
                    
        finally:
            # Clean up temp directory
            shutil.rmtree(temp_dir, ignore_errors=True)
            
        return None
    except Exception as e:
        return None

def parse_pr_analysis_report_markdown():
    """Extract complete PR analysis information as Markdown for GitHub Actions summary"""
    pr_files = list(Path('agent_reports/pr_analysis').glob('**/*.md'))
    
    # If no local artifacts, try fetching from latest run
    if not pr_files:
        pr_run_id = os.environ.get('PR_RUN_ID', '')
        github_token = os.environ.get('GH_TOKEN', '')
        
        if pr_run_id and github_token:
            run_info = fetch_workflow_run_summary(pr_run_id, github_token)
            if run_info and run_info.get('conclusion') == 'success':
                return f"Latest PR analysis completed successfully.\n\nView details in [workflow run]({run_info.get('html_url', '')})\n\n"
        
        return "No PR analysis report found in artifacts. Check latest workflow run for results.\n\n"
    
    # Get the most recent report
    report_file = max(pr_files, key=os.path.getmtime)
    
    try:
        with open(report_file, 'r') as f:
            content = f.read()
        
        output = []
        
        # Extract time period
        period_match = re.search(r'\*\*Analysis Period:\*\*\s*(.+)', content)
        if period_match:
            output.append(f"**Period:** {period_match.group(1)}\n")
        
        # Extract PR count
        pr_match = re.search(r'\*\*Total PRs:\*\*\s*(\d+)', content)
        if pr_match:
            output.append(f"**Total PRs Merged:** {pr_match.group(1)}\n")
        
        output.append("\n")
        
        # Extract creator type breakdown
        creator_section = re.search(r'## Creator Type Breakdown(.+?)(?=##|\Z)', content, re.DOTALL)
        if creator_section:
            creator_data = re.findall(r'\*\*(.+?):\*\*\s*(\d+)\s*\((.+?)\)', creator_section.group(1))
            if creator_data:
                output.append("#### PR Creator Type\n\n")
                output.append("| Type | Count | Percentage |\n")
                output.append("|------|-------|------------|\n")
                for creator_type, count, percentage in creator_data:
                    output.append(f"| {creator_type} | {count} | {percentage} |\n")
                output.append("\n")
        
        # Extract change type breakdown
        change_section = re.search(r'## Change Type Breakdown(.+?)(?=##|\Z)', content, re.DOTALL)
        if change_section:
            change_data = re.findall(r'\*\*(.+?):\*\*\s*(\d+)\s*\((.+?)\)', change_section.group(1))
            if change_data:
                output.append("#### Change Type Distribution\n\n")
                output.append("| Type | Count | Percentage |\n")
                output.append("|------|-------|------------|\n")
                for change_type, count, percentage in change_data:
                    output.append(f"| {change_type} | {count} | {percentage} |\n")
                output.append("\n")
        
        # Extract categories if available
        categories = re.findall(r'###\s+(.+?)\s+\((\d+)\s+PRs?\)', content)
        if categories:
            output.append("#### PR Categories\n\n")
            output.append("| Category | Count |\n")
            output.append("|----------|-------|\n")
            for category, count in categories:
                output.append(f"| {category} | {count} |\n")
            output.append("\n")
        
        return ''.join(output)
    except Exception as e:
        return f"Error parsing PR analysis: {str(e)}\n\n"

def parse_codeql_report_markdown():
    """Extract complete CodeQL security information as Markdown"""
    codeql_files = list(Path('agent_reports/codeql').glob('**/*.md'))
    
    # If no local artifacts, try fetching from latest run
    if not codeql_files:
        codeql_run_id = os.environ.get('CODEQL_RUN_ID', '')
        github_token = os.environ.get('GH_TOKEN', '')
        
        if codeql_run_id and github_token:
            run_info = fetch_workflow_run_summary(codeql_run_id, github_token)
            if run_info and run_info.get('conclusion') == 'success':
                return f"Latest CodeQL analysis completed successfully.\n\nView details in [workflow run]({run_info.get('html_url', '')})\n\n"
        
        return "No CodeQL report found in artifacts. Check latest workflow run for results.\n\n"
    
    report_file = max(codeql_files, key=os.path.getmtime)
    
    try:
        with open(report_file, 'r') as f:
            content = f.read()
        
        output = []
        
        # Check if analysis was skipped
        if 'Analysis Skipped' in content:
            output.append("ℹ️ **Analysis skipped** - no source code changes detected\n\n")
            return ''.join(output)
        
        # Extract alert counts by severity
        severity_pattern = r'\*\*(\w+):\*\*\s*(\d+)'
        matches = re.findall(severity_pattern, content)
        
        if matches:
            output.append("#### Security Alerts by Severity\n\n")
            output.append("| Severity | Count |\n")
            output.append("|----------|-------|\n")
            for severity, count in matches:
                if severity in ['Critical', 'High', 'Medium', 'Low', 'Warning', 'Note']:
                    # Add emoji indicators
                    emoji = ""
                    if severity == 'Critical':
                        emoji = "🔴 "
                    elif severity == 'High':
                        emoji = "🟠 "
                    elif severity == 'Medium':
                        emoji = "🟡 "
                    elif severity == 'Low':
                        emoji = "🟢 "
                    output.append(f"| {emoji}{severity} | {count} |\n")
            output.append("\n")
        
        # Try to extract alert details if available
        alert_section = re.search(r'## Alert Details(.+?)(?=##|\Z)', content, re.DOTALL)
        if alert_section:
            # Extract individual alerts
            alert_entries = re.findall(r'###\s+(.+?)\n', alert_section.group(1))
            if alert_entries and len(alert_entries) > 0:
                output.append("#### Recent Alerts (Top 5)\n\n")
                output.append("| Alert |\n")
                output.append("|-------|\n")
                for alert in alert_entries[:5]:
                    output.append(f"| {alert.strip()} |\n")
                output.append("\n")
        
        return ''.join(output)
    except Exception as e:
        return f"Error parsing CodeQL report: {str(e)}\n\n"

def parse_l3_failure_report_markdown():
    """Extract complete L3 failure analysis as Markdown"""
    l3_files = list(Path('agent_reports/l3_report').glob('**/l3_failure_report_*.md'))
    
    # If no local artifacts, try fetching from latest run
    if not l3_files:
        l3_report_run_id = os.environ.get('L3_REPORT_RUN_ID', '')
        github_token = os.environ.get('GH_TOKEN', '')
        
        if l3_report_run_id and github_token:
            # Try to fetch the report from the workflow run artifacts
            try:
                import tempfile
                import zipfile
                import shutil
                
                # Download artifacts from the L3 report workflow run
                temp_dir = tempfile.mkdtemp()
                
                try:
                    cmd = [
                        'gh', 'api',
                        '-H', 'Accept: application/vnd.github+json',
                        f'/repos/{os.environ.get("GITHUB_REPOSITORY", "")}/actions/runs/{l3_report_run_id}/artifacts'
                    ]
                    
                    result = subprocess.run(cmd, capture_output=True, text=True, env={**os.environ, 'GH_TOKEN': github_token})
                    
                    if result.returncode == 0:
                        artifacts_data = json.loads(result.stdout)
                        
                        # Look for L3 failure report artifacts
                        for artifact in artifacts_data.get('artifacts', []):
                            if 'l3' in artifact.get('name', '').lower() or 'report' in artifact.get('name', '').lower():
                                artifact_id = artifact['id']
                                artifact_file = os.path.join(temp_dir, f'{artifact_id}.zip')
                                
                                download_cmd = [
                                    'gh', 'api',
                                    '-H', 'Accept: application/vnd.github+json',
                                    f'/repos/{os.environ.get("GITHUB_REPOSITORY", "")}/actions/artifacts/{artifact_id}/zip'
                                ]
                                
                                with open(artifact_file, 'wb') as f:
                                    result = subprocess.run(download_cmd, stdout=f, env={**os.environ, 'GH_TOKEN': github_token})
                                
                                # Extract ZIP
                                if os.path.exists(artifact_file):
                                    with zipfile.ZipFile(artifact_file, 'r') as zip_ref:
                                        zip_ref.extractall(temp_dir)
                                    
                                    # Find the L3 failure report markdown file
                                    md_files = list(Path(temp_dir).rglob('l3_failure_report_*.md'))
                                    if md_files:
                                        l3_files = md_files
                                        break
                finally:
                    # Don't clean up yet if we found files - we'll use them below
                    pass
                
            except Exception as e:
                print(f"Warning: Could not fetch L3 failure report from workflow run: {e}", file=sys.stderr)
        
        if not l3_files:
            run_info = fetch_workflow_run_summary(l3_report_run_id, github_token) if l3_report_run_id and github_token else None
            if run_info and run_info.get('conclusion') == 'success':
                return f"Latest L3 failure analysis completed successfully.\n\nView details in [workflow run]({run_info.get('html_url', '')})\n\n"
            
            return "No L3 failure analysis report found in artifacts. Check latest workflow run for results.\n\n"
    
    report_file = max(l3_files, key=os.path.getmtime)
    
    try:
        with open(report_file, 'r') as f:
            content = f.read()
        
        output = []
        
        # Extract failure counts
        continuous_match = re.search(r'Continuous Failures:\*\*\s*(\d+)', content)
        intermittent_match = re.search(r'Intermittent Failures:\*\*\s*(\d+)', content)
        
        if continuous_match or intermittent_match:
            output.append("#### Failure Summary (6-Day Trend)\n\n")
            output.append("| Type | Count |\n")
            output.append("|------|-------|\n")
            if continuous_match:
                output.append(f"| 🔴 Continuous Failures | {continuous_match.group(1)} |\n")
            if intermittent_match:
                output.append(f"| 🟡 Intermittent Failures | {intermittent_match.group(1)} |\n")
            output.append("\n")
        
        # Extract test failure details if available
        test_failures = re.findall(r'\|\s*([^|]+)\s*\|\s*(\d+)/(\d+)\s*\|', content)
        if test_failures and len(test_failures) > 1:  # Skip header row
            output.append("#### Top Failing Tests\n\n")
            output.append("| Test Name | Failures | Total Runs |\n")
            output.append("|-----------|----------|------------|\n")
            count = 0
            for test_name, failures, total in test_failures:
                # Skip header row
                if test_name.strip() and not test_name.strip().startswith('Test'):
                    output.append(f"| {test_name.strip()} | {failures} | {total} |\n")
                    count += 1
                    if count >= 10:  # Show top 10
                        break
            output.append("\n")
        
        return ''.join(output)
    except Exception as e:
        return f"Error parsing L3 failure report: {str(e)}\n\n"

def parse_l3_daily_results_markdown():
    """Extract complete L3 daily run results as Markdown, including Consolidated L3 Test Summary"""
    csv_files = list(Path('agent_reports/l3_daily').glob('**/*.csv'))
    md_files = list(Path('agent_reports/l3_daily').glob('**/*.md'))
    
    # Try to generate consolidated summary using the same script as L3_DailyRun
    if csv_files:
        try:
            import sys
            import subprocess
            
            # Create a temporary directory for CSVs
            temp_dir = Path('/tmp/l3_summary_csvs')
            temp_dir.mkdir(exist_ok=True, parents=True)
            
            # Copy CSVs to temp directory
            for csv_file in csv_files:
                import shutil
                shutil.copy(csv_file, temp_dir)
            
            # Run consolidate_reports.py script
            result = subprocess.run(
                [sys.executable, '.github/scripts/consolidate_reports.py', str(temp_dir)],
                capture_output=True,
                text=True,
                timeout=30
            )
            
            if result.returncode == 0 and result.stdout:
                # The script outputs the complete consolidated summary
                # Remove the "### Consolidated L3 Test Summary" header as we'll add our own
                summary = result.stdout
                if summary.startswith('### Consolidated L3 Test Summary'):
                    summary = summary.replace('### Consolidated L3 Test Summary', '', 1).strip()
                return summary + "\n\n"
            
            # Clean up temp directory
            import shutil
            shutil.rmtree(temp_dir, ignore_errors=True)
            
        except Exception as e:
            print(f"Warning: Could not generate consolidated summary: {e}", file=sys.stderr)
            # Fall through to basic summary
    
    # If no local artifacts, try fetching from API
    if not csv_files and not md_files:
        l3_run_id = os.environ.get('L3_RUN_ID', '')
        github_token = os.environ.get('GH_TOKEN', '')
        
        if l3_run_id and github_token:
            summary_data = fetch_l3_consolidated_summary(l3_run_id, github_token)
            if summary_data:
                output = []
                output.append("#### Consolidated L3 Test Summary (from latest run)\n\n")
                output.append("| Metric | Value |\n")
                output.append("|--------|-------|\n")
                output.append(f"| Total Tests | {summary_data['total_tests']} |\n")
                output.append(f"| ✅ Passed | {summary_data['total_passed']} |\n")
                output.append(f"| ❌ Failed | {summary_data['total_failed']} |\n")
                output.append(f"| Pass Rate | {summary_data['pass_pct']}% |\n")
                output.append(f"| Targets Tested | {summary_data['num_targets']} |\n")
                if summary_data.get('projects'):
                    output.append(f"| Projects | {', '.join(summary_data['projects'])} |\n")
                output.append("\n")
                output.append("_Full consolidated report available in workflow run artifacts_\n\n")
                return ''.join(output)
        
        return "No L3 daily test results found\n\n"
    
    # Fallback: Basic summary if consolidate_reports.py didn't work
    output = []
    
    total_tests = 0
    total_passed = 0
    total_failed = 0
    target_results = []
    
    # Try to extract summary info from CSV files
    for csv_file in csv_files[:20]:  # Process up to 20 targets
        try:
            with open(csv_file, 'r') as f:
                reader = csv.DictReader(f)
                rows = list(reader)
                
                target_name = csv_file.stem
                num_tests = len(rows)
                
                # Try to determine pass/fail from common column names
                passed = 0
                failed = 0
                
                for row in rows:
                    # Check common status column names
                    status = (row.get('Status', '') or row.get('status', '') or 
                            row.get('Result', '') or row.get('result', '') or
                            row.get('RESULT', '')).lower()
                    
                    if 'pass' in status or 'success' in status or 'ok' in status:
                        passed += 1
                    elif 'fail' in status or 'error' in status:
                        failed += 1
                
                if num_tests > 0:
                    total_tests += num_tests
                    total_passed += passed
                    total_failed += failed
                    
                    status_emoji = '✅' if failed == 0 else '❌'
                    target_results.append({
                        'Target': target_name,
                        'Total': num_tests,
                        'Passed': passed,
                        'Failed': failed,
                        'Status': f'{status_emoji}'
                    })
        except Exception as e:
            # If CSV parsing fails, just count the file
            target_name = csv_file.stem
            target_results.append({
                'Target': target_name,
                'Total': '-',
                'Passed': '-',
                'Failed': '-',
                'Status': '📋'
            })
    
    # Display overall statistics
    if total_tests > 0:
        pass_rate = (total_passed / total_tests * 100) if total_tests > 0 else 0
        output.append("#### Overall Statistics\n\n")
        output.append("| Metric | Value |\n")
        output.append("|--------|-------|\n")
        output.append(f"| Total Tests | {total_tests} |\n")
        output.append(f"| ✅ Passed | {total_passed} |\n")
        output.append(f"| ❌ Failed | {total_failed} |\n")
        output.append(f"| Pass Rate | {pass_rate:.1f}% |\n")
        output.append("\n")
    
    # Display per-target results
    if target_results:
        output.append("#### Test Targets\n\n")
        output.append("| Target | Total | Passed | Failed | Status |\n")
        output.append("|--------|-------|--------|--------|--------|\n")
        for result in target_results:
            output.append(f"| {result['Target']} | {result['Total']} | {result['Passed']} | {result['Failed']} | {result['Status']} |\n")
        output.append("\n")
    elif csv_files:
        output.append(f"**Test targets executed:** {len(csv_files)}\n\n")
    
    # Check for markdown summary files
    if md_files:
        output.append(f"_Note: {len(md_files)} detailed markdown report(s) available_\n\n")
    
    return ''.join(output)

def parse_doc_generation_summary():
    """Extract documentation generation summary"""
    # Look for documentation artifacts or summaries
    doc_files = list(Path('agent_reports').glob('**/doc_generation*.md'))
    
    # If no local artifacts, try fetching from latest run
    if not doc_files:
        doc_run_id = os.environ.get('DOC_RUN_ID', '')
        github_token = os.environ.get('GH_TOKEN', '')
        
        if doc_run_id and github_token:
            run_info = fetch_workflow_run_summary(doc_run_id, github_token)
            if run_info and run_info.get('conclusion') == 'success':
                return f"Latest documentation generation completed successfully.\n\nView details in [workflow run]({run_info.get('html_url', '')})\n\n"
        
        return "Documentation verification and generation completed. Check latest workflow run for details.\n\n"
    
    try:
        report_file = max(doc_files, key=os.path.getmtime)
        with open(report_file, 'r') as f:
            content = f.read()
        
        # Extract summary if available
        summary_match = re.search(r'## Summary(.+?)(?=##|\Z)', content, re.DOTALL)
        if summary_match:
            return summary_match.group(1).strip() + "\n\n"
        
        return "Documentation verification and generation completed\n\n"
    except Exception as e:
        return "Documentation verification and generation completed\n\n"

def parse_l1_summary_markdown():
    """Extract L1 test summary as Markdown"""
    l1_files = list(Path('agent_reports/l1_summary').glob('**/*.md'))
    
    if not l1_files:
        return "No L1 test results found in artifacts.\n\n"
    
    try:
        report_file = max(l1_files, key=os.path.getmtime)
        with open(report_file, 'r') as f:
            content = f.read()
        
        # Extract the table from the summary
        # Look for the component table
        table_match = re.search(r'(### 📊 L1 Test Summary.*?)(?=###|$)', content, re.DOTALL)
        if table_match:
            return table_match.group(1) + "\n"
        
        return "L1 tests executed. Check workflow artifacts for detailed results.\n\n"
    except Exception as e:
        return f"Error parsing L1 summary: {str(e)}\n\n"

def parse_l2_summary_markdown():
    """Extract L2 test summary as Markdown"""
    l2_files = list(Path('agent_reports/l2_summary').glob('**/*.md'))
    
    if not l2_files:
        return "No L2 test results found in artifacts.\n\n"
    
    try:
        report_file = max(l2_files, key=os.path.getmtime)
        with open(report_file, 'r') as f:
            content = f.read()
        
        # Extract the table from the summary
        # Look for the component table
        table_match = re.search(r'(### 📊 L2 Test Summary.*?)(?=###|$)', content, re.DOTALL)
        if table_match:
            return table_match.group(1) + "\n"
        
        return "L2 tests executed. Check workflow artifacts for detailed results.\n\n"
    except Exception as e:
        return f"Error parsing L2 summary: {str(e)}\n\n"

if __name__ == '__main__':
    import sys
    
    # Get tag name and workflow run IDs from environment
    tag_name = os.environ.get('TAG_NAME', 'unknown')
    pr_run_id = os.environ.get('PR_RUN_ID', '')
    codeql_run_id = os.environ.get('CODEQL_RUN_ID', '')
    doc_run_id = os.environ.get('DOC_RUN_ID', '')
    l3_run_id = os.environ.get('L3_RUN_ID', '')
    l3_report_run_id = os.environ.get('L3_REPORT_RUN_ID', '')
    github_server_url = os.environ.get('GITHUB_SERVER_URL', 'https://github.com')
    github_repository = os.environ.get('GITHUB_REPOSITORY', '')
    
    # Generate the complete summary
    print("## 📊 Daily Agent Workflow Summary\n")
    print(f"**Release Tag:** {tag_name}\n")
    print(f"**Date:** {datetime.now().strftime('%Y-%m-%d')}\n")
    print("\n---\n")
    
    # Display L1 Test Summary
    print("## 🧪 L1 Test Results\n")
    print(parse_l1_summary_markdown())
    
    # Display L2 Test Summary
    print("## 🧪 L2 Test Results\n")
    print(parse_l2_summary_markdown())
    
    # Note: L3 sections removed as they are displayed in separate jobs
    # - L3 Failure Analysis (6-Day Trend) - displayed in l3_failure_analysis job
    # - L3 Daily Test Results - displayed in l3_daily_summary job
    
    print("📦 **Full consolidated report available in workflow artifacts**\n")
