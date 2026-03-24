#!/usr/bin/env python3
"""
Parse agent report artifacts and generate HTML summary sections

Note: The 'html' module is imported locally in parse_l3_daily_results() function
to avoid naming conflict with the 'html' variable used throughout this file
for building HTML output strings.
"""

import os
import json
import re
import sys
import base64
from pathlib import Path

# Import shared L3 CSV utilities
from l3_csv_utils import parse_build_status, safe_int, is_build_failed

def extract_project_name_from_chart_filename(filename_stem, chart_prefix):
    """
    Extract project name from chart filename.
    
    Args:
        filename_stem: Filename without extension (e.g., 'target_summary_line_chart_YYYYMMDD_ProjectName')
        chart_prefix: Chart type prefix (e.g., 'target_summary_line_chart', 'target_daily_summary')
    
    Returns:
        Extracted project name
    
    Expected formats:
        - {chart_prefix}_{report_basename}_{sanitized_project}.png
        - Project name is everything after the last underscore before .png
        - Project names may contain underscores (e.g., Project_Name)
    """
    # Pattern: matches "{chart_prefix}_*_{project_name}" where project_name can contain anything
    pattern = f'{chart_prefix}_.*_(.+)$'
    match = re.search(pattern, filename_stem)
    if match:
        return match.group(1)
    else:
        # Fallback: use last part after underscore if pattern doesn't match
        parts = filename_stem.split('_')
        return parts[-1] if len(parts) > 1 else "Project"


def parse_pr_analysis_report():
    """Extract key information from PR analysis report"""
    pr_files = list(Path('agent_reports/pr_analysis').glob('**/*.md'))
    if not pr_files:
        return "<p>No PR analysis report found</p>"
    
    # Get the most recent report
    report_file = max(pr_files, key=os.path.getmtime)
    
    try:
        with open(report_file, 'r') as f:
            content = f.read()
        
        # Extract summary statistics
        html = '<div class="workflow-item">'
        html += '<p><strong>Workflow:</strong> Agent evo_mw release (PR Analysis)</p>'
        
        # Extract time period
        period_match = re.search(r'\*\*Analysis Period:\*\*\s*(.+)', content)
        if period_match:
            html += f'<p><strong>Period:</strong> {period_match.group(1)}</p>'
        
        # Look for PR count
        pr_match = re.search(r'\*\*Total PRs:\*\*\s*(\d+)', content)
        if pr_match:
            html += f'<p><strong>Total PRs Merged:</strong> {pr_match.group(1)}</p>'
        
        # Extract creator type breakdown
        creator_section = re.search(r'## Creator Type Breakdown(.+?)(?=##|\Z)', content, re.DOTALL)
        if creator_section:
            creator_data = re.findall(r'\*\*(.+?):\*\*\s*(\d+)\s*\((.+?)\)', creator_section.group(1))
            if creator_data:
                html += '<h4>PR Creator Type:</h4>'
                html += '<table><thead><tr><th>Type</th><th>Count</th><th>Percentage</th></tr></thead><tbody>'
                for creator_type, count, percentage in creator_data:
                    html += f'<tr><td>{creator_type}</td><td>{count}</td><td>{percentage}</td></tr>'
                html += '</tbody></table>'
        
        # Extract change type breakdown
        change_section = re.search(r'## Change Type Breakdown(.+?)(?=##|\Z)', content, re.DOTALL)
        if change_section:
            change_data = re.findall(r'\*\*(.+?):\*\*\s*(\d+)\s*\((.+?)\)', change_section.group(1))
            if change_data:
                html += '<h4>Change Type Distribution:</h4>'
                html += '<table><thead><tr><th>Type</th><th>Count</th><th>Percentage</th></tr></thead><tbody>'
                for change_type, count, percentage in change_data:
                    html += f'<tr><td>{change_type}</td><td>{count}</td><td>{percentage}</td></tr>'
                html += '</tbody></table>'
        
        # Extract categories if available
        categories = re.findall(r'###\s+(.+?)\s+\((\d+)\s+PRs?\)', content)
        if categories:
            html += '<h4>PR Categories:</h4><table><thead><tr><th>Category</th><th>Count</th></tr></thead><tbody>'
            for category, count in categories:
                html += f'<tr><td>{category}</td><td>{count}</td></tr>'
            html += '</tbody></table>'
        
        html += '</div>'
        return html
    except Exception as e:
        return f'<p>Error parsing PR analysis: {str(e)}</p>'

def parse_codeql_report():
    """Extract key information from CodeQL security report"""
    codeql_files = list(Path('agent_reports/codeql').glob('**/*.md'))
    if not codeql_files:
        return "<p>No CodeQL report found</p>"
    
    report_file = max(codeql_files, key=os.path.getmtime)
    
    try:
        with open(report_file, 'r') as f:
            content = f.read()
        
        html = '<div class="workflow-item">'
        html += '<p><strong>Workflow:</strong> Agent evo_mw release (CodeQL Analysis)</p>'
        
        # Extract alert counts by severity
        severity_pattern = r'\*\*(\w+):\*\*\s*(\d+)'
        matches = re.findall(severity_pattern, content)
        
        if matches:
            html += '<h4>Security Alerts by Severity:</h4>'
            html += '<table><thead><tr><th>Severity</th><th>Count</th></tr></thead><tbody>'
            for severity, count in matches:
                if severity in ['Critical', 'High', 'Medium', 'Low', 'Warning', 'Note']:
                    html += f'<tr><td>{severity}</td><td>{count}</td></tr>'
            html += '</tbody></table>'
        
        # Check if analysis was skipped
        if 'Analysis Skipped' in content:
            html += '<p><em>ℹ️ Analysis skipped - no source code changes detected</em></p>'
        
        html += '</div>'
        return html
    except Exception as e:
        return f'<p>Error parsing CodeQL report: {str(e)}</p>'

def parse_doc_verification_report():
    """Extract key information from documentation verification report"""
    doc_files = list(Path('agent_reports/doc_generation').glob('**/doc_summary_*.md'))
    if not doc_files:
        return "<p>No documentation verification report found</p>"
    
    report_file = max(doc_files, key=os.path.getmtime)
    
    try:
        with open(report_file, 'r') as f:
            content = f.read()
        
        html = '<div class="workflow-item">'
        html += '<p><strong>Workflow:</strong> agent_doc_generation</p>'
        
        # Extract PR counts
        prs_analyzed_match = re.search(r'Total PRs analyzed:\*\*\s*(\d+)', content)
        if prs_analyzed_match:
            html += f'<p><strong>PRs Analyzed:</strong> {prs_analyzed_match.group(1)}</p>'
        
        # Extract issues count
        issues_match = re.search(r'PRs with.*?issues:\*\*\s*(\d+)', content)
        if issues_match:
            issues_count = int(issues_match.group(1))
            if issues_count > 0:
                html += f'<p><strong>PRs Needing Attention:</strong> <span class="status-failure">{issues_count}</span></p>'
            else:
                html += f'<p><strong>PRs Needing Attention:</strong> <span class="status-success">0</span></p>'
        
        # Extract verified count
        verified_match = re.search(r'PRs verified:\*\*\s*(\d+)', content)
        if verified_match:
            html += f'<p><strong>PRs Verified:</strong> <span class="status-success">{verified_match.group(1)}</span></p>'
        
        # Check for action required message
        if '⚠️  ACTION REQUIRED' in content or 'ACTION REQUIRED' in content:
            action_match = re.search(r'(\d+)\s+PR\(s\)\s+need documentation attention', content)
            if action_match:
                html += f'<p><strong>⚠️ Action Required:</strong> {action_match.group(1)} PR(s) need documentation attention</p>'
        
        # Check for success message
        if '✅ All PRs have proper documentation' in content:
            html += '<p class="status-success">✅ All PRs have proper documentation</p>'
        
        html += '</div>'
        return html
    except Exception as e:
        return f'<p>Error parsing documentation report: {str(e)}</p>'

def parse_runner_cost_report():
    """Extract runner cost information from report"""
    try:
        # Look for runner cost report artifact
        report_files = list(Path('.').glob('**/runner_usage_report.md'))
        if not report_files:
            # Also check in agent_reports directory
            report_files = list(Path('agent_reports').glob('**/runner_usage_report.md'))
        
        if not report_files:
            return '<p>No runner cost report found</p>'
        
        report_file = max(report_files, key=os.path.getmtime)
        with open(report_file, 'r') as f:
            content = f.read()
        
        html = '<div class="workflow-item">'
        
        # Extract status from new format
        status_match = re.search(r'\*\*Status:\*\*\s*(.+)', content)
        if status_match:
            status_text = status_match.group(1).strip()
            if 'All Self-Hosted Runners' in status_text or 'Zero Cost' in status_text:
                html += '<p><strong>Status:</strong> <span class="status-success">✅ All self-hosted runners (zero cost)</span></p>'
            else:
                html += '<p><strong>Status:</strong> <span class="status-failure">⚠️ GitHub-hosted runners detected (costs money)</span></p>'
        
        # Extract workflow distribution table - more flexible regex
        workflow_section = re.search(r'### Workflow Distribution(.+?)(?:###|##|$)', content, re.DOTALL)
        if workflow_section:
            # Extract all table rows
            table_rows = re.findall(r'\|\s*([^|]+)\s*\|\s*(\d+)\s*\|\s*(\d+)%\s*\|\s*([^|]+)\s*\|', workflow_section.group(1))
            if table_rows:
                html += '<h4>Workflow Distribution:</h4>'
                html += '<table><thead><tr><th>Runner Type</th><th>Count</th><th>%</th><th>Cost Status</th></tr></thead><tbody>'
                
                for runner_type, count, percent, cost_status in table_rows:
                    runner_type = runner_type.strip()
                    cost_status = cost_status.strip()
                    if '**' in runner_type:  # Total row
                        html += f'<tr style="font-weight: bold;"><td>{runner_type.replace("**", "")}</td><td>{count}</td><td>{percent}%</td><td>-</td></tr>'
                    else:
                        status_class = 'status-success' if '✅' in cost_status else 'status-failure'
                        html += f'<tr><td>{runner_type}</td><td>{count}</td><td>{percent}%</td><td class="{status_class}">{cost_status}</td></tr>'
                
                html += '</tbody></table>'
        
        # Extract runner group distribution - more flexible regex
        group_section = re.search(r'### Self-Hosted Runner Groups(.+?)(?:###|##|$)', content, re.DOTALL)
        if group_section:
            group_rows = re.findall(r'\|\s*([^|]+)\s*\|\s*(\d+)\s*\|\s*([^|]+)\s*\|', group_section.group(1))
            # Filter out header row
            group_rows = [(g, w, p) for g, w, p in group_rows if not ('Runner Group' in g or ':-' in g)]
            if group_rows:
                html += '<h4>Self-Hosted Runner Groups:</h4>'
                html += '<table><thead><tr><th>Runner Group</th><th>Workflows</th><th>Purpose</th></tr></thead><tbody>'
                
                for group, workflows, purpose in group_rows:
                    html += f'<tr><td>{group.strip()}</td><td>{workflows}</td><td>{purpose.strip()}</td></tr>'
                
                html += '</tbody></table>'
        
        # Extract cost analysis table - more flexible regex
        cost_section = re.search(r'## 💰 Cost Analysis(.+?)(?:##|$)', content, re.DOTALL)
        if cost_section:
            cost_rows = re.findall(r'\|\s*([^|]+)\s*\|\s*([^|]+)\s*\|', cost_section.group(1))
            # Filter out header and separator rows
            cost_rows = [(m, v) for m, v in cost_rows if not ('Metric' in m or ':-' in m)]
            if cost_rows:
                html += '<h4>Cost Analysis:</h4>'
                html += '<table><thead><tr><th>Metric</th><th>Value</th></tr></thead><tbody>'
                
                for metric, value in cost_rows:
                    metric = metric.strip()
                    value = value.strip()
                    if 'Status' in metric:
                        status_class = 'status-success' if '✅' in value else 'status-failure'
                        html += f'<tr><td>{metric}</td><td class="{status_class}">{value}</td></tr>'
                    elif '**' in metric or '**' in value:
                        html += f'<tr style="font-weight: bold;"><td>{metric.replace("**", "")}</td><td>{value.replace("**", "")}</td></tr>'
                    else:
                        html += f'<tr><td>{metric}</td><td>{value}</td></tr>'
                
                html += '</tbody></table>'
        
        html += '</div>'
        return html
    except Exception as e:
        return f'<p>Error parsing runner cost report: {str(e)}</p>'

def parse_storage_cost_report():
    """Extract storage cost information from report"""
    try:
        # Look for storage cost report artifact
        report_files = list(Path('.').glob('**/storage_usage_report.md'))
        if not report_files:
            # Also check in agent_reports directory
            report_files = list(Path('agent_reports').glob('**/storage_usage_report.md'))
        
        if not report_files:
            return '<p>No storage cost report found</p>'
        
        report_file = max(report_files, key=os.path.getmtime)
        with open(report_file, 'r') as f:
            content = f.read()
        
        html = '<div class="workflow-item">'
        
        # Extract status from new format - more flexible regex
        status_match = re.search(r'## 📊 Storage Summary.+?\*\*Status:\*\*\s*(\w+)', content, re.DOTALL)
        if status_match:
            status = status_match.group(1).upper()
            if status == 'OK':
                html += '<p><strong>Status:</strong> <span class="status-success">✅ Normal storage usage</span></p>'
            elif status == 'WARNING':
                html += '<p><strong>Status:</strong> <span class="status-pending">⚠️ Elevated storage usage</span></p>'
            elif status == 'CRITICAL':
                html += '<p><strong>Status:</strong> <span class="status-failure">🔴 Critical storage usage - cleanup needed</span></p>'
        
        # Extract storage summary table - more flexible regex
        summary_section = re.search(r'## 📊 Storage Summary(.+?)(?:###|##|$)', content, re.DOTALL)
        if summary_section:
            summary_rows = re.findall(r'\|\s*([^|]+)\s*\|\s*([^|]+)\s*\|\s*([^|]+)\s*\|', summary_section.group(1))
            # Filter out header and separator rows
            summary_rows = [(m, v, t) for m, v, t in summary_rows if not ('Metric' in m or ':-' in m)]
            if summary_rows:
                html += '<h4>Storage Summary:</h4>'
                html += '<table><thead><tr><th>Metric</th><th>Value</th><th>Threshold</th></tr></thead><tbody>'
                
                for metric, value, threshold in summary_rows:
                    html += f'<tr><td>{metric.strip()}</td><td>{value.strip()}</td><td>{threshold.strip()}</td></tr>'
                
                html += '</tbody></table>'
        
        # Extract artifacts by age table - more flexible regex
        age_section = re.search(r'### Artifacts by Age(.+?)(?:###|##|$)', content, re.DOTALL)
        if age_section:
            age_rows = re.findall(r'\|\s*([^|]+)\s*\|\s*(\d+)\s*\|\s*([\d.]+)\s*\|\s*([\d.]+)%\s*\|', age_section.group(1))
            if age_rows:
                html += '<h4>Artifacts by Age:</h4>'
                html += '<table><thead><tr><th>Age Range</th><th>Count</th><th>Size (GB)</th><th>% of Total</th></tr></thead><tbody>'
                
                for age_range, count, size_gb, percent in age_rows:
                    html += f'<tr><td>{age_range.strip()}</td><td>{count}</td><td>{size_gb} GB</td><td>{percent}%</td></tr>'
                
                html += '</tbody></table>'
        
        # Extract cost analysis table - more flexible regex
        cost_section = re.search(r'## 💰 Cost Analysis(.+?)(?:_Based on|##|$)', content, re.DOTALL)
        if cost_section:
            cost_rows = re.findall(r'\|\s*([^|]+)\s*\|\s*\$?([\d.]+)\s*\|', cost_section.group(1))
            # Filter out header and separator rows
            cost_rows = [(p, c) for p, c in cost_rows if not ('Period' in p or ':-' in p)]
            if cost_rows:
                html += '<h4>Cost Estimates:</h4>'
                html += '<table><thead><tr><th>Period</th><th>Estimated Cost</th></tr></thead><tbody>'
                
                for period, cost in cost_rows:
                    html += f'<tr><td>{period.strip()}</td><td>${cost}</td></tr>'
                
                html += '</tbody></table>'
                html += '<p style="font-size: 0.9em; color: #666;"><em>Based on $0.008 per GB per day (~$0.25/GB/month)</em></p>'
        
        # Extract retention policy table - more flexible regex
        retention_section = re.search(r'## 🔄 Retention Policy(.+?)(?:✅|⚠️|🔴|##|$)', content, re.DOTALL)
        if retention_section:
            retention_rows = re.findall(r'\|\s*([^|]+)\s*\|\s*(\d+)\s*\|\s*([^|]+)\s*\|', retention_section.group(1))
            # Filter out header and separator rows
            retention_rows = [(p, d, s) for p, d, s in retention_rows if not ('Policy' in p or ':-' in p)]
            if retention_rows:
                html += '<h4>Retention Policy:</h4>'
                html += '<table><thead><tr><th>Policy</th><th>Days</th><th>Status</th></tr></thead><tbody>'
                
                for policy, days, status in retention_rows:
                    html += f'<tr><td>{policy.strip()}</td><td>{days}</td><td>{status.strip()}</td></tr>'
                
                html += '</tbody></table>'
        
        # Extract cleanup requirements if any - more flexible regex
        cleanup_section = re.search(r'### 🔴 Cleanup Required(.+?)(?:###|##|$)', content, re.DOTALL)
        if cleanup_section:
            cleanup_rows = re.findall(r'\|\s*([^|]+)\s*\|\s*(\d+)\s*\|\s*([^|]+)\s*\|\s*([^|]+)\s*\|', cleanup_section.group(1))
            # Filter out header and separator rows
            cleanup_rows = [(i, c, s, a) for i, c, s, a in cleanup_rows if not ('Issue' in i or ':-' in i)]
            if cleanup_rows:
                html += '<h4 style="color: #dc3545;">⚠️ Cleanup Required:</h4>'
                html += '<table><thead><tr><th>Issue</th><th>Count</th><th>Size</th><th>Action</th></tr></thead><tbody>'
                
                for issue, count, size, action in cleanup_rows:
                    html += f'<tr><td>{issue.strip()}</td><td>{count}</td><td>{size.strip()}</td><td>{action.strip()}</td></tr>'
                
                html += '</tbody></table>'
        
        html += '</div>'
        return html
    except Exception as e:
        return f'<p>Error parsing storage cost report: {str(e)}</p>'

def parse_l1_summary():
    """Extract L1 test summary from artifacts"""
    l1_files = list(Path('agent_reports/l1_summary').glob('**/*.md'))
    
    if not l1_files:
        return '<p>No L1 test results found in artifacts.</p>'
    
    try:
        report_file = max(l1_files, key=os.path.getmtime)
        with open(report_file, 'r') as f:
            content = f.read()
        
        # Extract the table from the markdown summary
        # Convert markdown table to HTML
        html = '<div class="test-summary">\n'
        
        # Look for the component table
        table_match = re.search(r'\| Component \| Passed \| Failed \| Skipped \| Total LoC \| Lines Covered \| Coverage % \|(.+?)(?=\n\n|$)', content, re.DOTALL)
        if table_match:
            html += '<table>\n'
            html += '<thead>\n'
            html += '<tr><th>Component</th><th>Passed</th><th>Failed</th><th>Skipped</th><th>Total LoC</th><th>Lines Covered</th><th>Coverage %</th></tr>\n'
            html += '</thead>\n<tbody>\n'
            
            # Parse table rows
            rows = table_match.group(1).strip().split('\n')
            for row in rows:
                if '|' in row and not row.strip().startswith('|---'):
                    cells = [cell.strip() for cell in row.split('|')[1:-1]]
                    if len(cells) >= 7:
                        # Check if this is the Total row
                        if '**Total**' in cells[0] or '**' in cells[0]:
                            html += '<tr style="font-weight: bold; background-color: #f0f0f0;">\n'
                            cells = [cell.replace('**', '') for cell in cells]
                        else:
                            html += '<tr>\n'
                        for cell in cells:
                            html += f'<td>{cell}</td>'
                        html += '</tr>\n'
            
            html += '</tbody>\n</table>\n'
        else:
            html += '<p>L1 tests executed. Check workflow artifacts for detailed results.</p>\n'
        
        html += '</div>\n'
        return html
    except Exception as e:
        return f'<p>Error parsing L1 summary: {str(e)}</p>'

def parse_l2_summary():
    """Extract L2 test summary from artifacts"""
    l2_files = list(Path('agent_reports/l2_summary').glob('**/*.md'))
    
    if not l2_files:
        return '<p>No L2 test results found in artifacts.</p>'
    
    try:
        report_file = max(l2_files, key=os.path.getmtime)
        with open(report_file, 'r') as f:
            content = f.read()
        
        # Extract the table from the markdown summary
        # Convert markdown table to HTML
        html = '<div class="test-summary">\n'
        
        # Look for the component table
        table_match = re.search(r'\| Component \| Passed \| Failed \| Skipped \| Total \| Total Lines \| Covered Lines \| Coverage % \| Status \|(.+?)(?=\n\n|$)', content, re.DOTALL)
        if table_match:
            html += '<table>\n'
            html += '<thead>\n'
            html += '<tr><th>Component</th><th>Passed</th><th>Failed</th><th>Skipped</th><th>Total</th><th>Total Lines</th><th>Covered Lines</th><th>Coverage %</th><th>Status</th></tr>\n'
            html += '</thead>\n<tbody>\n'
            
            # Parse table rows
            rows = table_match.group(1).strip().split('\n')
            for row in rows:
                if '|' in row and not row.strip().startswith('|---'):
                    cells = [cell.strip() for cell in row.split('|')[1:-1]]
                    if len(cells) >= 9:
                        # Check if this is the Total row
                        if '**Total**' in cells[0] or '**' in cells[0]:
                            html += '<tr style="font-weight: bold; background-color: #f0f0f0;">\n'
                            cells = [cell.replace('**', '') for cell in cells]
                        else:
                            html += '<tr>\n'
                        for cell in cells:
                            html += f'<td>{cell}</td>'
                        html += '</tr>\n'
            
            html += '</tbody>\n</table>\n'
        else:
            html += '<p>L2 tests executed. Check workflow artifacts for detailed results.</p>\n'
        
        html += '</div>\n'
        return html
    except Exception as e:
        return f'<p>Error parsing L2 summary: {str(e)}</p>'

def parse_l3_failure_report():
    """Extract key information from L3 failure analysis"""
    # Check for status file first (indicates L3 failure analysis not available)
    status_file = Path('agent_reports/l3_report/l3_status.txt')
    
    if status_file.exists():
        try:
            with open(status_file, 'r') as f:
                status_content = f.read()
            
            # Escape HTML to prevent XSS vulnerabilities
            import html as html_escape
            escaped_content = html_escape.escape(status_content)
            
            html = '<div class="workflow-item">'
            html += '<p><strong>Workflow:</strong> Agent evo_mw release (L3 Failure Analysis)</p>'
            html += '<h4 style="color: #f39c12;">⚠️ L3 Failure Analysis Not Available</h4>'
            html += '<div style="background: #fff3cd; border: 1px solid #ffc107; padding: 15px; border-radius: 5px; margin: 10px 0;">'
            html += '<pre style="margin: 0; white-space: pre-wrap; font-family: monospace;">'
            html += escaped_content
            html += '</pre>'
            html += '</div>'
            html += '<p><em>L3 failure analysis will be available after the scheduled overnight run completes.</em></p>'
            html += '</div>'
            return html
        except Exception as e:
            # Log error and fall through to check for actual results
            print(f"Warning: Failed to read L3 failure analysis status file: {e}", file=sys.stderr)
    
    # Look for markdown reports
    l3_files = list(Path('agent_reports/l3_report').glob('**/l3_failure_report_*.md'))
    if not l3_files:
        html = '<div class="workflow-item">'
        html += '<p><strong>Workflow:</strong> Agent evo_mw release (L3 Failure Analysis)</p>'
        html += '<h4 style="color: #e74c3c;">❌ No L3 Failure Analysis Results</h4>'
        html += '<p>No L3 failure analysis report found. This may indicate:</p>'
        html += '<ul>'
        html += '<li>L3 failure analysis step has not run yet</li>'
        html += '<li>L3 failure analysis step failed before generating artifacts</li>'
        html += '<li>Artifacts expired or were not uploaded</li>'
        html += '</ul>'
        html += '</div>'
        return html
    
    report_file = max(l3_files, key=os.path.getmtime)
    
    try:
        with open(report_file, 'r') as f:
            content = f.read()
        
        html = '<div class="workflow-item">'
        html += '<p><strong>Workflow:</strong> Agent evo_mw release (L3 Failure Analysis)</p>'
        
        # Extract failure counts
        continuous_match = re.search(r'Continuous Failures:\*\*\s*(\d+)', content)
        intermittent_match = re.search(r'Intermittent Failures:\*\*\s*(\d+)', content)
        
        if continuous_match or intermittent_match:
            html += '<h4>Failure Summary (10-Day Trend):</h4><table><thead><tr><th>Type</th><th>Count</th></tr></thead><tbody>'
            if continuous_match:
                html += f'<tr><td>Continuous Failures</td><td class="status-failure">{continuous_match.group(1)}</td></tr>'
            if intermittent_match:
                html += f'<tr><td>Intermittent Failures</td><td class="status-pending">{intermittent_match.group(1)}</td></tr>'
            html += '</tbody></table>'
        
        # Extract and display PROJECT SUMMARY TABLE
        project_summary_match = re.search(
            r'## PROJECT SUMMARY TABLE\s*\n\s*\n(.*?)\n\s*\n',
            content,
            re.DOTALL
        )
        if project_summary_match:
            table_content = project_summary_match.group(1)
            # Parse markdown table and convert to HTML
            lines = [line.strip() for line in table_content.split('\n') if line.strip()]
            if len(lines) >= 2:
                html += '<h4>PROJECT SUMMARY TABLE:</h4>'
                html += '<table><thead>'
                # Parse header
                header = lines[0].split('|')[1:-1]  # Skip first and last empty elements
                html += '<tr>'
                for col in header:
                    html += f'<th>{col.strip()}</th>'
                html += '</tr></thead><tbody>'
                # Skip separator line (lines[1]) and parse data rows
                for row_line in lines[2:]:
                    cells = row_line.split('|')[1:-1]  # Skip first and last empty elements
                    html += '<tr>'
                    for cell in cells:
                        cell_text = cell.strip()
                        # Check if cell contains bold markers
                        if cell_text.startswith('**') and cell_text.endswith('**'):
                            html += f'<td><strong>{cell_text[2:-2]}</strong></td>'
                        else:
                            html += f'<td>{cell_text}</td>'
                    html += '</tr>'
                html += '</tbody></table>'
        
        # CHART ORDER: Updated based on requirements
        # After workflow details, show:
        # 1. PROJECT SUMMARY TABLE (extracted above)
        # 2. Test Failure trend for projects (renamed from "Failure Type Bar Chart")
        # 3. Test Failure Ranking Chart
        # 4. Target-wise Failure Type Analysis Bar Chart
        # Then: Project-specific sections (Tataplay, Bein, Airtel, Bein-c)
        # Each project section contains:
        #   - Sanity Test Matrix
        #   - Target Summary Line Chart
        #   - Target Pass Count Trend Line Chart
        
        # First, collect all chart files by type
        sanity_matrix_png_files = list(Path('agent_reports/l3_report').glob('**/sanity_test_matrix_*.png'))
        target_summary_png_files = list(Path('agent_reports/l3_report').glob('**/target_summary_line_chart_*.png'))
        target_pass_count_png_files = list(Path('agent_reports/l3_report').glob('**/target_pass_count_line_chart_*.png'))
        
        # Build a dictionary mapping project names to their chart files
        project_charts = {}
        
        # Process sanity matrix files
        for sanity_file in sanity_matrix_png_files:
            project_name = extract_project_name_from_chart_filename(
                sanity_file.stem, 'sanity_test_matrix'
            )
            if project_name not in project_charts:
                project_charts[project_name] = {}
            project_charts[project_name]['sanity_matrix'] = sanity_file
        
        # Process target summary files
        for target_summary_file in target_summary_png_files:
            project_name = extract_project_name_from_chart_filename(
                target_summary_file.stem, 'target_summary_line_chart'
            )
            if project_name not in project_charts:
                project_charts[project_name] = {}
            # If there's already a file for this project, keep the newer one (by modification time)
            if 'target_summary' in project_charts[project_name]:
                existing_file = project_charts[project_name]['target_summary']
                try:
                    if os.path.getmtime(target_summary_file) > os.path.getmtime(existing_file):
                        project_charts[project_name]['target_summary'] = target_summary_file
                except OSError as e:
                    print(f"⚠️  Warning: Could not compare file times for {target_summary_file.name}: {e}", file=sys.stderr)
                    # Keep the existing file if we can't compare times
            else:
                project_charts[project_name]['target_summary'] = target_summary_file
        
        # Process target pass count files
        for target_pass_count_file in target_pass_count_png_files:
            project_name = extract_project_name_from_chart_filename(
                target_pass_count_file.stem, 'target_pass_count_line_chart'
            )
            if project_name not in project_charts:
                project_charts[project_name] = {}
            project_charts[project_name]['target_pass_count'] = target_pass_count_file
        
        print(f"Debug: Found project charts for: {list(project_charts.keys())}", file=sys.stderr)
        
        # Step 1: Display summary charts (not project-specific)
        # Display in order: 1. Test Failure trend for projects, 2. Test Failure Ranking Chart, 3. Target-wise Failure Type Analysis
        
        # 1. Test Failure trend for projects (renamed from "Failure Type Bar Chart")
        failure_type_png_files = list(Path('agent_reports/l3_report').glob('**/failure_type_bar_chart_*.png'))
        if failure_type_png_files:
            # Use the most recent PNG file
            # Pre-compute stat to avoid multiple stat() calls during max() comparison
            failure_png_file = max(failure_type_png_files, key=lambda p: p.stat().st_mtime if p.exists() else 0)
            try:
                # Read PNG file and encode as base64 for inline embedding
                with open(failure_png_file, 'rb') as img_file:
                    img_data = img_file.read()
                    img_base64 = base64.b64encode(img_data).decode('utf-8')
                
                # Embed the image inline in HTML
                html += '<h4>Test Failure trend for projects:</h4>'
                html += '<div style="margin: 20px 0; text-align: center;">'
                html += (
                    f'<img src="data:image/png;base64,{img_base64}" '
                    'alt="Test Failure trend for projects" '
                    'style="max-width: 100%; height: auto; border: 1px solid #ddd; border-radius: 4px; padding: 5px;" />'
                )
                html += '</div>'
                print(f"Successfully embedded Test Failure trend for projects chart from {failure_png_file.name}", file=sys.stderr)
            except Exception as e:
                print(f"Warning: Failed to embed Test Failure trend for projects chart: {e}", file=sys.stderr)
        else:
            print("Info: No Test Failure trend for projects chart PNG file found in artifacts", file=sys.stderr)
        
        # 2. Test Failure Ranking chart PNG file
        ranking_png_files = list(Path('agent_reports/l3_report').glob('**/test_failure_ranking_chart_*.png'))
        if ranking_png_files:
            # Use the most recent PNG file
            # Pre-compute stat to avoid multiple stat() calls during max() comparison
            ranking_png_file = max(ranking_png_files, key=lambda p: p.stat().st_mtime if p.exists() else 0)
            try:
                # Read PNG file and encode as base64 for inline embedding
                with open(ranking_png_file, 'rb') as img_file:
                    img_data = img_file.read()
                    img_base64 = base64.b64encode(img_data).decode('utf-8')
                
                # Embed the image inline in HTML
                html += '<h4>Test Failure Ranking Chart:</h4>'
                html += '<div style="margin: 20px 0; text-align: center;">'
                html += (
                    f'<img src="data:image/png;base64,{img_base64}" '
                    'alt="Test Failure Ranking Chart" '
                    'style="max-width: 100%; height: auto; border: 1px solid #ddd; border-radius: 4px; padding: 5px;" />'
                )
                html += '</div>'
                print(f"Successfully embedded Test Failure Ranking chart from {ranking_png_file.name}", file=sys.stderr)
            except Exception as e:
                print(f"Warning: Failed to embed Test Failure Ranking chart: {e}", file=sys.stderr)
        else:
            print("Info: No Test Failure Ranking chart PNG file found in artifacts", file=sys.stderr)
        
        # 3. Target Failure Type bar chart PNG file
        target_failure_type_png_files = list(Path('agent_reports/l3_report').glob('**/target_failure_type_bar_chart_*.png'))
        if target_failure_type_png_files:
            # Use the most recent PNG file
            target_failure_type_png_file = max(target_failure_type_png_files, key=lambda p: p.stat().st_mtime if p.exists() else 0)
            try:
                # Read PNG file and encode as base64 for inline embedding
                with open(target_failure_type_png_file, 'rb') as img_file:
                    img_data = img_file.read()
                    img_base64 = base64.b64encode(img_data).decode('utf-8')
                
                # Embed the image inline in HTML
                html += '<h4>Target-wise Failure Type Analysis Bar Chart:</h4>'
                html += '<div style="margin: 20px 0; text-align: center;">'
                html += (
                    f'<img src="data:image/png;base64,{img_base64}" '
                    'alt="Target Failure Type Bar Chart" '
                    'style="max-width: 100%; height: auto; border: 1px solid #ddd; border-radius: 4px; padding: 5px;" />'
                )
                html += '</div>'
                print(f"Successfully embedded Target Failure Type bar chart from {target_failure_type_png_file.name}", file=sys.stderr)
            except Exception as e:
                print(f"Warning: Failed to embed Target Failure Type bar chart: {e}", file=sys.stderr)
        else:
            print("Info: No Target Failure Type bar chart PNG file found in artifacts", file=sys.stderr)
        
        # Step 2: Display project-specific sections
        # Projects should be displayed in order: Tataplay, Bein, Airtel, Bein-c
        project_order = ['Tataplay', 'Bein', 'Airtel', 'Bein-c']
        
        # Helper function to embed a chart image
        def embed_chart_image(png_file, project_name, chart_type, alt_text, style_override=None):
            """Embed a chart image with base64 encoding"""
            try:
                with open(png_file, 'rb') as img_file:
                    img_data = img_file.read()
                    img_base64 = base64.b64encode(img_data).decode('utf-8')
                
                img_style = style_override if style_override else 'max-width: 100%; height: auto; border: 1px solid #ddd; border-radius: 4px; padding: 5px;'
                
                chart_html = '<div style="margin: 20px 0; text-align: center; page-break-inside: avoid;">'
                chart_html += (
                    f'<img src="data:image/png;base64,{img_base64}" '
                    f'alt="{alt_text}" '
                    f'style="{img_style}" />'
                )
                chart_html += '</div>'
                return chart_html
            except Exception as e:
                print(f"Warning: Failed to embed {chart_type} chart for {project_name}: {e}", file=sys.stderr)
                return f'<p style="color: red;">Failed to load {chart_type} chart</p>'
        
        # Process each project in order
        for project_name in project_order:
            if project_name in project_charts:
                charts = project_charts[project_name]
                
                # Add project section header with page break before
                html += f'<div style="page-break-before: always; margin-top: 40px;">'
                html += f'<h3 style="color: #2c3e50; border-bottom: 3px solid #3498db; padding-bottom: 10px;">📊 {project_name} Project</h3>'
                
                # 1. Sanity Test Matrix
                if 'sanity_matrix' in charts:
                    html += '<h4 style="margin-top: 30px;">Sanity Test Matrix</h4>'
                    html += '<p><strong>Sanity Requirement:</strong> 277 tests | <strong>Can_automate:</strong> 157 tests</p>'
                    html += '<p>This chart shows the relationship between sanity requirements (yellow line), can_automate count (purple line), total enabled from baseline (blue line), passed tests on that day (green line), and failed tests on that day (red line).</p>'
                    html += embed_chart_image(
                        charts['sanity_matrix'], 
                        project_name, 
                        'Sanity Test Matrix',
                        f'{project_name} Sanity Test Matrix'
                    )
                    print(f"✅ Embedded Sanity Test Matrix for {project_name}", file=sys.stderr)
                
                # 2. Target Summary Line Chart (with page break for full width)
                if 'target_summary' in charts:
                    html += '<div style="page-break-before: always;">'
                    html += '<h4 style="margin-top: 30px;">Target Summary Line Chart</h4>'
                    html += '<p>Daily test count trends showing Total (blue), Can Automate (purple), Test Enabled (yellow), Pass (green), and Fail (red) counts over the analysis period.</p>'
                    html += embed_chart_image(
                        charts['target_summary'], 
                        project_name, 
                        'Target Summary Line Chart',
                        f'{project_name} Target Summary Line Chart',
                        'width: 100%; height: auto; border: 1px solid #ddd; border-radius: 4px; padding: 5px;'
                    )
                    html += '</div>'
                    print(f"✅ Embedded Target Summary Line Chart for {project_name}", file=sys.stderr)
                
                # 3. Target Pass Count Trend Line Chart
                if 'target_pass_count' in charts:
                    html += '<div style="page-break-before: always;">'
                    html += '<h4 style="margin-top: 30px;">Target Pass Count Trend Line Chart</h4>'
                    html += '<p>Daily pass count trends for all targets. Each line represents one target showing pass counts only.</p>'
                    html += embed_chart_image(
                        charts['target_pass_count'], 
                        project_name, 
                        'Target Pass Count Trend Line Chart',
                        f'{project_name} Target Pass Count Trend Line Chart',
                        'width: 100%; height: auto; border: 1px solid #ddd; border-radius: 4px; padding: 5px;'
                    )
                    html += '</div>'
                    print(f"✅ Embedded Target Pass Count Line Chart for {project_name}", file=sys.stderr)
                
                html += '</div>'  # Close project section
            else:
                print(f"⚠️ Warning: No charts found for project {project_name}", file=sys.stderr)
        
        # Check for any projects not in the standard order
        for project_name in sorted(project_charts.keys()):
            if project_name not in project_order:
                print(f"⚠️ Warning: Found charts for unlisted project: {project_name}", file=sys.stderr)
                charts = project_charts[project_name]
                
                # Add project section for unlisted project
                html += f'<div style="page-break-before: always; margin-top: 40px;">'
                html += f'<h3 style="color: #2c3e50; border-bottom: 3px solid #3498db; padding-bottom: 10px;">📊 {project_name} Project</h3>'
                
                if 'sanity_matrix' in charts:
                    html += '<h4 style="margin-top: 30px;">Sanity Test Matrix</h4>'
                    html += embed_chart_image(
                        charts['sanity_matrix'], 
                        project_name, 
                        'Sanity Test Matrix',
                        f'{project_name} Sanity Test Matrix'
                    )
                
                if 'target_summary' in charts:
                    html += '<div style="page-break-before: always;">'
                    html += '<h4 style="margin-top: 30px;">Target Summary Line Chart</h4>'
                    html += embed_chart_image(
                        charts['target_summary'], 
                        project_name, 
                        'Target Summary Line Chart',
                        f'{project_name} Target Summary Line Chart',
                        'width: 100%; height: auto; border: 1px solid #ddd; border-radius: 4px; padding: 5px;'
                    )
                    html += '</div>'
                
                if 'target_pass_count' in charts:
                    html += '<div style="page-break-before: always;">'
                    html += '<h4 style="margin-top: 30px;">Target Pass Count Trend Line Chart</h4>'
                    html += embed_chart_image(
                        charts['target_pass_count'], 
                        project_name, 
                        'Target Pass Count Trend Line Chart',
                        f'{project_name} Target Pass Count Trend Line Chart',
                        'width: 100%; height: auto; border: 1px solid #ddd; border-radius: 4px; padding: 5px;'
                    )
                    html += '</div>'
                
                html += '</div>'
        

        html += '</div>'
        return html
    except Exception as e:
        return f'<p>Error parsing L3 failure report: {str(e)}</p>'

def parse_l3_daily_results():
    """
    Extract key information from L3 daily run results.
    This section should contain ALL tables present in the "Consolidated L3 Test Summary" section,
    including:
    1. Overall statistics
    2. Summary by Project table
    3. Summary by Target Type table
    4. Detailed Results table
    """
    # Check for status file first (indicates L3 results not available)
    status_file = Path('agent_reports/l3_daily/l3_status.txt')
    
    if status_file.exists():
        try:
            with open(status_file, 'r') as f:
                status_content = f.read()
            
            # Escape HTML to prevent XSS vulnerabilities
            import html as html_escape
            escaped_content = html_escape.escape(status_content)
            
            html = '<div class="workflow-item">'
            html += '<p><strong>Workflow:</strong> L3_DailyRun</p>'
            html += '<h4 style="color: #f39c12;">⚠️ L3 Daily Test Results Not Available</h4>'
            html += '<div style="background: #fff3cd; border: 1px solid #ffc107; padding: 15px; border-radius: 5px; margin: 10px 0;">'
            html += '<pre style="margin: 0; white-space: pre-wrap; font-family: monospace;">'
            html += escaped_content
            html += '</pre>'
            html += '</div>'
            html += '<p><em>L3 test results will be available after the scheduled overnight run completes.</em></p>'
            html += '</div>'
            return html
        except Exception as e:
            # Log error and fall through to check for actual results
            print(f"Warning: Failed to read L3 status file: {e}", file=sys.stderr)
    
    # Look for CSV summaries and markdown reports
    csv_files = list(Path('agent_reports/l3_daily').glob('**/*.csv'))
    md_files = list(Path('agent_reports/l3_daily').glob('**/*.md'))
    
    if not csv_files and not md_files:
        html = '<div class="workflow-item">'
        html += '<p><strong>Workflow:</strong> L3_DailyRun</p>'
        html += '<h4 style="color: #e74c3c;">❌ No L3 Daily Test Results</h4>'
        html += '<p>No L3 daily test results found. This may indicate:</p>'
        html += '<ul>'
        html += '<li>L3_DailyRun workflow has not run yet</li>'
        html += '<li>L3_DailyRun workflow failed before generating artifacts</li>'
        html += '<li>Artifacts expired or were not uploaded</li>'
        html += '</ul>'
        html += '</div>'
        return html
    
    html = '<div class="workflow-item">'
    html += '<p><strong>Workflow:</strong> L3_DailyRun</p>'
    
    # Build comprehensive tables matching the Consolidated L3 Test Summary structure
    try:
        import csv
        from collections import defaultdict
        
        # Aggregate data structures (matching consolidate_reports.py logic)
        all_rows = []
        total_tests = 0
        total_passed = 0
        total_failed = 0
        
        # Read all CSV files and aggregate
        for csv_file in csv_files:
            try:
                with open(csv_file, 'r') as f:
                    reader = csv.DictReader(f)
                    rows = list(reader)
                    
                    for row in rows:
                        # Skip total rows or invalid rows
                        if 'Total' in row.get('Target Name', '') or not row.get('Target Name'):
                            continue
                        
                        # Read columns using safe_int from shared utils
                        total = safe_int(row.get('Total', '0'))
                        failed = safe_int(row.get('Failed', '0'))
                        
                        # Calculate passed
                        if 'Passed' in row:
                            passed = safe_int(row.get('Passed', '0'))
                        else:
                            passed = max(0, total - failed)
                        
                        if total > 0:
                            total_tests += total
                            total_passed += passed
                            total_failed += failed
                            
                            all_rows.append({
                                'Project': row.get('Project', 'Unknown'),
                                'Target Type': row.get('Target Type', 'Unknown'),
                                'Target Name': row.get('Target Name', ''),
                                'Build': row.get('Build', '-'),
                                'Test': row.get('Test', '-'),
                                'Total': total,
                                'Passed': passed,
                                'Failed': failed,
                                'Failure Details': row.get('Failure Details', '-')
                            })
            except Exception as e:
                print(f"Warning: Could not process CSV file {csv_file}: {e}", file=sys.stderr)
        
        if not all_rows:
            html += '<p>No test data found in CSV files.</p></div>'
            return html
        
        # Calculate aggregations by project
        agg_by_project = defaultdict(lambda: {'targets': 0, 'Total': 0, 'Passed': 0, 'Failed': 0})
        agg_by_project_type = defaultdict(lambda: defaultdict(lambda: {'targets': 0, 'Total': 0, 'Passed': 0, 'Failed': 0}))
        
        for row in all_rows:
            project = row['Project']
            target_type = row['Target Type']
            
            agg_by_project[project]['targets'] += 1
            agg_by_project[project]['Total'] += row['Total']
            agg_by_project[project]['Passed'] += row['Passed']
            agg_by_project[project]['Failed'] += row['Failed']
            
            agg_by_project_type[project][target_type]['targets'] += 1
            agg_by_project_type[project][target_type]['Total'] += row['Total']
            agg_by_project_type[project][target_type]['Passed'] += row['Passed']
            agg_by_project_type[project][target_type]['Failed'] += row['Failed']
        
        # Calculate overall pass rate
        if total_tests > 0:
            pass_rate = round((total_passed / total_tests) * 100)
        else:
            pass_rate = 0
        
        # Display overall statistics with compact styling
        html += '<div style="page-break-inside: avoid;">'
        html += '<h4>Overall Statistics:</h4>'
        html += '<table style="width: 50%; margin: 5px 0; font-size: 0.9em;"><tbody>'
        html += f'<tr><td><strong>Total Tests:</strong></td><td>{total_tests}</td></tr>'
        html += f'<tr><td><strong>Passed:</strong></td><td class="status-success">{total_passed}</td></tr>'
        html += f'<tr><td><strong>Failed:</strong></td><td class="status-failure">{total_failed}</td></tr>'
        html += f'<tr><td><strong>Pass Rate:</strong></td><td>{pass_rate}%</td></tr>'
        html += '</tbody></table>'
        html += '</div>'
        
        # Summary by Project (matching consolidate_reports.py output) with compact styling
        html += '<div style="page-break-inside: avoid;">'
        html += '<h4>📊 Summary by Project:</h4>'
        html += '<table style="font-size: 0.85em;"><thead><tr><th>Project</th><th>Pass %</th><th>Targets</th><th>Total Tests</th><th>Failed</th></tr></thead><tbody>'
        
        # Total row
        total_targets = sum(data['targets'] for data in agg_by_project.values())
        html += f'<tr><td><strong>Total</strong></td><td>{pass_rate}%</td><td>{total_targets}</td><td>{total_tests}</td><td>{total_failed}</td></tr>'
        
        # Individual projects
        for project in sorted(agg_by_project.keys()):
            data = agg_by_project[project]
            proj_pass_pct = round((data['Passed'] / data['Total']) * 100) if data['Total'] > 0 else 0
            html += f"<tr><td><strong>{project}</strong></td><td>{proj_pass_pct}%</td><td>{data['targets']}</td><td>{data['Total']}</td><td>{data['Failed']}</td></tr>"
        
        html += '</tbody></table>'
        html += '</div>'
        
        # Summary by Target Type (matching consolidate_reports.py output) with compact styling
        html += '<div style="page-break-inside: avoid;">'
        html += '<h4>🎯 Summary by Target Type:</h4>'
        html += '<table style="font-size: 0.85em;"><thead><tr><th>Project</th><th>Target Type</th><th>Pass %</th><th>Targets</th><th>Total Tests</th><th>Failed</th></tr></thead><tbody>'
        
        for project in sorted(agg_by_project_type.keys()):
            for target_type in sorted(agg_by_project_type[project].keys()):
                data = agg_by_project_type[project][target_type]
                type_pass_pct = round((data['Passed'] / data['Total']) * 100) if data['Total'] > 0 else 0
                html += f"<tr><td><strong>{project}</strong></td><td>{target_type}</td><td>{type_pass_pct}%</td><td>{data['targets']}</td><td>{data['Total']}</td><td>{data['Failed']}</td></tr>"
        
        html += '</tbody></table>'
        html += '</div>'
        
        # Detailed Results (matching consolidate_reports.py output) with compact styling
        html += '<div style="page-break-inside: avoid;">'
        html += '<h4>📋 Detailed Results:</h4>'
        html += '<table style="font-size: 0.8em;"><thead><tr><th>Project</th><th>Target Type</th><th>Target Name</th><th>Build</th><th>Test</th><th>Total</th><th>Failed</th><th>Failure Details</th></tr></thead><tbody>'
        
        # Sort rows by Project, Target Type, Target Name
        sorted_rows = sorted(all_rows, key=lambda r: (r['Project'], r['Target Type'], r['Target Name']))
        
        last_project, last_target_type = "", ""
        for row in sorted_rows:
            project = row['Project']
            target_type = row['Target Type']
            
            # Only show project name when it changes
            display_project = f"<strong>{project}</strong>" if project != last_project else ""
            # Only show target type when it changes (or project changes)
            display_target_type = target_type if (target_type != last_target_type or project != last_project) else ""
            
            # Format failure details (convert semicolon-separated to numbered list with line breaks)
            failure_details = row.get('Failure Details', '-')
            if failure_details and failure_details not in ['-', 'N/A', 'nan', 'Build failed', 'Cancelled']:
                failures = [f.strip() for f in str(failure_details).split(';') if f.strip()]
                if failures:
                    formatted_failures = '<br>'.join([f"{i+1}. {f}" for i, f in enumerate(failures)])
                else:
                    formatted_failures = failure_details
            else:
                formatted_failures = failure_details
            
            html += f"<tr><td>{display_project}</td><td>{display_target_type}</td><td>{row['Target Name']}</td>"
            html += f"<td>{row['Build']}</td><td>{row['Test']}</td><td>{row['Total']}</td><td>{row['Failed']}</td>"
            html += f"<td>{formatted_failures}</td></tr>"
            
            last_project, last_target_type = project, target_type
        
        # Grand Total row
        html += f'<tr><td><strong>Grand Total</strong></td><td></td><td></td><td></td><td></td><td><strong>{total_tests}</strong></td><td><strong>{total_failed}</strong></td><td></td></tr>'
        html += '</tbody></table>'
        html += '</div>'
        
    except ImportError as e:
        # If required libraries not available, show basic summary
        print(f"Warning: Could not generate comprehensive tables: {e}", file=sys.stderr)
        html += '<p>CSV processing libraries not available. Showing basic summary.</p>'
        html += f'<p>Test targets executed: {len(csv_files)}</p>'
    except Exception as e:
        print(f"Error generating L3 daily results tables: {e}", file=sys.stderr)
        html += f'<p>Error generating comprehensive tables: {str(e)}</p>'
    
    html += '</div>'
    return html


def generate_workflow_execution_summary():
    """Generate HTML summary of Agent evo_mw release workflow execution flow"""
    html = '<div class="section">'
    html += '<h2>🔄 Agent evo_mw Release Workflow Execution</h2>'
    html += '<p>This workflow orchestrates a comprehensive daily quality and release process.</p>'
    
    # Add workflow architecture diagram
    html += '<div style="background: #f8f9fa; padding: 20px; border-radius: 8px; margin: 15px 0;">'
    html += '<h3 style="margin-top: 0;">Workflow Architecture</h3>'
    html += '<div style="font-family: monospace; line-height: 2.0;">'
    
    # Step 1: Collection
    html += '<div style="margin: 10px 0; padding: 10px; background: #e3f2fd; border-left: 4px solid #2196f3;">'
    html += '<strong style="color: #1976d2;">Step 1: Collect Workflow Information</strong><br/>'
    html += '<span style="color: #666;">↳ Validate trigger context<br/>'
    html += '↳ Get or create release tag (daily-YYYY-MM-DD)</span>'
    html += '</div>'
    
    # Step 2: PR Analysis
    html += '<div style="margin: 10px 0; padding: 10px; background: #fff3e0; border-left: 4px solid #ff9800;">'
    html += '<strong style="color: #f57c00;">Step 2: PR Analysis (1 day)</strong><br/>'
    html += '<span style="color: #666;">↳ Analyze merged PRs from last 24 hours<br/>'
    html += '↳ Generate PR analysis report<br/>'
    html += '↳ Upload artifacts</span>'
    html += '</div>'
    
    # Step 3: CodeQL
    html += '<div style="margin: 10px 0; padding: 10px; background: #fce4ec; border-left: 4px solid #e91e63;">'
    html += '<strong style="color: #c2185b;">Step 3: CodeQL Security Analysis</strong><br/>'
    html += '<span style="color: #666;">↳ Check for source code changes<br/>'
    html += '↳ Run CodeQL analysis (if changes detected)<br/>'
    html += '↳ Generate security alert report</span>'
    html += '</div>'
    
    # Step 4: L3 Tests
    html += '<div style="margin: 10px 0; padding: 10px; background: #e8f5e9; border-left: 4px solid #4caf50;">'
    html += '<strong style="color: #388e3c;">Step 4: L3 Daily Test Runs</strong><br/>'
    html += '<span style="color: #666;">↳ L3_Tataplay (HW and vSTB targets)<br/>'
    html += '↳ L3_Bein (vSTB targets)<br/>'
    html += '↳ L3_Airtel (vSTB targets)<br/>'
    html += '↳ Generate consolidated summary</span>'
    html += '</div>'
    
    # Step 5: L3 Failure Analysis
    html += '<div style="margin: 10px 0; padding: 10px; background: #f3e5f5; border-left: 4px solid #9c27b0;">'
    html += '<strong style="color: #7b1fa2;">Step 5: L3 Failure Trend Analysis</strong><br/>'
    html += '<span style="color: #666;">↳ Analyze last 7 days of L3 test results<br/>'
    html += '↳ Classify failures (New, Continuous, Intermittent)<br/>'
    html += '↳ Generate Project Summary bar chart (stacked)<br/>'
    html += '↳ Generate Failure Type bar chart<br/>'
    html += '↳ Upload PNG graphs and markdown report</span>'
    html += '</div>'
    
    # Step 6: Report Generation
    html += '<div style="margin: 10px 0; padding: 10px; background: #e0f2f1; border-left: 4px solid #009688;">'
    html += '<strong style="color: #00796b;">Step 6: Release Tag Report Generation</strong><br/>'
    html += '<span style="color: #666;">↳ Download all artifacts<br/>'
    html += '↳ Parse and consolidate reports<br/>'
    html += '↳ Embed PNG graphs in HTML<br/>'
    html += '↳ Generate comprehensive HTML report<br/>'
    html += '↳ Send email notification</span>'
    html += '</div>'
    
    html += '</div>'
    html += '</div>'
    
    # Add jobs summary
    html += '<div style="margin-top: 20px;">'
    html += '<h3>Jobs Executed</h3>'
    html += '<table><thead><tr><th>Job Name</th><th>Description</th><th>Dependencies</th></tr></thead><tbody>'
    
    jobs = [
        ('Collect Workflow Information', 'Get/create release tag and validate context', 'None'),
        ('PR Analysis (1 day)', 'Analyze merged PRs', 'collect_workflow_info'),
        ('Check for Source Code Changes', 'Detect source code changes for CodeQL', 'collect_workflow_info'),
        ('CodeQL Report Generation (1 day)', 'Generate security alert report', 'collect_workflow_info, check_codeql_changes'),
        ('CodeQL Security Analysis', 'Run CodeQL scan if source changes detected', 'collect_workflow_info, check_codeql_changes'),
        ('L3_Tataplay', 'Run L3 tests for Tataplay', 'collect_workflow_info'),
        ('L3_Bein', 'Run L3 tests for Bein', 'L3_Tataplay'),
        ('L3_Airtel', 'Run L3 tests for Airtel', 'L3_Bein'),
        ('Generate L3 Daily Summary', 'Consolidate L3 test results', 'L3_Tataplay, L3_Bein, L3_Airtel'),
        ('L3 Failure Trend Analysis', 'Analyze 7-day failure trends + generate graphs', 'collect_workflow_info, l3_daily_summary'),
        ('Release Tag Report', 'Generate consolidated HTML report and send email', 'All above jobs'),
        ('Check Runner Cost', 'Scan workflows for GitHub-hosted runners', 'release_tag_report'),
        ('Check Storage Cost', 'Analyze artifact storage usage and costs', 'release_tag_report')
    ]
    
    for job_name, description, dependencies in jobs:
        html += f'<tr><td><strong>{job_name}</strong></td><td>{description}</td><td style="font-size: 0.9em;">{dependencies}</td></tr>'
    
    html += '</tbody></table>'
    html += '</div>'
    
    html += '</div>'
    return html


if __name__ == '__main__':
    # Generate sections for each agent
    print('''
    <div class="section">
      <h2>📝 PR Analysis Summary</h2>
''')
    print(parse_pr_analysis_report())
    print('''
    </div>
    
    <div class="section">
      <h2>🔒 CodeQL Security Alerts</h2>
''')
    print(parse_codeql_report())
    print('''
    </div>
    
    <div class="section">
      <h2>🧪 L1 Test Results</h2>
''')
    print(parse_l1_summary())
    print('''
    </div>
    
    <div class="section">
      <h2>🧪 L2 Test Results</h2>
''')
    print(parse_l2_summary())
    print('''
    </div>
    
    <div class="section">
      <h2>📈 begin of L3 Failure Analysis (10-Day Trend)</h2>
''')
    print(parse_l3_failure_report())
    print('''
    </div>
    
    <div class="section">
      <h2>🧪 L3 Test Results</h2>
''')
    print(parse_l3_daily_results())
    print('''
    </div>
    
    <div class="section">
      <h2>💰 Runner Cost Analysis</h2>
''')
    print(parse_runner_cost_report())
    print('''
    </div>
    
    <div class="section">
      <h2>💾 Storage Cost Analysis</h2>
''')
    print(parse_storage_cost_report())
    print('''
    </div>
''')
    # Add workflow execution summary at the end
    print(generate_workflow_execution_summary())
