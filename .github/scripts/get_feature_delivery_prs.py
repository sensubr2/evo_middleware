#!/usr/bin/env python3
"""
Feature Delivery PR Analyzer
Retrieves and displays merged PRs specifically for feature delivery
(PRs with 'feat:' or 'story:' prefixes or linked to specific tickets)
"""

import os
import sys
import argparse
import requests
import re
from datetime import datetime, timedelta
import pytz
from typing import List, Dict, Optional, Set
from collections import defaultdict
import json


class FeatureDeliveryAnalyzer:
    """Analyzes and retrieves feature delivery PRs"""
    
    def __init__(self, repo_owner: str, repo_name: str, github_token: str):
        self.repo_owner = repo_owner
        self.repo_name = repo_name
        self.github_token = github_token
        self.api_base = "https://api.github.com"
        self.headers = {
            "Authorization": f"token {github_token}",
            "Accept": "application/vnd.github.v3+json"
        }
        
    def get_time_range(self, period: str = '1month') -> tuple:
        """Get time range based on period"""
        ist = pytz.timezone('Asia/Kolkata')
        now_ist = datetime.now(ist)
        end_time = now_ist
        
        period_map = {
            "1week": timedelta(days=7),
            "1month": timedelta(days=30),
            "3months": timedelta(days=90),
            "6months": timedelta(days=180),
            "1year": timedelta(days=365),
            "all": None,
        }
        
        period_key = period.replace(" ", "").lower()
        if period_key not in period_map:
            print(f"Warning: Invalid period '{period}', defaulting to 1month")
            period_key = "1month"
        
        delta = period_map[period_key]
        if delta:
            start_time = end_time - delta
        else:
            start_time = None
        
        return start_time, end_time
    
    def extract_ticket_from_title(self, title: str) -> Optional[str]:
        """Extract ticket number from PR title (CR-XXX, IPDTH-XXX, STBSW-XXX, etc.)"""
        match = re.search(r'\[(STBSW|CR|IPDTH|EVOFOUTATASKY)-(\d+)\]', title)
        if match:
            return f"{match.group(1)}-{match.group(2)}"
        return None
    
    def get_pr_details(self, pr_number: int) -> Dict:
        """Get detailed PR information including body"""
        url = f"{self.api_base}/repos/{self.repo_owner}/{self.repo_name}/pulls/{pr_number}"
        try:
            response = requests.get(url, headers=self.headers, timeout=30)
            response.raise_for_status()
            return response.json()
        except requests.exceptions.RequestException as e:
            print(f"Error fetching PR #{pr_number} details: {e}")
            return {}
    
    def is_feature_delivery_pr(self, pr_title: str) -> bool:
        """Check if PR is a feature delivery PR"""
        pr_title_lower = pr_title.lower()
        return (pr_title_lower.startswith('feat:') or 
                pr_title_lower.startswith('story:'))
    
    def fetch_prs_by_tickets(self, ticket_numbers: List[str]) -> List[Dict]:
        """Fetch PRs that are associated with specific ticket numbers"""
        url = f"{self.api_base}/repos/{self.repo_owner}/{self.repo_name}/pulls"
        params = {
            "state": "closed",
            "sort": "updated",
            "direction": "desc",
            "per_page": 100
        }
        
        ticket_set = set(ticket_numbers)
        matched_prs = []
        page = 1
        max_pages = 100  # Increased to search more PRs
        
        print(f"Searching for PRs with tickets: {', '.join(ticket_numbers)}...")
        
        while page <= max_pages:
            try:
                params["page"] = page
                response = requests.get(url, headers=self.headers, 
                                        params=params, timeout=30)
                response.raise_for_status()
                
                prs = response.json()
                if not prs:
                    break
                
                for pr in prs:
                    if not pr.get("merged_at"):
                        continue
                    
                    title = pr.get('title', '')
                    ticket = self.extract_ticket_from_title(title)
                    
                    if ticket and ticket in ticket_set:
                        matched_prs.append(pr)
                
                page += 1
                
            except requests.exceptions.RequestException as e:
                print(f"Error fetching PRs (page {page}): {e}")
                break
        
        print(f"Found {len(matched_prs)} PRs matching the specified tickets")
        return matched_prs
    
    def fetch_merged_prs(self, start_time: datetime = None, 
                         end_time: datetime = None) -> List[Dict]:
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
        max_pages = 50
        
        print(f"Fetching merged PRs from {self.repo_owner}/{self.repo_name}...")
        
        while page <= max_pages:
            try:
                params["page"] = page
                response = requests.get(url, headers=self.headers, 
                                        params=params, timeout=30)
                response.raise_for_status()
                
                prs = response.json()
                if not prs:
                    break
                
                for pr in prs:
                    if not pr.get("merged_at"):
                        continue
                    
                    merged_at = datetime.strptime(pr["merged_at"], 
                                                  "%Y-%m-%dT%H:%M:%SZ")
                    merged_at = merged_at.replace(tzinfo=pytz.UTC).astimezone(
                        pytz.timezone('Asia/Kolkata'))
                    
                    if start_time and merged_at < start_time:
                        return merged_prs
                    
                    if not end_time or merged_at <= end_time:
                        merged_prs.append(pr)
                
                page += 1
                
            except requests.exceptions.RequestException as e:
                print(f"Error fetching PRs (page {page}): {e}")
                break
        
        return merged_prs
    
    def analyze_prs_by_tickets(self, ticket_numbers: List[str]) -> Dict:
        """Analyze PRs grouped by ticket numbers"""
        prs = self.fetch_prs_by_tickets(ticket_numbers)
        
        # Group PRs by ticket
        grouped_prs = defaultdict(list)
        
        for pr in prs:
            title = pr.get('title', '')
            ticket = self.extract_ticket_from_title(title)
            
            if ticket:
                # Get detailed PR info
                pr_details = self.get_pr_details(pr['number'])
                
                pr_info = {
                    'number': pr['number'],
                    'title': title,
                    'body': pr_details.get('body', '') or '',
                    'created_at': pr.get('created_at', ''),
                    'merged_at': pr.get('merged_at', ''),
                    'author': pr['user']['login'],
                    'url': pr['html_url'],
                    'ticket': ticket
                }
                grouped_prs[ticket].append(pr_info)
        
        # Sort PRs within each ticket by creation date
        for ticket in grouped_prs:
            grouped_prs[ticket].sort(key=lambda x: x['created_at'])
        
        return {
            'ticket_numbers': ticket_numbers,
            'grouped_prs': dict(grouped_prs),
            'total_prs': len(prs)
        }
    
    def analyze_feature_prs(self, period: str = '1month') -> Dict:
        """Analyze feature delivery PRs for the given period"""
        start_time, end_time = self.get_time_range(period)
        all_prs = self.fetch_merged_prs(start_time, end_time)
        
        feature_prs = []
        feat_prs = []
        story_prs = []
        
        for pr in all_prs:
            title = pr.get('title', '')
            if self.is_feature_delivery_pr(title):
                pr_info = {
                    'number': pr['number'],
                    'title': title,
                    'merged_at': pr['merged_at'],
                    'author': pr['user']['login'],
                    'url': pr['html_url'],
                    'type': 'feat' if title.lower().startswith('feat:') else 'story'
                }
                feature_prs.append(pr_info)
                
                if pr_info['type'] == 'feat':
                    feat_prs.append(pr_info)
                else:
                    story_prs.append(pr_info)
        
        return {
            'period': period,
            'start_time': start_time.isoformat() if start_time else 'All time',
            'end_time': end_time.isoformat(),
            'total_merged_prs': len(all_prs),
            'total_feature_prs': len(feature_prs),
            'feat_prs': feat_prs,
            'story_prs': story_prs,
            'feature_prs': feature_prs
        }
    
    def generate_ticket_report(self, analysis: Dict, output_format: str = 'markdown') -> str:
        """Generate a report for ticket-based analysis"""
        if output_format == 'json':
            return json.dumps(analysis, indent=2)
        
        report = []
        report.append("# Feature Delivery PRs Report by Ticket")
        report.append("")
        report.append(f"**Generated:** {datetime.now(pytz.timezone('Asia/Kolkata')).strftime('%Y-%m-%d %H:%M:%S IST')}")
        report.append("")
        report.append(f"**Requested Tickets:** {', '.join(analysis['ticket_numbers'])}")
        report.append("")
        report.append("---")
        report.append("")
        
        grouped_prs = analysis['grouped_prs']
        
        if not grouped_prs:
            report.append("## No PRs Found")
            report.append("")
            report.append(f"No merged PRs found for the specified tickets: {', '.join(analysis['ticket_numbers'])}")
            report.append("")
            return "\n".join(report)
        
        report.append("## Summary")
        report.append("")
        report.append(f"- **Total Tickets Analyzed:** {len(analysis['ticket_numbers'])}")
        report.append(f"- **Tickets with PRs:** {len(grouped_prs)}")
        report.append(f"- **Total PRs Found:** {analysis['total_prs']}")
        report.append("")
        report.append("---")
        report.append("")
        
        # Generate table for each ticket
        for ticket in sorted(grouped_prs.keys()):
            prs = grouped_prs[ticket]
            
            report.append(f"## Story Ticket: {ticket}")
            report.append("")
            report.append("| PR# | PR Title | PR Description | Author | Start Date | Merge Date | Link |")
            report.append("|-----|----------|----------------|--------|------------|------------|------|")
            
            for pr in prs:
                # Format dates
                created_date = datetime.strptime(pr['created_at'], "%Y-%m-%dT%H:%M:%SZ")
                created_ist = created_date.replace(tzinfo=pytz.UTC).astimezone(pytz.timezone('Asia/Kolkata'))
                created_str = created_ist.strftime('%Y-%m-%d')
                
                merged_date = datetime.strptime(pr['merged_at'], "%Y-%m-%dT%H:%M:%SZ")
                merged_ist = merged_date.replace(tzinfo=pytz.UTC).astimezone(pytz.timezone('Asia/Kolkata'))
                merged_str = merged_ist.strftime('%Y-%m-%d')
                
                # Extract first line of PR body as description
                pr_description = pr['body'].split('\n')[0] if pr['body'] else 'N/A'
                # Truncate long descriptions
                if len(pr_description) > 100:
                    pr_description = pr_description[:97] + "..."
                # Clean up markdown and special characters
                pr_description = pr_description.replace('|', '\\|').replace('\n', ' ').strip()
                
                # Clean up title
                pr_title = pr['title'].replace('|', '\\|')
                
                report.append(f"| #{pr['number']} | {pr_title} | {pr_description} | "
                              f"{pr['author']} | {created_str} | {merged_str} | "
                              f"[View]({pr['url']}) |")
            
            report.append("")
            report.append(f"**Total PRs for {ticket}:** {len(prs)}")
            report.append("")
            report.append("---")
            report.append("")
        
        return "\n".join(report)
    
    def generate_report(self, analysis: Dict, output_format: str = 'markdown') -> str:
        """Generate a report from the analysis"""
        if output_format == 'json':
            return json.dumps(analysis, indent=2)
        
        report = []
        report.append("# Feature Delivery PRs Report")
        report.append("")
        report.append(f"**Generated:** {datetime.now(pytz.timezone('Asia/Kolkata')).strftime('%Y-%m-%d %H:%M:%S IST')}")
        report.append("")
        report.append("---")
        report.append("")
        
        report.append("## Summary")
        report.append("")
        report.append(f"- **Analysis Period:** {analysis['period']}")
        report.append(f"- **Start Date:** {analysis['start_time']}")
        report.append(f"- **End Date:** {analysis['end_time']}")
        report.append(f"- **Total Merged PRs:** {analysis['total_merged_prs']}")
        report.append(f"- **Feature Delivery PRs:** {analysis['total_feature_prs']}")
        report.append(f"  - feat: PRs: {len(analysis['feat_prs'])}")
        report.append(f"  - story: PRs: {len(analysis['story_prs'])}")
        report.append("")
        
        if analysis['total_feature_prs'] > 0:
            percentage = (analysis['total_feature_prs'] / 
                         analysis['total_merged_prs'] * 100)
            report.append(f"**Feature Delivery Percentage:** {percentage:.1f}%")
            report.append("")
        
        report.append("---")
        report.append("")
        
        if analysis['feat_prs']:
            report.append("## Feature PRs (feat:)")
            report.append("")
            report.append("| PR# | Title | Author | Merged At | Link |")
            report.append("|-----|-------|--------|-----------|------|")
            
            for pr in analysis['feat_prs']:
                merged_date = datetime.strptime(pr['merged_at'], 
                                                "%Y-%m-%dT%H:%M:%SZ")
                merged_ist = merged_date.replace(tzinfo=pytz.UTC).astimezone(
                    pytz.timezone('Asia/Kolkata'))
                merged_str = merged_ist.strftime('%Y-%m-%d %H:%M IST')
                
                report.append(f"| #{pr['number']} | {pr['title']} | "
                              f"{pr['author']} | {merged_str} | "
                              f"[View]({pr['url']}) |")
            
            report.append("")
            report.append("---")
            report.append("")
        
        if analysis['story_prs']:
            report.append("## Story PRs (story:)")
            report.append("")
            report.append("| PR# | Title | Author | Merged At | Link |")
            report.append("|-----|-------|--------|-----------|------|")
            
            for pr in analysis['story_prs']:
                merged_date = datetime.strptime(pr['merged_at'], 
                                                "%Y-%m-%dT%H:%M:%SZ")
                merged_ist = merged_date.replace(tzinfo=pytz.UTC).astimezone(
                    pytz.timezone('Asia/Kolkata'))
                merged_str = merged_ist.strftime('%Y-%m-%d %H:%M IST')
                
                report.append(f"| #{pr['number']} | {pr['title']} | "
                              f"{pr['author']} | {merged_str} | "
                              f"[View]({pr['url']}) |")
            
            report.append("")
        
        if not analysis['feat_prs'] and not analysis['story_prs']:
            report.append("## No Feature Delivery PRs Found")
            report.append("")
            report.append("No PRs with 'feat:' or 'story:' prefix were found "
                          "in the specified time period.")
            report.append("")
        
        return "\n".join(report)
    
    def save_report(self, report: str, output_path: str = None):
        """Save report to file"""
        if not output_path:
            timestamp = datetime.now(pytz.timezone('Asia/Kolkata')).strftime(
                '%Y%m%d_%H%M%S')
            output_path = f".github/pr_analysis/feature_delivery_{timestamp}.md"
        
        os.makedirs(os.path.dirname(output_path), exist_ok=True)
        
        with open(output_path, 'w') as f:
            f.write(report)
        
        print(f"\nReport saved to: {output_path}")
        return output_path


def main():
    parser = argparse.ArgumentParser(
        description='Retrieve merged PRs for feature delivery')
    parser.add_argument('--tickets', type=str, default=None,
                        help='Comma-separated ticket numbers (CR-XXX,IPDTH-XXX)')
    parser.add_argument('--period', type=str, default='1month',
                        choices=['1week', '1month', '3months', '6months', 
                                 '1year', 'all'],
                        help='Time period to analyze (default: 1month)')
    parser.add_argument('--output', type=str, default=None,
                        help='Output file path (default: auto-generated)')
    parser.add_argument('--format', type=str, default='markdown',
                        choices=['markdown', 'json'],
                        help='Output format (default: markdown)')
    parser.add_argument('--print', action='store_true',
                        help='Print report to console')
    
    args = parser.parse_args()
    
    github_token = os.environ.get('GITHUB_TOKEN')
    if not github_token:
        print("Error: GITHUB_TOKEN environment variable not set")
        sys.exit(1)
    
    repo = os.environ.get('GITHUB_REPOSITORY', 
                          'synamedia-evo-sw/evo_middleware')
    repo_owner, repo_name = repo.split('/')
    
    analyzer = FeatureDeliveryAnalyzer(repo_owner, repo_name, github_token)
    
    # Ticket-based analysis
    if args.tickets:
        ticket_numbers = [t.strip() for t in args.tickets.split(',')]
        print(f"Analyzing PRs for tickets: {', '.join(ticket_numbers)}")
        analysis = analyzer.analyze_prs_by_tickets(ticket_numbers)
        report = analyzer.generate_ticket_report(analysis, args.format)
        
        if args.print:
            print("\n" + "="*80)
            print(report)
            print("="*80)
        
        output_path = analyzer.save_report(report, args.output)
        
        print(f"\nFound {analysis['total_prs']} PRs for {len(analysis['grouped_prs'])} tickets")
        for ticket, prs in sorted(analysis['grouped_prs'].items()):
            print(f"  - {ticket}: {len(prs)} PR(s)")
    
    # Period-based analysis
    else:
        print(f"Analyzing feature delivery PRs for period: {args.period}")
        analysis = analyzer.analyze_feature_prs(args.period)
        
        report = analyzer.generate_report(analysis, args.format)
        
        if args.print:
            print("\n" + "="*80)
            print(report)
            print("="*80)
        
        output_path = analyzer.save_report(report, args.output)
        
        print(f"\nFound {analysis['total_feature_prs']} feature delivery PRs "
              f"out of {analysis['total_merged_prs']} total merged PRs")
        print(f"  - feat: PRs: {len(analysis['feat_prs'])}")
        print(f"  - story: PRs: {len(analysis['story_prs'])}")



if __name__ == '__main__':
    main()
