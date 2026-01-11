#!/usr/bin/env python3
"""
CodeQL Security Analysis Report Generator
Generates both markdown reports and console output organized by component.
"""

import os
import sys
import requests
from datetime import datetime
import pytz
from collections import defaultdict

# GitHub API setup
repo = os.environ['GITHUB_REPOSITORY']
token = os.environ['GITHUB_TOKEN']
should_run = os.environ.get('SHOULD_RUN', 'false')
prs_analyzed = os.environ.get('PRS_ANALYZED', 'none')
all_changes = os.environ.get('ALL_CHANGES', 'none')

headers = {
    'Authorization': f'token {token}',
    'Accept': 'application/vnd.github.v3+json'
}

# Helper function to extract component from file path
def extract_component(file_path):
    """Extract component name from file path"""
    if not file_path:
        return 'unknown'
    
    # List of known components (top-level directories)
    components = ['HAL', 'Iris', 'cmaf', 'core', 'engine', 'evo_tools', 
                'helper', 'metadata', 'network', 'player', 'security', 'system', 'xtv']
    
    parts = file_path.split('/')
    if len(parts) > 0:
        first_part = parts[0]
        if first_part in components:
            return first_part
    
    return 'other'

# Generate report
report_dir = '.github/nightly_analysis'
os.makedirs(report_dir, exist_ok=True)

ist = pytz.timezone('Asia/Kolkata')
report_date = datetime.now(ist).strftime('%Y-%m-%d')
report_file = f'{report_dir}/codeql_report_{report_date}.md'

with open(report_file, 'w') as f:
    f.write(f'# CodeQL Security Analysis Report\n\n')
    f.write(f'**Generated:** {datetime.now(ist).strftime("%Y-%m-%d %H:%M:%S IST")}\n\n')
    
    # Check if CodeQL analysis was run
    if should_run == 'false':
        f.write(f'## ℹ️ Analysis Skipped - No Source Code Changes\n\n')
        f.write(f'The CodeQL security analysis was skipped because no source code changes were detected in the last 24 hours.\n\n')
        
        # List PRs analyzed
        if prs_analyzed and prs_analyzed != 'none':
            pr_list = [pr.strip() for pr in prs_analyzed.split(',') if pr.strip()]
            f.write(f'### PRs Analyzed\n\n')
            if pr_list:
                for pr in pr_list:
                    f.write(f'- {pr}\n')
            else:
                f.write(f'- No PRs merged in the last 24 hours\n')
            f.write(f'\n')
        
        # List what changed
        if all_changes and all_changes != 'none':
            f.write(f'### Files Changed (Non-Source Code)\n\n')
            changes = [c.strip() for c in all_changes.split('\n') if c.strip()]
            for change in changes[:20]:  # Limit to first 20 files
                f.write(f'- `{change}`\n')
            if len(changes) > 20:
                f.write(f'\n*...and {len(changes) - 20} more files*\n')
            f.write(f'\n')
        else:
            f.write(f'### Files Changed\n\n')
            f.write(f'- No commits in the last 24 hours\n\n')
        
        f.write(f'**Note:** Only documentation, test files, or configuration files were modified. ')
        f.write(f'Source code files (`.c`, `.cpp`, `.h`, `.hpp`) outside of test directories were not changed.\n\n')
        f.write(f'CodeQL analysis will run automatically when source code changes are detected.\n')
    else:
        # Fetch CodeQL alerts
        url = f'https://api.github.com/repos/{repo}/code-scanning/alerts'
        params = {
            'state': 'open',
            'per_page': 100,
            'tool_name': 'CodeQL'
        }
        
        try:
            response = requests.get(url, headers=headers, params=params, timeout=30)
            response.raise_for_status()
            alerts = response.json()
        except requests.exceptions.HTTPError as e:
            print(f'HTTP error fetching CodeQL alerts (status {response.status_code}): {e}', file=sys.stderr)
            alerts = []
        except requests.exceptions.RequestException as e:
            print(f'Error fetching CodeQL alerts: {e}', file=sys.stderr)
            alerts = []
        except requests.exceptions.JSONDecodeError as e:
            print(f'Error parsing CodeQL alerts JSON: {e}', file=sys.stderr)
            alerts = []
        
        # Organize alerts by severity
        severity_levels = {
            'critical': [],
            'high': [],
            'medium': [],
            'low': [],
            'warning': [],
            'note': [],
            'error': []
        }
        
        for alert in alerts:
            rule = alert.get('rule', {})
            severity = rule.get('security_severity_level', rule.get('severity', 'unknown')).lower()
            
            location = alert.get('most_recent_instance', {}).get('location', {})
            file_path = location.get('path', '')
            component = extract_component(file_path)
            
            alert_info = {
                'number': alert.get('number'),
                'rule_id': rule.get('id'),
                'rule_name': rule.get('name', 'Unknown'),
                'description': rule.get('description', 'No description'),
                'severity': severity,
                'state': alert.get('state'),
                'created_at': alert.get('created_at'),
                'url': alert.get('html_url'),
                'location': location,
                'message': alert.get('most_recent_instance', {}).get('message', {}).get('text', ''),
                'component': component,
                'file_path': file_path
            }
            
            if severity in severity_levels:
                severity_levels[severity].append(alert_info)
            else:
                severity_levels['note'].append(alert_info)
        
        total_alerts = sum(len(alerts) for alerts in severity_levels.values())
        
        # Summary Count Table
        f.write(f'## 📊 Summary Count\n\n')
        f.write(f'| Severity | Count |\n')
        f.write(f'|----------|-------|\n')
        f.write(f'| 🔴 **Critical** | {len(severity_levels["critical"])} |\n')
        f.write(f'| 🟠 **High** | {len(severity_levels["high"])} |\n')
        f.write(f'| 🟡 **Medium** | {len(severity_levels["medium"])} |\n')
        f.write(f'| 🟢 **Low** | {len(severity_levels["low"])} |\n')
        f.write(f'| ⚠️  **Warning** | {len(severity_levels["warning"])} |\n')
        f.write(f'| ℹ️  **Note** | {len(severity_levels["note"])} |\n')
        f.write(f'| ❌ **Error** | {len(severity_levels["error"])} |\n')
        f.write(f'| **Total** | **{total_alerts}** |\n\n')
        
        # Component-based tables by severity (High to Low impact)
        severity_order = ['critical', 'high', 'medium', 'low', 'warning', 'note', 'error']
        severity_icons = {
            'critical': '🔴',
            'high': '🟠',
            'medium': '🟡',
            'low': '🟢',
            'warning': '⚠️',
            'note': 'ℹ️',
            'error': '❌'
        }
        
        for severity in severity_order:
            alerts_list = severity_levels[severity]
            if alerts_list:
                icon = severity_icons.get(severity, '•')
                f.write(f'\n## {icon} {severity.upper()} Severity Alerts ({len(alerts_list)})\n\n')
                
                # Group alerts by component
                component_alerts = defaultdict(list)
                for alert in alerts_list:
                    component_alerts[alert['component']].append(alert)
                
                # Sort components alphabetically
                for component in sorted(component_alerts.keys()):
                    component_alert_list = component_alerts[component]
                    f.write(f'### Component: `{component}` ({len(component_alert_list)} alert{"s" if len(component_alert_list) > 1 else ""})\n\n')
                    
                    # Create table for alerts in this component
                    f.write(f'| # | Alert | Rule ID | Location | Link |\n')
                    f.write(f'|---|-------|---------|----------|------|\n')
                    
                    for alert in component_alert_list:
                        location = alert['location']
                        if location:
                            path = location.get('path', 'Unknown')
                            start_line = location.get('start_line', '')
                            loc_str = f"`{path}:{start_line}`" if start_line else f"`{path}`"
                        else:
                            loc_str = "Unknown"
                        
                        # Truncate rule name if too long
                        rule_name = alert['rule_name']
                        if len(rule_name) > 50:
                            rule_name = rule_name[:47] + '...'
                        
                        f.write(f'| #{alert["number"]} | {rule_name} | `{alert["rule_id"]}` | {loc_str} | [View]({alert["url"]}) |\n')
                    
                    f.write(f'\n')
        
        if total_alerts == 0:
            f.write('\n## ✅ No Open Alerts\n\n')
            f.write('All security checks passed! No CodeQL alerts found.\n')
        
        # Console output per component
        print('\n' + '='*80)
        print('CodeQL SECURITY ANALYSIS - CONSOLE REPORT')
        print('='*80)
        print(f'Generated: {datetime.now(ist).strftime("%Y-%m-%d %H:%M:%S IST")}')
        print('='*80)
        
        # Print summary
        print('\n📊 SUMMARY BY SEVERITY')
        print('-' * 80)
        print(f'  🔴 Critical: {len(severity_levels["critical"]):3d}')
        print(f'  🟠 High:     {len(severity_levels["high"]):3d}')
        print(f'  🟡 Medium:   {len(severity_levels["medium"]):3d}')
        print(f'  🟢 Low:      {len(severity_levels["low"]):3d}')
        print(f'  ⚠️  Warning:  {len(severity_levels["warning"]):3d}')
        print(f'  ℹ️  Note:     {len(severity_levels["note"]):3d}')
        print(f'  ❌ Error:    {len(severity_levels["error"]):3d}')
        print(f'  {"─"*76}')
        print(f'  Total Alerts: {total_alerts}')
        print('-' * 80)
        
        # Group all alerts by component first
        all_component_alerts = defaultdict(lambda: defaultdict(list))
        for severity in severity_order:
            for alert in severity_levels[severity]:
                all_component_alerts[alert['component']][severity].append(alert)
        
        # Print per-component breakdown
        if all_component_alerts:
            print('\n📦 ALERTS BY COMPONENT')
            print('=' * 80)
            
            for component in sorted(all_component_alerts.keys()):
                component_severities = all_component_alerts[component]
                component_total = sum(len(alerts) for alerts in component_severities.values())
                
                print(f'\n┌─ Component: {component.upper()}')
                print(f'│  Total Alerts: {component_total}')
                print('├' + '─' * 78)
                
                # Show breakdown by severity for this component
                for severity in severity_order:
                    alerts_list = component_severities.get(severity, [])
                    if alerts_list:
                        icon = severity_icons.get(severity, '•')
                        print(f'│  {icon} {severity.upper()} ({len(alerts_list)} alert{"s" if len(alerts_list) > 1 else ""})')
                        
                        for i, alert in enumerate(alerts_list[:5], 1):  # Show max 5 alerts per severity per component in console
                            location = alert['location']
                            if location:
                                path = location.get('path', 'Unknown')
                                start_line = location.get('start_line', '')
                                loc_str = f"{path}:{start_line}" if start_line else path
                            else:
                                loc_str = "Unknown"
                            
                            rule_name = alert['rule_name']
                            if len(rule_name) > 60:
                                rule_name = rule_name[:57] + '...'
                            
                            print(f'│     #{alert["number"]}: {rule_name}')
                            print(f'│          Location: {loc_str}')
                            print(f'│          Rule: {alert["rule_id"]}')
                            # Don't print separator after the last alert (up to 5 shown)
                            if i < len(alerts_list[:5]):
                                print('│     ' + '─' * 70)
                        
                        if len(alerts_list) > 5:
                            print(f'│     ... and {len(alerts_list) - 5} more {severity} alert(s)')
                
                print('└' + '─' * 78)
        else:
            print('\n✅ NO OPEN ALERTS')
            print('All security checks passed! No CodeQL alerts found.')
        
        print('\n' + '='*80)
        print(f'Full report saved to: {report_file}')
        print('='*80 + '\n')
        
        # Exit with error if critical or high severity alerts found
        critical_high_count = len(severity_levels['critical']) + len(severity_levels['high'])
        if critical_high_count > 0:
            print(f'⚠️  WARNING: Found {critical_high_count} critical/high severity alerts!')
            exit(1)

print(f'Report generated: {report_file}')
