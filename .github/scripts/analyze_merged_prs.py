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
                # Create L1 documentation placeholder in RST format
                l1_doc_path = f"evo_tools/L1Tests/docs/PR_{pr_number}_DOCUMENTATION.rst"
                
                # Extract component name if possible from file paths
                test_files = categories.get('l1_tests', [])
                component_name = "Component"
                if test_files:
                    for f in test_files:
                        if '/tests/' in f:
                            parts = f.split('/tests/')
                            if len(parts) > 1:
                                component_name = parts[1].split('/')[0]
                                break
                
                l1_content = f"""Documentation Needed for PR #{pr_number}
==========================================

Overview
--------

This documentation was automatically generated because PR #{pr_number} modified L1 test files without updating documentation.

**Original PR Information:**

- **Title**: {original_pr['title']}
- **Link**: {original_pr['html_url']}
- **Merged By**: @{original_pr['user']['login']}
- **Merged At**: {original_pr.get('merged_at', 'N/A')}

Files Changed in Original PR
-----------------------------

Test Files Modified:

"""
                for test_file in test_files:
                    l1_content += f"* ``{test_file}``\n"
                
                l1_content += f"""

Action Required - Update L1_testcases_summary.rst
--------------------------------------------------

Please update the file ``evo_tools/L1Tests/docs/L1_testcases_summary.rst`` to include these new test cases.

Follow this format:
~~~~~~~~~~~~~~~~~~~

.. _component_name_component_l1_testcases_summary:

{component_name} Component L1 Test cases Summary
-------------------------------------------------------

This section summarizes the test cases implemented in the {component_name} component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Case File Summary
   * - [UPDATE: test_file.cpp]
     - [UPDATE: count]
     - [UPDATE: Summary describing what the test suite covers, including:]
       
       * Purpose of the tests
       * Main functionality tested
       * Key scenarios covered
       * Integration points tested
       * Error handling verified

Documentation Guidelines
------------------------

For each test file added/modified, provide:

1. **Test Case Count**: Total number of test cases in the file
2. **Test Case File Summary**: Comprehensive description including:
   
   * **Purpose**: Why were these tests added/modified?
   * **Functionality**: What component functionality is being tested?
   * **Scenarios**: What test scenarios are covered?
   * **Behavior**: What are the expected behaviors and outcomes?
   * **Coverage**: What edge cases and error conditions are tested?

Example Entry
~~~~~~~~~~~~~

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Case File Summary
   * - exampleTest.cpp
     - 25
     - This test suite verifies the Example component, covering initialization, 
       configuration management, event handling, error scenarios, state transitions,
       callback mechanisms, resource management, and integration with dependent components.
       Tests validate both normal operation and edge cases including null inputs,
       invalid parameters, and resource exhaustion scenarios.

Reference Documentation
-----------------------

For format guidelines and examples, refer to:

* Main L1 test documentation: ``evo_tools/L1Tests/docs/L1_testcases_summary.rst``
* RST format guide: https://www.sphinx-doc.org/en/master/usage/restructuredtext/basics.html
* L1 Test Documentation Standards: ``.github/README_NIGHTLY_ANALYSIS.md``

Important Notes
---------------

* Use RST (reStructuredText) format
* Maintain consistent table structure
* Follow existing naming conventions
* Add entries in alphabetical order within component sections
* Ensure proper indentation (3 spaces for list-table content)
"""
                files_to_create.append((l1_doc_path, l1_content))
            
            if doc_result.get('has_l3_changes') and not doc_result.get('has_l3_docs'):
                # Create L3 documentation placeholder in RST format
                l3_doc_path = f"evo_tools/droid/docs/PR_{pr_number}_DOCUMENTATION.rst"
                
                # Extract test suite name if possible
                test_files = categories.get('l3_tests', [])
                suite_name = f"PR_{pr_number}_TestSuite"
                
                l3_content = f"""========================================
Documentation for PR #{pr_number}
========================================

.. contents:: Table of Contents
   :depth: 3
   :local:

1. Overview
===========

This documentation was automatically generated because PR #{pr_number} modified L3 test files without updating documentation.

**Original PR Information:**

- **Title**: {original_pr['title']}
- **Link**: {original_pr['html_url']}
- **Merged By**: @{original_pr['user']['login']}
- **Merged At**: {original_pr.get('merged_at', 'N/A')}

2. Files Changed in Original PR
================================

Test Scripts and Configurations Modified
-----------------------------------------

"""
                for test_file in test_files:
                    l3_content += f"* ``{test_file}``\n"
                
                l3_content += f"""

3. Action Required - Documentation Guidelines
=============================================

Please update this documentation to include the following sections:

3.1 Test Suite Details
-----------------------

Suite Configuration
~~~~~~~~~~~~~~~~~~~

Provide a table with suite configuration details:

+-------------------+-------------------------+------------------------------------------------------------------+
| Parameter         | Value                   | Description                                                      |
+===================+=========================+==================================================================+
| Suite Title       | {suite_name}            | [UPDATE: Add actual suite title]                                |
+-------------------+-------------------------+------------------------------------------------------------------+
| Suite Number      | [UPDATE]                | [UPDATE: Add suite number]                                      |
+-------------------+-------------------------+------------------------------------------------------------------+
| Test Components   | [UPDATE]                | [UPDATE: Number and description of test components]            |
+-------------------+-------------------------+------------------------------------------------------------------+
| Configuration File| [UPDATE]                | [UPDATE: Configuration files used]                              |
+-------------------+-------------------------+------------------------------------------------------------------+

3.2 Purpose of Changes
----------------------

**[UPDATE: Describe the purpose of the test changes]**

* Why were these tests added or modified?
* What functionality is being tested?
* What problem does this solve?

3.3 Test Scenarios Covered
---------------------------

**[UPDATE: List the test scenarios covered by these changes]**

Test Cases Summary
~~~~~~~~~~~~~~~~~~

+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| Test Case Name                                                | File Name                                        | Description                                                   |
+===============================================================+==================================================+===============================================================+
| [UPDATE: Test case 1]                                        | [UPDATE: File name]                             | [UPDATE: Description]                                        |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| [UPDATE: Test case 2]                                        | [UPDATE: File name]                             | [UPDATE: Description]                                        |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+

3.4 Integration Points and Dependencies
----------------------------------------

Dependencies
~~~~~~~~~~~~

**[UPDATE: List dependencies required for these tests]**

* External libraries or components
* Configuration requirements
* Environment prerequisites

Integration Points
~~~~~~~~~~~~~~~~~~

**[UPDATE: Describe integration points with other components]**

* Which middleware components are tested?
* What external services are involved?
* Data flow and communication protocols

3.5 Detailed Test Cases
========================

For each test case, provide the following structure:

Test Case: [UPDATE: Test Case Name]
------------------------------------

Scope
~~~~~

**[UPDATE: Describe the scope of the test case]**

Test Use Cases
~~~~~~~~~~~~~~

**[UPDATE: List the use cases covered]**

* Use case 1
* Use case 2

Test Steps
~~~~~~~~~~

**[UPDATE: Provide step-by-step test execution]**

1. Step 1
2. Step 2
3. Step 3

Pass Criteria
~~~~~~~~~~~~~

.. note::
   **[UPDATE: Define pass criteria]**
   
   * Condition 1
   * Condition 2

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   **[UPDATE: Define fail criteria]**
   
   * Condition 1
   * Condition 2

4. Reference Documentation
===========================

For format guidelines and examples, refer to:

* Existing L3 documentation in ``evo_tools/droid/application/java/src/com/nds/droid/app/testcases/*/docs/``
* Example: ``evo_tools/droid/application/java/src/com/nds/droid/app/testcases/AspectRatio/docs/AspectRatioSuite.rst``
* L3 Test Documentation Standards: ``.github/README_NIGHTLY_ANALYSIS.md``
"""
                files_to_create.append((l3_doc_path, l3_content))
            
            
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
            for test_file in categories.get('l1_tests', []) + categories.get('l3_tests', []):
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

#### For L3 Test Documentation:
1. Complete the RST documentation template
2. Fill in test suite configuration details
3. Document test scenarios and use cases
4. Describe integration points and dependencies
5. Add detailed test case descriptions

### 📚 Documentation Guidelines

- **L1 Tests**: Follow format in `evo_tools/L1Tests/docs/L1_testcases_summary.rst`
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
        
        # Collect missing documentation PRs
        missing_docs_prs = []
        verified_prs = []
        na_prs = []
        
        for pr_data in all_prs_data:
            doc_result = pr_data.get('doc_result')
            if doc_result:
                if doc_result.get('issues'):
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
            report += "The following PRs modified L1/L3 test files but did not include proper documentation:\n\n"
            report += "| Category | PR # | Merged Date | Creator | Files Changed | Title | Doc PR Created |\n"
            report += "|----------|------|-------------|---------|---------------|-------|----------------|\n"
            
            # Group missing docs PRs by category
            category_groups = {
                "L1 Tests": [],
                "L3 Tests": [],
                "Source Code": []
            }
            
            for pr_data in missing_docs_prs:
                pr = pr_data['pr']
                categories = pr_data['categories']
                
                # Determine category
                if categories['l1_tests']:
                    category_groups["L1 Tests"].append(pr_data)
                elif categories['l3_tests']:
                    category_groups["L3 Tests"].append(pr_data)
                else:
                    category_groups["Source Code"].append(pr_data)
            
            # Output grouped by category
            for category in ["L1 Tests", "L3 Tests", "Source Code"]:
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
            report += "- **L3 Tests**: Add documentation in `evo_tools/droid/docs/` using RST/Markdown format\n"
            report += "- Follow existing documentation structure and format in the respective directories\n"
            report += "\n---\n\n"
        
        # Add new table grouped by change type (Source code, Test, YML, Doc) - Combined into single table
        report += "## 📋 PRs Grouped by Change Type\n\n"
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
            elif categories['l1_tests'] or categories['l1_docs'] or categories['l3_tests'] or categories['l3_docs']:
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
                
                # Check if doc is needed (use green bullet for needed, white for N/A)
                doc_result = pr_data.get('doc_result')
                if doc_result and doc_result.get('issues'):
                    doc_needed = "🟢"
                else:
                    doc_needed = "⚪"
                
                # Check if doc PR was generated (use white bullet if not needed)
                doc_pr_link = pr_data.get('doc_pr_link')
                if doc_result and doc_result.get('issues'):
                    # Doc was needed
                    if doc_pr_link:
                        doc_generated = f"[Yes]({doc_pr_link})"
                    else:
                        doc_generated = "No"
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
                    
                    pr_data = {
                        'pr': pr,
                        'categories': categories,
                        'doc_result': None,
                        'doc_pr_link': None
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
                            
                            # Create documentation PR for missing docs
                            if any(issue['type'] == 'missing_docs' for issue in doc_result['issues']):
                                print(f"  📝 Creating documentation PR...")
                                doc_pr_url = self.create_documentation_pr(pr, categories, doc_result)
                                if doc_pr_url:
                                    pr_data['doc_pr_link'] = doc_pr_url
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
