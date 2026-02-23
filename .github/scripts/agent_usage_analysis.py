#!/usr/bin/env python3
"""
Agent Usage Analysis Script
Analyzes PRs to track agent usage patterns over configurable time periods.
Generates tables and graphs showing:
- Total PRs and agent-assisted PRs
- Agent types used (coding, workflow, doc, review, etc.)
- PR links and metadata
- Visualizations of usage patterns
"""

import os
import sys
import argparse
import requests
from datetime import datetime, timedelta
import pytz
from typing import List, Dict, Tuple
from collections import defaultdict
import json
import re

try:
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    import matplotlib.dates as mdates
    MATPLOTLIB_AVAILABLE = True
except ImportError:
    MATPLOTLIB_AVAILABLE = False
    print("Warning: matplotlib not available, graphs will be skipped")


class AgentUsageAnalyzer:
    """Analyzes agent usage in PRs over specified time periods"""
    
    # Agent types we track
    # Custom agents present in this repo + GitHub Copilot provided agents
    AGENT_TYPES = {
        'coding': ['code-writer-agent', 'code-writer'],
        'workflow': ['workflow-agent', 'workflow agent'],
        'review': ['@copilot'],  # GitHub Copilot for PR reviews
        'analyser': ['code-analyser-agent', 'code-analyser'],  # For defect debug, memory analysis, code flow analysis
        'design': ['code-designer-agent', 'code-designer'],
        'test': ['l1-writer-agent', 'l2-writer-agent', 'l3-writer-agent', 'l1-writer', 'l2-writer', 'l3-writer'],
        'creator': ['agent-creator'],
        'build': ['build-config']
    }
    
    # Mapping of agent types to full agent names
    AGENT_FULL_NAMES = {
        'coding': 'code-writer-agent',
        'workflow': 'workflow-agent',
        'review': '@copilot',
        'analyser': 'code-analyser-agent',
        'design': 'code-designer-agent',
        'test': 'test-writer-agent',
        'creator': 'agent-creator',
        'build': 'build-config'
    }
    
    # LLM models to detect
    LLM_MODELS = [
        'claude sonnet 3.5',
        'claude-3.5-sonnet',
        'claude 3.5',
        'sonnet 3.5',
        'claude sonnet',
        'gpt-4',
        'gpt-3.5'
    ]
    
    def __init__(self, repo_owner: str, repo_name: str, github_token: str):
        self.repo_owner = repo_owner
        self.repo_name = repo_name
        self.github_token = github_token
        self.api_base = "https://api.github.com"
        self.headers = {
            "Authorization": f"token {github_token}",
            "Accept": "application/vnd.github.v3+json"
        }
        self.reports_dir = ".github/agent_usage"
        os.makedirs(self.reports_dir, exist_ok=True)
    
    def parse_time_period(self, period: str) -> timedelta:
        """Convert period string to timedelta"""
        period_map = {
            "1day": timedelta(days=1),
            "1week": timedelta(days=7),
            "1month": timedelta(days=30),
            "3months": timedelta(days=90),
            "6months": timedelta(days=180),
        }
        
        period_key = period.replace(" ", "").lower()
        if period_key not in period_map:
            raise ValueError(f"Invalid period: {period}. Use: 1day, 1week, 1month, 3months, or 6months")
        
        return period_map[period_key]
    
    def get_time_range(self, period: str) -> Tuple[datetime, datetime]:
        """Get time range for analysis"""
        ist = pytz.timezone('Asia/Kolkata')
        now = datetime.now(ist)
        delta = self.parse_time_period(period)
        
        # Align to midnight
        end_time = now.replace(hour=23, minute=59, second=59, microsecond=999999)
        start_time = end_time - delta
        
        return start_time, end_time
    
    def fetch_merged_prs(self, start_time: datetime, end_time: datetime) -> List[Dict]:
        """Fetch all merged PRs in the time range"""
        all_prs = []
        url = f"{self.api_base}/search/issues"
        
        start_str = start_time.strftime("%Y-%m-%d")
        end_str = end_time.strftime("%Y-%m-%d")
        query = (
            f"repo:{self.repo_owner}/{self.repo_name} "
            f"is:pr is:merged "
            f"merged:{start_str}..{end_str}"
        )
        
        params = {
            "q": query,
            "sort": "updated",
            "order": "desc",
            "per_page": 100,
        }
        
        page = 1
        while page <= 10:  # Safety limit
            try:
                params["page"] = page
                response = requests.get(url, headers=self.headers, params=params, timeout=30)
                response.raise_for_status()
                data = response.json()
                items = data.get("items", [])
                
                if not items:
                    break
                
                for item in items:
                    pr_number = item["number"]
                    # Get full PR details
                    pr_url = f"{self.api_base}/repos/{self.repo_owner}/{self.repo_name}/pulls/{pr_number}"
                    try:
                        pr_resp = requests.get(pr_url, headers=self.headers, timeout=30)
                        pr_resp.raise_for_status()
                        pr = pr_resp.json()
                        all_prs.append(pr)
                    except Exception as e:
                        print(f"Error fetching PR #{pr_number}: {e}")
                        # Use search API data as fallback
                        all_prs.append(item)
                
                if len(items) < params["per_page"]:
                    break
                page += 1
                
            except Exception as e:
                print(f"Error fetching PRs (page {page}): {e}")
                break
        
        return all_prs
    
    def get_pr_review_comments(self, pr_number: int) -> List[Dict]:
        """Get all review comments on a PR"""
        url = f"{self.api_base}/repos/{self.repo_owner}/{self.repo_name}/pulls/{pr_number}/comments"
        
        try:
            response = requests.get(url, headers=self.headers, timeout=30)
            response.raise_for_status()
            return response.json()
        except Exception as e:
            print(f"Error fetching review comments for PR #{pr_number}: {e}")
            return []
    
    def extract_conversation_metrics(self, pr: Dict, pr_number: int) -> Dict:
        """
        Extract conversation metrics from a PR including:
        - Conversation count (total comments + review comments)
        - Token count (estimated from comment lengths or extracted from metadata)
        """
        metrics = {
            'conversation_count': 0,
            'tokens_used': 0,
            'comment_count': 0,
            'review_comment_count': 0
        }
        
        # Get issue comments
        comments = self.get_pr_comments(pr_number)
        metrics['comment_count'] = len(comments)
        
        # Get review comments
        review_comments = self.get_pr_review_comments(pr_number)
        metrics['review_comment_count'] = len(review_comments)
        
        # Total conversation count
        metrics['conversation_count'] = metrics['comment_count'] + metrics['review_comment_count']
        
        # Estimate tokens used (rough estimate: ~4 chars per token)
        # This includes PR body, comments, and review comments
        total_text_length = 0
        
        # PR body
        pr_body = pr.get('body', '') or ''
        total_text_length += len(pr_body)
        
        # Comments
        for comment in comments:
            comment_body = comment.get('body', '') or ''
            total_text_length += len(comment_body)
        
        # Review comments
        for review_comment in review_comments:
            comment_body = review_comment.get('body', '') or ''
            total_text_length += len(comment_body)
        
        # Rough token estimation (1 token ≈ 4 characters)
        metrics['tokens_used'] = total_text_length // 4
        
        return metrics
    
    def calculate_days_to_merge(self, created_at: str, merged_at: str) -> float:
        """Calculate days between PR creation and merge"""
        try:
            if not created_at or not merged_at:
                return 0.0
            
            created = datetime.strptime(created_at, "%Y-%m-%dT%H:%M:%SZ")
            merged = datetime.strptime(merged_at, "%Y-%m-%dT%H:%M:%SZ")
            
            delta = merged - created
            return round(delta.total_seconds() / 86400, 2)  # Convert to days
        except Exception as e:
            print(f"Error calculating days to merge: {e}")
            return 0.0
    
    def get_pr_comments(self, pr_number: int) -> List[Dict]:
        """Get all comments on a PR"""
        url = f"{self.api_base}/repos/{self.repo_owner}/{self.repo_name}/issues/{pr_number}/comments"
        
        try:
            response = requests.get(url, headers=self.headers, timeout=30)
            response.raise_for_status()
            return response.json()
        except Exception as e:
            print(f"Error fetching comments for PR #{pr_number}: {e}")
            return []
    
    def get_pr_contributors(self, pr_number: int) -> List[str]:
        """Get all contributors (reviewers + commenters) for a PR"""
        contributors = set()
        
        try:
            # Get reviews
            reviews_url = f"{self.api_base}/repos/{self.repo_owner}/{self.repo_name}/pulls/{pr_number}/reviews"
            response = requests.get(reviews_url, headers=self.headers, timeout=30)
            response.raise_for_status()
            reviews = response.json()
            for review in reviews:
                user = review.get('user', {})
                if user and user.get('login'):
                    contributors.add(user['login'])
            
            # Get comments
            comments = self.get_pr_comments(pr_number)
            for comment in comments:
                user = comment.get('user', {})
                if user and user.get('login'):
                    contributors.add(user['login'])
            
            # Get review comments
            review_comments = self.get_pr_review_comments(pr_number)
            for comment in review_comments:
                user = comment.get('user', {})
                if user and user.get('login'):
                    contributors.add(user['login'])
            
        except Exception as e:
            print(f"Error fetching contributors for PR #{pr_number}: {e}")
        
        return sorted(list(contributors))
    
    def detect_llm_model(self, pr: Dict, pr_number: int) -> str:
        """
        Detect LLM model used in the PR from comments/body
        Returns detected model name or 'N/A'
        """
        search_text = ""
        
        # PR body
        pr_body = (pr.get('body', '') or '').lower()
        search_text += pr_body + " "
        
        # Get comments
        if pr_number:
            comments = self.get_pr_comments(pr_number)
            for comment in comments:
                comment_body = (comment.get('body', '') or '').lower()
                search_text += comment_body + " "
        
        # Check for each LLM model
        for model in self.LLM_MODELS:
            if model.lower() in search_text:
                # Format the model name nicely
                if 'claude' in model.lower() and 'sonnet' in model.lower():
                    if '3.5' in model or '3-5' in model:
                        return 'Claude Sonnet 3.5'
                    return 'Claude Sonnet'
                elif 'gpt-4' in model.lower():
                    return 'GPT-4'
                elif 'gpt-3.5' in model.lower():
                    return 'GPT-3.5'
        
        return 'N/A'
    
    def count_premium_requests(self, pr: Dict, pr_number: int) -> int:
        """
        Count premium requests in a PR
        This is estimated from the number of agent-related comments/interactions
        """
        premium_count = 0
        
        # Get comments
        if pr_number:
            comments = self.get_pr_comments(pr_number)
            for comment in comments:
                comment_body = (comment.get('body', '') or '').lower()
                # Count comments mentioning agent, copilot, or having code blocks
                # as potential premium requests
                if any(keyword in comment_body for keyword in ['@copilot', 'agent', 'github-actions', '```']):
                    premium_count += 1
        
        # Also count PR body if it has agent mentions
        pr_body = (pr.get('body', '') or '').lower()
        if any(keyword in pr_body for keyword in ['@copilot', 'agent', 'github-actions']):
            premium_count += 1
        
        return premium_count
    
    def detect_agent_usage(self, pr: Dict) -> Dict[str, bool]:
        """
        Detect which agents were used in a PR by analyzing:
        - PR title and body
        - PR labels
        - Comments
        - Branch name
        """
        agent_usage = {agent_type: False for agent_type in self.AGENT_TYPES.keys()}
        
        # Collect all text to search
        search_text = ""
        
        # PR title and body
        search_text += (pr.get('title', '') + " " + pr.get('body', '') or '').lower()
        
        # Branch name
        branch = pr.get('head', {}).get('ref', '').lower()
        search_text += " " + branch
        
        # Labels
        labels = [label.get('name', '').lower() for label in pr.get('labels', [])]
        search_text += " " + " ".join(labels)
        
        # Get comments
        pr_number = pr.get('number')
        if pr_number:
            comments = self.get_pr_comments(pr_number)
            for comment in comments:
                search_text += " " + (comment.get('body', '') or '').lower()
        
        # Check for each agent type
        for agent_type, keywords in self.AGENT_TYPES.items():
            for keyword in keywords:
                if keyword.lower() in search_text:
                    agent_usage[agent_type] = True
                    break
        
        return agent_usage
    
    def analyze_prs(self, prs: List[Dict]) -> Dict:
        """Analyze PRs for agent usage"""
        results = {
            'total_prs': len(prs),
            'agent_prs': 0,
            'non_agent_prs': 0,
            'agent_types': defaultdict(int),
            'prs_by_agent_type': defaultdict(list),
            'all_prs': [],
            'agent_assisted_prs': [],
            'non_agent_prs_list': [],
            'total_conversations': 0,
            'total_tokens': 0,
            'avg_days_to_merge': 0.0
        }
        
        total_days_to_merge = 0.0
        
        for pr in prs:
            pr_number = pr.get('number')
            pr_title = pr.get('title', '')
            pr_url = pr.get('html_url', '')
            pr_user = pr.get('user', {}).get('login', 'unknown')
            merged_at = pr.get('merged_at', pr.get('closed_at', ''))
            created_at = pr.get('created_at', '')
            
            # Extract all assignees (include PR creator if no assignees)
            assignees = pr.get('assignees', [])
            if assignees and len(assignees) > 0:
                # Get all assignee logins
                pr_assignees = [assignee.get('login', '') for assignee in assignees if assignee.get('login')]
            else:
                # If no assignees, use PR creator
                pr_assignees = [pr_user]
            
            # Calculate days to merge
            days_to_merge = self.calculate_days_to_merge(created_at, merged_at)
            total_days_to_merge += days_to_merge
            
            # Get conversation metrics
            conversation_metrics = self.extract_conversation_metrics(pr, pr_number)
            results['total_conversations'] += conversation_metrics['conversation_count']
            results['total_tokens'] += conversation_metrics['tokens_used']
            
            # Detect agent usage first
            agent_usage = self.detect_agent_usage(pr)
            has_agent = any(agent_usage.values())
            
            # For agent-assisted PRs, detect LLM model and premium requests
            llm_used = 'N/A'
            premium_requests = 0
            contributors = []
            if has_agent:
                llm_used = self.detect_llm_model(pr, pr_number)
                premium_requests = self.count_premium_requests(pr, pr_number)
                # Get contributors for agent-assisted PRs
                contributors = self.get_pr_contributors(pr_number)
            
            pr_info = {
                'number': pr_number,
                'title': pr_title,
                'url': pr_url,
                'user': pr_user,
                'assignees': pr_assignees,
                'contributors': contributors,
                'created_at': created_at,
                'merged_at': merged_at,
                'days_to_merge': days_to_merge,
                'conversation_count': conversation_metrics['conversation_count'],
                'tokens_used': conversation_metrics['tokens_used'],
                'agents_used': [],
                'llm_used': llm_used,
                'premium_requests': premium_requests
            }
            
            if has_agent:
                results['agent_prs'] += 1
                for agent_type, used in agent_usage.items():
                    if used:
                        results['agent_types'][agent_type] += 1
                        results['prs_by_agent_type'][agent_type].append(pr_info)
                        pr_info['agents_used'].append(agent_type)
                results['agent_assisted_prs'].append(pr_info)
            else:
                results['non_agent_prs'] += 1
                results['non_agent_prs_list'].append(pr_info)
            
            results['all_prs'].append(pr_info)
        
        # Calculate average days to merge
        if results['total_prs'] > 0:
            results['avg_days_to_merge'] = round(total_days_to_merge / results['total_prs'], 2)
        
        return results
    
    def generate_markdown_report(self, results: Dict, period: str, start_time: datetime, end_time: datetime) -> str:
        """Generate markdown report"""
        report = []
        
        report.append(f"# Agent Usage Analysis Report")
        report.append(f"\n**Period:** {period}")
        report.append(f"**Time Range:** {start_time.strftime('%Y-%m-%d %H:%M')} to {end_time.strftime('%Y-%m-%d %H:%M')} IST")
        report.append(f"**Generated:** {datetime.now(pytz.timezone('Asia/Kolkata')).strftime('%Y-%m-%d %H:%M:%S IST')}\n")
        
        # Summary Statistics
        report.append("## Summary Statistics\n")
        total = results['total_prs']
        agent_prs = results['agent_prs']
        non_agent = results['non_agent_prs']
        
        agent_pct = (agent_prs / total * 100) if total > 0 else 0
        non_agent_pct = (non_agent / total * 100) if total > 0 else 0
        
        report.append(f"| Metric | Count | Percentage |")
        report.append(f"|--------|-------|------------|")
        report.append(f"| **Total PRs** | {total} | 100.0% |")
        report.append(f"| **Agent-Assisted PRs** | {agent_prs} | {agent_pct:.1f}% |")
        report.append(f"| **Non-Agent PRs** | {non_agent} | {non_agent_pct:.1f}% |")
        
        # New Conversation and Token Metrics
        report.append("\n## Conversation & Token Metrics\n")
        report.append(f"| Metric | Value |")
        report.append(f"|--------|-------|")
        report.append(f"| **Total Conversations** | {results['total_conversations']} |")
        report.append(f"| **Total Tokens Used (Est.)** | {results['total_tokens']:,} |")
        report.append(f"| **Avg Conversations per PR** | {results['total_conversations'] / total if total > 0 else 0:.1f} |")
        report.append(f"| **Avg Tokens per PR (Est.)** | {results['total_tokens'] / total if total > 0 else 0:,.0f} |")
        report.append(f"| **Avg Days to Merge** | {results['avg_days_to_merge']:.2f} days |")
        
        # Agent Type Distribution
        report.append("\n## Agent Type Distribution\n")
        report.append("| Agent Type | Count | Percentage of Total PRs | Percentage of Agent PRs |")
        report.append("|------------|-------|-------------------------|-------------------------|")
        
        for agent_type in ['coding', 'workflow', 'review', 'analyser', 'design', 'test', 'creator', 'build']:
            count = results['agent_types'].get(agent_type, 0)
            pct_total = (count / total * 100) if total > 0 else 0
            pct_agent = (count / agent_prs * 100) if agent_prs > 0 else 0
            report.append(f"| {agent_type.title()} | {count} | {pct_total:.1f}% | {pct_agent:.1f}% |")
        
        # User Metrics
        report.append("\n## User Metrics\n")
        
        # Calculate user metrics from all PRs, grouped by PR Assign (assignees)
        user_metrics = defaultdict(lambda: {
            'total_prs': 0,
            'agent_assisted': 0,
            'self_merged': 0,
            'agents_used': set(),
            'premium_requests': 0,
            'tokens_used': 0
        })
        
        # Process all PRs to collect user metrics
        for pr in results['all_prs']:
            # Group by assignees (PR Assign) instead of user (PR creator)
            assignees = pr.get('assignees', [])
            if not assignees:
                assignees = [pr['user']]  # Fallback to PR creator if no assignees
            
            # Count metrics for each assignee
            for assignee in assignees:
                user_metrics[assignee]['total_prs'] += 1
                user_metrics[assignee]['premium_requests'] += pr.get('premium_requests', 0)
                user_metrics[assignee]['tokens_used'] += pr.get('tokens_used', 0)
                
                # Check if PR is agent-assisted
                if pr['agents_used']:
                    user_metrics[assignee]['agent_assisted'] += 1
                    # Add agents used
                    for agent in pr['agents_used']:
                        user_metrics[assignee]['agents_used'].add(agent)
                else:
                    user_metrics[assignee]['self_merged'] += 1
        
        # Sort users by premium tokens used (descending)
        sorted_users = sorted(
            user_metrics.items(),
            key=lambda x: (x[1]['tokens_used'], x[1]['premium_requests']),
            reverse=True
        )
        
        # Create User Metrics table
        report.append("| PR Assign | Total PRs Merged | Agent-Assisted PRs | Self-Merged PRs | Agents Used | Premium Requests | Tokens Used |")
        report.append("|-----------|------------------|--------------------|--------------------|-------------|------------------|-------------|")
        
        for user, metrics in sorted_users:
            agents_list = ', '.join(sorted(metrics['agents_used'])) if metrics['agents_used'] else 'None'
            report.append(
                f"| @{user} | {metrics['total_prs']} | {metrics['agent_assisted']} | "
                f"{metrics['self_merged']} | {agents_list} | {metrics['premium_requests']} | {metrics['tokens_used']:,} |"
            )
        
        report.append(f"\n*Note: Sorted by highest tokens used. Metrics grouped by PR Assign (assignees). Total assignees: {len(user_metrics)}*\n")
        
        # All Agent-Assisted PRs with Extended Metrics
        report.append("\n## All Agent-Assisted PRs (with Extended Metrics)\n")
        
        # Group PRs by agent combination (sorted tuple of agents)
        prs_by_combination = defaultdict(list)
        for pr in results['agent_assisted_prs']:
            # Create a sorted tuple of agent types to group by combinations
            agent_combo = tuple(sorted(pr['agents_used']))
            prs_by_combination[agent_combo].append(pr)
        
        # Sort combinations by PR count (descending)
        sorted_combinations = sorted(
            prs_by_combination.keys(),
            key=lambda combo: len(prs_by_combination[combo]),
            reverse=True
        )
        
        # Create a single table with all PRs grouped by agent combination
        report.append("| Agent Combination | PR # | Title | LLM Used | PR Dates | Days | Conv | Premium Requests | Tokens | PR Assign |")
        report.append("|-------------------|------|-------|----------|----------|------|------|------------------|--------|-----------|")
        
        total_displayed = 0
        max_display = 100
        
        for combo in sorted_combinations:
            if total_displayed >= max_display:
                break
            
            combo_prs = prs_by_combination[combo]
            # Create agent combination display name using full names
            combo_display = ', '.join([self.AGENT_FULL_NAMES.get(a, a) for a in combo])
            
            # Sort PRs within this combination by premium_requests (descending), then by tokens_used (descending)
            sorted_prs = sorted(
                combo_prs,
                key=lambda x: (x.get('premium_requests', 0), x.get('tokens_used', 0)),
                reverse=True
            )
            
            for idx, pr in enumerate(sorted_prs):
                if total_displayed >= max_display:
                    break
                
                title = pr['title'][:40] + "..." if len(pr['title']) > 40 else pr['title']
                title = title.replace('|', '\\|')
                
                # Show combo display name only on first row of each group
                combo_cell = f"{combo_display} ({len(combo_prs)})" if idx == 0 else ""
                
                llm_used = pr.get('llm_used', 'N/A')
                created_date = pr['created_at'][:10] if pr.get('created_at') else 'N/A'
                merged_date = pr['merged_at'][:10] if pr.get('merged_at') else 'N/A'
                # Combine created and merged dates
                pr_dates = f"{created_date} → {merged_date}"
                days = f"{pr.get('days_to_merge', 0):.1f}"
                conv = pr.get('conversation_count', 0)
                premium_reqs = pr.get('premium_requests', 0)
                tokens = pr.get('tokens_used', 0)
                
                # Format PR Assign (assignees) with @ prefix
                assignees = pr.get('assignees', [])
                assignees_str = ', '.join([f"@{assignee}" for assignee in assignees]) if assignees else 'N/A'
                
                # Make PR # a link
                pr_link = f"[#{pr['number']}]({pr['url']})"
                
                report.append(f"| {combo_cell} | {pr_link} | {title} | {llm_used} | {pr_dates} | {days} | {conv} | {premium_reqs} | {tokens:,} | {assignees_str} |")
                
                total_displayed += 1

        
        # Note: Show total unique PRs
        if len(results['agent_assisted_prs']) > max_display:
            report.append(f"\n*Note: Showing up to {max_display} PR entries grouped by agent combination. Total unique PRs: {len(results['agent_assisted_prs'])}*\n")
        else:
            report.append(f"\n*Total unique PRs: {len(results['agent_assisted_prs'])}*\n")
        
        return "\n".join(report)
    
    def generate_graphs(self, results: Dict, period: str, timestamp: str):
        """Generate visualization graphs"""
        if not MATPLOTLIB_AVAILABLE:
            print("Matplotlib not available, skipping graph generation")
            return []
        
        generated_graphs = []
        
        # 1. Agent vs Non-Agent PRs Pie Chart
        try:
            fig, ax = plt.subplots(figsize=(10, 6))
            
            labels = ['Agent-Assisted PRs', 'Non-Agent PRs']
            sizes = [results['agent_prs'], results['non_agent_prs']]
            colors = ['#2ecc71', '#95a5a6']
            explode = (0.1, 0)
            
            ax.pie(sizes, explode=explode, labels=labels, colors=colors, autopct='%1.1f%%',
                   shadow=True, startangle=90)
            ax.axis('equal')
            
            plt.title(f'Agent Usage in PRs - {period}', fontsize=14, fontweight='bold', pad=20)
            
            filename = f"{self.reports_dir}/agent_usage_pie_{period}_{timestamp}.png"
            plt.savefig(filename, dpi=150, bbox_inches='tight')
            plt.close()
            generated_graphs.append(filename)
            print(f"Generated: {filename}")
            
        except Exception as e:
            print(f"Error generating pie chart: {e}")
        
        # 2. Agent Type Distribution Bar Chart
        try:
            fig, ax = plt.subplots(figsize=(12, 7))
            
            agent_types = []
            counts = []
            for agent_type in ['coding', 'workflow', 'review', 'analyser', 'design', 'test', 'creator', 'build']:
                count = results['agent_types'].get(agent_type, 0)
                if count > 0:
                    agent_types.append(agent_type.title())
                    counts.append(count)
            
            if agent_types:
                colors = ['#3498db', '#9b59b6', '#f39c12', '#e74c3c', '#1abc9c', '#95a5a6', '#34495e', '#16a085']
                bars = ax.bar(agent_types, counts, color=colors[:len(agent_types)])
                
                # Add value labels on bars
                for bar in bars:
                    height = bar.get_height()
                    ax.text(bar.get_x() + bar.get_width()/2., height,
                           f'{int(height)}',
                           ha='center', va='bottom', fontweight='bold')
                
                ax.set_xlabel('Agent Type', fontsize=12, fontweight='bold')
                ax.set_ylabel('Number of PRs', fontsize=12, fontweight='bold')
                ax.set_title(f'Agent Type Distribution - {period}', fontsize=14, fontweight='bold', pad=20)
                ax.grid(axis='y', alpha=0.3)
                
                filename = f"{self.reports_dir}/agent_type_distribution_{period}_{timestamp}.png"
                plt.savefig(filename, dpi=150, bbox_inches='tight')
                plt.close()
                generated_graphs.append(filename)
                print(f"Generated: {filename}")
            
        except Exception as e:
            print(f"Error generating bar chart: {e}")
        
        return generated_graphs
    
    def generate_html_report(self, markdown_report: str, graphs: List[str], period: str, timestamp: str) -> str:
        """Generate HTML report with embedded graphs"""
        import base64
        
        html = []
        html.append("<!DOCTYPE html>")
        html.append("<html><head>")
        html.append("<meta charset='UTF-8'>")
        html.append("<title>Agent Usage Analysis Report</title>")
        html.append("<style>")
        html.append("body { font-family: Arial, sans-serif; margin: 40px; background-color: #f5f5f5; }")
        html.append("h1 { color: #2c3e50; border-bottom: 3px solid #3498db; padding-bottom: 10px; }")
        html.append("h2 { color: #34495e; margin-top: 30px; border-bottom: 2px solid #95a5a6; padding-bottom: 5px; }")
        html.append("h3 { color: #7f8c8d; }")
        html.append("table { border-collapse: collapse; width: 100%; margin: 20px 0; background-color: white; box-shadow: 0 2px 4px rgba(0,0,0,0.1); }")
        html.append("th { background-color: #3498db; color: white; padding: 12px; text-align: left; }")
        html.append("td { padding: 10px; border-bottom: 1px solid #ecf0f1; }")
        html.append("tr:hover { background-color: #f8f9fa; }")
        html.append("img { max-width: 100%; margin: 20px 0; box-shadow: 0 2px 8px rgba(0,0,0,0.1); }")
        html.append(".summary { background-color: #ecf0f1; padding: 20px; border-radius: 8px; margin: 20px 0; }")
        html.append("a { color: #3498db; text-decoration: none; }")
        html.append("a:hover { text-decoration: underline; }")
        html.append("</style>")
        html.append("</head><body>")
        
        # Convert markdown to HTML (simple conversion)
        lines = markdown_report.split('\n')
        in_table = False
        
        for line in lines:
            if line.startswith('# '):
                html.append(f"<h1>{line[2:]}</h1>")
            elif line.startswith('## '):
                html.append(f"<h2>{line[3:]}</h2>")
            elif line.startswith('### '):
                html.append(f"<h3>{line[4:]}</h3>")
            elif line.startswith('| '):
                if not in_table:
                    html.append("<table>")
                    in_table = True
                
                if '|---' in line:
                    continue
                
                cells = [c.strip() for c in line.split('|')[1:-1]]
                
                if line.startswith('| **') or line.startswith('| PR #') or line.startswith('| Metric') or line.startswith('| Agent Type') or line.startswith('| PR Assign') or line.startswith('| Agent Combination'):
                    html.append("<tr>" + "".join([f"<th>{c}</th>" for c in cells]) + "</tr>")
                else:
                    html.append("<tr>" + "".join([f"<td>{c}</td>" for c in cells]) + "</tr>")
            else:
                if in_table:
                    html.append("</table>")
                    in_table = False
                
                if line.strip().startswith('**'):
                    html.append(f"<p><strong>{line.strip()}</strong></p>")
                elif line.strip():
                    html.append(f"<p>{line}</p>")
        
        if in_table:
            html.append("</table>")
        
        # Embed graphs
        if graphs:
            html.append("<h2>Visualizations</h2>")
            for graph_path in graphs:
                if os.path.exists(graph_path):
                    try:
                        with open(graph_path, 'rb') as f:
                            img_data = base64.b64encode(f.read()).decode('utf-8')
                            html.append(f"<img src='data:image/png;base64,{img_data}' alt='Graph' />")
                    except Exception as e:
                        print(f"Error embedding graph {graph_path}: {e}")
        
        html.append("</body></html>")
        
        html_content = "\n".join(html)
        html_file = f"{self.reports_dir}/agent_usage_report_{period}_{timestamp}.html"
        
        with open(html_file, 'w') as f:
            f.write(html_content)
        
        return html_file
    
    def run_analysis(self, period: str):
        """Run complete analysis for a time period"""
        print(f"\n{'='*60}")
        print(f"Agent Usage Analysis - {period}")
        print(f"{'='*60}\n")
        
        # Get time range
        start_time, end_time = self.get_time_range(period)
        print(f"Time Range: {start_time.strftime('%Y-%m-%d %H:%M')} to {end_time.strftime('%Y-%m-%d %H:%M')} IST")
        
        # Fetch PRs
        print(f"Fetching merged PRs...")
        prs = self.fetch_merged_prs(start_time, end_time)
        print(f"Found {len(prs)} merged PRs")
        
        # Analyze PRs
        print(f"Analyzing PRs for agent usage and metrics...")
        results = self.analyze_prs(prs)
        
        # Generate timestamp
        timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
        
        # Generate reports
        print(f"\nGenerating reports...")
        
        # Markdown report
        markdown_report = self.generate_markdown_report(results, period, start_time, end_time)
        md_file = f"{self.reports_dir}/agent_usage_report_{period}_{timestamp}.md"
        with open(md_file, 'w') as f:
            f.write(markdown_report)
        print(f"Generated markdown report: {md_file}")
        
        # Graphs
        graphs = self.generate_graphs(results, period, timestamp)
        
        # HTML report
        html_file = self.generate_html_report(markdown_report, graphs, period, timestamp)
        print(f"Generated HTML report: {html_file}")
        
        # Summary with new metrics
        print(f"\n{'='*60}")
        print(f"Analysis Complete - {period}")
        print(f"{'='*60}")
        print(f"Total PRs: {results['total_prs']}")
        print(f"Agent-Assisted: {results['agent_prs']} ({results['agent_prs']/results['total_prs']*100:.1f}%)")
        print(f"Non-Agent: {results['non_agent_prs']} ({results['non_agent_prs']/results['total_prs']*100:.1f}%)")
        print(f"\nConversation Metrics:")
        print(f"  Total Conversations: {results['total_conversations']}")
        print(f"  Total Tokens (Est.): {results['total_tokens']:,}")
        print(f"  Avg Conversations/PR: {results['total_conversations']/results['total_prs'] if results['total_prs'] > 0 else 0:.1f}")
        print(f"  Avg Tokens/PR (Est.): {results['total_tokens']/results['total_prs'] if results['total_prs'] > 0 else 0:,.0f}")
        print(f"\nMerge Time:")
        print(f"  Avg Days to Merge: {results['avg_days_to_merge']:.2f} days")
        print(f"\nReports saved to: {self.reports_dir}/")
        print(f"{'='*60}\n")
        
        return results


def main():
    parser = argparse.ArgumentParser(description="Analyze agent usage in PRs")
    parser.add_argument("--period", required=True, 
                       choices=["1day", "1week", "1month", "3months", "6months"],
                       help="Time period to analyze")
    
    args = parser.parse_args()
    
    # Get environment variables
    github_token = os.environ.get("GITHUB_TOKEN")
    if not github_token:
        print("Error: GITHUB_TOKEN environment variable not set")
        sys.exit(1)
    
    repo = os.environ.get("GITHUB_REPOSITORY", "synamedia-evo-sw/evo_middleware")
    repo_parts = repo.split("/")
    if len(repo_parts) != 2:
        print(f"Error: Invalid repository format: {repo}")
        sys.exit(1)
    
    repo_owner, repo_name = repo_parts
    
    # Run analysis
    analyzer = AgentUsageAnalyzer(repo_owner, repo_name, github_token)
    analyzer.run_analysis(args.period)


if __name__ == "__main__":
    main()
