#!/usr/bin/env python3
"""
Convert markdown L3 analysis report to HTML for email
"""

import sys
import re
import os

def convert_md_to_html(md_file, tag_name, run_ids, num_runs, repo):
    """Convert markdown report to formatted HTML email"""
    
    with open(md_file, "r") as f:
        content = f.read()
    
    # HTML header with inline CSS
    html = """<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<style>
body { font-family: Arial, sans-serif; line-height: 1.6; color: #333; max-width: 1200px; margin: 0 auto; padding: 20px; }
h1 { color: #0366d6; border-bottom: 3px solid #0366d6; padding-bottom: 10px; }
h2 { color: #0366d6; border-bottom: 2px solid #e1e4e8; padding-bottom: 5px; margin-top: 30px; }
h3 { color: #24292e; margin-top: 20px; }
table { border-collapse: collapse; width: 100%; margin: 15px 0; font-size: 14px; }
th { background-color: #0366d6; color: white; padding: 12px 8px; text-align: left; font-weight: bold; }
td { border: 1px solid #ddd; padding: 10px 8px; }
tr:nth-child(even) { background-color: #f6f8fa; }
tr:hover { background-color: #e1e4e8; }
.metadata { background-color: #f6f8fa; padding: 15px; margin: 20px 0; border-radius: 5px; }
a { color: #0366d6; text-decoration: none; }
a:hover { text-decoration: underline; }
</style>
</head>
<body>
"""
    
    # Add metadata section
    html += f"""
<div class='metadata'>
<h3>Daily L3 Test Automation Report</h3>
<p><strong>Date:</strong> {tag_name}</p>
<p><strong>Release Tag:</strong> {tag_name}</p>
<p><strong>Number of L3 Runs:</strong> {num_runs}</p>
<p><strong>Run IDs:</strong> {run_ids}</p>
<p><strong>Repository:</strong> {repo}</p>
</div>
"""
    
    # Convert markdown to HTML
    content = re.sub(r'^# (.+)$', r'<h1>\1</h1>', content, flags=re.MULTILINE)
    content = re.sub(r'^## (.+)$', r'<h2>\1</h2>', content, flags=re.MULTILINE)
    content = re.sub(r'^### (.+)$', r'<h3>\1</h3>', content, flags=re.MULTILINE)
    content = re.sub(r'\*\*(.+?)\*\*', r'<strong>\1</strong>', content)
    content = re.sub(r'\[(.+?)\]\((.+?)\)', r'<a href="\2">\1</a>', content)
    
    # Convert tables
    lines = content.split('\n')
    in_table = False
    result_lines = []
    
    for line in lines:
        if '|' in line:
            if not in_table:
                result_lines.append('<table>')
                in_table = True
                cells = [cell.strip() for cell in line.split('|')[1:-1]]
                result_lines.append('<thead><tr>')
                for cell in cells:
                    result_lines.append(f'<th>{cell}</th>')
                result_lines.append('</tr></thead><tbody>')
            elif '---' in line:
                continue
            else:
                cells = [cell.strip() for cell in line.split('|')[1:-1]]
                result_lines.append('<tr>')
                for cell in cells:
                    result_lines.append(f'<td>{cell}</td>')
                result_lines.append('</tr>')
        else:
            if in_table:
                result_lines.append('</tbody></table>')
                in_table = False
            if line.strip() and not line.startswith('<'):
                result_lines.append(f'<p>{line}</p>')
            else:
                result_lines.append(line)
    
    if in_table:
        result_lines.append('</tbody></table>')
    
    html += '\n'.join(result_lines)
    html += "\n</body>\n</html>"
    
    return html


if __name__ == "__main__":
    if len(sys.argv) != 6:
        print("Usage: convert_l3_report_to_html.py <md_file> <tag_name> <run_ids> <num_runs> <repo>")
        sys.exit(1)
    
    md_file = sys.argv[1]
    tag_name = sys.argv[2]
    run_ids = sys.argv[3]
    num_runs = sys.argv[4]
    repo = sys.argv[5]
    
    html = convert_md_to_html(md_file, tag_name, run_ids, num_runs, repo)
    print(html)
