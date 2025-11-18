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

# Import documentation generators
try:
    from doc_generator import L1DocGenerator, L3DocGenerator
except ImportError:
    # Handle import from same directory
    import sys
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from doc_generator import L1DocGenerator, L3DocGenerator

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
        # Initialize documentation generators
        self.l1_doc_gen = L1DocGenerator(self, repo_owner, repo_name)
        self.l3_doc_gen = L3DocGenerator(self, repo_owner, repo_name)
        
    def get_ist_time_range(self, period: str = '1day') -> tuple:
        """Get time range based on period (11 PM IST to 11 PM IST)"""
        ist = pytz.timezone('Asia/Kolkata')
        now_ist = datetime.now(ist)
        
        # Set to 11 PM (23:00) today
        end_time = now_ist.replace(hour=23, minute=0, second=0, microsecond=0)
        
        # If current time is before 11 PM, use yesterday's 11 PM as end
        if now_ist.hour < 23:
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
    
    def get_file_content(self, file_path: str, ref: str = None) -> str:
        """Get the content of a file from GitHub"""
        try:
            url = f"{self.api_base}/repos/{self.repo_owner}/{self.repo_name}/contents/{file_path}"
            params = {}
            if ref:
                params["ref"] = ref
            
            response = requests.get(url, headers=self.headers, params=params, timeout=30)
            response.raise_for_status()
            
            import base64
            content = response.json().get('content', '')
            if content:
                return base64.b64decode(content).decode('utf-8', errors='ignore')
            return ''
        except Exception as e:
            print(f"  Warning: Could not fetch content for {file_path}: {e}")
            return ''
    
    def is_significant_change(self, file_info: Dict) -> bool:
        """
        Determine if a file change is significant enough to warrant documentation.
        
        Returns True if the change includes meaningful code modifications.
        Returns False for trivial changes like:
        - Only whitespace/formatting changes
        - Only comment changes
        - Very small edits (< 5 lines of actual code)
        - Configuration-only tweaks
        """
        filename = file_info.get('filename', '')
        status = file_info.get('status', '')
        additions = file_info.get('additions', 0)
        deletions = file_info.get('deletions', 0)
        patch = file_info.get('patch', '')
        
        # New files are always significant
        if status == 'added':
            return True
        
        # Deleted files don't need new documentation
        if status == 'removed':
            return False
        
        # If no patch data available, use simple heuristics
        if not patch:
            # Require at least 5 lines of changes for significance
            return (additions + deletions) >= 5
        
        # Analyze the patch to determine significance
        significant_lines = 0
        total_change_lines = 0
        
        for line in patch.split('\n'):
            # Skip diff metadata lines
            if line.startswith('@@') or line.startswith('---') or line.startswith('+++'):
                continue
            
            # Check for added or removed lines (not context)
            if line.startswith('+') or line.startswith('-'):
                total_change_lines += 1
                stripped = line[1:].strip()
                
                # Skip empty lines
                if not stripped:
                    continue
                
                # Skip comment-only lines
                # C/C++ style comments
                if stripped.startswith('//') or stripped.startswith('/*') or stripped.startswith('*'):
                    continue
                # Python/Shell style comments
                if stripped.startswith('#'):
                    continue
                # Java/C++ block comment end
                if stripped == '*/':
                    continue
                
                # Skip lines that are only whitespace changes
                if line.startswith('+') and line[1:].isspace():
                    continue
                if line.startswith('-') and line[1:].isspace():
                    continue
                
                # This is a significant line
                significant_lines += 1
        
        # Require at least 5 significant lines of code changes
        # This filters out minor tweaks and formatting changes
        return significant_lines >= 5
    
    def categorize_changes(self, files: List[Dict]) -> Dict[str, List[str]]:
        """Categorize changed files into different types"""
        categories = {
            "l1_tests": [],
            "l1_docs": [],
            "l3_tests": [],
            "l3_docs": [],
            "l2_tests": [],
            "l2_docs": [],
            "yml_changes": [],
            "doc_updates": [],
            "source_changes": [],
            "other": []
        }
        
        for file in files:
            filename = file["filename"]
            
            # YML/Workflow changes - should NOT trigger doc generation
            if filename.startswith(".github/workflows/") and filename.endswith(('.yml', '.yaml')):
                categories["yml_changes"].append(filename)
            # L1 test changes - only actual test code changes should trigger doc generation
            elif "evo_tools/L1Tests/" in filename:
                if "/docs/" in filename or filename.endswith(('.rst', '.md', '.txt')):
                    categories["l1_docs"].append(filename)
                elif filename.endswith(('.cpp', '.cc', '.cxx', '.c', '.h', '.hpp')):
                    # Only C/C++ test files with significant changes should trigger doc generation
                    if self.is_significant_change(file):
                        categories["l1_tests"].append(filename)
                    else:
                        print(f"    ℹ️  Skipping {filename} - changes are not significant (trivial edits)")
                        categories["other"].append(filename)
                else:
                    # Other L1 files (configs, scripts, etc.) - track but don't trigger docs
                    categories["other"].append(filename)
            # L2 test changes - only actual test code changes should trigger doc generation
            elif "evo_tools/L2Tests/" in filename:
                if "/docs/" in filename or filename.endswith(('.rst', '.md', '.txt')):
                    categories["l2_docs"].append(filename)
                elif filename.endswith(('.cpp', '.cc', '.cxx', '.c', '.h', '.hpp', '.py', '.java')):
                    # Only test code files with significant changes should trigger doc generation
                    if self.is_significant_change(file):
                        categories["l2_tests"].append(filename)
                    else:
                        print(f"    ℹ️  Skipping {filename} - changes are not significant (trivial edits)")
                        categories["other"].append(filename)
                else:
                    # Other L2 files (configs, scripts, etc.) - track but don't trigger docs
                    categories["other"].append(filename)
            # L3 test changes - only actual test code changes should trigger doc generation
            elif "evo_tools/droid/" in filename:
                if "/docs/" in filename or filename.endswith(('.rst', '.md', '.txt')):
                    categories["l3_docs"].append(filename)
                elif filename.endswith(('.java', '.py', '.xml')):
                    # Only actual test files with significant changes should trigger doc generation
                    if self.is_significant_change(file):
                        categories["l3_tests"].append(filename)
                    else:
                        print(f"    ℹ️  Skipping {filename} - changes are not significant (trivial edits)")
                        categories["other"].append(filename)
                else:
                    # Other droid files (configs, build files, etc.) - track but don't trigger docs
                    categories["other"].append(filename)
            # L3 scripts - only actual test scripts should trigger doc generation (not workflow-related scripts)
            elif ".github/scripts/" in filename and any(x in filename for x in 
                   ["trigger_jenkins", "monitor_downstream", "generate_summary", 
                    "parse_daily_run", "vstb_test", "target_build"]):
                if "/docs/" in filename or filename.endswith(('.rst', '.md', '.txt')):
                    categories["l3_docs"].append(filename)
                elif filename.endswith(('.py', '.sh')):
                    # Only test-related scripts with significant changes should trigger doc generation
                    if self.is_significant_change(file):
                        categories["l3_tests"].append(filename)
                    else:
                        print(f"    ℹ️  Skipping {filename} - changes are not significant (trivial edits)")
                        categories["other"].append(filename)
                else:
                    categories["other"].append(filename)
            # Documentation updates (general docs) - should NOT trigger doc generation
            elif filename.endswith(('.md', '.rst', '.txt')) or "/docs/" in filename or "/doc/" in filename:
                categories["doc_updates"].append(filename)
            # Source code changes - only non-evo_tools, non-workflow changes should trigger doc generation
            elif (not filename.startswith("evo_tools/") and 
                  not filename.startswith(".github/") and
                  any(filename.startswith(comp + "/") for comp in 
                      ["engine", "player", "network", "core", "xtv", "helper", 
                       "security", "system", "metadata", "cmaf", "HAL", "Iris"])):
                # Only actual source code files with significant changes should trigger doc generation
                if filename.endswith(('.cpp', '.cc', '.cxx', '.c', '.h', '.hpp', '.java', '.py')):
                    if self.is_significant_change(file):
                        categories["source_changes"].append(filename)
                    else:
                        print(f"    ℹ️  Skipping {filename} - changes are not significant (trivial edits)")
                        categories["other"].append(filename)
                else:
                    categories["other"].append(filename)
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
        """Check if PR has proper documentation
        
        Only checks documentation for:
        - L1/L2/L3 test code changes (actual test files, not configs/yml)
        - Source code changes (non-evo_tools, non-workflow)
        
        Ignores:
        - YML/workflow changes
        - Documentation updates
        - Config file changes
        """
        pr_number = pr['number']
        pr_title = pr['title']
        issues = []
        warnings = []
        
        # Check L1 test changes - only for actual test code files
        if categories['l1_tests']:
            if not categories['l1_docs']:
                issues.append({
                    'type': 'missing_docs',
                    'category': 'L1',
                    'message': f"PR has L1 test code changes but NO documentation updates",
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
        
        # Check L2 test changes - only for actual test code files
        if categories['l2_tests']:
            if not categories['l2_docs']:
                issues.append({
                    'type': 'missing_docs',
                    'category': 'L2',
                    'message': f"PR has L2 test code changes but NO documentation updates",
                    'files': categories['l2_tests']
                })
            else:
                # Verify format of L2 docs (similar to L3 for now)
                for doc_file in categories['l2_docs']:
                    is_valid, message = self.verify_l3_doc_format(doc_file)
                    if not is_valid:
                        issues.append({
                            'type': 'invalid_format',
                            'category': 'L2',
                            'message': f"L2 doc format issue in {doc_file}: {message}",
                            'files': [doc_file]
                        })
                    else:
                        warnings.append({
                            'type': 'doc_verified',
                            'category': 'L2',
                            'message': f"L2 documentation verified: {doc_file}",
                            'files': [doc_file]
                        })
        
        # Check L3 test changes - only for actual test code files
        if categories['l3_tests']:
            if not categories['l3_docs']:
                issues.append({
                    'type': 'missing_docs',
                    'category': 'L3',
                    'message': f"PR has L3 test code changes but NO documentation updates",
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
            'has_l2_changes': bool(categories['l2_tests']),
            'has_l3_changes': bool(categories['l3_tests']),
            'has_l1_docs': bool(categories['l1_docs']),
            'has_l2_docs': bool(categories['l2_docs']),
            'has_l3_docs': bool(categories['l3_docs'])
        }
    
    def create_documentation_pr(self, original_pr: Dict, categories: Dict, doc_result: Dict) -> str:
        """Create a PR to add missing documentation"""
        try:
            pr_number = original_pr['number']
            
            # Get the base branch from the original PR (the branch that was merged into)
            base_branch = original_pr.get('base', {}).get('ref', 'main')
            
            # Create a new branch name for documentation PR
            doc_branch_name = f"docs/add-docs-for-pr-{pr_number}"
            
            # Get the latest commit SHA from base branch
            url = f"{self.api_base}/repos/{self.repo_owner}/{self.repo_name}/git/refs/heads/{base_branch}"
            response = requests.get(url, headers=self.headers, timeout=30)
            response.raise_for_status()
            base_sha = response.json()['object']['sha']
            
            # Create new branch
            create_branch_url = f"{self.api_base}/repos/{self.repo_owner}/{self.repo_name}/git/refs"
            branch_data = {
                "ref": f"refs/heads/{doc_branch_name}",
                "sha": base_sha
            }
            response = requests.post(create_branch_url, headers=self.headers, json=branch_data, timeout=30)
            
            # If branch already exists, delete and recreate
            if response.status_code == 422:
                # Delete existing branch
                delete_url = f"{self.api_base}/repos/{self.repo_owner}/{self.repo_name}/git/refs/heads/{doc_branch_name}"
                requests.delete(delete_url, headers=self.headers, timeout=30)
                # Recreate
                response = requests.post(create_branch_url, headers=self.headers, json=branch_data, timeout=30)
            
            response.raise_for_status()
            
            # Determine documentation files to create based on missing docs
            files_to_create = []
            doc_content_template = ""
            
            if doc_result.get('has_l1_changes') and not doc_result.get('has_l1_docs'):
                print(f"  📝 Generating L1 documentation using documentation generator...")
                
                # Get test files and generate documentation for each
                test_files = categories.get('l1_tests', [])
                l1_doc_path = f"evo_tools/L1Tests/docs/PR_{pr_number}_L1_DOCUMENTATION.rst"
                
                # Fetch content of test files and analyze them
                l1_entries = []
                for test_file in test_files:
                    if test_file.endswith(('.cpp', '.cc', '.cxx')):
                        print(f"    Analyzing {test_file}...")
                        # Get the SHA of the merged commit to fetch file content
                        merged_sha = original_pr.get('merge_commit_sha', base_sha)
                        file_content = self.get_file_content(test_file, ref=merged_sha)
                        
                        if file_content:
                            # Analyze test file
                            analysis = self.l1_doc_gen.analyze_test_file(file_content, test_file)
                            # Generate documentation entry
                            entry = self.l1_doc_gen.generate_documentation_entry(analysis)
                            l1_entries.append(entry)
                            print(f"      ✓ Found {analysis['test_count']} test cases")
                
                if l1_entries:
                    # Create comprehensive L1 documentation
                    l1_content = f"""Documentation for PR #{pr_number} - L1 Tests
{'=' * 50}

Overview
--------

This documentation was automatically generated from PR #{pr_number}.

**Original PR Information:**

- **Title**: {original_pr['title']}
- **Link**: {original_pr['html_url']}
- **Merged By**: @{original_pr['user']['login']}
- **Merged At**: {original_pr.get('merged_at', 'N/A')}

Test Files Analyzed
-------------------

The following test files were modified/added in this PR:

"""
                    for test_file in test_files:
                        l1_content += f"* ``{test_file}``\n"
                    
                    l1_content += """

Generated Documentation Entries
--------------------------------

The following entries should be added to ``evo_tools/L1Tests/docs/L1_testcases_summary.rst``:

"""
                    # Add all generated entries
                    for entry in l1_entries:
                        l1_content += entry + "\n"
                    
                    l1_content += """

Instructions
------------

1. Review the generated documentation above
2. Copy the appropriate section(s) to ``evo_tools/L1Tests/docs/L1_testcases_summary.rst``
3. Place entries in the correct component section
4. Verify test counts and summaries are accurate
5. Adjust formatting if needed to match existing entries

Reference Documentation
-----------------------

* Main L1 test documentation: ``evo_tools/L1Tests/docs/L1_testcases_summary.rst``
* L1 Test Documentation Standards: ``.github/README_NIGHTLY_ANALYSIS.md``
"""
                    files_to_create.append((l1_doc_path, l1_content))
                    print(f"    ✅ Generated L1 documentation with {len(l1_entries)} entries")
                else:
                    print(f"    ⚠️  Could not generate L1 documentation (no analyzable test files)")
            
            if doc_result.get('has_l2_changes') and not doc_result.get('has_l2_docs'):
                print(f"  📝 Generating L2 documentation...")
                
                # Get test files
                test_files = categories.get('l2_tests', [])
                l2_doc_path = f"evo_tools/L2Tests/docs/PR_{pr_number}_L2_DOCUMENTATION.rst"
                
                # Create basic L2 documentation template
                l2_content = f"""Documentation for PR #{pr_number} - L2 Tests
{'=' * 50}

Overview
--------

This documentation was automatically generated from PR #{pr_number}.

**Original PR Information:**

- **Title**: {original_pr['title']}
- **Link**: {original_pr['html_url']}
- **Merged By**: @{original_pr['user']['login']}
- **Merged At**: {original_pr.get('merged_at', 'N/A')}

Test Files Modified
-------------------

The following test files were modified/added in this PR:

"""
                for test_file in test_files:
                    l2_content += f"* ``{test_file}``\n"
                
                l2_content += """

Instructions
------------

1. Review the test files above
2. Add documentation to the appropriate L2 test documentation location
3. Describe the test scenarios and purpose
4. Document any configuration changes
5. Add test case descriptions

Reference Documentation
-----------------------

* L2 Test Documentation Standards: ``.github/README_NIGHTLY_ANALYSIS.md``
"""
                files_to_create.append((l2_doc_path, l2_content))
                print(f"    ✅ Generated L2 documentation template")
            
            if doc_result.get('has_l3_changes') and not doc_result.get('has_l3_docs'):
                print(f"  📝 Generating L3 documentation using documentation generator...")
                
                # Get test files and fetch their content
                test_files = categories.get('l3_tests', [])
                
                # Determine documentation directory based on test files
                # Try to place docs in the same directory as the tests
                if test_files:
                    first_test_file = test_files[0]
                    # Extract directory path (e.g., evo_tools/droid/application/java/src/com/nds/droid/app/testcases/SettingsSuite/)
                    test_dir = '/'.join(first_test_file.split('/')[:-1])
                    l3_doc_dir = f"{test_dir}/docs"
                    
                    # Extract suite name from directory or filename
                    suite_name = None
                    for part in first_test_file.split('/'):
                        if 'Suite' in part or 'testcases' in part:
                            if 'Suite' in part:
                                suite_name = part.replace('Suite', '').replace('.java', '')
                            break
                    
                    if not suite_name:
                        suite_name = f"PR_{pr_number}"
                    
                    l3_master_doc_path = f"{l3_doc_dir}/{suite_name}_Tests.rst"
                else:
                    l3_doc_dir = f"evo_tools/droid/docs"
                    l3_master_doc_path = f"{l3_doc_dir}/PR_{pr_number}_L3_DOCUMENTATION.rst"
                
                # Prepare file information for analysis
                files_info = []
                for test_file in test_files:
                    print(f"    Analyzing {test_file}...")
                    merged_sha = original_pr.get('merge_commit_sha', base_sha)
                    file_content = self.get_file_content(test_file, ref=merged_sha)
                    
                    files_info.append({
                        'filename': test_file,
                        'content': file_content
                    })
                
                if files_info:
                    # Prepare PR info for documentation
                    pr_info = {
                        'title': original_pr['title'],
                        'author': original_pr['user']['login'],
                        'description': original_pr.get('body', '')[:500] if original_pr.get('body') else '',
                        'url': original_pr['html_url'],
                        'merged_at': original_pr.get('merged_at', 'N/A')
                    }
                    
                    # Analyze files and generate documentation
                    analysis = self.l3_doc_gen.analyze_test_files(files_info, pr_info)
                    
                    # Generate master documentation file
                    l3_master_content = self.l3_doc_gen.generate_documentation(analysis)
                    files_to_create.append((l3_master_doc_path, l3_master_content))
                    
                    # Generate individual test case documentation files
                    for test_case in analysis['test_cases']:
                        tc_filename = test_case['filename'].replace('.java', '.rst').replace('.py', '.rst')
                        tc_doc_path = f"{l3_doc_dir}/{tc_filename}"
                        tc_content = self.l3_doc_gen.generate_individual_test_case_doc(test_case)
                        files_to_create.append((tc_doc_path, tc_content))
                    
                    print(f"    ✅ Generated L3 documentation: 1 master file + {len(analysis['test_cases'])} test case files")
                else:
                    print(f"    ⚠️  Could not generate L3 documentation (no analyzable test files)")
            
            
            
            # Create commits for each file
            for file_path, content in files_to_create:
                # Create blob
                blob_url = f"{self.api_base}/repos/{self.repo_owner}/{self.repo_name}/git/blobs"
                blob_data = {
                    "content": content,
                    "encoding": "utf-8"
                }
                response = requests.post(blob_url, headers=self.headers, json=blob_data, timeout=30)
                response.raise_for_status()
                blob_sha = response.json()['sha']
                
                # Get current tree
                tree_url = f"{self.api_base}/repos/{self.repo_owner}/{self.repo_name}/git/trees/{base_sha}"
                response = requests.get(tree_url, headers=self.headers, timeout=30)
                response.raise_for_status()
                
                # Create new tree
                create_tree_url = f"{self.api_base}/repos/{self.repo_owner}/{self.repo_name}/git/trees"
                tree_data = {
                    "base_tree": base_sha,
                    "tree": [{
                        "path": file_path,
                        "mode": "100644",
                        "type": "blob",
                        "sha": blob_sha
                    }]
                }
                response = requests.post(create_tree_url, headers=self.headers, json=tree_data, timeout=30)
                response.raise_for_status()
                new_tree_sha = response.json()['sha']
                
                # Create commit
                commit_url = f"{self.api_base}/repos/{self.repo_owner}/{self.repo_name}/git/commits"
                commit_data = {
                    "message": f"docs: Add documentation placeholder for PR #{pr_number}",
                    "tree": new_tree_sha,
                    "parents": [base_sha]
                }
                response = requests.post(commit_url, headers=self.headers, json=commit_data, timeout=30)
                response.raise_for_status()
                new_commit_sha = response.json()['sha']
                
                # Update branch reference
                update_ref_url = f"{self.api_base}/repos/{self.repo_owner}/{self.repo_name}/git/refs/heads/{doc_branch_name}"
                ref_data = {
                    "sha": new_commit_sha,
                    "force": True
                }
                response = requests.patch(update_ref_url, headers=self.headers, json=ref_data, timeout=30)
                response.raise_for_status()
                
                base_sha = new_commit_sha  # Update for next file
            
            # Create pull request
            pr_url = f"{self.api_base}/repos/{self.repo_owner}/{self.repo_name}/pulls"
            
            # Build file list with descriptions
            files_list = ""
            for file_path, _ in files_to_create:
                file_type = "L1 Test Documentation" if "L1Tests" in file_path else "L3 Test Documentation"
                files_list += f"- [`{file_path}`]({original_pr['html_url'].replace('/pull/', '/blob/main/')}) - {file_type}\n"
            
            pr_body = f"""## 📝 Automated Documentation PR

This PR was automatically created by DocAgent because PR #{pr_number} modified test files without updating documentation.

### Original PR Details
- **Title**: {original_pr['title']}
- **Link**: {original_pr['html_url']}
- **Merged By**: @{original_pr['user']['login']}
- **Merged At**: {original_pr.get('merged_at', 'N/A')}

### Test Files Modified in Original PR
"""
            
            # List test files that were changed
            for test_file in categories.get('l1_tests', []) + categories.get('l2_tests', []) + categories.get('l3_tests', []):
                pr_body += f"- `{test_file}`\n"
            
            pr_body += f"""

### 📄 Documentation Files Created

The following documentation placeholder files have been created with comprehensive templates:

{files_list}

### ✅ Action Required

Please review and update the placeholder documentation files:

#### For L1 Test Documentation:
1. Update ``evo_tools/L1Tests/docs/L1_testcases_summary.rst`` 
2. Add entries to the appropriate component section
3. Include test case count and comprehensive summary
4. Follow RST format with proper list-table structure

#### For L2 Test Documentation:
1. Complete the RST documentation template
2. Describe test scenarios and configurations
3. Document integration test cases
4. Add test case descriptions

#### For L3 Test Documentation:
1. Complete the RST documentation template
2. Fill in test suite configuration details
3. Document test scenarios and use cases
4. Describe integration points and dependencies
5. Add detailed test case descriptions

### 📚 Documentation Guidelines

- **L1 Tests**: Follow format in `evo_tools/L1Tests/docs/L1_testcases_summary.rst`
- **L2 Tests**: Follow format in `evo_tools/L2Tests/docs/` (if available)
- **L3 Tests**: Follow format in `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/*/docs/*.rst`
- **Reference**: See `.github/README_NIGHTLY_ANALYSIS.md` for standards

### 🔍 What to Document

#### Test Scripts and Configurations:
- List all test scripts added or modified
- Describe configuration changes
- Explain parameter updates

#### Purpose of Changes:
- Why were these tests added/modified?
- What problem do they solve?
- What functionality is being tested?

#### Test Scenarios Covered:
- Positive test cases
- Negative test cases
- Edge cases and boundary conditions
- Error handling scenarios

#### Integration Points and Dependencies:
- Component dependencies
- External service integrations
- Configuration requirements
- Environment prerequisites
"""
            
            pr_data = {
                "title": f"docs: Add missing documentation for PR #{pr_number}",
                "body": pr_body,
                "head": doc_branch_name,
                "base": base_branch
            }
            response = requests.post(pr_url, headers=self.headers, json=pr_data, timeout=30)
            response.raise_for_status()
            
            new_pr_url = response.json()['html_url']
            print(f"  ✅ Created documentation PR: {new_pr_url}")
            return new_pr_url
            
        except Exception as e:
            print(f"  ❌ Failed to create documentation PR: {e}")
            import traceback
            traceback.print_exc()
            return None
    
    def generate_report(self, all_prs_data: List[Dict], start_time: datetime, end_time: datetime) -> str:
        """Generate markdown report with executive summary tables by category"""
        report = f"""# DocAgent Report

**Analysis Period:** {start_time.strftime('%Y-%m-%d %I:%M %p IST')} to {end_time.strftime('%Y-%m-%d %I:%M %p IST')}

**Total PRs Merged:** {len(all_prs_data)}

---

"""
        
        # Group PRs by primary category
        grouped_prs = {
            "Source Changes": [],
            "L1 Changes": [],
            "L2 Changes": [],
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
            elif categories['l2_tests'] or categories['l2_docs']:
                grouped_prs["L2 Changes"].append(pr_data)
            elif categories['l3_tests'] or categories['l3_docs']:
                grouped_prs["L3 Changes"].append(pr_data)
            elif categories['yml_changes']:
                grouped_prs["YML Changes"].append(pr_data)
            elif categories['doc_updates']:
                grouped_prs["Doc Updates"].append(pr_data)
        
        # Collect missing documentation PRs
        missing_docs_prs = []
        verified_prs = []
        na_prs = []
        
        for pr_data in all_prs_data:
            doc_result = pr_data.get('doc_result')
            if doc_result:
                if doc_result.get('issues'):
                    # Check if this PR also has warnings (docs were included but maybe had issues)
                    # If it has BOTH issues AND warnings, it means docs were included in PR
                    # but had format issues - still needs action
                    if doc_result.get('warnings'):
                        # Docs were included in the PR (verified warnings exist)
                        # Only add to missing if there are actual missing_docs issues (not just invalid_format)
                        has_missing_docs = any(issue['type'] == 'missing_docs' for issue in doc_result.get('issues', []))
                        if has_missing_docs:
                            missing_docs_prs.append(pr_data)
                        else:
                            # Format issues only - docs were included, just need fixing
                            verified_prs.append(pr_data)
                    else:
                        # No warnings means no docs were included at all
                        missing_docs_prs.append(pr_data)
                elif doc_result.get('warnings'):
                    verified_prs.append(pr_data)
                else:
                    na_prs.append(pr_data)
            else:
                na_prs.append(pr_data)
        
        # Add Missing Documentation table first if there are any (with Category grouping)
        if missing_docs_prs:
            report += "## 🟢 Doc Generated (Action/merge Required)\n\n"
            report += "The following PRs modified L1/L2/L3 test files but did not include proper documentation:\n\n"
            report += "| Category | PR # | Merged Date | Creator | Files Changed | Title | Doc PR Created |\n"
            report += "|----------|------|-------------|---------|---------------|-------|----------------|\n"
            
            # Group missing docs PRs by category
            category_groups = {
                "L1 Tests": [],
                "L2 Tests": [],
                "L3 Tests": [],
                "Source Code": []
            }
            
            for pr_data in missing_docs_prs:
                pr = pr_data['pr']
                categories = pr_data['categories']
                
                # Determine category
                if categories['l1_tests']:
                    category_groups["L1 Tests"].append(pr_data)
                elif categories['l2_tests']:
                    category_groups["L2 Tests"].append(pr_data)
                elif categories['l3_tests']:
                    category_groups["L3 Tests"].append(pr_data)
                else:
                    category_groups["Source Code"].append(pr_data)
            
            # Output grouped by category
            for category in ["L1 Tests", "L2 Tests", "L3 Tests", "Source Code"]:
                prs_in_category = category_groups[category]
                if not prs_in_category:
                    continue
                
                for idx, pr_data in enumerate(prs_in_category):
                    pr = pr_data['pr']
                    categories = pr_data['categories']
                    
                    # Count all files
                    all_files = []
                    for cat_files in categories.values():
                        all_files.extend(cat_files)
                    
                    pr_number = pr['number']
                    title = pr['title']
                    if len(title) > 50:
                        title = title[:47] + "..."
                    files_count = len(all_files)
                    pr_link = pr['html_url']
                    creator = pr['user']['login']
                    
                    # Get merged date
                    merged_at = pr.get('merged_at', 'N/A')
                    if merged_at != 'N/A':
                        # Parse and format the date
                        merged_date = datetime.strptime(merged_at, "%Y-%m-%dT%H:%M:%SZ")
                        merged_date_str = merged_date.strftime("%Y-%m-%d")
                    else:
                        merged_date_str = "N/A"
                    
                    # Check if doc PR was created
                    doc_pr_link = pr_data.get('doc_pr_link')
                    if doc_pr_link:
                        doc_pr_status = f"[Yes]({doc_pr_link})"
                    else:
                        doc_pr_status = "No"
                    
                    # Show category only for first row of each group
                    category_display = category if idx == 0 else ""
                    
                    report += f"| {category_display} | [#{pr_number}]({pr_link}) | {merged_date_str} | @{creator} | {files_count} | {title} | {doc_pr_status} |\n"
            
            report += "\n### Action Required:\n"
            report += "Please update the documentation for the above PRs following the guidelines:\n"
            report += "- **L1 Tests**: Update `evo_tools/L1Tests/docs/L1_testcases_summary.rst` using RST format\n"
            report += "- **L2 Tests**: Add documentation in `evo_tools/L2Tests/docs/` using RST/Markdown format\n"
            report += "- **L3 Tests**: Add documentation in `evo_tools/droid/docs/` using RST/Markdown format\n"
            report += "- Follow existing documentation structure and format in the respective directories\n"
            report += "\n---\n\n"
        
        # Add new table grouped by change type (Source code, Test, YML, Doc) - Combined into single table
        report += "## 📋 PRs Grouped by Change Type\n\n"
        report += "**Legend:**\n"
        report += "- **Doc Needed**: 🟢 = Action required (no docs in PR) | ✅ = Already included in PR | ⚪ = N/A\n"
        report += "- **Doc Generated**: [Yes] = Auto-generated doc PR | No = Not generated | ✅ = Included in PR | ⚪ = N/A\n\n"
        report += "| Change Type | PR # | Merged Date | Files Changed | Title | Creator | Doc Needed | Doc Generated |\n"
        report += "|-------------|------|-------------|---------------|-------|---------|------------|---------------|\n"
        
        # Categorize PRs by change type and sort by merged date
        change_type_groups = {
            "Source code": [],
            "Test": [],
            "YML": [],
            "Doc": []
        }
        
        for pr_data in all_prs_data:
            pr = pr_data['pr']
            categories = pr_data['categories']
            
            # Determine primary change type
            if categories['source_changes']:
                change_type_groups["Source code"].append(pr_data)
            elif categories['l1_tests'] or categories['l1_docs'] or categories['l2_tests'] or categories['l2_docs'] or categories['l3_tests'] or categories['l3_docs']:
                change_type_groups["Test"].append(pr_data)
            elif categories['yml_changes']:
                change_type_groups["YML"].append(pr_data)
            elif categories['doc_updates']:
                change_type_groups["Doc"].append(pr_data)
        
        # Output PRs grouped by change type in order: Source code, Test, YML, Doc
        for change_type in ["Source code", "Test", "YML", "Doc"]:
            prs_list = change_type_groups[change_type]
            if not prs_list:
                continue
            
            # Sort by merged date (latest to oldest)
            prs_list.sort(key=lambda x: x['pr'].get('merged_at', ''), reverse=True)
            
            for idx, pr_data in enumerate(prs_list):
                pr = pr_data['pr']
                categories = pr_data['categories']
                
                pr_number = pr['number']
                title = pr['title']
                if len(title) > 50:
                    title = title[:47] + "..."
                creator = pr['user']['login']
                pr_link = pr['html_url']
                
                # Get merged date
                merged_at = pr.get('merged_at', 'N/A')
                if merged_at != 'N/A':
                    # Parse and format the date
                    merged_date = datetime.strptime(merged_at, "%Y-%m-%dT%H:%M:%SZ")
                    merged_date_str = merged_date.strftime("%Y-%m-%d")
                else:
                    merged_date_str = "N/A"
                
                # Count files changed
                all_files = []
                for cat_files in categories.values():
                    all_files.extend(cat_files)
                files_count = len(all_files)
                
                # Check if doc is needed and if it was included in PR
                doc_result = pr_data.get('doc_result')
                has_warnings = doc_result and doc_result.get('warnings')
                has_issues = doc_result and doc_result.get('issues')
                
                # Determine Doc Needed status
                if has_issues:
                    # Check if docs were included (has warnings) or completely missing
                    if has_warnings:
                        # Docs were included in the PR - show as green/complete
                        doc_needed = "✅"  # Green checkmark - docs included
                    else:
                        # Docs not included - needs action
                        doc_needed = "🟢"  # Green circle - action needed
                else:
                    doc_needed = "⚪"  # White circle - N/A
                
                # Check if doc PR was generated
                doc_pr_link = pr_data.get('doc_pr_link')
                if has_issues and not has_warnings:
                    # Doc was needed and NOT included in PR
                    if doc_pr_link:
                        doc_generated = f"[Yes]({doc_pr_link})"
                    else:
                        doc_generated = "No"
                elif has_warnings:
                    # Docs were included in the PR
                    doc_generated = "✅"  # Included in PR
                else:
                    # Doc not needed
                    doc_generated = "⚪"
                
                # Show change type only for first row of each group
                change_type_display = change_type if idx == 0 else ""
                
                report += f"| {change_type_display} | [#{pr_number}]({pr_link}) | {merged_date_str} | {files_count} | {title} | @{creator} | {doc_needed} | {doc_generated} |\n"
        
        report += "\n---\n\n"
        
        # Add Consolidated Summary section at the end - New format with Total PR, Creator, Doc Missed
        report += "## 📊 Consolidated Summary Across All Layers\n\n"
        report += "| Total PR | Creator | Doc Missed |\n"
        report += "|----------|---------|------------|\n"
        
        # Group by creator
        creator_stats = defaultdict(lambda: {'total': 0, 'doc_missed': 0})
        for pr_data in all_prs_data:
            pr = pr_data['pr']
            creator = pr['user']['login']
            creator_stats[creator]['total'] += 1
            
            # Check if doc is missed
            doc_result = pr_data.get('doc_result')
            if doc_result and doc_result.get('issues'):
                creator_stats[creator]['doc_missed'] += 1
        
        # Sort by creator name
        for creator in sorted(creator_stats.keys()):
            stats = creator_stats[creator]
            report += f"| {stats['total']} | @{creator} | {stats['doc_missed']} |\n"
        
        report += "\n"
        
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
                    
                    # Print what types of changes were detected
                    change_summary = []
                    if categories['l1_tests']:
                        change_summary.append(f"L1 test code ({len(categories['l1_tests'])} files)")
                    if categories['l2_tests']:
                        change_summary.append(f"L2 test code ({len(categories['l2_tests'])} files)")
                    if categories['l3_tests']:
                        change_summary.append(f"L3 test code ({len(categories['l3_tests'])} files)")
                    if categories['source_changes']:
                        change_summary.append(f"source code ({len(categories['source_changes'])} files)")
                    if categories['yml_changes']:
                        change_summary.append(f"YML/workflow ({len(categories['yml_changes'])} files)")
                    if categories['doc_updates']:
                        change_summary.append(f"docs ({len(categories['doc_updates'])} files)")
                    if categories['l1_docs']:
                        change_summary.append(f"L1 docs ({len(categories['l1_docs'])} files)")
                    if categories['l2_docs']:
                        change_summary.append(f"L2 docs ({len(categories['l2_docs'])} files)")
                    if categories['l3_docs']:
                        change_summary.append(f"L3 docs ({len(categories['l3_docs'])} files)")
                    
                    if change_summary:
                        print(f"  Changes detected: {', '.join(change_summary)}")
                    else:
                        print(f"  No categorized changes detected")
                    
                    pr_data = {
                        'pr': pr,
                        'categories': categories,
                        'doc_result': None,
                        'doc_pr_link': None
                    }
                    
                    # Check documentation ONLY for L1/L2/L3 test code changes or source code changes
                    # Ignore YML changes and doc updates
                    needs_doc_check = (categories['l1_tests'] or 
                                      categories['l2_tests'] or 
                                      categories['l3_tests'] or 
                                      categories['source_changes'])
                    
                    if needs_doc_check:
                        doc_result = self.check_pr_documentation(pr, categories)
                        pr_data['doc_result'] = doc_result
                        
                        # Print immediate feedback
                        if doc_result['issues']:
                            print(f"  ⚠️  Documentation issues found: {len(doc_result['issues'])}")
                            for issue in doc_result['issues']:
                                print(f"    - {issue['message']}")
                            l1_l3_issues.append(doc_result)
                            
                            # Create documentation PR for missing docs
                            if any(issue['type'] == 'missing_docs' for issue in doc_result['issues']):
                                print(f"  📝 Creating documentation PR...")
                                doc_pr_url = self.create_documentation_pr(pr, categories, doc_result)
                                if doc_pr_url:
                                    pr_data['doc_pr_link'] = doc_pr_url
                        else:
                            print(f"  ✅ Documentation verified")
                    else:
                        # PR only has YML changes or doc updates - no doc check needed
                        if categories['yml_changes'] and not any([categories['l1_tests'], 
                                                                  categories['l2_tests'],
                                                                  categories['l3_tests'], 
                                                                  categories['source_changes']]):
                            print(f"  ℹ️  Only YML/workflow changes - no documentation check needed")
                        elif categories['doc_updates'] and not any([categories['l1_tests'], 
                                                                    categories['l2_tests'],
                                                                    categories['l3_tests'], 
                                                                    categories['source_changes']]):
                            print(f"  ℹ️  Only documentation updates - no documentation check needed")
                        else:
                            print(f"  ℹ️  No test code or source code changes")
                    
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
            
            # Write to GitHub Actions summary if available
            github_step_summary = os.environ.get("GITHUB_STEP_SUMMARY")
            if github_step_summary:
                try:
                    with open(github_step_summary, "a") as f:
                        f.write(report)
                    print(f"Report also written to GitHub Actions Summary")
                except Exception as e:
                    print(f"Warning: Could not write to GitHub Actions Summary: {e}")
            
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
            print(f"PRs with L1/L2/L3 test code issues: {len(l1_l3_issues)}")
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

## L2 Test Documentation
- [L2 Tests Documentation](../../evo_tools/L2Tests/docs/)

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
