#!/usr/bin/env python3
"""
Documentation Generator Module
Generates actual documentation content by analyzing test files from PRs.
"""

import re
from typing import Dict, List, Tuple, Optional


class L1DocGenerator:
    """Generates L1 test documentation in RST format"""
    
    def __init__(self, github_api, repo_owner: str, repo_name: str):
        self.github_api = github_api
        self.repo_owner = repo_owner
        self.repo_name = repo_name
    
    def analyze_test_file(self, file_content: str, filename: str) -> Dict:
        """
        Analyze L1 test file content and extract test information
        
        Returns:
            Dict with test_cases, test_count, component_name, summary
        """
        test_cases = []
        component_name = self._extract_component_name(filename)
        
        # Extract test cases using TEST_F or TEST_P patterns
        test_patterns = [
            r'TEST_F\s*\(\s*(\w+)\s*,\s*(\w+)\s*\)',
            r'TEST_P\s*\(\s*(\w+)\s*,\s*(\w+)\s*\)',
            r'TEST\s*\(\s*(\w+)\s*,\s*(\w+)\s*\)'
        ]
        
        for pattern in test_patterns:
            matches = re.finditer(pattern, file_content)
            for match in matches:
                test_fixture = match.group(1)
                test_name = match.group(2)
                
                # Try to find test case number and description
                test_case_num = self._find_test_case_number(file_content, match.start())
                brief_desc = self._find_brief_description(file_content, match.start())
                details = self._find_test_details(file_content, match.start())
                
                test_cases.append({
                    'number': test_case_num,
                    'name': test_name,
                    'fixture': test_fixture,
                    'brief': brief_desc,
                    'details': details,
                    'type': 'Parameterized' if 'TEST_P' in pattern else 'Standard'
                })
        
        # Handle parameterized test instantiations
        param_tests = self._extract_parameterized_tests(file_content)
        if param_tests:
            test_cases.extend(param_tests)
        
        # Generate summary based on test case analysis
        summary = self._generate_test_summary(test_cases, component_name, filename)
        
        return {
            'test_cases': test_cases,
            'test_count': len(test_cases),
            'component_name': component_name,
            'summary': summary,
            'filename': filename
        }
    
    def _extract_component_name(self, filename: str) -> str:
        """Extract component name from filename"""
        # Try to extract from path like evo_tools/L1Tests/tests/ComponentName/...
        match = re.search(r'evo_tools/L1Tests/tests/([^/]+)/', filename)
        if match:
            return match.group(1)
        
        # Try to extract from filename like test_ComponentName.cpp
        match = re.search(r'test_(\w+)\.cpp', filename)
        if match:
            return match.group(1)
        
        return "Component"
    
    def _find_test_case_number(self, content: str, pos: int) -> str:
        """Find test case number from comments before test"""
        # Look backwards from pos for test case number comment
        lines_before = content[:pos].split('\n')[-20:]  # Check last 20 lines
        
        for line in reversed(lines_before):
            match = re.search(r'@Test Case Number:\s*(\w+)', line, re.IGNORECASE)
            if match:
                return match.group(1)
            
            match = re.search(r'TC[_-](\d+)', line, re.IGNORECASE)
            if match:
                return f"TC_{match.group(1)}"
        
        return "TC_XXX"
    
    def _find_brief_description(self, content: str, pos: int) -> str:
        """Find brief description from comments"""
        lines_before = content[:pos].split('\n')[-20:]
        
        for line in reversed(lines_before):
            match = re.search(r'@brief\s+(.+)', line, re.IGNORECASE)
            if match:
                return match.group(1).strip()
        
        return "Test case description"
    
    def _find_test_details(self, content: str, pos: int) -> str:
        """Find detailed test description"""
        lines_before = content[:pos].split('\n')[-30:]
        
        details = []
        in_details = False
        
        for line in reversed(lines_before):
            if '@details' in line.lower() or '@return' in line.lower():
                in_details = True
                # Extract text after @details or @return
                match = re.search(r'@(?:details|return)\s+(.+)', line, re.IGNORECASE)
                if match:
                    details.insert(0, match.group(1).strip())
            elif in_details and line.strip().startswith('*'):
                # Continuation of comment
                text = line.strip().lstrip('*').strip()
                if text:
                    details.insert(0, text)
            elif in_details and not line.strip().startswith('*'):
                break
        
        return ' '.join(details) if details else "Test validates functionality"
    
    def _extract_parameterized_tests(self, content: str) -> List[Dict]:
        """Extract parameterized test instances"""
        param_tests = []
        
        # Find INSTANTIATE_TEST_SUITE_P
        pattern = r'INSTANTIATE_TEST_SUITE_P\s*\(\s*(\w+)\s*,\s*(\w+)\s*,\s*::testing::Values\s*\((.*?)\)\s*\)'
        matches = re.finditer(pattern, content, re.DOTALL)
        
        for match in matches:
            suite_name = match.group(1)
            fixture = match.group(2)
            params_str = match.group(3)
            
            # Count parameters
            params = self._parse_test_parameters(params_str)
            
            for idx, param in enumerate(params, 1):
                param_tests.append({
                    'number': f'TC_PARAM_{idx:03d}',
                    'name': f'{suite_name}_{idx}',
                    'fixture': fixture,
                    'brief': f'Parameterized test with {param}',
                    'details': f'Test execution with parameter: {param}',
                    'type': 'Parameterized'
                })
        
        return param_tests
    
    def _parse_test_parameters(self, params_str: str) -> List[str]:
        """Parse parameter values from parameterized test"""
        # This is a simplified parser - may need enhancement for complex types
        params = []
        
        # Try to find tuple parameters
        tuple_pattern = r'std::make_tuple\s*\(([^)]+)\)'
        tuples = re.findall(tuple_pattern, params_str)
        
        if tuples:
            params = [f'tuple({t.strip()})' for t in tuples]
        else:
            # Simple comma-separated values
            values = [v.strip() for v in params_str.split(',') if v.strip()]
            params = values
        
        return params if params else ['param']
    
    def _generate_test_summary(self, test_cases: List[Dict], component: str, filename: str) -> str:
        """Generate comprehensive test summary"""
        if not test_cases:
            return f"Test suite for {component} component covering various scenarios."
        
        # Analyze test names to infer tested functionality
        positive_tests = [tc for tc in test_cases if 'positive' in tc['name'].lower()]
        negative_tests = [tc for tc in test_cases if 'negative' in tc['name'].lower()]
        error_tests = [tc for tc in test_cases if 'error' in tc['name'].lower()]
        
        summary_parts = [
            f"This test suite verifies the {component} component",
        ]
        
        # Add functionality areas
        functionality = set()
        for tc in test_cases:
            name_lower = tc['name'].lower()
            if 'init' in name_lower:
                functionality.add('initialization')
            if 'config' in name_lower:
                functionality.add('configuration')
            if 'create' in name_lower or 'destroy' in name_lower:
                functionality.add('lifecycle management')
            if 'get' in name_lower or 'set' in name_lower:
                functionality.add('getter/setter operations')
            if 'callback' in name_lower or 'event' in name_lower:
                functionality.add('event handling')
            if 'null' in name_lower or 'invalid' in name_lower:
                functionality.add('error handling')
        
        if functionality:
            summary_parts.append(f", covering {', '.join(sorted(functionality))}")
        
        # Add test type information
        test_info = []
        if positive_tests:
            test_info.append(f"{len(positive_tests)} positive test cases")
        if negative_tests:
            test_info.append(f"{len(negative_tests)} negative test cases")
        if error_tests:
            test_info.append(f"{len(error_tests)} error condition tests")
        
        if test_info:
            summary_parts.append(f". The suite includes {', '.join(test_info)}")
        
        summary_parts.append(". Tests validate both normal operation and edge cases including null inputs, invalid parameters, and error scenarios.")
        
        return ''.join(summary_parts)
    
    def generate_documentation_entry(self, analysis: Dict) -> str:
        """
        Generate RST documentation entry for L1_testcases_summary.rst
        
        Returns:
            RST-formatted string ready to be inserted into the summary file
        """
        filename = analysis['filename'].split('/')[-1]
        test_count = analysis['test_count']
        summary = analysis['summary']
        component = analysis['component_name']
        
        # Generate RST list-table entry
        rst_entry = f"""
.. _{component.lower()}_component_l1_testcases_summary:

{component} Component L1 Test cases Summary
{'-' * (len(component) + 36)}

This section summarizes the test cases implemented in the {component} component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Case File Summary
   * - {filename}
     - {test_count}
     - {summary}
"""
        
        return rst_entry


class L3DocGenerator:
    """Generates L3 test documentation in RST format"""
    
    def __init__(self, github_api, repo_owner: str, repo_name: str):
        self.github_api = github_api
        self.repo_owner = repo_owner
        self.repo_name = repo_name
    
    def analyze_test_files(self, files: List[Dict], pr_info: Dict) -> Dict:
        """
        Analyze L3 test files and extract test information
        
        Args:
            files: List of file dicts with 'filename' and 'content'
            pr_info: Dict with PR title, description, author
        
        Returns:
            Dict with suite_info, test_cases, configuration
        """
        suite_info = {
            'title': self._extract_suite_title(files, pr_info),
            'number': 'TBD',
            'component_count': len(files),
            'dependencies': self._extract_dependencies(files),
        }
        
        test_cases = []
        for idx, file_info in enumerate(files, 1):
            filename = file_info['filename']
            content = file_info.get('content', '')
            
            test_case = {
                'number': f'TC-{idx:03d}',
                'name': self._extract_test_name(filename, content),
                'filename': filename.split('/')[-1],
                'description': self._extract_test_description(content, filename),
                'scope': self._extract_test_scope(content, filename),
                'use_cases': self._extract_use_cases(content),
                'steps': self._extract_test_steps(content),
                'pass_criteria': self._extract_pass_criteria(content),
                'fail_criteria': self._extract_fail_criteria(content),
            }
            test_cases.append(test_case)
        
        return {
            'suite_info': suite_info,
            'test_cases': test_cases,
            'pr_info': pr_info
        }
    
    def _extract_suite_title(self, files: List[Dict], pr_info: Dict) -> str:
        """Extract suite title from PR title or files"""
        pr_title = pr_info.get('title', '')
        
        # Try to extract from PR title
        match = re.search(r'(\w+)\s*[Ss]uite', pr_title)
        if match:
            return f"{match.group(1)}Suite"
        
        # Try to extract from filename
        for file_info in files:
            filename = file_info['filename']
            if 'Suite' in filename:
                match = re.search(r'(\w+Suite)', filename)
                if match:
                    return match.group(1)
        
        # Default
        return "TestSuite"
    
    def _extract_dependencies(self, files: List[Dict]) -> List[str]:
        """Extract dependencies from test files"""
        dependencies = set()
        
        for file_info in files:
            content = file_info.get('content', '')
            
            # Look for common imports/dependencies
            if 'VideoControl' in content:
                dependencies.add('Video Control')
            if 'Configuration' in content or 'droid.cfg' in content:
                dependencies.add('Configuration File')
            if 'Standby' in content:
                dependencies.add('Standby Support')
        
        return list(dependencies)
    
    def _extract_test_name(self, filename: str, content: str) -> str:
        """Extract test name from filename or content"""
        # Try to extract from filename
        name = filename.split('/')[-1].replace('.java', '').replace('.py', '')
        
        # Clean up common prefixes
        name = re.sub(r'^(S\d+_)?T\d+_', '', name)
        
        return name
    
    def _extract_test_description(self, content: str, filename: str) -> str:
        """Extract test description from content"""
        # Look for class-level JavaDoc comments
        javadoc_pattern = r'/\*\*\s*(.*?)\s*\*/'
        matches = re.findall(javadoc_pattern, content, re.DOTALL)
        
        if matches:
            # Use first substantial javadoc comment
            for match in matches:
                lines = [line.strip().lstrip('*').strip() for line in match.split('\n')]
                description = ' '.join([l for l in lines if l])
                if len(description) > 20:
                    return description[:200] + ('...' if len(description) > 200 else '')
        
        # Default based on filename
        test_name = self._extract_test_name(filename, content)
        return f"Test case for {test_name} functionality"
    
    def _extract_test_scope(self, content: str, filename: str) -> str:
        """Extract test scope"""
        test_name = self._extract_test_name(filename, content)
        return f"Comprehensive test for {test_name} functionality covering various scenarios"
    
    def _extract_use_cases(self, content: str) -> List[str]:
        """Extract use cases from content"""
        use_cases = []
        
        # Look for common test patterns
        if 'assert' in content.lower() or 'verify' in content.lower():
            use_cases.append('Validate expected behavior')
        if 'invalid' in content.lower() or 'error' in content.lower():
            use_cases.append('Test error handling')
        if 'null' in content.lower():
            use_cases.append('Test null parameter handling')
        if 'standby' in content.lower():
            use_cases.append('Verify standby mode behavior')
        
        # Default use cases if none found
        if not use_cases:
            use_cases = [
                'Test primary functionality',
                'Validate input parameters',
                'Verify expected outputs'
            ]
        
        return use_cases
    
    def _extract_test_steps(self, content: str) -> List[str]:
        """Extract test steps from content"""
        steps = []
        
        # Look for step-like comments
        step_patterns = [
            r'//\s*\d+[\.\)]\s*(.+)',
            r'/\*\s*\d+[\.\)]\s*(.+?)\s*\*/',
            r'//\s*[Ss]tep\s*\d+:\s*(.+)',
        ]
        
        for pattern in step_patterns:
            matches = re.findall(pattern, content)
            if matches:
                steps.extend([m.strip() for m in matches])
        
        # Default steps if none found
        if not steps:
            steps = [
                'Initialize test environment',
                'Execute test scenario',
                'Validate results',
                'Clean up resources'
            ]
        
        return steps[:10]  # Limit to 10 steps
    
    def _extract_pass_criteria(self, content: str) -> List[str]:
        """Extract pass criteria"""
        criteria = []
        
        # Look for assertions
        assert_patterns = [
            r'assert(?:Equals|True|False|NotNull)\s*\(',
            r'verify.*\(',
        ]
        
        for pattern in assert_patterns:
            matches = re.findall(pattern, content, re.IGNORECASE)
            if matches:
                criteria.append(f'All assertions pass ({len(matches)} checks)')
                break
        
        # Default criteria
        if not criteria:
            criteria = [
                'Test executes without errors',
                'Expected behavior is observed',
                'All validations pass'
            ]
        
        return criteria
    
    def _extract_fail_criteria(self, content: str) -> List[str]:
        """Extract fail criteria"""
        return [
            'Test throws unexpected exception',
            'Assertions fail',
            'Unexpected behavior observed',
            'Resource errors occur'
        ]
    
    def generate_documentation(self, analysis: Dict) -> str:
        """
        Generate complete RST documentation for L3 test suite
        
        Returns:
            Complete RST-formatted documentation
        """
        suite = analysis['suite_info']
        test_cases = analysis['test_cases']
        pr_info = analysis['pr_info']
        
        # Build RST document
        title = f"{suite['title']} Test Cases"
        rst_doc = f"""{'=' * len(title)}
{title}
{'=' * len(title)}

.. contents:: Table of Contents
   :depth: 3
   :local:

1. Overview
===========

This document describes the {suite['title']} test cases with structured details for scope, use cases, steps, and criteria.

**PR Information:**

- **Title**: {pr_info.get('title', 'N/A')}
- **Author**: @{pr_info.get('author', 'unknown')}
- **Description**: {pr_info.get('description', 'Test suite implementation')[:200]}

2. Test Suite Details
======================

Test Suite Overview
--------------------

Comprehensive test suite for {suite['title']} functionality covering various scenarios and validation cases.

Suite Configuration
--------------------

+-------------------+-------------------------+------------------------------------------------------------------+
| Parameter         | Value                   | Description                                                      |
+===================+=========================+==================================================================+
| Suite Title       | {suite['title']:<23} | Test suite for {suite['title']} functionality                   |
+-------------------+-------------------------+------------------------------------------------------------------+
| Suite Number      | {suite['number']:<23} | Suite identifier                                                 |
+-------------------+-------------------------+------------------------------------------------------------------+
| Test Components   | {suite['component_count']:<23} | Number of test components in suite                               |
+-------------------+-------------------------+------------------------------------------------------------------+
"""
        
        # Add dependencies
        for dep in suite.get('dependencies', []):
            rst_doc += f"""| {dep:<17} | Required                | {dep} functionality required                                     |
+-------------------+-------------------------+------------------------------------------------------------------+
"""
        
        # Test Cases Summary
        rst_doc += """
3. Test Cases Summary
=====================

+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| Test Case Name                                                | File Name                                        | Description                                                   |
+===============================================================+==================================================+===============================================================+
"""
        
        for tc in test_cases:
            rst_doc += f"""| {tc['number']}: {tc['name']:<52} | {tc['filename']:<48} | {tc['description']:<61} |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
"""
        
        # Detailed Test Cases
        rst_doc += """
4. Detailed Test Cases
======================

"""
        
        for tc in test_cases:
            rst_doc += f"""4.{tc['number'].split('-')[1]} {tc['number']}: {tc['name']}
{'-' * (len(tc['number']) + len(tc['name']) + 5)}

Scope
~~~~~

{tc['scope']}

Test Use Cases
~~~~~~~~~~~~~~

"""
            for uc in tc['use_cases']:
                rst_doc += f"* {uc}\n"
            
            rst_doc += """
Test Steps
~~~~~~~~~~

"""
            for idx, step in enumerate(tc['steps'], 1):
                rst_doc += f"{idx}. {step}\n"
            
            rst_doc += """
Pass Criteria
~~~~~~~~~~~~~

.. note::
"""
            for criteria in tc['pass_criteria']:
                rst_doc += f"   * {criteria}\n"
            
            rst_doc += """
Fail Criteria
~~~~~~~~~~~~~

.. warning::
"""
            for criteria in tc['fail_criteria']:
                rst_doc += f"   * {criteria}\n"
            
            rst_doc += "\n"
        
        return rst_doc
