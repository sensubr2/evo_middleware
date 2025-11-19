#!/usr/bin/env python3
"""
PR Analysis Agent - PR Checkin Summary Report
Analyzes PRs merged in a specified time period and categorizes them by:
1. Creator type: Copilot agent created, User created, Copilot conversed
2. Change type: Test, Source code, Docs, YMLs
Generates percentage-based analysis tables.
"""

import os
import sys
import argparse
import requests
from datetime import datetime, timedelta
import pytz
from typing import List, Dict, Tuple
from collections import defaultdict


class PRAnalysisAgent:
    """Analyzes PR check-in patterns and generates summary reports"""
    
    def __init__(self, repo_owner: str, repo_name: str, github_token: str):
        self.repo_owner = repo_owner
        self.repo_name = repo_name
        self.github_token = github_token
        self.api_base = "https://api.github.com"
        self.headers = {
            "Authorization": f"token {github_token}",
            "Accept": "application/vnd.github.v3+json"
        }
    
    def parse_time_period(self, period: str) -> timedelta:
        """Convert period string to timedelta"""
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
            raise ValueError(f"Invalid period: {period}. Use: 1day, 1week, 1month, 3months, 6months, or 1year")
        
        return period_map[period_key]
    
    def get_time_range(self, period: str) -> Tuple[datetime, datetime]:
        """Get time range for analysis, aligned to 11PM IST window"""
        ist = pytz.timezone('Asia/Kolkata')
        now = datetime.now(ist)
        delta = self.parse_time_period(period)

        # Align end_time to the most recent 11PM IST
        aligned_end = now.replace(hour=23, minute=0, second=0, microsecond=0)
        if now.hour < 23:
            aligned_end = aligned_end - timedelta(days=1)

        aligned_start = aligned_end - delta
        return aligned_start, aligned_end
    
    def fetch_all_prs(self, start_time: datetime, end_time: datetime) -> List[Dict]:
        """
        Fetch all merged PRs in the given time range using the GitHub Search API.
        This is more efficient than fetching all closed PRs and filtering by merged_at.
        """
        all_prs = []
        url = f"{self.api_base}/search/issues"
        # Format datetimes as ISO 8601 dates (YYYY-MM-DD)
        start_str = start_time.strftime("%Y-%m-%d")
        end_str = end_time.strftime("%Y-%m-%d")
        query = (
            f"repo:{self.repo_owner}/{self.repo_name} "
            f"is:pr is:merged "
            f"merged:>={start_str} merged:<={end_str}"
        )
        params = {
            "q": query,
            "sort": "updated",
            "order": "desc",
            "per_page": 100,
        }
        page = 1
        while True:
            try:
                params["page"] = page
                response = requests.get(url, headers=self.headers, params=params, timeout=30)
                response.raise_for_status()
                data = response.json()
                items = data.get("items", [])
                if not items:
                    break
                for item in items:
                    # Use data from search API directly when possible to avoid extra API calls
                    pr_number = item["number"]
                    pr_url = f"{self.api_base}/repos/{self.repo_owner}/{self.repo_name}/pulls/{pr_number}"
                    try:
                        pr_resp = requests.get(pr_url, headers=self.headers, timeout=30)
                        pr_resp.raise_for_status()
                        pr = pr_resp.json()
                        # Double-check merged_at is in range (should always be true)
                        if pr.get("merged_at"):
                            merged_at = datetime.strptime(pr["merged_at"], "%Y-%m-%dT%H:%M:%SZ")
                            merged_at = merged_at.replace(tzinfo=pytz.UTC).astimezone(pytz.timezone('Asia/Kolkata'))
                            if start_time <= merged_at <= end_time:
                                all_prs.append(pr)
                    except requests.exceptions.HTTPError as e:
                        if e.response.status_code == 403:
                            print(f"Rate limit or permission error for PR #{pr_number}. Skipping and using search data.")
                            # Use search API data as fallback when we can't get full PR details
                            # This is less detailed but allows the analysis to continue
                            fallback_pr = {
                                "number": pr_number,
                                "title": item.get("title", ""),
                                "user": item.get("user", {}),
                                "created_at": item.get("created_at", ""),
                                "updated_at": item.get("updated_at", ""),
                                "merged_at": item.get("closed_at", ""),  # Search API doesn't have merged_at, use closed_at
                                "body": item.get("body", ""),
                                "html_url": item.get("html_url", ""),
                                "labels": item.get("labels", []),
                            }
                            all_prs.append(fallback_pr)
                        else:
                            print(f"HTTP error fetching PR details for PR #{pr_number}: {e}")
                        continue
                    except requests.exceptions.RequestException as e:
                        print(f"Error fetching PR details for PR #{pr_number}: {e}")
                        continue
                # Pagination: check if we've reached the last page
                if len(items) < params["per_page"]:
                    break
                page += 1
                # Safety limit
                if page > 50:
                    break
            except requests.exceptions.RequestException as e:
                print(f"Error fetching PRs (page {page}): {e}")
                break
        return all_prs
    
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
    
    def get_pr_comments(self, pr_number: int) -> List[Dict]:
        """Get comments on a PR to check for copilot conversation"""
        url = f"{self.api_base}/repos/{self.repo_owner}/{self.repo_name}/issues/{pr_number}/comments"
        params = {"per_page": 100}
        
        try:
            response = requests.get(url, headers=self.headers, params=params, timeout=30)
            response.raise_for_status()
            return response.json()
        except requests.exceptions.RequestException as e:
            print(f"Error fetching comments for PR #{pr_number}: {e}")
            return []
    
    def categorize_pr_by_creator(self, pr: Dict, comments: List[Dict]) -> str:
        """
        Categorize PR by creator type:
        - copilot_agent: Created by copilot bot
        - copilot_conversed: Created by user but has copilot comments/activity
        - user_created: Created by user without copilot involvement
        """
        user_login = pr['user']['login'].lower()
        
        # Check if created by copilot agent
        if 'copilot' in user_login or 'bot' in user_login:
            return "copilot_agent"
        
        # Check commit authors in the PR
        # Note: We'd need to fetch commits, but for simplicity checking user info
        
        # Check if copilot was involved in comments/reviews
        has_copilot_activity = False
        for comment in comments:
            commenter = comment.get('user', {}).get('login', '').lower()
            if 'copilot' in commenter or 'bot' in commenter:
                has_copilot_activity = True
                break
        
        if has_copilot_activity:
            return "copilot_conversed"
        
        return "user_created"
    
    def categorize_pr_by_changes(self, files: List[Dict]) -> Dict[str, int]:
        """
        Categorize files by change type:
        - test: Test files (L1Tests, L2Tests, droid, test directories)
        - source: Source code files (.c, .cpp, .h, .hpp in main components)
        - docs: Documentation files (.md, .rst, .txt, docs/)
        - yml: Workflow and configuration files (.yml, .yaml, .github/ files)
        """
        categories = {
            "test": 0,
            "source": 0,
            "docs": 0,
            "yml": 0,
        }
        
        for file in files:
            filename = file["filename"]
            
            # YML/YAML files and .github files
            if filename.endswith(('.yml', '.yaml')) or filename.startswith('.github/'):
                categories["yml"] += 1
            # Test files
            elif any(test_path in filename for test_path in 
                    ["evo_tools/L1Tests/", "evo_tools/L2Tests/", "evo_tools/droid/",
                     "/test/", "/tests/", "_test.c", "_test.cpp", "test_", "Test"]):
                categories["test"] += 1
            # Documentation files
            elif (filename.endswith(('.md', '.rst', '.txt')) or 
                  "/docs/" in filename or "/doc/" in filename or
                  "README" in filename or "CHANGELOG" in filename):
                categories["docs"] += 1
            # Source code files in main components
            elif (filename.endswith(('.c', '.cpp', '.h', '.hpp', '.cc', '.cxx')) and
                  any(filename.startswith(comp + "/") for comp in 
                      ["engine", "player", "network", "core", "xtv", "helper", 
                       "security", "system", "metadata", "cmaf", "HAL", "Iris"])):
                categories["source"] += 1
            # Other source code files
            elif filename.endswith(('.c', '.cpp', '.h', '.hpp', '.cc', '.cxx')):
                categories["source"] += 1
        
        return categories
    
    def extract_pr_purpose(self, pr: Dict, comments: List[Dict] = None) -> str:
        """
        Extract the purpose of a PR from its title, body, and comments.
        Returns a concise summary of what the PR does based on description.
        Prioritizes 'Analysis' section if found in PR description or comments.
        """
        body = pr.get('body', '') or ''
        title = pr.get('title', '')
        comments = comments or []
        
        # Try to extract purpose from PR description
        purpose = ""
        
        # Look for common patterns in PR descriptions
        body_lower = body.lower()
        
        # First priority: Look for "Analysis" section (as mentioned in problem statement)
        for section_header in ['## analysis', '### analysis', 'analysis:']:
            if section_header in body_lower:
                idx = body_lower.find(section_header)
                # Get text after the header
                start_idx = idx + len(section_header)
                # Find the next section or take next 200 chars
                end_idx = body.find('\n##', start_idx)
                if end_idx == -1:
                    end_idx = body.find('\n###', start_idx)
                if end_idx == -1:
                    end_idx = start_idx + 200
                
                purpose = body[start_idx:end_idx].strip()
                # Clean up and take first line/sentence
                purpose = purpose.split('\n')[0].strip()
                # Remove bullet points if present
                purpose = purpose.lstrip('-*•').strip()
                if purpose:
                    break
        
        # If no Analysis section in PR body, check comments
        if not purpose and comments:
            for comment in comments:
                comment_body = comment.get('body', '') or ''
                comment_lower = comment_body.lower()
                for section_header in ['## analysis', '### analysis', 'analysis:']:
                    if section_header in comment_lower:
                        idx = comment_lower.find(section_header)
                        start_idx = idx + len(section_header)
                        end_idx = comment_body.find('\n##', start_idx)
                        if end_idx == -1:
                            end_idx = comment_body.find('\n###', start_idx)
                        if end_idx == -1:
                            end_idx = start_idx + 200
                        
                        purpose = comment_body[start_idx:end_idx].strip()
                        purpose = purpose.split('\n')[0].strip()
                        purpose = purpose.lstrip('-*•').strip()
                        if purpose:
                            break
                if purpose:
                    break
        
        # Check for other sections like "Purpose:", "Description:", "What:", "Summary:" etc
        if not purpose:
            for section_header in ['## purpose', '## description', '## what', '## summary', 
                                    '### purpose', '### description', '### what', '### summary',
                                    'purpose:', 'description:', 'what:', 'summary:']:
                if section_header in body_lower:
                    idx = body_lower.find(section_header)
                    # Get text after the header
                    start_idx = idx + len(section_header)
                    # Find the next section or take next 200 chars
                    end_idx = body.find('\n##', start_idx)
                    if end_idx == -1:
                        end_idx = body.find('\n###', start_idx)
                    if end_idx == -1:
                        end_idx = start_idx + 200
                    
                    purpose = body[start_idx:end_idx].strip()
                    # Clean up and take first line/sentence
                    purpose = purpose.split('\n')[0].strip()
                    if purpose:
                        break
        
        # If no specific purpose section found, try first paragraph of body
        if not purpose and body:
            # Take first non-empty line that's not a heading
            lines = body.split('\n')
            for line in lines:
                line = line.strip()
                if line and not line.startswith('#') and not line.startswith('---') and len(line) > 20:
                    purpose = line
                    break
        
        # If still no purpose, use title
        if not purpose:
            purpose = title
        
        # Limit length for table display
        if len(purpose) > 150:
            purpose = purpose[:147] + "..."
        
        return purpose
    
    def extract_pr_changes_summary(self, pr: Dict, file_categories: Dict[str, int]) -> str:
        """
        Extract a bullet-point summary of PR changes based on title, body, and file categories.
        Returns a concise bullet list of key changes.
        """
        title = pr.get('title', '').lower()
        body = pr.get('body', '') or ''
        
        changes = []
        
        # Extract from title
        if 'test' in title or 'tests' in title:
            changes.append("• Test updates")
        if 'fix' in title or 'bug' in title:
            changes.append("• Bug fix")
        if 'feat' in title or 'feature' in title:
            changes.append("• New feature")
        if 'doc' in title or 'documentation' in title:
            changes.append("• Documentation")
        if 'refactor' in title:
            changes.append("• Code refactoring")
        if 'workflow' in title or 'ci' in title:
            changes.append("• CI/CD workflow")
        
        # If no changes extracted from title, infer from file categories
        if not changes:
            if file_categories['test'] > 0:
                changes.append(f"• {file_categories['test']} test file(s)")
            if file_categories['source'] > 0:
                changes.append(f"• {file_categories['source']} source file(s)")
            if file_categories['docs'] > 0:
                changes.append(f"• {file_categories['docs']} doc file(s)")
            if file_categories['yml'] > 0:
                changes.append(f"• {file_categories['yml']} workflow file(s)")
        
        # If still no changes, use title
        if not changes:
            # Truncate title for display
            truncated_title = pr.get('title', 'Code changes')
            if len(truncated_title) > 50:
                truncated_title = truncated_title[:47] + "..."
            changes.append(f"• {truncated_title}")
        
        return "<br>".join(changes[:3])  # Limit to 3 bullet points
    
    def extract_pr_benefits(self, pr: Dict, file_categories: Dict[str, int], comments: List[Dict] = None) -> str:
        """
        Extract benefits from PR based on title, body, comments, and change types.
        Returns point-wise benefits with specific details.
        Prioritizes 'Analysis' and 'Implementation' sections if found.
        """
        body = pr.get('body', '') or ''
        title = pr.get('title', '').lower()
        body_lower = body.lower()
        comments = comments or []
        
        benefits = []
        
        # First priority: Look for Analysis section
        for section_header in ['## analysis', '### analysis', 'analysis:']:
            if section_header in body_lower:
                idx = body_lower.find(section_header)
                start_idx = idx + len(section_header)
                end_idx = body.find('\n##', start_idx)
                if end_idx == -1:
                    end_idx = body.find('\n###', start_idx)
                if end_idx == -1:
                    end_idx = start_idx + 300
                
                analysis_text = body[start_idx:end_idx].strip()
                # Extract bullet points or lines
                for line in analysis_text.split('\n'):
                    line = line.strip()
                    if line and (line.startswith('-') or line.startswith('*') or line.startswith('•')):
                        # Remove bullet point markers
                        line = line.lstrip('-*•').strip()
                        if len(line) > 10:
                            benefits.append(line)
                if benefits:
                    break
        
        # Check Analysis section in comments if not found in PR body
        if not benefits and comments:
            for comment in comments:
                comment_body = comment.get('body', '') or ''
                comment_lower = comment_body.lower()
                for section_header in ['## analysis', '### analysis', 'analysis:']:
                    if section_header in comment_lower:
                        idx = comment_lower.find(section_header)
                        start_idx = idx + len(section_header)
                        end_idx = comment_body.find('\n##', start_idx)
                        if end_idx == -1:
                            end_idx = comment_body.find('\n###', start_idx)
                        if end_idx == -1:
                            end_idx = start_idx + 300
                        
                        analysis_text = comment_body[start_idx:end_idx].strip()
                        for line in analysis_text.split('\n'):
                            line = line.strip()
                            if line and (line.startswith('-') or line.startswith('*') or line.startswith('•')):
                                line = line.lstrip('-*•').strip()
                                if len(line) > 10:
                                    benefits.append(line)
                        if benefits:
                            break
                if benefits:
                    break
        
        # Second priority: Look for Implementation section
        if not benefits:
            for section_header in ['## implementation', '### implementation', 'implementation:']:
                if section_header in body_lower:
                    idx = body_lower.find(section_header)
                    start_idx = idx + len(section_header)
                    end_idx = body.find('\n##', start_idx)
                    if end_idx == -1:
                        end_idx = body.find('\n###', start_idx)
                    if end_idx == -1:
                        end_idx = start_idx + 300
                    
                    impl_text = body[start_idx:end_idx].strip()
                    # Extract bullet points or lines
                    for line in impl_text.split('\n'):
                        line = line.strip()
                        if line and (line.startswith('-') or line.startswith('*') or line.startswith('•')):
                            # Remove bullet point markers
                            line = line.lstrip('-*•').strip()
                            if len(line) > 10:
                                benefits.append(line)
                    if benefits:
                        break
        
        # Check Implementation section in comments if not found in PR body
        if not benefits and comments:
            for comment in comments:
                comment_body = comment.get('body', '') or ''
                comment_lower = comment_body.lower()
                for section_header in ['## implementation', '### implementation', 'implementation:']:
                    if section_header in comment_lower:
                        idx = comment_lower.find(section_header)
                        start_idx = idx + len(section_header)
                        end_idx = comment_body.find('\n##', start_idx)
                        if end_idx == -1:
                            end_idx = comment_body.find('\n###', start_idx)
                        if end_idx == -1:
                            end_idx = start_idx + 300
                        
                        impl_text = comment_body[start_idx:end_idx].strip()
                        for line in impl_text.split('\n'):
                            line = line.strip()
                            if line and (line.startswith('-') or line.startswith('*') or line.startswith('•')):
                                line = line.lstrip('-*•').strip()
                                if len(line) > 10:
                                    benefits.append(line)
                        if benefits:
                            break
                if benefits:
                    break
        
        # Look for Benefits section in PR description
        if not benefits:
            for section_header in ['## benefits', '### benefits', 'benefits:']:
                if section_header in body_lower:
                    idx = body_lower.find(section_header)
                    start_idx = idx + len(section_header)
                    end_idx = body.find('\n##', start_idx)
                    if end_idx == -1:
                        end_idx = body.find('\n###', start_idx)
                    if end_idx == -1:
                        end_idx = start_idx + 300
                    
                    benefits_text = body[start_idx:end_idx].strip()
                    # Extract bullet points or lines
                    for line in benefits_text.split('\n'):
                        line = line.strip()
                        if line and (line.startswith('-') or line.startswith('*') or line.startswith('•')):
                            # Remove bullet point markers
                            line = line.lstrip('-*•').strip()
                            if len(line) > 10:
                                benefits.append(line)
                    if benefits:
                        break
        
        # If no benefits section found, infer from content
        if not benefits:
            # Analyze based on change types with specific counts
            if file_categories['test'] > 0:
                benefits.append(f"Added/updated {file_categories['test']} test file(s) for better coverage")
            
            if file_categories['source'] > 0:
                if 'fix' in title or 'bug' in title:
                    # Try to extract what was fixed
                    if 'crash' in body_lower or 'crash' in title:
                        benefits.append("Fixed crash/stability issue")
                    elif 'memory leak' in body_lower or 'leak' in title:
                        benefits.append("Fixed memory leak")
                    elif 'deadlock' in body_lower or 'race condition' in body_lower:
                        benefits.append("Fixed concurrency issue")
                    else:
                        benefits.append(f"Bug fix in {file_categories['source']} source file(s)")
                elif 'feature' in title or 'add' in title:
                    benefits.append(f"New feature implementation ({file_categories['source']} file(s) changed)")
                elif 'improve' in title or 'enhance' in title or 'optimize' in title:
                    benefits.append(f"Performance/quality improvement ({file_categories['source']} file(s))")
                elif 'refactor' in title:
                    benefits.append(f"Code refactoring for better maintainability ({file_categories['source']} file(s))")
                else:
                    benefits.append(f"Code enhancement ({file_categories['source']} file(s))")
            
            if file_categories['docs'] > 0:
                benefits.append(f"Improved documentation ({file_categories['docs']} file(s))")
            
            if file_categories['yml'] > 0:
                if 'ci' in title or 'workflow' in title:
                    benefits.append(f"CI/CD workflow improvement ({file_categories['yml']} file(s))")
                else:
                    benefits.append(f"Configuration update ({file_categories['yml']} file(s))")
            
            # Look for specific benefit keywords in body
            if 'performance' in body_lower and not any('performance' in b.lower() for b in benefits):
                benefits.append("Performance optimization")
            
            if ('security' in body_lower or 'vulnerability' in body_lower) and not any('security' in b.lower() for b in benefits):
                benefits.append("Security enhancement")
        
        # If no benefits identified, provide a generic one
        if not benefits:
            benefits.append("Code improvement")
        
        return "<br>".join([f"• {b}" for b in benefits[:4]])  # Limit to top 4
    
    def extract_pr_savings(self, pr: Dict, file_categories: Dict[str, int], comments: List[Dict] = None) -> str:
        """
        Extract time/effort savings information from PR.
        Returns point-wise savings with specific details.
        Looks for improvements, optimizations, and savings sections.
        """
        body = pr.get('body', '') or ''
        title = pr.get('title', '').lower()
        body_lower = body.lower()
        comments = comments or []
        
        savings = []
        
        # Look for Improvements section
        for section_header in ['## improvements', '### improvements', 'improvements:', '## optimization', '### optimization', 'optimization:']:
            if section_header in body_lower:
                idx = body_lower.find(section_header)
                start_idx = idx + len(section_header)
                end_idx = body.find('\n##', start_idx)
                if end_idx == -1:
                    end_idx = body.find('\n###', start_idx)
                if end_idx == -1:
                    end_idx = start_idx + 300
                
                improvements_text = body[start_idx:end_idx].strip()
                # Extract bullet points or lines
                for line in improvements_text.split('\n'):
                    line = line.strip()
                    if line and (line.startswith('-') or line.startswith('*') or line.startswith('•')):
                        # Remove bullet point markers
                        line = line.lstrip('-*•').strip()
                        if len(line) > 10:
                            savings.append(line)
                if savings:
                    break
        
        # Check Improvements section in comments if not found in PR body
        if not savings and comments:
            for comment in comments:
                comment_body = comment.get('body', '') or ''
                comment_lower = comment_body.lower()
                for section_header in ['## improvements', '### improvements', 'improvements:', '## optimization', '### optimization', 'optimization:']:
                    if section_header in comment_lower:
                        idx = comment_lower.find(section_header)
                        start_idx = idx + len(section_header)
                        end_idx = comment_body.find('\n##', start_idx)
                        if end_idx == -1:
                            end_idx = comment_body.find('\n###', start_idx)
                        if end_idx == -1:
                            end_idx = start_idx + 300
                        
                        improvements_text = comment_body[start_idx:end_idx].strip()
                        for line in improvements_text.split('\n'):
                            line = line.strip()
                            if line and (line.startswith('-') or line.startswith('*') or line.startswith('•')):
                                line = line.lstrip('-*•').strip()
                                if len(line) > 10:
                                    savings.append(line)
                        if savings:
                            break
                if savings:
                    break
        
        # Look for Savings/Impact section in PR description
        if not savings:
            for section_header in ['## savings', '### savings', 'savings:', '## impact', '### impact', 'impact:', 
                                    '## time saved', '### time saved', 'time saved:']:
                if section_header in body_lower:
                    idx = body_lower.find(section_header)
                    start_idx = idx + len(section_header)
                    end_idx = body.find('\n##', start_idx)
                    if end_idx == -1:
                        end_idx = body.find('\n###', start_idx)
                    if end_idx == -1:
                        end_idx = start_idx + 300
                    
                    savings_text = body[start_idx:end_idx].strip()
                    # Extract bullet points or lines
                    for line in savings_text.split('\n'):
                        line = line.strip()
                        if line and (line.startswith('-') or line.startswith('*') or line.startswith('•')):
                            # Remove bullet point markers
                            line = line.lstrip('-*•').strip()
                            if len(line) > 10:
                                savings.append(line)
                    if savings:
                        break
        
        # If no savings section found, infer from content
        if not savings:
            # Look for automation-related savings
            if 'automat' in title or 'automat' in body_lower:
                if file_categories['yml'] > 0:
                    savings.append("Automated process saves manual effort")
                else:
                    savings.append("Automation reduces manual work")
            
            # Test-related savings
            if file_categories['test'] > 0:
                savings.append(f"Reduced manual testing with {file_categories['test']} automated test(s)")
            
            # Bug fix savings
            if 'fix' in title or 'bug' in title:
                if 'crash' in body_lower or 'crash' in title:
                    savings.append("Prevents production crashes and incident response time")
                elif 'memory' in body_lower or 'leak' in title:
                    savings.append("Prevents resource issues and system instability")
                else:
                    savings.append("Prevents future bug reports and debugging effort")
            
            # Documentation savings
            if file_categories['docs'] > 0:
                savings.append(f"Reduced onboarding time with better docs ({file_categories['docs']} file(s))")
            
            # Refactoring/optimization savings
            if 'refactor' in title or 'cleanup' in title:
                savings.append("Easier future maintenance and development")
            
            if 'optimize' in title or 'performance' in body_lower:
                savings.append("Reduced execution time/resource usage")
            
            # Workflow improvements
            if file_categories['yml'] > 0:
                if 'ci' in title or 'workflow' in title or 'pipeline' in title:
                    savings.append("Faster CI/CD feedback and deployment time")
                elif 'action' in title or 'github' in title:
                    savings.append("Improved development workflow efficiency")
            
            # Security improvements
            if 'security' in body_lower or 'vulnerability' in body_lower:
                savings.append("Reduced security risk and potential incident cost")
        
        # If no specific savings identified
        if not savings:
            savings.append("Improved code maintainability")
        
        return "<br>".join([f"• {s}" for s in savings[:4]])  # Limit to top 4
    
    def analyze_prs(self, prs: List[Dict]) -> Dict:
        """Analyze all PRs and categorize them"""
        pr_by_creator = {
            "copilot_agent": [],
            "copilot_conversed": [],
            "user_created": []
        }
        
        change_stats = {
            "test": 0,
            "source": 0,
            "docs": 0,
            "yml": 0,
        }
        
        # Track PRs by change type (a PR can be in multiple categories)
        pr_by_change_type = {
            "test": [],
            "source": [],
            "docs": [],
            "yml": [],
        }
        
        total_files = 0
        
        print(f"Analyzing {len(prs)} PRs...")
        
        for idx, pr in enumerate(prs, 1):
            try:
                pr_number = pr['number']
                print(f"[{idx}/{len(prs)}] Analyzing PR #{pr_number}: {pr['title'][:50]}...")
                
                # Get PR files
                files = self.get_pr_files(pr_number)
                
                # Get PR comments
                comments = self.get_pr_comments(pr_number)
                
                # Categorize by creator
                creator_type = self.categorize_pr_by_creator(pr, comments)
                
                # Categorize by changes
                file_categories = self.categorize_pr_by_changes(files)
                
                # Store PR data
                pr_data = {
                    'pr': pr,
                    'creator_type': creator_type,
                    'file_categories': file_categories,
                    'total_files': len(files),
                    'comments': comments
                }
                
                pr_by_creator[creator_type].append(pr_data)
                
                # Accumulate change statistics and track PRs by change type
                for category, count in file_categories.items():
                    change_stats[category] += count
                    # Add PR to change type category if it has files of that type
                    if count > 0:
                        pr_by_change_type[category].append(pr_data)
                
                total_files += len(files)
                
            except Exception as e:
                print(f"Error analyzing PR #{pr.get('number', 'unknown')}: {e}")
                continue
        
        return {
            'pr_by_creator': pr_by_creator,
            'pr_by_change_type': pr_by_change_type,
            'change_stats': change_stats,
            'total_files': total_files,
            'total_prs': len(prs)
        }
    
    def generate_report(self, analysis: Dict, start_time: datetime, end_time: datetime, period: str) -> str:
        """Generate executive summary report with comprehensive analysis table"""
        
        pr_by_creator = analysis['pr_by_creator']
        pr_by_change_type = analysis['pr_by_change_type']
        change_stats = analysis['change_stats']
        total_files = analysis['total_files']
        total_prs = analysis['total_prs']
        
        # Helper function to format PR links with numbering and title
        def format_pr_links(pr_list, max_display=None):
            if not pr_list:
                return "None"
            pr_links = [f"{i+1}. [#{pr_data['pr']['number']}]({pr_data['pr']['html_url']}): {pr_data['pr']['title']}" for i, pr_data in enumerate(pr_list)]
            if max_display is None or len(pr_links) <= max_display:
                return "<br>".join(pr_links)
            else:
                displayed = "<br>".join(pr_links[:max_display])
                return f"{displayed}<br>... (+{len(pr_links) - max_display} more)"
        
        # Helper function to format creator breakdown for a PR list - returns separate columns
        def format_creator_breakdown_columns(pr_list):
            """Returns tuple of (copilot_agent_info, user_info, copilot_conversed_info)"""
            if not pr_list:
                return ("No PRs", "No PRs", "No PRs")
            
            # Group PRs by creator type
            by_creator = {
                'copilot_agent': [],
                'copilot_conversed': [],
                'user_created': []
            }
            
            for pr_data in pr_list:
                creator_type = pr_data['creator_type']
                by_creator[creator_type].append(pr_data)
            
            total = len(pr_list)
            
            # Format each creator type
            def format_creator_info(prs):
                if not prs:
                    return "0 (0.0%)"
                count = len(prs)
                percentage = (count / total * 100) if total > 0 else 0
                pr_links = [f"{i+1}. [#{pr_data['pr']['number']}]({pr_data['pr']['html_url']}): {pr_data['pr']['title']}" for i, pr_data in enumerate(prs)]
                links_str = "<br>".join(pr_links)
                return f"{count} ({percentage:.1f}%)<br>{links_str}"
            
            copilot_agent_info = format_creator_info(by_creator['copilot_agent'])
            user_info = format_creator_info(by_creator['user_created'])
            copilot_conversed_info = format_creator_info(by_creator['copilot_conversed'])
            
            return (copilot_agent_info, user_info, copilot_conversed_info)
        
        report = f"""# PR Analysis - Executive Summary

**Analysis Period:** {period} | **Start:** {start_time.strftime('%Y-%m-%d %H:%M IST')} | **End:** {end_time.strftime('%Y-%m-%d %H:%M IST')}  
**Generated:** {datetime.now(pytz.timezone('Asia/Kolkata')).strftime('%Y-%m-%d %H:%M:%S IST')}

## Summary Statistics

| Analysis Period | Start Date | End Date | Total PRs Analyzed | Copilot Agent Created | Copilot Conversed | User Created | Total Files Changed | Source | Test | YAML | Docs |
|:---------------:|:----------:|:--------:|:------------------:|:---------------------:|:-----------------:|:------------:|:-------------------:|:------:|:----:|:----:|:----:|
| {period} | {start_time.strftime('%Y-%m-%d %H:%M:%S IST')} | {end_time.strftime('%Y-%m-%d %H:%M:%S IST')} | {total_prs} | {len(pr_by_creator['copilot_agent'])} ({(len(pr_by_creator['copilot_agent']) / total_prs * 100) if total_prs > 0 else 0:.1f}%) | {len(pr_by_creator['copilot_conversed'])} ({(len(pr_by_creator['copilot_conversed']) / total_prs * 100) if total_prs > 0 else 0:.1f}%) | {len(pr_by_creator['user_created'])} ({(len(pr_by_creator['user_created']) / total_prs * 100) if total_prs > 0 else 0:.1f}%) | {total_files} | {change_stats['source']} ({(change_stats['source'] / total_files * 100) if total_files > 0 else 0:.1f}%) | {change_stats['test']} ({(change_stats['test'] / total_files * 100) if total_files > 0 else 0:.1f}%) | {change_stats['yml']} ({(change_stats['yml'] / total_files * 100) if total_files > 0 else 0:.1f}%) | {change_stats['docs']} ({(change_stats['docs'] / total_files * 100) if total_files > 0 else 0:.1f}%) |

---

## Executive Summary - All PRs Analyzed

This table shows how PRs are distributed based on who created them and whether Copilot was involved.
Each PR is listed as a separate row for better readability.

| Creator Type | PR Count | PR Link |
|--------------|----------|---------|
"""
        
        # Add rows for each creator type, sorted by PR count (highest to lowest)
        creator_types = [
            ("copilot_agent", "Copilot Agent Created"),
            ("user_created", "User Created"),
            ("copilot_conversed", "Copilot Conversed")
        ]
        
        # Sort creator types by PR count (highest to lowest)
        creator_types_sorted = sorted(
            creator_types,
            key=lambda x: len(pr_by_creator[x[0]]),
            reverse=True
        )
        
        for creator_key, creator_label in creator_types_sorted:
            pr_list = pr_by_creator[creator_key]
            # Always show creator type even if there are no PRs
            if pr_list:
                for i, pr_data in enumerate(pr_list):
                    pr = pr_data['pr']
                    # For first PR of each creator type, show the creator type label and count
                    if i == 0:
                        creator_display = f"**{creator_label}**"
                        pr_count = f"{len(pr_list)} ({(len(pr_list) / total_prs * 100) if total_prs > 0 else 0:.2f}%)"
                    else:
                        creator_display = ""
                        pr_count = ""
                    
                    # Include PR title in link for better readability
                    pr_title = pr['title'].replace('|', '\\|')  # Escape pipe characters
                    pr_link = f"[#{pr['number']}]({pr['html_url']}): {pr_title}"
                    
                    report += f"| {creator_display} | {pr_count} | {pr_link} |\n"
            else:
                # Show creator type even if no PRs
                creator_display = f"**{creator_label}**"
                pr_count = f"0 (0.00%)"
                pr_link = "No PRs"
                report += f"| {creator_display} | {pr_count} | {pr_link} |\n"
        
        # Remove duplicate summary section
        report += f"""
---

## Changes Summary

This table shows the distribution of file changes across different categories, broken down by creator type. Note that PRs can appear in multiple categories if they contain multiple types of changes.

| Change Type | Creator Type | PR Count | Percentage | PR Links |
|------------|--------------|----------|------------|----------|
"""
        
        # Generate rows for each change type with creator breakdown
        change_type_order = [
            ('test', 'Test Files'),
            ('source', 'Source Code'),
            ('docs', 'Documentation'),
            ('yml', 'YAML/Config')
        ]
        
        creator_type_order = [
            ('copilot_agent', 'Copilot Agent'),
            ('user_created', 'User'),
            ('copilot_conversed', 'Copilot Conversed')
        ]
        
        for change_key, change_label in change_type_order:
            pr_list = pr_by_change_type[change_key]
            
            # Group PRs by creator type for this change category
            by_creator = {
                'copilot_agent': [],
                'copilot_conversed': [],
                'user_created': []
            }
            
            for pr_data in pr_list:
                creator_type = pr_data['creator_type']
                by_creator[creator_type].append(pr_data)
            
            total_prs_in_category = len(pr_list)
            
            # Add rows for each creator type
            for idx, (creator_key, creator_label) in enumerate(creator_type_order):
                prs = by_creator[creator_key]
                pr_count = len(prs)
                percentage = (pr_count / total_prs_in_category * 100) if total_prs_in_category > 0 else 0
                
                # Format PR links
                if prs:
                    pr_links = [f"{i+1}. [#{pr_data['pr']['number']}]({pr_data['pr']['html_url']}): {pr_data['pr']['title']}" for i, pr_data in enumerate(prs)]
                    links_str = "<br>".join(pr_links)
                else:
                    links_str = "No PRs"
                
                # For first row of each change type, show the change type label
                if idx == 0:
                    change_type_display = f"**{change_label}**"
                else:
                    change_type_display = ""
                
                report += f"| {change_type_display} | {creator_label} | {pr_count} | {percentage:.1f}% | {links_str} |\n"
        
        report += """
---

## Detailed PR List

"""
        
        # Create a comprehensive table with all PR details
        all_prs = pr_by_creator['copilot_agent'] + pr_by_creator['user_created'] + pr_by_creator['copilot_conversed']
        if all_prs:
            # Add table header with separate columns for each file type and changes
            report += "| # | PR | Title | Author | Creator Type | Merged Date | Test | Source | Docs | YAML | Changes |\n"
            report += "|---|----|----|--------|--------------|-------------|------|--------|------|------|----------|\n"
            
            # Sort by merge date (latest to oldest)
            sorted_prs = sorted(all_prs, key=lambda x: x['pr'].get('merged_at', ''), reverse=True)
            
            for idx, pr_data in enumerate(sorted_prs, 1):
                pr = pr_data['pr']
                file_cats = pr_data['file_categories']
                creator_type = pr_data['creator_type']
                
                # Format creator type for display
                creator_display = {
                    'copilot_agent': 'Copilot Agent',
                    'copilot_conversed': 'Copilot Conv.',
                    'user_created': 'User'
                }.get(creator_type, creator_type)
                
                # Parse merged date to display format
                merged_date = pr.get('merged_at', 'N/A')
                if merged_date != 'N/A':
                    try:
                        dt = datetime.strptime(merged_date, "%Y-%m-%dT%H:%M:%SZ")
                        merged_date = dt.strftime("%Y-%m-%d")
                    except (ValueError, TypeError):
                        pass
                
                # Escape pipe characters in title
                title = pr['title'].replace('|', '\\|')
                # Truncate long titles for better table readability
                if len(title) > 60:
                    title = title[:57] + "..."
                
                # Separate file counts into individual columns
                test_count = file_cats['test']
                source_count = file_cats['source']
                docs_count = file_cats['docs']
                yaml_count = file_cats['yml']
                
                # Get changes summary
                changes = self.extract_pr_changes_summary(pr, file_cats)
                
                report += f"| {idx} | [#{pr['number']}]({pr['html_url']}) | {title} | @{pr['user']['login']} | {creator_display} | {merged_date} | {test_count} | {source_count} | {docs_count} | {yaml_count} | {changes} |\n"
        else:
            report += "| # | PR | Title | Author | Creator Type | Merged Date | Test | Source | Docs | YAML | Changes |\n"
            report += "|---|----|----|--------|--------------|-------------|------|--------|------|------|----------|\n"
            report += "| | | No PRs found in the specified period | | | | | | | | |\n"
        
        report += """

---

*This executive summary provides a comprehensive analysis of all PRs merged during the specified period, including creator type, purpose, benefits, and resource savings.*
"""
        
        return report
    
    def run_analysis(self, period: str, output_file: str = None):
        """Main analysis workflow"""
        try:
            print("="*60)
            print("PR Analysis Agent - Starting Analysis")
            print("="*60)
            
            # Get time range
            start_time, end_time = self.get_time_range(period)
            print(f"Period: {period}")
            print(f"Start: {start_time.strftime('%Y-%m-%d %H:%M:%S IST')}")
            print(f"End: {end_time.strftime('%Y-%m-%d %H:%M:%S IST')}")
            print()
            
            # Fetch PRs
            print("Fetching merged PRs...")
            prs = self.fetch_all_prs(start_time, end_time)
            print(f"Found {len(prs)} merged PRs\n")
            
            if not prs:
                print("No PRs found in the specified time range.")
                return
            
            # Analyze PRs
            analysis = self.analyze_prs(prs)
            
            # Generate report
            print("\nGenerating report...")
            report = self.generate_report(analysis, start_time, end_time, period)
            
            # Save report
            if not output_file:
                report_dir = ".github/pr_analysis"
                os.makedirs(report_dir, exist_ok=True)
                timestamp = datetime.now(pytz.UTC).strftime("%Y%m%d_%H%M%S")
                output_file = f"{report_dir}/pr_analysis_{period}_{timestamp}_UTC.md"
            
            with open(output_file, "w") as f:
                f.write(report)
            
            print(f"Report saved to: {output_file}")
            
            # Print summary
            print(f"\n{'='*60}")
            print("Analysis Complete")
            print("="*60)
            print(f"Total PRs: {analysis['total_prs']}")
            print(f"  - Copilot Agent: {len(analysis['pr_by_creator']['copilot_agent'])}")
            print(f"  - User Created: {len(analysis['pr_by_creator']['user_created'])}")
            print(f"  - Copilot Conversed: {len(analysis['pr_by_creator']['copilot_conversed'])}")
            print(f"\nTotal Files Changed: {analysis['total_files']}")
            print(f"  - Test: {analysis['change_stats']['test']}")
            print(f"  - Source: {analysis['change_stats']['source']}")
            print(f"  - Docs: {analysis['change_stats']['docs']}")
            print(f"  - YAML: {analysis['change_stats']['yml']}")
            print("="*60)
            
        except Exception as e:
            print(f"Fatal error in analysis: {e}")
            import traceback
            traceback.print_exc()
            sys.exit(1)


def main():
    parser = argparse.ArgumentParser(
        description="PR Analysis Agent - Analyze PR check-ins and generate summary report"
    )
    parser.add_argument(
        "--period",
        type=str,
        required=True,
        choices=["1day", "1week", "1month", "3months", "6months", "1year"],
        help="Time period for analysis"
    )
    parser.add_argument(
        "--output",
        type=str,
        help="Output file path (optional, defaults to .github/pr_analysis/)"
    )
    
    args = parser.parse_args()
    
    # Get environment variables
    repo_full_name = os.environ.get("GITHUB_REPOSITORY", "synamedia-evo-sw/evo_middleware")
    github_token = os.environ.get("GITHUB_TOKEN")
    
    if not github_token:
        print("Error: GITHUB_TOKEN environment variable not set")
        sys.exit(1)
    
    repo_owner, repo_name = repo_full_name.split("/")
    
    # Run analysis
    agent = PRAnalysisAgent(repo_owner, repo_name, github_token)
    agent.run_analysis(args.period, args.output)


if __name__ == "__main__":
    main()
