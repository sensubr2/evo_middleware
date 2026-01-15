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
        
        # CHART ORDER: Match the order from analyze_l3_workflow_failures.py
        # 1. Sanity Test Matrix (one per project) - MOVED TO TOP
        # 2. Test Failure Ranking Chart
        # 3. Target-wise Failure Type Analysis Bar Chart
        # 4. Failure Type Analysis Bar Chart
        # 5. Project Summary Bar Chart
        # 6. Target Summary Line Charts (one per project)
        # 7. Target Daily Summary Chart (one per project)
        # 8. Target Pass Count Line Charts (one per project)
        
        # 1. Look for Sanity Test Matrix PNG files (one per project)
        sanity_matrix_png_files = list(Path('agent_reports/l3_report').glob('**/sanity_test_matrix_*.png'))
        print(f"Debug: Searching for Sanity Test Matrix charts with pattern: '**/sanity_test_matrix_*.png'", file=sys.stderr)
        print(f"Debug: Found {len(sanity_matrix_png_files)} sanity_test_matrix PNG files", file=sys.stderr)
        if sanity_matrix_png_files:
            print(f"Debug: Sanity Test Matrix files found: {[f.name for f in sanity_matrix_png_files]}", file=sys.stderr)
            try:
                # Sort files by name for consistent ordering
                sanity_matrix_png_files.sort(key=lambda p: p.name)
                
                html += '<h4>📊 Sanity Test Matrix:</h4>'
                html += '<p><strong>Sanity Requirement:</strong> Each target should have 277 sanity tests enabled.</p>'
                html += '<p><strong>Can_automate Requirement:</strong> Each target should have 157 tests that can be automated.</p>'
                html += '<p>The charts below show the relationship between the sanity requirement (277 tests), can_automate count (157 tests), and the actual tests enabled for each target.</p>'
                html += '<p>Each project has its own line chart showing Sanity (277) as a blue line, Can_automate (157) as a yellow line, Tests Enabled as a green line, and Failed Count as red dots (larger size).</p>'
                
                # Embed all sanity matrix charts (one per project)
                for sanity_matrix_png_file in sanity_matrix_png_files:
                    # Extract project name from filename using helper function
                    project_name = extract_project_name_from_chart_filename(
                        sanity_matrix_png_file.stem, 'sanity_test_matrix'
                    )
                    
                    print(f"Debug: Processing {sanity_matrix_png_file.name} for project {project_name}", file=sys.stderr)
                    
                    # Read PNG file and encode as base64 for inline embedding
                    with open(sanity_matrix_png_file, 'rb') as img_file:
                        img_data = img_file.read()
                        img_base64 = base64.b64encode(img_data).decode('utf-8')
                    
                    print(f"Debug: Successfully encoded {len(img_data)} bytes as base64 ({len(img_base64)} chars)", file=sys.stderr)
                    
                    # Embed the image inline in HTML with project-specific heading
                    html += f'<h5 style="margin-top: 20px;">{project_name}</h5>'
                    html += '<div style="margin: 20px 0; text-align: center;">'
                    html += (
                        f'<img src="data:image/png;base64,{img_base64}" '
                        f'alt="{project_name} Sanity Test Matrix" '
                        'style="max-width: 100%; height: auto; border: 1px solid #ddd; border-radius: 4px; padding: 5px;" />'
                    )
                    html += '</div>'
                
                print(f"✅ Successfully embedded {len(sanity_matrix_png_files)} Sanity Test Matrix charts", file=sys.stderr)
            except Exception as e:
                print(f"❌ Warning: Failed to embed Sanity Test Matrix charts: {e}", file=sys.stderr)
                import traceback
                traceback.print_exc(file=sys.stderr)
        else:
            print("⚠️ Info: No Sanity Test Matrix PNG files found in artifacts", file=sys.stderr)
        
        # 2. Look for Test Failure Ranking chart PNG file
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
        
        # 3. Look for Target Failure Type bar chart PNG file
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
        
        # 4. Look for Failure Type bar chart PNG file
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
        
        # 5. Look for Project Summary line chart PNG file
        png_files = list(Path('agent_reports/l3_report').glob('**/project_summary_line_chart_*.png'))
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
                html += '<h4>Project Summary Line Chart:</h4>'
                html += '<div style="margin: 20px 0; text-align: center;">'
                html += (
                    f'<img src="data:image/png;base64,{img_base64}" '
                    'alt="Project Summary Line Chart" '
                    'style="max-width: 100%; height: auto; border: 1px solid #ddd; border-radius: 4px; padding: 5px;" />'
                )
                html += '</div>'
                print(f"Successfully embedded Project Summary line chart from {png_file.name}", file=sys.stderr)
            except Exception as e:
                print(f"Warning: Failed to embed Project Summary line chart: {e}", file=sys.stderr)
        else:
            print("Info: No Project Summary line chart PNG file found in artifacts", file=sys.stderr)
        
        # 6. Look for Target Summary line chart PNG files (one per project)
        target_summary_png_files = list(Path('agent_reports/l3_report').glob('**/target_summary_line_chart_*.png'))
        print(f"Debug: Found {len(target_summary_png_files)} target_summary_line_chart PNG files", file=sys.stderr)
        if target_summary_png_files:
            print(f"Debug: Files found: {[f.name for f in target_summary_png_files]}", file=sys.stderr)
            try:
                # Sort files by name for consistent ordering
                target_summary_png_files.sort(key=lambda p: p.name)
                
                html += '<h4>Target Summary Line Charts:</h4>'
                html += '<p>Daily test count trends for each project showing Total, Pass, and Fail counts over the analysis period. Each graph shows three lines (Blue=Total, Green=Pass, Red=Fail).</p>'
                
                # Embed all target summary charts (one per project)
                for target_summary_png_file in target_summary_png_files:
                    # Extract project name from filename using helper function
                    project_name = extract_project_name_from_chart_filename(
                        target_summary_png_file.stem, 'target_summary_line_chart'
                    )
                    
                    print(f"Debug: Processing {target_summary_png_file.name} for project {project_name}", file=sys.stderr)
                    
                    # Read PNG file and encode as base64 for inline embedding
                    with open(target_summary_png_file, 'rb') as img_file:
                        img_data = img_file.read()
                        img_base64 = base64.b64encode(img_data).decode('utf-8')
                    
                    print(f"Debug: Successfully encoded {len(img_data)} bytes as base64 ({len(img_base64)} chars)", file=sys.stderr)
                    
                    # Embed the image inline in HTML with project-specific heading
                    html += f'<h5 style="margin-top: 20px;">{project_name}</h5>'
                    html += '<div style="margin: 20px 0; text-align: center;">'
                    html += (
                        f'<img src="data:image/png;base64,{img_base64}" '
                        f'alt="{project_name} Target Summary Line Chart" '
                        'style="max-width: 100%; height: auto; border: 1px solid #ddd; border-radius: 4px; padding: 5px;" />'
                    )
                    html += '</div>'
                
                print(f"Successfully embedded {len(target_summary_png_files)} Target Summary line charts", file=sys.stderr)
            except Exception as e:
                print(f"Warning: Failed to embed Target Summary line charts: {e}", file=sys.stderr)
                import traceback
                traceback.print_exc(file=sys.stderr)
        else:
            print("Info: No Target Summary line chart PNG files found in artifacts", file=sys.stderr)
            # Add debug info about what files ARE present
            try:
                all_png_files = list(Path('agent_reports/l3_report').glob('**/*.png'))
                print(f"Debug: All PNG files in l3_report: {[f.name for f in all_png_files]}", file=sys.stderr)
            except Exception as e:
                print(f"Debug: Failed to list PNG files: {e}", file=sys.stderr)
        
        # 7. Look for Target Daily Summary trend chart PNG files (one per project)
        target_daily_summary_png_files = list(Path('agent_reports/l3_report').glob('**/target_daily_summary_*.png'))
        print(f"Debug: Searching for Target Daily Summary charts with pattern: '**/target_daily_summary_*.png'", file=sys.stderr)
        print(f"Debug: Found {len(target_daily_summary_png_files)} target_daily_summary PNG files", file=sys.stderr)
        if target_daily_summary_png_files:
            print(f"Debug: Target Daily Summary files found: {[f.name for f in target_daily_summary_png_files]}", file=sys.stderr)
            try:
                # Sort files by name for consistent ordering
                target_daily_summary_png_files.sort(key=lambda p: p.name)
                
                html += '<h4>Target Daily Summary Trend Chart:</h4>'
                html += '<p>Daily trend showing pass/fail counts over time for each target by project.</p>'
                
                # Embed all target daily summary charts (one per project)
                for target_daily_summary_png_file in target_daily_summary_png_files:
                    # Extract project name from filename using helper function
                    project_name = extract_project_name_from_chart_filename(
                        target_daily_summary_png_file.stem, 'target_daily_summary'
                    )
                    
                    print(f"Debug: Processing Target Daily Summary for {target_daily_summary_png_file.name} -> project: {project_name}", file=sys.stderr)
                    
                    # Read PNG file and encode as base64 for inline embedding
                    with open(target_daily_summary_png_file, 'rb') as img_file:
                        img_data = img_file.read()
                        img_base64 = base64.b64encode(img_data).decode('utf-8')
                    
                    print(f"Debug: Successfully encoded {len(img_data)} bytes as base64 for {project_name}", file=sys.stderr)
                    
                    # Embed the image inline in HTML with project-specific heading
                    html += f'<h5 style="margin-top: 20px;">{project_name}</h5>'
                    html += '<div style="margin: 20px 0; text-align: center;">'
                    html += (
                        f'<img src="data:image/png;base64,{img_base64}" '
                        f'alt="{project_name} Target Daily Summary Trend Chart" '
                        'style="max-width: 100%; height: auto; border: 1px solid #ddd; border-radius: 4px; padding: 5px;" />'
                    )
                    html += '</div>'
                
                print(f"✅ Successfully embedded {len(target_daily_summary_png_files)} Target Daily Summary trend charts", file=sys.stderr)
            except Exception as e:
                print(f"❌ Warning: Failed to embed Target Daily Summary trend charts: {e}", file=sys.stderr)
                import traceback
                traceback.print_exc(file=sys.stderr)
        else:
            print("⚠️ Info: No Target Daily Summary trend chart PNG files found in artifacts", file=sys.stderr)
            # Add debug info about what files ARE present
            try:
                all_png_files = list(Path('agent_reports/l3_report').glob('**/*.png'))
                print(f"Debug: All PNG files in l3_report directory: {[f.name for f in all_png_files]}", file=sys.stderr)
                print(f"Debug: Total PNG files found: {len(all_png_files)}", file=sys.stderr)
            except Exception as e:
                print(f"Debug: Failed to list PNG files: {e}", file=sys.stderr)
        
        # 8. Look for Target Pass Count Line Chart PNG files (one per project) - NEW
        target_pass_count_png_files = list(Path('agent_reports/l3_report').glob('**/target_pass_count_line_chart_*.png'))
        print(f"Debug: Searching for Target Pass Count Line charts with pattern: '**/target_pass_count_line_chart_*.png'", file=sys.stderr)
        print(f"Debug: Found {len(target_pass_count_png_files)} target_pass_count_line_chart PNG files", file=sys.stderr)
        if target_pass_count_png_files:
            print(f"Debug: Target Pass Count Line Chart files found: {[f.name for f in target_pass_count_png_files]}", file=sys.stderr)
            try:
                # Sort files by name for consistent ordering
                target_pass_count_png_files.sort(key=lambda p: p.name)
                
                html += '<h4>Target Pass Count Trend Line Charts:</h4>'
                html += '<p>Daily pass count trends for all targets in each project. Each line chart shows one line per target displaying pass counts only (no fail data).</p>'
                
                # Embed all target pass count line charts (one per project)
                for target_pass_count_png_file in target_pass_count_png_files:
                    # Extract project name from filename using helper function
                    project_name = extract_project_name_from_chart_filename(
                        target_pass_count_png_file.stem, 'target_pass_count_line_chart'
                    )
                    
                    print(f"Debug: Processing {target_pass_count_png_file.name} for project {project_name}", file=sys.stderr)
                    
                    # Read PNG file and encode as base64 for inline embedding
                    with open(target_pass_count_png_file, 'rb') as img_file:
                        img_data = img_file.read()
                        img_base64 = base64.b64encode(img_data).decode('utf-8')
                    
                    print(f"Debug: Successfully encoded {len(img_data)} bytes as base64 ({len(img_base64)} chars)", file=sys.stderr)
                    
                    # Embed the image inline in HTML with project-specific heading
                    html += f'<h5 style="margin-top: 20px;">{project_name}</h5>'
                    html += '<div style="margin: 20px 0; text-align: center;">'
                    html += (
                        f'<img src="data:image/png;base64,{img_base64}" '
                        f'alt="{project_name} Target Pass Count Trend Line Chart" '
                        'style="max-width: 100%; height: auto; border: 1px solid #ddd; border-radius: 4px; padding: 5px;" />'
                    )
                    html += '</div>'
                
                print(f"✅ Successfully embedded {len(target_pass_count_png_files)} Target Pass Count Line charts", file=sys.stderr)
            except Exception as e:
                print(f"❌ Warning: Failed to embed Target Pass Count Line charts: {e}", file=sys.stderr)
                import traceback
                traceback.print_exc(file=sys.stderr)
        else:
            print("⚠️ Info: No Target Pass Count Line Chart PNG files found in artifacts", file=sys.stderr)
        
        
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
''')
    # Add workflow execution summary at the end
    print(generate_workflow_execution_summary())
