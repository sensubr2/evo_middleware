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
import base64
from io import BytesIO
try:
    import matplotlib
    matplotlib.use('Agg')  # Use non-interactive backend
    import matplotlib.pyplot as plt
    import matplotlib.dates as mdates
    MATPLOTLIB_AVAILABLE = True
except ImportError:
    MATPLOTLIB_AVAILABLE = False
import traceback
from html import escape as html_escape


def encode_image_to_base64(image_path: str) -> str:
    """
    Encode an image file to base64 string.
    
    Args:
        image_path: Path to the image file
        
    Returns:
        str: Base64-encoded image data, or empty string on error
    """
    if not image_path or not os.path.exists(image_path):
        return ""
    
    try:
        with open(image_path, 'rb') as img_file:
            img_data = img_file.read()
            return base64.b64encode(img_data).decode('utf-8')
    except Exception as e:
        print(f"Warning: Could not encode image {image_path}: {e}")
        return ""


class PRAnalysisAgent:
    """Analyzes PR check-in patterns and generates summary reports"""
    
    # Periods that require day-wise graph generation
    PERIODS_REQUIRING_GRAPHS = ["1week", "1month", "3months", "6months", "1year"]
    
    def __init__(self, repo_owner: str, repo_name: str, github_token: str):
        self.repo_owner = repo_owner
        self.repo_name = repo_name
        self.github_token = github_token
        self.api_base = "https://api.github.com"
        self.headers = {
            "Authorization": f"token {github_token}",
            "Accept": "application/vnd.github.v3+json"
        }
    
    @staticmethod
    def format_number(num: int) -> str:
        """
        Format large numbers for display.
        Numbers >= 1000 are shown in thousands (e.g., 1.5K)
        """
        if num >= 1000:
            return f"{num / 1000:.1f}K"
        return str(int(num))
    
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
    
    def categorize_pr_by_changes_with_lines(self, files: List[Dict]) -> tuple:
        """
        Categorize files by change type and count lines changed.
        Returns tuple: (file_categories, line_categories)
        - file_categories: Dict[str, int] - count of files per category
        - line_categories: Dict[str, int] - count of lines changed per category
        """
        file_categories = {
            "test": 0,
            "source": 0,
            "docs": 0,
            "yml": 0,
        }
        
        line_categories = {
            "test": 0,
            "source": 0,
            "docs": 0,
            "yml": 0,
        }
        
        for file in files:
            filename = file["filename"]
            # additions + deletions = total lines changed
            lines_changed = file.get('additions', 0) + file.get('deletions', 0)
            
            # YML/YAML files and .github files
            if filename.endswith(('.yml', '.yaml')) or filename.startswith('.github/'):
                file_categories["yml"] += 1
                line_categories["yml"] += lines_changed
            # Test files
            elif any(test_path in filename for test_path in 
                    ["evo_tools/L1Tests/", "evo_tools/L2Tests/", "evo_tools/droid/",
                     "/test/", "/tests/", "_test.c", "_test.cpp", "test_", "Test"]):
                file_categories["test"] += 1
                line_categories["test"] += lines_changed
            # Documentation files
            elif (filename.endswith(('.md', '.rst', '.txt')) or 
                  "/docs/" in filename or "/doc/" in filename or
                  "README" in filename or "CHANGELOG" in filename):
                file_categories["docs"] += 1
                line_categories["docs"] += lines_changed
            # Source code files in main components
            elif (filename.endswith(('.c', '.cpp', '.h', '.hpp', '.cc', '.cxx')) and
                  any(filename.startswith(comp + "/") for comp in 
                      ["engine", "player", "network", "core", "xtv", "helper", 
                       "security", "system", "metadata", "cmaf", "HAL", "Iris"])):
                file_categories["source"] += 1
                line_categories["source"] += lines_changed
            # Other source code files
            elif filename.endswith(('.c', '.cpp', '.h', '.hpp', '.cc', '.cxx')):
                file_categories["source"] += 1
                line_categories["source"] += lines_changed
        
        return file_categories, line_categories
    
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
    
    def _aggregate_data_by_week(self, daily_data: Dict) -> Dict:
        """
        Aggregate daily data into weekly buckets (Monday to Sunday).
        Returns dictionary with week start dates as keys.
        """
        from collections import defaultdict
        
        weekly_data = defaultdict(lambda: {
            'creator_type': {'copilot_agent': 0, 'user_created': 0, 'copilot_conversed': 0},
            'change_type': {'test': 0, 'source': 0, 'docs': 0, 'yml': 0},
            'lines_by_creator_area': {
                'test': {'copilot_agent': 0, 'user_created': 0, 'copilot_conversed': 0},
                'source': {'copilot_agent': 0, 'user_created': 0, 'copilot_conversed': 0},
                'docs': {'copilot_agent': 0, 'user_created': 0, 'copilot_conversed': 0},
                'yml': {'copilot_agent': 0, 'user_created': 0, 'copilot_conversed': 0}
            }
        })
        
        for date_str, data in daily_data.items():
            date_obj = datetime.strptime(date_str, '%Y-%m-%d')
            # Get Monday of the week (ISO week starts on Monday)
            week_start = date_obj - timedelta(days=date_obj.weekday())
            week_key = week_start.strftime('%Y-%m-%d')
            
            # Aggregate creator type
            for creator, count in data['creator_type'].items():
                weekly_data[week_key]['creator_type'][creator] += count
            
            # Aggregate change type
            for change, count in data['change_type'].items():
                weekly_data[week_key]['change_type'][change] += count
            
            # Aggregate lines by creator area
            for area in ['test', 'source', 'docs', 'yml']:
                for creator in ['copilot_agent', 'user_created', 'copilot_conversed']:
                    weekly_data[week_key]['lines_by_creator_area'][area][creator] += \
                        data['lines_by_creator_area'][area][creator]
        
        return dict(weekly_data)
    
    def _aggregate_data_by_month(self, daily_data: Dict) -> Dict:
        """
        Aggregate daily data into monthly buckets.
        Returns dictionary with month start dates as keys (YYYY-MM-01).
        """
        from collections import defaultdict
        
        monthly_data = defaultdict(lambda: {
            'creator_type': {'copilot_agent': 0, 'user_created': 0, 'copilot_conversed': 0},
            'change_type': {'test': 0, 'source': 0, 'docs': 0, 'yml': 0},
            'lines_by_creator_area': {
                'test': {'copilot_agent': 0, 'user_created': 0, 'copilot_conversed': 0},
                'source': {'copilot_agent': 0, 'user_created': 0, 'copilot_conversed': 0},
                'docs': {'copilot_agent': 0, 'user_created': 0, 'copilot_conversed': 0},
                'yml': {'copilot_agent': 0, 'user_created': 0, 'copilot_conversed': 0}
            }
        })
        
        for date_str, data in daily_data.items():
            date_obj = datetime.strptime(date_str, '%Y-%m-%d')
            # Get first day of the month
            month_key = date_obj.replace(day=1).strftime('%Y-%m-%d')
            
            # Aggregate creator type
            for creator, count in data['creator_type'].items():
                monthly_data[month_key]['creator_type'][creator] += count
            
            # Aggregate change type
            for change, count in data['change_type'].items():
                monthly_data[month_key]['change_type'][change] += count
            
            # Aggregate lines by creator area
            for area in ['test', 'source', 'docs', 'yml']:
                for creator in ['copilot_agent', 'user_created', 'copilot_conversed']:
                    monthly_data[month_key]['lines_by_creator_area'][area][creator] += \
                        data['lines_by_creator_area'][area][creator]
        
        return dict(monthly_data)
    
    def _get_aggregated_data(self, daily_data: Dict, period: str) -> tuple:
        """
        Get appropriately aggregated data based on period.
        Returns tuple of (aggregated_data, time_unit_label, date_format)
        """
        if period == '1month':
            # For 1 month: use week-wise data
            aggregated = self._aggregate_data_by_week(daily_data)
            return aggregated, 'Week', '%Y-%m-%d'
        elif period in ['3months', '6months', '1year']:
            # For > 1 month: use month-wise data
            aggregated = self._aggregate_data_by_month(daily_data)
            return aggregated, 'Month', '%Y-%m'
        else:
            # For 1day and 1week: use day-wise data
            return daily_data, 'Day', '%Y-%m-%d'
    
    def generate_creator_type_graph(self, daily_data: Dict, period: str, save_to_file: str = None) -> str:
        """
        Generate Creator Type graph with appropriate time granularity.
        - 1month: week-wise
        - >1month: month-wise
        - others: day-wise
        Returns base64-encoded PNG image string for embedding in markdown.
        
        Args:
            daily_data: Dictionary with daily PR statistics
            period: Analysis period (e.g., '1week', '1month')
            save_to_file: Optional file path to save the graph image
        """
        if not MATPLOTLIB_AVAILABLE:
            return None
        
        # Get appropriately aggregated data
        aggregated_data, time_unit, date_format = self._get_aggregated_data(daily_data, period)
        
        # Sort dates
        sorted_dates = sorted(aggregated_data.keys())
        
        # Prepare data for plotting
        dates = [datetime.strptime(d, '%Y-%m-%d') for d in sorted_dates]
        copilot_agent = [aggregated_data[d]['creator_type']['copilot_agent'] for d in sorted_dates]
        user_created = [aggregated_data[d]['creator_type']['user_created'] for d in sorted_dates]
        copilot_conversed = [aggregated_data[d]['creator_type']['copilot_conversed'] for d in sorted_dates]
        
        # Create figure
        fig, ax = plt.subplots(figsize=(12, 6))
        
        # Plot lines
        ax.plot(dates, copilot_agent, marker='o', label='Copilot Agent Created', linewidth=2, markersize=6)
        ax.plot(dates, user_created, marker='s', label='User Created', linewidth=2, markersize=6)
        ax.plot(dates, copilot_conversed, marker='^', label='Copilot Conversed', linewidth=2, markersize=6)
        
        # Format x-axis based on time unit
        if time_unit == 'Month':
            ax.xaxis.set_major_formatter(mdates.DateFormatter('%Y-%m'))
            ax.xaxis.set_major_locator(mdates.MonthLocator())
        elif time_unit == 'Week':
            ax.xaxis.set_major_formatter(mdates.DateFormatter('%Y-%m-%d'))
            ax.xaxis.set_major_locator(mdates.WeekdayLocator(byweekday=mdates.MO))
        else:  # Day
            ax.xaxis.set_major_formatter(mdates.DateFormatter('%Y-%m-%d'))
            ax.xaxis.set_major_locator(mdates.DayLocator(interval=self._calculate_date_tick_interval(len(dates))))
        
        plt.xticks(rotation=45, ha='right')
        
        # Labels and title
        ax.set_xlabel(f'{time_unit}', fontsize=12, fontweight='bold')
        ax.set_ylabel('Number of PRs', fontsize=12, fontweight='bold')
        ax.set_title(f'Creator Type Distribution - {time_unit}-wise ({period})', fontsize=14, fontweight='bold')
        ax.legend(loc='best', fontsize=10)
        ax.grid(True, alpha=0.3)
        
        # Tight layout
        plt.tight_layout()
        
        # Save to file if path provided
        if save_to_file:
            plt.savefig(save_to_file, format='png', dpi=100, bbox_inches='tight')
            print(f"  → Saved Creator Type graph to: {save_to_file}")
        
        # Save to buffer
        buffer = BytesIO()
        plt.savefig(buffer, format='png', dpi=100, bbox_inches='tight')
        buffer.seek(0)
        image_base64 = base64.b64encode(buffer.read()).decode()
        plt.close(fig)
        
        return image_base64
    
    def _calculate_date_tick_interval(self, num_dates: int) -> int:
        """
        Calculate appropriate tick interval for date axis based on number of dates.
        Returns interval that shows approximately 10 ticks.
        """
        return max(1, num_dates // 10)
    
    def _print_daily_data_debug(self, daily_data: Dict, period: str) -> None:
        """
        Print detailed day-wise statistics for debugging.
        
        Args:
            daily_data: Dictionary with daily PR statistics
            period: Analysis period (e.g., '1week', '1month')
        """
        print(f"\n{'='*80}")
        print(f"DAY-WISE DATA DEBUG - Period: {period}")
        print(f"{'='*80}")
        
        # Sort dates
        sorted_dates = sorted(daily_data.keys())
        
        # Print Creator Type data
        print(f"\n📊 CREATOR TYPE DISTRIBUTION (Day-wise):")
        print(f"{'─'*80}")
        print(f"{'Date':<15} {'Copilot Agent':>15} {'User Created':>15} {'Copilot Conv.':>15} {'Total':>10}")
        print(f"{'─'*80}")
        
        total_copilot_agent = 0
        total_user_created = 0
        total_copilot_conversed = 0
        
        for date in sorted_dates:
            data = daily_data[date]
            copilot_agent = data['creator_type']['copilot_agent']
            user_created = data['creator_type']['user_created']
            copilot_conversed = data['creator_type']['copilot_conversed']
            day_total = copilot_agent + user_created + copilot_conversed
            
            total_copilot_agent += copilot_agent
            total_user_created += user_created
            total_copilot_conversed += copilot_conversed
            
            print(f"{date:<15} {copilot_agent:>15} {user_created:>15} {copilot_conversed:>15} {day_total:>10}")
        
        print(f"{'─'*80}")
        grand_total = total_copilot_agent + total_user_created + total_copilot_conversed
        print(f"{'TOTAL':<15} {total_copilot_agent:>15} {total_user_created:>15} {total_copilot_conversed:>15} {grand_total:>10}")
        print(f"{'─'*80}")
        
        # Print Change Type data
        print(f"\n📊 CHANGE TYPE DISTRIBUTION (Day-wise):")
        print(f"{'─'*80}")
        print(f"{'Date':<15} {'Test':>10} {'Source':>10} {'Docs':>10} {'YAML':>10} {'Total':>10}")
        print(f"{'─'*80}")
        
        total_test = 0
        total_source = 0
        total_docs = 0
        total_yml = 0
        
        for date in sorted_dates:
            data = daily_data[date]
            test = data['change_type']['test']
            source = data['change_type']['source']
            docs = data['change_type']['docs']
            yml = data['change_type']['yml']
            day_total = test + source + docs + yml
            
            total_test += test
            total_source += source
            total_docs += docs
            total_yml += yml
            
            print(f"{date:<15} {test:>10} {source:>10} {docs:>10} {yml:>10} {day_total:>10}")
        
        print(f"{'─'*80}")
        grand_total = total_test + total_source + total_docs + total_yml
        print(f"{'TOTAL':<15} {total_test:>10} {total_source:>10} {total_docs:>10} {total_yml:>10} {grand_total:>10}")
        print(f"{'─'*80}")
        
        print(f"\n{'='*80}\n")
    
    def _export_daily_data_markdown(self, daily_data: Dict, period: str, output_file: str) -> None:
        """
        Export day-wise statistics as markdown tables for GitHub summary.
        
        Args:
            daily_data: Dictionary with daily PR statistics
            period: Analysis period (e.g., '1week', '1month')
            output_file: Path to save the markdown file
        """
        # Sort dates
        sorted_dates = sorted(daily_data.keys())
        
        with open(output_file, 'w') as f:
            f.write(f"# Day-wise Analysis Details - {period}\n\n")
            
            # Creator Type Table (removed Total column)
            f.write("## Creator Type Distribution (Day-wise)\n\n")
            f.write("| Date | Copilot Agent | User Created | Copilot Conversed |\n")
            f.write("|------|---------------|--------------|-------------------|\n")
            
            total_copilot_agent = 0
            total_user_created = 0
            total_copilot_conversed = 0
            
            for date in sorted_dates:
                data = daily_data[date]
                copilot_agent = data['creator_type']['copilot_agent']
                user_created = data['creator_type']['user_created']
                copilot_conversed = data['creator_type']['copilot_conversed']
                
                total_copilot_agent += copilot_agent
                total_user_created += user_created
                total_copilot_conversed += copilot_conversed
                
                f.write(f"| {date} | {copilot_agent} | {user_created} | {copilot_conversed} |\n")
            
            f.write(f"| **TOTAL** | **{total_copilot_agent}** | **{total_user_created}** | **{total_copilot_conversed}** |\n")
            
            # Change Type Table (removed Total column)
            f.write("\n## Change Type Distribution (Day-wise)\n\n")
            f.write("| Date | Test | Source | Docs | YAML |\n")
            f.write("|------|------|--------|------|------|\n")
            
            total_test = 0
            total_source = 0
            total_docs = 0
            total_yml = 0
            
            for date in sorted_dates:
                data = daily_data[date]
                test = data['change_type']['test']
                source = data['change_type']['source']
                docs = data['change_type']['docs']
                yml = data['change_type']['yml']
                
                total_test += test
                total_source += source
                total_docs += docs
                total_yml += yml
                
                f.write(f"| {date} | {test} | {source} | {docs} | {yml} |\n")
            
            f.write(f"| **TOTAL** | **{total_test}** | **{total_source}** | **{total_docs}** | **{total_yml}** |\n")
            
            # Lines Changed by Creator and Area Table (NEW)
            f.write("\n## Lines Changed by Creator and Area (Day-wise)\n\n")
            f.write("| Date | Test (Agent/User/Conv) | Source (Agent/User/Conv) | Docs (Agent/User/Conv) | YAML (Agent/User/Conv) |\n")
            f.write("|------|------------------------|--------------------------|------------------------|------------------------|\n")
            
            # Initialize totals for each area and creator
            total_lines = {
                'test': {'copilot_agent': 0, 'user_created': 0, 'copilot_conversed': 0},
                'source': {'copilot_agent': 0, 'user_created': 0, 'copilot_conversed': 0},
                'docs': {'copilot_agent': 0, 'user_created': 0, 'copilot_conversed': 0},
                'yml': {'copilot_agent': 0, 'user_created': 0, 'copilot_conversed': 0}
            }
            
            for date in sorted_dates:
                data = daily_data[date]['lines_by_creator_area']
                
                # Format as "Agent/User/Conv" for each area
                test_lines = f"{self.format_number(data['test']['copilot_agent'])}/{self.format_number(data['test']['user_created'])}/{self.format_number(data['test']['copilot_conversed'])}"
                source_lines = f"{self.format_number(data['source']['copilot_agent'])}/{self.format_number(data['source']['user_created'])}/{self.format_number(data['source']['copilot_conversed'])}"
                docs_lines = f"{self.format_number(data['docs']['copilot_agent'])}/{self.format_number(data['docs']['user_created'])}/{self.format_number(data['docs']['copilot_conversed'])}"
                yml_lines = f"{self.format_number(data['yml']['copilot_agent'])}/{self.format_number(data['yml']['user_created'])}/{self.format_number(data['yml']['copilot_conversed'])}"
                
                # Accumulate totals
                for area in ['test', 'source', 'docs', 'yml']:
                    for creator in ['copilot_agent', 'user_created', 'copilot_conversed']:
                        total_lines[area][creator] += data[area][creator]
                
                f.write(f"| {date} | {test_lines} | {source_lines} | {docs_lines} | {yml_lines} |\n")
            
            # Write totals row
            test_total = f"{self.format_number(total_lines['test']['copilot_agent'])}/{self.format_number(total_lines['test']['user_created'])}/{self.format_number(total_lines['test']['copilot_conversed'])}"
            source_total = f"{self.format_number(total_lines['source']['copilot_agent'])}/{self.format_number(total_lines['source']['user_created'])}/{self.format_number(total_lines['source']['copilot_conversed'])}"
            docs_total = f"{self.format_number(total_lines['docs']['copilot_agent'])}/{self.format_number(total_lines['docs']['user_created'])}/{self.format_number(total_lines['docs']['copilot_conversed'])}"
            yml_total = f"{self.format_number(total_lines['yml']['copilot_agent'])}/{self.format_number(total_lines['yml']['user_created'])}/{self.format_number(total_lines['yml']['copilot_conversed'])}"
            
            f.write(f"| **TOTAL** | **{test_total}** | **{source_total}** | **{docs_total}** | **{yml_total}** |\n")
    
    def generate_change_type_graph(self, daily_data: Dict, period: str, save_to_file: str = None) -> str:
        """
        Generate Change Type graph with appropriate time granularity.
        - 1month: week-wise
        - >1month: month-wise
        - others: day-wise
        Returns base64-encoded PNG image string for embedding in markdown.
        
        Args:
            daily_data: Dictionary with daily PR statistics
            period: Analysis period (e.g., '1week', '1month')
            save_to_file: Optional file path to save the graph image
        """
        if not MATPLOTLIB_AVAILABLE:
            return None
        
        # Get appropriately aggregated data
        aggregated_data, time_unit, date_format = self._get_aggregated_data(daily_data, period)
        
        # Sort dates
        sorted_dates = sorted(aggregated_data.keys())
        
        # Prepare data for plotting
        dates = [datetime.strptime(d, '%Y-%m-%d') for d in sorted_dates]
        test = [aggregated_data[d]['change_type']['test'] for d in sorted_dates]
        source = [aggregated_data[d]['change_type']['source'] for d in sorted_dates]
        docs = [aggregated_data[d]['change_type']['docs'] for d in sorted_dates]
        yml = [aggregated_data[d]['change_type']['yml'] for d in sorted_dates]
        
        # Create figure
        fig, ax = plt.subplots(figsize=(12, 6))
        
        # Plot lines
        ax.plot(dates, test, marker='o', label='Test Files', linewidth=2, markersize=6)
        ax.plot(dates, source, marker='s', label='Source Code', linewidth=2, markersize=6)
        ax.plot(dates, docs, marker='^', label='Documentation', linewidth=2, markersize=6)
        ax.plot(dates, yml, marker='D', label='YAML/Config', linewidth=2, markersize=6)
        
        # Format x-axis based on time unit
        if time_unit == 'Month':
            ax.xaxis.set_major_formatter(mdates.DateFormatter('%Y-%m'))
            ax.xaxis.set_major_locator(mdates.MonthLocator())
        elif time_unit == 'Week':
            ax.xaxis.set_major_formatter(mdates.DateFormatter('%Y-%m-%d'))
            ax.xaxis.set_major_locator(mdates.WeekdayLocator(byweekday=mdates.MO))
        else:  # Day
            ax.xaxis.set_major_formatter(mdates.DateFormatter('%Y-%m-%d'))
            ax.xaxis.set_major_locator(mdates.DayLocator(interval=self._calculate_date_tick_interval(len(dates))))
        
        plt.xticks(rotation=45, ha='right')
        
        # Labels and title
        ax.set_xlabel(f'{time_unit}', fontsize=12, fontweight='bold')
        ax.set_ylabel('Number of PRs', fontsize=12, fontweight='bold')
        ax.set_title(f'Change Type Distribution - {time_unit}-wise ({period})', fontsize=14, fontweight='bold')
        ax.legend(loc='best', fontsize=10)
        ax.grid(True, alpha=0.3)
        
        # Tight layout
        plt.tight_layout()
        
        # Save to file if path provided
        if save_to_file:
            plt.savefig(save_to_file, format='png', dpi=100, bbox_inches='tight')
            print(f"  → Saved Change Type graph to: {save_to_file}")
        
        # Save to buffer
        buffer = BytesIO()
        plt.savefig(buffer, format='png', dpi=100, bbox_inches='tight')
        buffer.seek(0)
        image_base64 = base64.b64encode(buffer.read()).decode()
        plt.close(fig)
        
        return image_base64
    
    def generate_creator_by_area_graph(self, analysis: Dict, period: str, save_to_file: str = None) -> str:
        """
        Generate a grouped bar chart showing Creator Type breakdown for each Change Type area.
        Shows Agent vs Conversed vs User for Source, Test, Docs, and YAML.
        Returns base64-encoded PNG image string for embedding in markdown.
        
        Args:
            analysis: Analysis results dictionary with pr_by_change_type
            period: Analysis period (e.g., '1week', '1month')
            save_to_file: Optional file path to save the graph image
        """
        if not MATPLOTLIB_AVAILABLE:
            return None
        
        # Get PR data by change type
        pr_by_change_type = analysis.get('pr_by_change_type', {})
        
        # Count PRs by creator type for each change area
        areas = ['test', 'source', 'docs', 'yml']
        area_labels = ['Test Files', 'Source Code', 'Documentation', 'YAML/Config']
        
        copilot_agent_counts = []
        user_created_counts = []
        copilot_conversed_counts = []
        
        for area in areas:
            prs_in_area = pr_by_change_type.get(area, [])
            
            # Count by creator type
            copilot_agent = sum(1 for pr_data in prs_in_area if pr_data['creator_type'] == 'copilot_agent')
            user_created = sum(1 for pr_data in prs_in_area if pr_data['creator_type'] == 'user_created')
            copilot_conversed = sum(1 for pr_data in prs_in_area if pr_data['creator_type'] == 'copilot_conversed')
            
            copilot_agent_counts.append(copilot_agent)
            user_created_counts.append(user_created)
            copilot_conversed_counts.append(copilot_conversed)
        
        # Create figure
        fig, ax = plt.subplots(figsize=(12, 6))
        
        # Set the width of bars and positions
        x = range(len(area_labels))
        width = 0.25
        
        # Create bars
        bars1 = ax.bar([i - width for i in x], copilot_agent_counts, width, label='Copilot Agent', color='#0366d6')
        bars2 = ax.bar(x, user_created_counts, width, label='User Created', color='#28a745')
        bars3 = ax.bar([i + width for i in x], copilot_conversed_counts, width, label='Copilot Conversed', color='#ffd33d')
        
        # Add value labels on bars
        def add_value_labels(bars):
            for bar in bars:
                height = bar.get_height()
                if height > 0:
                    ax.text(bar.get_x() + bar.get_width()/2., height,
                           f'{int(height)}',
                           ha='center', va='bottom', fontsize=9)
        
        add_value_labels(bars1)
        add_value_labels(bars2)
        add_value_labels(bars3)
        
        # Customize plot
        ax.set_xlabel('Change Type Area', fontsize=12, fontweight='bold')
        ax.set_ylabel('Number of PRs', fontsize=12, fontweight='bold')
        ax.set_title(f'Creator Type by Change Area - {period}', fontsize=14, fontweight='bold')
        ax.set_xticks(x)
        ax.set_xticklabels(area_labels)
        ax.legend(loc='best', fontsize=10)
        ax.grid(True, alpha=0.3, axis='y')
        
        # Tight layout
        plt.tight_layout()
        
        # Save to file if path provided
        if save_to_file:
            plt.savefig(save_to_file, format='png', dpi=100, bbox_inches='tight')
            print(f"  → Saved Creator by Area graph to: {save_to_file}")
        
        # Save to buffer
        buffer = BytesIO()
        plt.savefig(buffer, format='png', dpi=100, bbox_inches='tight')
        buffer.seek(0)
        image_base64 = base64.b64encode(buffer.read()).decode()
        plt.close(fig)
        
        return image_base64
    
    def generate_combined_summary_graph(self, analysis: Dict, period: str, save_to_file: str = None) -> str:
        """
        Generate a combined visualization showing both Summary Statistics and Changes Summary.
        This creates a 2x2 subplot layout:
        - Top-left: Pie chart for Creator Type distribution
        - Top-right: Bar chart for File Changes by Type
        - Bottom-left: Table showing PR counts and percentages
        - Bottom-right: Table showing file counts and percentages
        
        Args:
            analysis: Analysis results dictionary with keys: pr_by_creator, change_stats, total_prs, total_files
            period: Analysis period (e.g., '1week', '1month')
            save_to_file: Optional file path to save the graph image
            
        Returns:
            str: Base64-encoded PNG image string for embedding in markdown.
                 Returns empty string if matplotlib is not available.
                 
        Example:
            >>> analysis = {'total_prs': 10, 'total_files': 50, ...}
            >>> img_base64 = agent.generate_combined_summary_graph(analysis, '1week', 'output.png')
            >>> # img_base64 can be embedded in markdown or HTML: <img src="data:image/png;base64,{img_base64}">
        """
        if not MATPLOTLIB_AVAILABLE:
            return ""
        
        pr_by_creator = analysis['pr_by_creator']
        change_stats = analysis['change_stats']
        total_prs = analysis['total_prs']
        total_files = analysis['total_files']
        
        # Create figure with 2x2 subplots
        fig = plt.figure(figsize=(16, 12))
        gs = fig.add_gridspec(2, 2, hspace=0.3, wspace=0.3)
        
        # Top-left: Pie chart for Creator Type distribution
        ax1 = fig.add_subplot(gs[0, 0])
        creator_counts = [
            len(pr_by_creator['copilot_agent']),
            len(pr_by_creator['user_created']),
            len(pr_by_creator['copilot_conversed'])
        ]
        creator_labels = ['Copilot Agent', 'User Created', 'Copilot Conversed']
        colors = ['#0366d6', '#28a745', '#ffd33d']
        
        # Only create pie chart if there are PRs
        if sum(creator_counts) > 0:
            wedges, texts, autotexts = ax1.pie(creator_counts, labels=creator_labels, colors=colors,
                                                autopct='%1.1f%%', startangle=90, textprops={'fontsize': 10})
            for autotext in autotexts:
                autotext.set_color('white')
                autotext.set_fontweight('bold')
        ax1.set_title('PR Creator Type Distribution', fontsize=12, fontweight='bold', pad=10)
        
        # Top-right: Bar chart for File Changes by Type
        ax2 = fig.add_subplot(gs[0, 1])
        change_types = ['Test', 'Source', 'Docs', 'YAML']
        change_counts = [
            change_stats['test'],
            change_stats['source'],
            change_stats['docs'],
            change_stats['yml']
        ]
        change_colors = ['#6f42c1', '#28a745', '#ffc107', '#dc3545']
        
        bars = ax2.bar(change_types, change_counts, color=change_colors, alpha=0.8)
        ax2.set_ylabel('Number of Files Changed', fontsize=11, fontweight='bold')
        ax2.set_title('File Changes by Type', fontsize=12, fontweight='bold', pad=10)
        ax2.grid(True, alpha=0.3, axis='y')
        
        # Add value labels on bars
        for bar in bars:
            height = bar.get_height()
            if height > 0:
                ax2.text(bar.get_x() + bar.get_width()/2., height,
                        f'{int(height)}',
                        ha='center', va='bottom', fontsize=10, fontweight='bold')
        
        # Bottom-left: Table showing PR counts and percentages
        ax3 = fig.add_subplot(gs[1, 0])
        ax3.axis('off')
        
        table_data = [
            ['Creator Type', 'PR Count', 'Percentage'],
            ['Copilot Agent', str(len(pr_by_creator['copilot_agent'])), 
             f"{(len(pr_by_creator['copilot_agent']) / total_prs * 100) if total_prs > 0 else 0:.1f}%"],
            ['User Created', str(len(pr_by_creator['user_created'])), 
             f"{(len(pr_by_creator['user_created']) / total_prs * 100) if total_prs > 0 else 0:.1f}%"],
            ['Copilot Conversed', str(len(pr_by_creator['copilot_conversed'])), 
             f"{(len(pr_by_creator['copilot_conversed']) / total_prs * 100) if total_prs > 0 else 0:.1f}%"],
            ['Total', str(total_prs), '100.0%']
        ]
        
        table = ax3.table(cellText=table_data, cellLoc='center', loc='center',
                         colWidths=[0.5, 0.25, 0.25])
        table.auto_set_font_size(False)
        table.set_fontsize(10)
        table.scale(1, 2)
        
        # Style header row
        for i in range(3):
            table[(0, i)].set_facecolor('#0366d6')
            table[(0, i)].set_text_props(weight='bold', color='white')
        
        # Style total row
        for i in range(3):
            table[(4, i)].set_facecolor('#e1e4e8')
            table[(4, i)].set_text_props(weight='bold')
        
        # Alternate row colors
        for i in range(1, 4):
            for j in range(3):
                if i % 2 == 0:
                    table[(i, j)].set_facecolor('#f6f8fa')
        
        ax3.set_title('Summary Statistics - PR Distribution', fontsize=12, fontweight='bold', pad=20)
        
        # Bottom-right: Table showing file counts and percentages
        ax4 = fig.add_subplot(gs[1, 1])
        ax4.axis('off')
        
        table_data2 = [
            ['Change Type', 'File Count', 'Percentage'],
            ['Test Files', str(change_stats['test']), 
             f"{(change_stats['test'] / total_files * 100) if total_files > 0 else 0:.1f}%"],
            ['Source Code', str(change_stats['source']), 
             f"{(change_stats['source'] / total_files * 100) if total_files > 0 else 0:.1f}%"],
            ['Documentation', str(change_stats['docs']), 
             f"{(change_stats['docs'] / total_files * 100) if total_files > 0 else 0:.1f}%"],
            ['YAML/Config', str(change_stats['yml']), 
             f"{(change_stats['yml'] / total_files * 100) if total_files > 0 else 0:.1f}%"],
            ['Total', str(total_files), '100.0%']
        ]
        
        table2 = ax4.table(cellText=table_data2, cellLoc='center', loc='center',
                          colWidths=[0.5, 0.25, 0.25])
        table2.auto_set_font_size(False)
        table2.set_fontsize(10)
        table2.scale(1, 2)
        
        # Style header row
        for i in range(3):
            table2[(0, i)].set_facecolor('#0366d6')
            table2[(0, i)].set_text_props(weight='bold', color='white')
        
        # Style total row
        for i in range(3):
            table2[(5, i)].set_facecolor('#e1e4e8')
            table2[(5, i)].set_text_props(weight='bold')
        
        # Alternate row colors
        for i in range(1, 5):
            for j in range(3):
                if i % 2 == 0:
                    table2[(i, j)].set_facecolor('#f6f8fa')
        
        ax4.set_title('Changes Summary - File Distribution', fontsize=12, fontweight='bold', pad=20)
        
        # Add overall title
        fig.suptitle(f'PR Analysis Summary - {period}', fontsize=16, fontweight='bold', y=0.98)
        
        # Save to file if path provided
        if save_to_file:
            plt.savefig(save_to_file, format='png', dpi=100, bbox_inches='tight')
            print(f"  → Saved Combined Summary graph to: {save_to_file}")
        
        # Save to buffer
        buffer = BytesIO()
        plt.savefig(buffer, format='png', dpi=100, bbox_inches='tight')
        buffer.seek(0)
        image_base64 = base64.b64encode(buffer.read()).decode()
        plt.close(fig)
        
        return image_base64
    
    def generate_lines_by_creator_area_graph(self, daily_data: Dict, period: str, save_to_file: str = None) -> str:
        """
        Generate a grouped bar chart showing lines changed by creator for each area.
        - 1month: week-wise
        - >1month: month-wise
        - others: day-wise
        Returns base64-encoded PNG image string for embedding in markdown.
        
        Args:
            daily_data: Dictionary with daily PR statistics including lines_by_creator_area
            period: Analysis period (e.g., '1week', '1month')
            save_to_file: Optional file path to save the graph image
        """
        if not MATPLOTLIB_AVAILABLE:
            return None
        
        # Get appropriately aggregated data
        aggregated_data, time_unit, date_format = self._get_aggregated_data(daily_data, period)
        
        # Sort dates
        sorted_dates = sorted(aggregated_data.keys())
        
        # Prepare data - for each date, we need lines changed by creator for each area
        areas = ['test', 'source', 'docs', 'yml']
        area_labels = ['Test', 'Source', 'Docs', 'YAML']
        
        # Create figure with appropriate size based on number of periods
        num_periods = len(sorted_dates)
        fig_width = max(14, num_periods * 2.5)  # Wider for more periods
        fig, ax = plt.subplots(figsize=(fig_width, 8))
        
        # Width of each bar and spacing
        bar_width = 0.2
        group_spacing = 0.1
        group_width = len(areas) * bar_width + group_spacing
        
        # X positions for each period
        x_positions = range(len(sorted_dates))
        
        # Colors for each creator type
        colors = {'copilot_agent': '#0366d6', 'user_created': '#28a745', 'copilot_conversed': '#ffd33d'}
        creator_labels = {'copilot_agent': 'Copilot Agent', 'user_created': 'User Created', 'copilot_conversed': 'Copilot Conversed'}
        
        # Plot bars for each period
        for period_idx, date in enumerate(sorted_dates):
            data = aggregated_data[date]['lines_by_creator_area']
            
            # For each area, plot 3 bars (one for each creator type)
            for area_idx, area in enumerate(areas):
                # Position for this area's bars within the period's group
                base_pos = period_idx + (area_idx * bar_width * 3)
                
                # Plot bars for each creator type
                for creator_idx, creator_type in enumerate(['copilot_agent', 'user_created', 'copilot_conversed']):
                    lines = data[area][creator_type]
                    pos = base_pos + (creator_idx * bar_width)
                    
                    # Only show label once for the legend
                    label = None
                    if period_idx == 0 and area_idx == 0:
                        label = creator_labels[creator_type]
                    
                    bar = ax.bar(pos, lines, bar_width * 0.9, color=colors[creator_type], label=label, alpha=0.8)
                    
                    # Add value labels on bars if significant
                    if lines > 0:
                        ax.text(pos, lines, self.format_number(int(lines)), ha='center', va='bottom', fontsize=7, rotation=90)
        
        # Set x-axis labels based on time unit
        ax.set_xticks([i + group_width/2 for i in x_positions])
        if time_unit == 'Month':
            ax.set_xticklabels([datetime.strptime(d, '%Y-%m-%d').strftime('%Y-%m') for d in sorted_dates], rotation=45, ha='right')
        elif time_unit == 'Week':
            ax.set_xticklabels([datetime.strptime(d, '%Y-%m-%d').strftime('%m/%d') for d in sorted_dates], rotation=45, ha='right')
        else:  # Day
            ax.set_xticklabels([datetime.strptime(d, '%Y-%m-%d').strftime('%m/%d') for d in sorted_dates], rotation=45, ha='right')
        
        # Add area labels as secondary x-axis or annotations
        # Add subtle grid lines for each period to help separate groups
        for i in x_positions:
            ax.axvline(x=i - 0.3, color='gray', linestyle='--', alpha=0.2, linewidth=0.5)
        
        # Labels and title
        ax.set_xlabel(f'{time_unit} → Areas (Test | Source | Docs | YAML)', fontsize=12, fontweight='bold')
        ax.set_ylabel('Lines Changed', fontsize=12, fontweight='bold')
        ax.set_title(f'Lines Changed by Creator and Area - {time_unit}-wise ({period})', fontsize=14, fontweight='bold')
        ax.legend(loc='upper left', fontsize=10)
        ax.grid(True, alpha=0.3, axis='y')
        
        # Tight layout
        plt.tight_layout()
        
        # Save to file if path provided
        if save_to_file:
            plt.savefig(save_to_file, format='png', dpi=100, bbox_inches='tight')
            print(f"  → Saved Lines by Creator/Area graph to: {save_to_file}")
        
        # Save to buffer
        buffer = BytesIO()
        plt.savefig(buffer, format='png', dpi=100, bbox_inches='tight')
        buffer.seek(0)
        image_base64 = base64.b64encode(buffer.read()).decode()
        plt.close(fig)
        
        return image_base64
    
    def analyze_prs(self, prs: List[Dict], collect_daily_data: bool = False, 
                    start_time: datetime = None, end_time: datetime = None) -> Dict:
        """
        Analyze all PRs and categorize them
        
        Args:
            prs: List of PR data
            collect_daily_data: If True, also collect day-wise statistics
            start_time: Start time for daily data collection (required if collect_daily_data=True)
            end_time: End time for daily data collection (required if collect_daily_data=True)
        """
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
        
        # Initialize daily data structure if needed
        daily_data = None
        if collect_daily_data and start_time and end_time:
            ist = pytz.timezone('Asia/Kolkata')
            current_date = start_time.replace(hour=0, minute=0, second=0, microsecond=0)
            end_date = end_time.replace(hour=23, minute=59, second=59, microsecond=0)
            
            daily_data = {}
            while current_date <= end_date:
                date_key = current_date.strftime('%Y-%m-%d')
                daily_data[date_key] = {
                    'date': current_date,
                    'creator_type': {
                        'copilot_agent': 0,
                        'user_created': 0,
                        'copilot_conversed': 0
                    },
                    'change_type': {
                        'test': 0,
                        'source': 0,
                        'docs': 0,
                        'yml': 0
                    },
                    # Track lines changed by creator for each area
                    'lines_by_creator_area': {
                        'test': {'copilot_agent': 0, 'user_created': 0, 'copilot_conversed': 0},
                        'source': {'copilot_agent': 0, 'user_created': 0, 'copilot_conversed': 0},
                        'docs': {'copilot_agent': 0, 'user_created': 0, 'copilot_conversed': 0},
                        'yml': {'copilot_agent': 0, 'user_created': 0, 'copilot_conversed': 0}
                    }
                }
                current_date += timedelta(days=1)
        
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
                
                # Also get line counts if collecting daily data
                line_categories = None
                if daily_data is not None:
                    file_categories, line_categories = self.categorize_pr_by_changes_with_lines(files)
                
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
                
                # Collect daily data if requested
                if daily_data is not None:
                    try:
                        merged_at_str = pr.get('merged_at')
                        if merged_at_str:
                            ist = pytz.timezone('Asia/Kolkata')
                            merged_at = datetime.strptime(merged_at_str, "%Y-%m-%dT%H:%M:%SZ")
                            merged_at = merged_at.replace(tzinfo=pytz.UTC).astimezone(ist)
                            date_key = merged_at.strftime('%Y-%m-%d')
                            
                            if date_key in daily_data:
                                # Update creator type count
                                daily_data[date_key]['creator_type'][creator_type] += 1
                                
                                # Update change type count (count PR once per change type if it has that type)
                                for category, count in file_categories.items():
                                    if count > 0:
                                        daily_data[date_key]['change_type'][category] += 1
                                
                                # Update lines changed by creator for each area
                                if line_categories:
                                    for category, lines in line_categories.items():
                                        if lines > 0:
                                            daily_data[date_key]['lines_by_creator_area'][category][creator_type] += lines
                    except Exception as e:
                        print(f"Warning: Failed to collect daily data for PR #{pr_number}: {e}")
                
            except Exception as e:
                print(f"Error analyzing PR #{pr.get('number', 'unknown')}: {e}")
                continue
        
        result = {
            'pr_by_creator': pr_by_creator,
            'pr_by_change_type': pr_by_change_type,
            'change_stats': change_stats,
            'total_files': total_files,
            'total_prs': len(prs)
        }
        
        # Add daily data to result if it was collected
        if daily_data is not None:
            result['daily_data'] = daily_data
        
        return result
    
    def generate_report(self, analysis: Dict, start_time: datetime, end_time: datetime, period: str, 
                        creator_graph_file: str = None, change_graph_file: str = None, 
                        creator_area_graph_file: str = None) -> str:
        """Generate executive summary report with comprehensive analysis table"""
        
        pr_by_creator = analysis['pr_by_creator']
        pr_by_change_type = analysis['pr_by_change_type']
        change_stats = analysis['change_stats']
        total_files = analysis['total_files']
        total_prs = analysis['total_prs']
        
        # Helper function to format PR links with numbering and title
        def format_pr_links(pr_list, max_display=5):
            if not pr_list:
                return "None"
            # Truncate long titles
            pr_links = [f"{i+1}. [#{pr_data['pr']['number']}]({pr_data['pr']['html_url']}): {pr_data['pr']['title'][:60]}{'...' if len(pr_data['pr']['title']) > 60 else ''}" for i, pr_data in enumerate(pr_list)]
            if max_display is None or len(pr_links) <= max_display:
                return "<br>".join(pr_links)
            else:
                displayed = "<br>".join(pr_links[:max_display])
                return f"{displayed}<br>_... (+{len(pr_links) - max_display} more)_"
        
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
            
            # Format each creator type with limited PR display
            def format_creator_info(prs, max_display=5):
                if not prs:
                    return "0 (0.0%)"
                count = len(prs)
                percentage = (count / total * 100) if total > 0 else 0
                
                # For longer periods, limit the number of PRs shown
                if count <= max_display:
                    pr_links = [f"{i+1}. [#{pr_data['pr']['number']}]({pr_data['pr']['html_url']}): {pr_data['pr']['title'][:60]}{'...' if len(pr_data['pr']['title']) > 60 else ''}" for i, pr_data in enumerate(prs)]
                    links_str = "<br>".join(pr_links)
                    return f"{count} ({percentage:.1f}%)<br>{links_str}"
                else:
                    # Show only first few PRs and a count of remaining
                    pr_links = [f"{i+1}. [#{pr_data['pr']['number']}]({pr_data['pr']['html_url']}): {pr_data['pr']['title'][:60]}{'...' if len(pr_data['pr']['title']) > 60 else ''}" for i, pr_data in enumerate(prs[:max_display])]
                    links_str = "<br>".join(pr_links)
                    return f"{count} ({percentage:.1f}%)<br>{links_str}<br>_...and {count - max_display} more_"
            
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
"""
        
        # Add graphs if provided (for periods >= 1 week)
        if creator_graph_file or change_graph_file or creator_area_graph_file:
            report += f"""
---

## Day-wise Analysis Graphs

"""
            if creator_graph_file:
                # Use relative path from the report file location
                report += f"""### Creator Type Distribution (Day-wise)

![Creator Type Distribution]({os.path.basename(creator_graph_file)})

"""
            
            if change_graph_file:
                report += f"""### Change Type Distribution (Day-wise)

![Change Type Distribution]({os.path.basename(change_graph_file)})

"""
            
            if creator_area_graph_file:
                report += f"""### Creator Type by Change Area

![Creator Type by Area]({os.path.basename(creator_area_graph_file)})

"""
        
        report += """---

## Executive Summary - All PRs Analyzed

This table shows how PRs are distributed based on who created them and whether Copilot was involved.
PRs are grouped by creator type with sample listings (max 5 PRs shown per category).

| Creator Type | PR Count | Sample PR Links |
|--------------|----------|-----------------|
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
            creator_display = f"**{creator_label}**"
            pr_count = f"{len(pr_list)} ({(len(pr_list) / total_prs * 100) if total_prs > 0 else 0:.2f}%)"
            
            # Show max 5 PRs
            if pr_list:
                pr_links = format_pr_links(pr_list, max_display=5)
            else:
                pr_links = "No PRs"
            
            report += f"| {creator_display} | {pr_count} | {pr_links} |\n"
        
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

This section shows a sample of recent PRs with detailed breakdown of changes.
For the complete list, download the full report from workflow artifacts.

"""
        
        # Create a comprehensive table with all PR details
        all_prs = pr_by_creator['copilot_agent'] + pr_by_creator['user_created'] + pr_by_creator['copilot_conversed']
        if all_prs:
            # Sort by merge date (latest to oldest)
            sorted_prs = sorted(all_prs, key=lambda x: x['pr'].get('merged_at', ''), reverse=True)
            
            # Limit display to max 20 PRs for summary, show message about full list
            max_display = 20
            display_prs = sorted_prs[:max_display]
            remaining = len(sorted_prs) - max_display
            
            # Add table header with separate columns for each file type and changes
            report += "| # | PR | Title | Author | Creator Type | Merged Date | Test | Source | Docs | YAML | Changes |\n"
            report += "|---|----|----|--------|--------------|-------------|------|--------|------|------|----------|\n"
            
            for idx, pr_data in enumerate(display_prs, 1):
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
            
            # Add note about remaining PRs if applicable
            if remaining > 0:
                report += f"\n**Note:** Showing {max_display} of {len(sorted_prs)} total PRs. Download the full report artifact for complete details.\n"
        else:
            report += "| # | PR | Title | Author | Creator Type | Merged Date | Test | Source | Docs | YAML | Changes |\n"
            report += "|---|----|----|--------|--------------|-------------|------|--------|------|------|----------|\n"
            report += "| | | No PRs found in the specified period | | | | | | | | |\n"
        
        report += """

---

*This executive summary provides a comprehensive analysis of all PRs merged during the specified period, including creator type, purpose, benefits, and resource savings.*
"""
        
        return report
    
    def generate_html_report(self, analysis: Dict, start_time: datetime, end_time: datetime, period: str,
                            combined_summary_graph: str = None, creator_graph_file: str = None, 
                            change_graph_file: str = None) -> str:
        """
        Generate HTML report with comprehensive PR analysis including graphs and detailed PR list.
        
        Args:
            analysis: Analysis results dictionary
            start_time: Analysis start time
            end_time: Analysis end time
            period: Analysis period
            combined_summary_graph: Path to combined summary graph PNG file
            creator_graph_file: Path to creator type graph PNG file
            change_graph_file: Path to change type graph PNG file
        
        Returns:
            HTML content as string
        """
        pr_by_creator = analysis['pr_by_creator']
        change_stats = analysis['change_stats']
        total_files = analysis['total_files']
        total_prs = analysis['total_prs']
        
        # Read and encode images as base64
        combined_graph_b64 = encode_image_to_base64(combined_summary_graph)
        creator_graph_b64 = encode_image_to_base64(creator_graph_file)
        change_graph_b64 = encode_image_to_base64(change_graph_file)
        
        # HTML header with inline CSS
        html = """<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<style>
body { font-family: Arial, sans-serif; line-height: 1.6; color: #333; max-width: 1400px; margin: 0 auto; padding: 20px; background-color: #f6f8fa; }
.container { background-color: white; padding: 30px; border-radius: 8px; box-shadow: 0 2px 4px rgba(0,0,0,0.1); }
h1 { color: #0366d6; border-bottom: 3px solid #0366d6; padding-bottom: 10px; font-size: 28px; }
h2 { color: #0366d6; border-bottom: 2px solid #e1e4e8; padding-bottom: 5px; margin-top: 30px; font-size: 22px; }
h3 { color: #24292e; margin-top: 20px; font-size: 18px; }
.metadata { background-color: #f6f8fa; padding: 20px; margin: 20px 0; border-radius: 5px; border-left: 4px solid #0366d6; }
.metadata p { margin: 8px 0; }
.graph-container { text-align: center; margin: 30px 0; padding: 20px; background-color: #fafbfc; border-radius: 5px; }
.graph-container img { max-width: 100%; height: auto; border: 1px solid #e1e4e8; border-radius: 5px; }
table { border-collapse: collapse; width: 100%; margin: 20px 0; font-size: 13px; }
th { background-color: #0366d6; color: white; padding: 12px 8px; text-align: left; font-weight: bold; position: sticky; top: 0; }
td { border: 1px solid #ddd; padding: 10px 8px; vertical-align: top; }
tr:nth-child(even) { background-color: #f6f8fa; }
tr:hover { background-color: #e1e4e8; }
a { color: #0366d6; text-decoration: none; }
a:hover { text-decoration: underline; }
.pr-number { font-weight: bold; color: #0366d6; }
.creator-type { display: inline-block; padding: 3px 8px; border-radius: 3px; font-size: 11px; font-weight: bold; }
.creator-agent { background-color: #0366d6; color: white; }
.creator-user { background-color: #28a745; color: white; }
.creator-conversed { background-color: #ffc107; color: #333; }
.file-count { text-align: center; font-weight: bold; }
.section-divider { margin: 40px 0; border-top: 2px solid #e1e4e8; }
</style>
</head>
<body>
<div class="container">
"""
        
        # Add header and metadata
        html += f"""
<h1>PR Analysis - Executive Summary</h1>

<div class="metadata">
<p><strong>Analysis Period:</strong> {period}</p>
<p><strong>Start Date:</strong> {start_time.strftime('%Y-%m-%d %H:%M IST')}</p>
<p><strong>End Date:</strong> {end_time.strftime('%Y-%m-%d %H:%M IST')}</p>
<p><strong>Generated:</strong> {datetime.now(pytz.timezone('Asia/Kolkata')).strftime('%Y-%m-%d %H:%M:%S IST')}</p>
<p><strong>Total PRs Analyzed:</strong> {total_prs}</p>
<p><strong>Total Files Changed:</strong> {total_files}</p>
</div>
"""
        
        # Add combined summary graph
        if combined_graph_b64:
            html += """
<h2>Summary Statistics and Changes Summary</h2>
<div class="graph-container">
<img src="data:image/png;base64,""" + combined_graph_b64 + """" alt="PR Analysis Summary" />
<p style="font-size: 12px; color: #666; margin-top: 10px;"><em>Combined visualization showing PR creator distribution and file change breakdown</em></p>
</div>
"""
        
        # Add day-wise graphs if available
        if creator_graph_b64 or change_graph_b64:
            html += """
<div class="section-divider"></div>
<h2>Day-wise Analysis Trends</h2>
"""
            if creator_graph_b64:
                html += """
<h3>Creator Type Distribution (Day-wise)</h3>
<div class="graph-container">
<img src="data:image/png;base64,""" + creator_graph_b64 + """" alt="Creator Type Distribution" />
</div>
"""
            if change_graph_b64:
                html += """
<h3>Change Type Distribution (Day-wise)</h3>
<div class="graph-container">
<img src="data:image/png;base64,""" + change_graph_b64 + """" alt="Change Type Distribution" />
</div>
"""
        
        # Add detailed PR list
        html += """
<div class="section-divider"></div>
<h2>Detailed PR List</h2>
<p>Complete list of all PRs analyzed during this period, with detailed breakdown of changes.</p>

<table>
<thead>
<tr>
<th style="width: 3%;">#</th>
<th style="width: 5%;">PR</th>
<th style="width: 30%;">Title</th>
<th style="width: 10%;">Author</th>
<th style="width: 12%;">Creator Type</th>
<th style="width: 10%;">Merged Date</th>
<th style="width: 5%;">Test</th>
<th style="width: 5%;">Source</th>
<th style="width: 5%;">Docs</th>
<th style="width: 5%;">YAML</th>
<th style="width: 10%;">Total Files</th>
</tr>
</thead>
<tbody>
"""
        
        # Create a comprehensive table with all PR details
        all_prs = pr_by_creator['copilot_agent'] + pr_by_creator['user_created'] + pr_by_creator['copilot_conversed']
        if all_prs:
            # Sort by merge date (latest to oldest)
            sorted_prs = sorted(all_prs, key=lambda x: x['pr'].get('merged_at', ''), reverse=True)
            
            for idx, pr_data in enumerate(sorted_prs, 1):
                pr = pr_data['pr']
                file_cats = pr_data['file_categories']
                creator_type = pr_data['creator_type']
                
                # Format creator type for display
                creator_display_map = {
                    'copilot_agent': '<span class="creator-type creator-agent">Copilot Agent</span>',
                    'copilot_conversed': '<span class="creator-type creator-conversed">Copilot Conv.</span>',
                    'user_created': '<span class="creator-type creator-user">User</span>'
                }
                creator_display = creator_display_map.get(creator_type, creator_type)
                
                # Parse merged date to display format
                merged_date = pr.get('merged_at', 'N/A')
                if merged_date != 'N/A':
                    try:
                        dt = datetime.strptime(merged_date, "%Y-%m-%dT%H:%M:%SZ")
                        merged_date = dt.strftime("%Y-%m-%d")
                    except (ValueError, TypeError):
                        pass
                
                # Escape HTML special characters in title
                title = html_escape(pr['title'])
                
                # Calculate total files
                total_pr_files = file_cats['test'] + file_cats['source'] + file_cats['docs'] + file_cats['yml']
                
                html += f"""
<tr>
<td>{idx}</td>
<td><a href="{pr['html_url']}" class="pr-number">#{pr['number']}</a></td>
<td>{title}</td>
<td>@{pr['user']['login']}</td>
<td>{creator_display}</td>
<td>{merged_date}</td>
<td class="file-count">{file_cats['test']}</td>
<td class="file-count">{file_cats['source']}</td>
<td class="file-count">{file_cats['docs']}</td>
<td class="file-count">{file_cats['yml']}</td>
<td class="file-count"><strong>{total_pr_files}</strong></td>
</tr>
"""
        else:
            html += """
<tr>
<td colspan="11" style="text-align: center; padding: 20px;">No PRs found in the specified period</td>
</tr>
"""
        
        html += """
</tbody>
</table>

<div class="section-divider"></div>
<p style="text-align: center; color: #666; font-size: 12px; margin-top: 30px;">
<em>This executive summary provides a comprehensive analysis of all PRs merged during the specified period.</em>
</p>

</div>
</body>
</html>
"""
        
        return html
    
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
            
            # Analyze PRs (with day-wise data collection if needed)
            collect_daily = period in self.PERIODS_REQUIRING_GRAPHS
            if collect_daily:
                print(f"Analyzing PRs and collecting day-wise data for graph generation...")
                analysis = self.analyze_prs(prs, collect_daily_data=True, 
                                          start_time=start_time, end_time=end_time)
            else:
                analysis = self.analyze_prs(prs)
            
            # Generate graphs if daily data was collected OR always generate combined summary graph
            creator_graph_file = None
            change_graph_file = None
            creator_area_graph_file = None
            combined_summary_graph_file = None
            
            # Create output directory for graphs and reports
            report_dir = ".github/pr_analysis"
            os.makedirs(report_dir, exist_ok=True)
            timestamp = datetime.now(pytz.UTC).strftime("%Y%m%d_%H%M%S")
            
            # Always generate combined summary graph (requirement 1)
            if MATPLOTLIB_AVAILABLE:
                try:
                    print("Generating Combined Summary graph (Summary Statistics + Changes Summary)...")
                    combined_summary_graph_file = f"{report_dir}/combined_summary_graph_{period}_{timestamp}.png"
                    self.generate_combined_summary_graph(
                        analysis, period, save_to_file=combined_summary_graph_file
                    )
                except Exception as e:
                    print(f"Warning: Failed to generate combined summary graph: {e}")
                    traceback.print_exc()
            
            if collect_daily and 'daily_data' in analysis:
                if MATPLOTLIB_AVAILABLE:
                    try:
                        daily_data = analysis['daily_data']
                        
                        # Print debug information for day-wise data
                        self._print_daily_data_debug(daily_data, period)
                        
                        # Export day-wise data as markdown for GitHub summary
                        debug_markdown_file = f"{report_dir}/daywise_details_{period}_{timestamp}.md"
                        self._export_daily_data_markdown(daily_data, period, debug_markdown_file)
                        print(f"  → Saved day-wise details to: {debug_markdown_file}")
                        
                        # Generate Creator Type graph
                        print("Generating Creator Type graph...")
                        creator_graph_file = f"{report_dir}/creator_type_graph_{period}_{timestamp}.png"
                        self.generate_creator_type_graph(
                            daily_data, period, save_to_file=creator_graph_file
                        )
                        
                        # Generate Change Type graph
                        print("Generating Change Type graph...")
                        change_graph_file = f"{report_dir}/change_type_graph_{period}_{timestamp}.png"
                        self.generate_change_type_graph(
                            daily_data, period, save_to_file=change_graph_file
                        )
                        
                        # Generate Creator by Area graph
                        print("Generating Creator by Area graph...")
                        creator_area_graph_file = f"{report_dir}/creator_by_area_graph_{period}_{timestamp}.png"
                        self.generate_creator_by_area_graph(
                            analysis, period, save_to_file=creator_area_graph_file
                        )
                        
                        # Generate Lines by Creator/Area graph
                        print("Generating Lines Changed by Creator/Area graph...")
                        lines_area_graph_file = f"{report_dir}/lines_by_creator_area_graph_{period}_{timestamp}.png"
                        self.generate_lines_by_creator_area_graph(
                            daily_data, period, save_to_file=lines_area_graph_file
                        )
                        
                        print("Graphs generated successfully!")
                    except Exception as e:
                        print(f"Warning: Failed to generate graphs: {e}")
                        traceback.print_exc()
                else:
                    print("Warning: matplotlib not available, skipping graph generation")
            
            # Generate report
            print("\nGenerating report...")
            report = self.generate_report(analysis, start_time, end_time, period, 
                                         creator_graph_file, change_graph_file, creator_area_graph_file)
            
            # Save report
            if not output_file:
                report_dir = ".github/pr_analysis"
                os.makedirs(report_dir, exist_ok=True)
                timestamp = datetime.now(pytz.UTC).strftime("%Y%m%d_%H%M%S")
                output_file = f"{report_dir}/pr_analysis_{period}_{timestamp}_UTC.md"
            
            with open(output_file, "w") as f:
                f.write(report)
            
            print(f"Report saved to: {output_file}")
            
            # Generate HTML report (requirement 2)
            print("\nGenerating HTML report...")
            html_report = self.generate_html_report(
                analysis, start_time, end_time, period,
                combined_summary_graph_file, creator_graph_file, change_graph_file
            )
            
            # Save HTML report
            html_output_file = output_file.replace('.md', '.html')
            with open(html_output_file, "w") as f:
                f.write(html_report)
            
            print(f"HTML report saved to: {html_output_file}")
            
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
            print(f"\nReports generated:")
            print(f"  - Markdown: {output_file}")
            print(f"  - HTML: {html_output_file}")
            if combined_summary_graph_file:
                print(f"  - Combined Summary Graph: {combined_summary_graph_file}")
            print("="*60)
            
        except Exception as e:
            print(f"Fatal error in analysis: {e}")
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
