#!/usr/bin/env python3
"""
Parse agent report artifacts and generate HTML summary sections
"""

import os
import json
import re
from pathlib import Path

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
        html += '<p><strong>Workflow:</strong> agent_pr_analysis</p>'
        
        # Look for PR count
        pr_match = re.search(r'\*\*Total PRs:\*\*\s*(\d+)', content)
        if pr_match:
            html += f'<p><strong>Total PRs Merged:</strong> {pr_match.group(1)}</p>'
        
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
        html += '<p><strong>Workflow:</strong> agent_codeQL_alert</p>'
        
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

def parse_l3_failure_report():
    """Extract key information from L3 failure analysis"""
    l3_files = list(Path('agent_reports/l3_report').glob('**/l3_failure_report_*.md'))
    if not l3_files:
        return "<p>No L3 failure analysis report found</p>"
    
    report_file = max(l3_files, key=os.path.getmtime)
    
    try:
        with open(report_file, 'r') as f:
            content = f.read()
        
        html = '<div class="workflow-item">'
        html += '<p><strong>Workflow:</strong> agent_evpl3_reportcheck</p>'
        
        # Extract failure counts
        continuous_match = re.search(r'Continuous Failures:\*\*\s*(\d+)', content)
        intermittent_match = re.search(r'Intermittent Failures:\*\*\s*(\d+)', content)
        
        if continuous_match or intermittent_match:
            html += '<h4>Failure Summary (6-Day Trend):</h4><table><thead><tr><th>Type</th><th>Count</th></tr></thead><tbody>'
            if continuous_match:
                html += f'<tr><td>Continuous Failures</td><td class="status-failure">{continuous_match.group(1)}</td></tr>'
            if intermittent_match:
                html += f'<tr><td>Intermittent Failures</td><td class="status-pending">{intermittent_match.group(1)}</td></tr>'
            html += '</tbody></table>'
        
        # Extract test failure details if available
        test_failures = re.findall(r'\|\s*([^|]+)\s*\|\s*(\d+)/(\d+)\s*\|', content)
        if test_failures and len(test_failures) > 1:  # Skip header row
            html += '<h4>Top Failing Tests:</h4><table><thead><tr><th>Test Name</th><th>Failures</th></tr></thead><tbody>'
            for test_name, failures, _ in test_failures[:5]:  # Show top 5
                if test_name.strip() and not test_name.strip().startswith('Test'):
                    html += f'<tr><td>{test_name.strip()}</td><td>{failures}</td></tr>'
            html += '</tbody></table>'
        
        html += '</div>'
        return html
    except Exception as e:
        return f'<p>Error parsing L3 failure report: {str(e)}</p>'

def parse_l3_daily_results():
    """Extract key information from L3 daily run results"""
    # Look for CSV summaries
    csv_files = list(Path('agent_reports/l3_daily').glob('**/*.csv'))
    if not csv_files:
        return "<p>No L3 daily test results found</p>"
    
    html = '<div class="workflow-item">'
    html += '<p><strong>Workflow:</strong> L3_DailyRun</p>'
    html += '<h4>Test Execution Summary:</h4>'
    
    # Count CSV files as indication of test targets
    html += f'<p>Test targets executed: {len(csv_files)}</p>'
    
    # Try to extract summary info from CSV if available
    try:
        import pandas as pd
        summary_data = []
        for csv_file in csv_files[:4]:  # Show max 4 targets
            try:
                df = pd.read_csv(csv_file, nrows=10)
                target_name = csv_file.stem
                summary_data.append({'Target': target_name, 'Status': 'Completed'})
            except:
                pass
        
        if summary_data:
            html += '<table><thead><tr><th>Target</th><th>Status</th></tr></thead><tbody>'
            for item in summary_data:
                html += f"<tr><td>{item['Target']}</td><td>{item['Status']}</td></tr>"
            html += '</tbody></table>'
    except:
        pass
    
    html += '<p><em>Detailed results available in workflow run artifacts</em></p>'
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
      <h2>📈 L3 Failure Analysis (6-Day Trend)</h2>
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
''')
