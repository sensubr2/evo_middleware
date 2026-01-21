#!/usr/bin/env python3
"""
Convert markdown L3 analysis report to HTML for email
"""

import sys
import re
import os
import base64

def make_test_level_summary_collapsible(html_content):
    """
    Make the 'Test-Level Failure Summary' section collapsible.
    The section starts with <h2>Test-Level Failure Summary</h2> and ends before the next <h2> tag.
    By default, the section is collapsed (hidden).
    """
    lines = html_content.split('\n')
    result_lines = []
    in_test_level_section = False
    
    for line in lines:
        # Check if this is the Test-Level Failure Summary h2 tag
        if '<h2>Test-Level Failure Summary</h2>' in line:
            in_test_level_section = True
            # Add the h2 with collapsible class and onclick handler
            result_lines.append('<h2 class="collapsible-header collapsed" onclick="toggleCollapsible(this)">Test-Level Failure Summary</h2>')
            result_lines.append('<div class="collapsible-content collapsed">')
            continue
        
        # If we're in the section and encounter the next h2, close the collapsible div
        if in_test_level_section and '<h2>' in line:
            result_lines.append('</div>')
            in_test_level_section = False
            result_lines.append(line)
            continue
        
        result_lines.append(line)
    
    # If the section was still open at the end, close it
    if in_test_level_section:
        result_lines.append('</div>')
    
    return '\n'.join(result_lines)

def convert_md_to_html(md_file, tag_name, run_ids, num_runs, repo):
    """Convert markdown report to formatted HTML email"""
    
    with open(md_file, "r") as f:
        content = f.read()
    
    # Get the directory of the markdown file for resolving relative image paths
    md_dir = os.path.dirname(os.path.abspath(md_file))
    
    # Remove <details> and <summary> tags from markdown (for Test-Level Failure Summary)
    # These will be replaced with JavaScript-based collapsible for better email client support
    # Pattern: <details>\n<summary>...</summary>\n -> (empty)
    # Pattern: </details> -> (empty)
    content = re.sub(r'<details>\s*\n\s*<summary>.*?</summary>\s*\n', '', content, flags=re.DOTALL)
    content = re.sub(r'</details>', '', content)
    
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
h4 { color: #0366d6; margin-top: 15px; margin-bottom: 10px; }
table { border-collapse: collapse; width: 100%; margin: 15px 0; font-size: 14px; }
th { background-color: #0366d6; color: white; padding: 12px 8px; text-align: left; font-weight: bold; }
td { border: 1px solid #ddd; padding: 10px 8px; }
tr:nth-child(even) { background-color: #f6f8fa; }
tr:hover { background-color: #e1e4e8; }
.metadata { background-color: #f6f8fa; padding: 15px; margin: 20px 0; border-radius: 5px; }
.executive-summary { background-color: #fff3cd; border-left: 4px solid #ffc107; padding: 15px; margin: 15px 0; border-radius: 5px; }
.project-section { margin: 20px 0; padding: 20px; border-radius: 8px; }
.project-tataplay { background-color: #e3f2fd; }
.project-airtel { background-color: #f3e5f5; }
.project-bein { background-color: #fff9c4; }
.project-beinc { background-color: #e0f2f1; }
.project-default { background-color: #f5f5f5; }
img { max-width: 100%; height: auto; margin: 15px 0; display: block; }
a { color: #0366d6; text-decoration: none; }
a:hover { text-decoration: underline; }
.collapsible-header { cursor: pointer; user-select: none; display: flex; align-items: center; }
.collapsible-header::before { content: '▼'; display: inline-block; margin-right: 10px; transition: transform 0.3s; }
.collapsible-header.collapsed::before { transform: rotate(-90deg); }
.collapsible-content { max-height: 5000px; overflow: hidden; transition: max-height 0.3s ease-out; }
.collapsible-content.collapsed { max-height: 0; }
</style>
<script>
function toggleCollapsible(element) {
  element.classList.toggle('collapsed');
  const content = element.nextElementSibling;
  if (content && content.classList.contains('collapsible-content')) {
    content.classList.toggle('collapsed');
  }
}
</script>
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
    
    # Convert markdown images to HTML img tags BEFORE converting links
    # This handles both file references and data URIs
    def convert_image(match):
        alt_text = match.group(1)
        img_src = match.group(2)
        
        # If it's already a data URI, use it directly
        if img_src.startswith('data:'):
            return f'<img src="{img_src}" alt="{alt_text}" />'
        
        # Otherwise, try to load the image file and convert to base64
        # Look for the image in the same directory as the markdown file
        img_path = os.path.join(md_dir, img_src)
        
        if os.path.exists(img_path):
            try:
                with open(img_path, 'rb') as img_file:
                    img_data = img_file.read()
                    img_base64 = base64.b64encode(img_data).decode('utf-8')
                    
                    # Detect MIME type from file extension
                    _, ext = os.path.splitext(img_path.lower())
                    mime_types = {
                        '.png': 'image/png',
                        '.jpg': 'image/jpeg',
                        '.jpeg': 'image/jpeg',
                        '.gif': 'image/gif',
                        '.svg': 'image/svg+xml',
                        '.webp': 'image/webp'
                    }
                    mime_type = mime_types.get(ext, 'image/png')  # Default to PNG for L3 test charts
                    
                    return f'<img src="data:{mime_type};base64,{img_base64}" alt="{alt_text}" />'
            except (IOError, OSError, PermissionError) as e:
                print(f"Warning: Could not read image file {img_path}: {e}. Using original path as fallback.", file=sys.stderr)
                # Fallback to regular img tag with file path
                return f'<img src="{img_src}" alt="{alt_text}" />'
        else:
            # Image file not found, use the path as-is
            print(f"Warning: Image file not found: {img_path}", file=sys.stderr)
            return f'<img src="{img_src}" alt="{alt_text}" />'
    
    content = re.sub(r'!\[([^\]]*)\]\(([^)]+)\)', convert_image, content)
    
    # Convert markdown to HTML
    content = re.sub(r'^# (.+)$', r'<h1>\1</h1>', content, flags=re.MULTILINE)
    content = re.sub(r'^## (.+)$', r'<h2>\1</h2>', content, flags=re.MULTILINE)
    content = re.sub(r'^### (.+)$', r'<h3>\1</h3>', content, flags=re.MULTILINE)
    content = re.sub(r'^#### (.+)$', r'<h4>\1</h4>', content, flags=re.MULTILINE)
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
    
    # Join the lines first
    html_content = '\n'.join(result_lines)
    
    # Make "Test-Level Failure Summary" section collapsible (collapsed by default)
    html_content = make_test_level_summary_collapsible(html_content)
    
    # Wrap h4 project sections in colored divs
    # Projects: Tataplay, Airtel, Bein, Beinc (case-insensitive matching)
    project_names = ['tataplay', 'airtel', 'bein', 'beinc']
    
    # Split by h4 tags and wrap project sections
    lines_with_sections = html_content.split('\n')
    final_lines = []
    in_project_section = False
    current_project = None
    
    for i, line in enumerate(lines_with_sections):
        # Check if this is an h4 tag with a project name
        if '<h4>' in line:
            # Extract project name
            h4_match = re.search(r'<h4>([^<]+)</h4>', line)
            if h4_match:
                project_text = h4_match.group(1).strip().lower()
                # Check if it's a known project (case-insensitive)
                for proj in project_names:
                    if proj in project_text:
                        # Close previous project section if open
                        if in_project_section:
                            final_lines.append('</div>')
                        # Start new project section
                        project_class = f"project-{proj}"
                        final_lines.append(f'<div class="project-section {project_class}">')
                        in_project_section = True
                        current_project = proj
                        break
        
        # Check if we should close the section (next h3 or h2 that's not within the project)
        if in_project_section and ('<h2>' in line or ('<h3>' in line and '📊' in line)):
            final_lines.append('</div>')
            in_project_section = False
            current_project = None
        
        final_lines.append(line)
    
    # Close any open project section
    if in_project_section:
        final_lines.append('</div>')
    
    html += '\n'.join(final_lines)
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
