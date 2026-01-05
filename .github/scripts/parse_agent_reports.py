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
        
        # CHART ORDER: Match the order from PR #1299 in analyze_l3_workflow_failures.py (lines 2324-2329)
        # 1. Test Failure Ranking Chart
        # 2. Target-wise Failure Type Analysis Bar Chart
        # 3. Failure Type Analysis Bar Chart
        # 4. Project Summary Bar Chart
        # 5. Target Summary Bar Chart
        
        # 1. Look for Test Failure Ranking chart PNG file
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
        
        # 2. Look for Target Failure Type bar chart PNG file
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
        
        # 3. Look for Failure Type bar chart PNG file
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
                html += '<h4>Failure Type Analysis Bar Chart:</h4>'
                html += '<div style="margin: 20px 0; text-align: center;">'
                html += (
                    f'<img src="data:image/png;base64,{img_base64}" '
                    'alt="Failure Type Bar Chart" '
                    'style="max-width: 100%; height: auto; border: 1px solid #ddd; border-radius: 4px; padding: 5px;" />'
                )
                html += '</div>'
                print(f"Successfully embedded Failure Type bar chart from {failure_png_file.name}", file=sys.stderr)
            except Exception as e:
                print(f"Warning: Failed to embed Failure Type bar chart: {e}", file=sys.stderr)
        else:
            print("Info: No Failure Type bar chart PNG file found in artifacts", file=sys.stderr)
        
        # 4. Look for Project Summary bar chart PNG file
        png_files = list(Path('agent_reports/l3_report').glob('**/project_summary_bar_chart_*.png'))
        if png_files:
            # Use the most recent PNG file
            # Pre-compute stat to avoid multiple stat() calls during max() comparison
            png_file = max(png_files, key=lambda p: p.stat().st_mtime if p.exists() else 0)
            try:
                # Read PNG file and encode as base64 for inline embedding
                with open(png_file, 'rb') as img_file:
                    img_data = img_file.read()
                    img_base64 = base64.b64encode(img_data).decode('utf-8')
                
                # Embed the image inline in HTML
                html += '<h4>Project Summary Bar Chart:</h4>'
                html += '<div style="margin: 20px 0; text-align: center;">'
                html += (
                    f'<img src="data:image/png;base64,{img_base64}" '
                    'alt="Project Summary Bar Chart" '
                    'style="max-width: 100%; height: auto; border: 1px solid #ddd; border-radius: 4px; padding: 5px;" />'
                )
                html += '</div>'
                print(f"Successfully embedded Project Summary bar chart from {png_file.name}", file=sys.stderr)
            except Exception as e:
                print(f"Warning: Failed to embed Project Summary bar chart: {e}", file=sys.stderr)
        else:
            print("Info: No Project Summary bar chart PNG file found in artifacts", file=sys.stderr)
        
        # 5. Look for Target Summary bar chart PNG file
        target_summary_png_files = list(Path('agent_reports/l3_report').glob('**/target_summary_bar_chart_*.png'))
        if target_summary_png_files:
            # Use the most recent PNG file
            target_summary_png_file = max(target_summary_png_files, key=lambda p: p.stat().st_mtime if p.exists() else 0)
            try:
                # Read PNG file and encode as base64 for inline embedding
                with open(target_summary_png_file, 'rb') as img_file:
                    img_data = img_file.read()
                    img_base64 = base64.b64encode(img_data).decode('utf-8')
                
                # Embed the image inline in HTML
                html += '<h4>Target Summary Bar Chart:</h4>'
                html += '<div style="margin: 20px 0; text-align: center;">'
                html += (
                    f'<img src="data:image/png;base64,{img_base64}" '
                    'alt="Target Summary Bar Chart" '
                    'style="max-width: 100%; height: auto; border: 1px solid #ddd; border-radius: 4px; padding: 5px;" />'
                )
                html += '</div>'
                print(f"Successfully embedded Target Summary bar chart from {target_summary_png_file.name}", file=sys.stderr)
            except Exception as e:
                print(f"Warning: Failed to embed Target Summary bar chart: {e}", file=sys.stderr)
        else:
            print("Info: No Target Summary bar chart PNG file found in artifacts", file=sys.stderr)
        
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
    html += '<h4>Test Execution Summary:</h4>'
    
    total_tests = 0
    total_passed = 0
    total_failed = 0
    target_results = []
    
    # Try to extract summary info from CSV files
    try:
        import csv
        for csv_file in csv_files[:20]:  # Show up to 20 targets
            try:
                with open(csv_file, 'r') as f:
                    reader = csv.DictReader(f)
                    rows = list(reader)
                    
                    # Process each row in the CSV (each row is a target summary)
                    for row in rows:
                        target_name = row.get('Target Name', csv_file.stem)
                        
                        # Skip total rows or invalid rows
                        if 'Total' in target_name or not target_name:
                            continue
                        
                        # Read Total and Failed columns using safe_int from shared utils
                        total = safe_int(row.get('Total', '0'))
                        failed = safe_int(row.get('Failed', '0'))
                        
                        # Calculate passed (new format doesn't have Passed column)
                        if 'Passed' in row:
                            # Use the Passed column value if it exists (old format)
                            passed = safe_int(row.get('Passed', '0'))
                        else:
                            # Calculate from Total - Failed (new format)
                            passed = max(0, total - failed)
                        
                        # Parse build status
                        build_raw = row.get('Build', '-')
                        build_status = parse_build_status(build_raw)
                        
                        # Determine overall status using shared utility
                        if is_build_failed(build_status):
                            status = '❌ Build Failed'
                        elif total == 0:
                            status = '⚪ Not Run'
                        elif failed == 0:
                            status = '✅ Pass'
                        else:
                            status = f'⚠️ {failed} Failed'
                        
                        if total > 0:
                            total_tests += total
                            total_passed += passed
                            total_failed += failed
                            
                            target_results.append({
                                'Target': target_name,
                                'Total': total,
                                'Passed': passed,
                                'Failed': failed,
                                'Status': status
                            })
            except Exception as e:
                # If CSV parsing fails, just count the file
                target_name = csv_file.stem
                target_results.append({
                    'Target': target_name,
                    'Total': '-',
                    'Passed': '-',
                    'Failed': '-',
                    'Status': 'Completed'
                })
    except ImportError:
        # If pandas/csv not available, show basic count
        html += f'<p>Test targets executed: {len(csv_files)}</p>'
    
    # Display overall statistics
    if total_tests > 0:
        pass_rate = (total_passed / total_tests * 100) if total_tests > 0 else 0
        html += f'<p><strong>Overall Statistics:</strong></p>'
        html += '<table style="width: 60%; margin: 10px 0;"><tbody>'
        html += f'<tr><td><strong>Total Tests:</strong></td><td>{total_tests}</td></tr>'
        html += f'<tr><td><strong>Passed:</strong></td><td class="status-success">{total_passed}</td></tr>'
        html += f'<tr><td><strong>Failed:</strong></td><td class="status-failure">{total_failed}</td></tr>'
        html += f'<tr><td><strong>Pass Rate:</strong></td><td>{pass_rate:.1f}%</td></tr>'
        html += '</tbody></table>'
    
    # Display per-target results
    if target_results:
        html += '<h4>Test Targets:</h4>'
        html += '<table><thead><tr><th>Target</th><th>Total</th><th>Passed</th><th>Failed</th><th>Status</th></tr></thead><tbody>'
        for result in target_results:
            html += f"<tr><td>{result['Target']}</td><td>{result['Total']}</td>"
            html += f"<td>{result['Passed']}</td><td>{result['Failed']}</td>"
            html += f"<td>{result['Status']}</td></tr>"
        html += '</tbody></table>'
    elif csv_files:
        html += f'<p>Test targets executed: {len(csv_files)}</p>'
    
    # Check for markdown summary files
    if md_files:
        html += f'<p><em>Note: {len(md_files)} detailed markdown report(s) available</em></p>'
    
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
    html += '↳ L3_Beinc (vSTB targets)<br/>'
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
        ('L3_Beinc', 'Run L3 tests for Beinc', 'L3_Tataplay'),
        ('L3_Airtel', 'Run L3 tests for Airtel', 'L3_Bein, L3_Beinc'),
        ('Generate L3 Daily Summary', 'Consolidate L3 test results', 'L3_Tataplay, L3_Bein, L3_Beinc, L3_Airtel'),
        ('L3 Failure Trend Analysis', 'Analyze 7-day failure trends + generate graphs', 'collect_workflow_info, l3_daily_summary'),
        ('Release Tag Report', 'Generate consolidated HTML report and send email', 'All above jobs')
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
      <h2>📈 L3 Failure Analysis (10-Day Trend)</h2>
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
    # Add workflow execution summary at the end
    print(generate_workflow_execution_summary())
