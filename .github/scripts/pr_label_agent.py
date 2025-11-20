#!/usr/bin/env python3
"""
PR Label Agent - Automatic PR Labeling
Analyzes PRs and assigns appropriate labels based on:
1. PR title and description
2. Changed files and their paths
3. Existing repository labels

Only assigns labels if PR currently has no labels.
"""

import os
import sys
import argparse
import requests
import json
import re
from typing import List, Dict, Set, Tuple
from collections import defaultdict


class PRLabelAgent:
    """Automatically assigns appropriate labels to PRs based on content analysis"""
    
    def __init__(self, repo_owner: str, repo_name: str, github_token: str):
        self.repo_owner = repo_owner
        self.repo_name = repo_name
        self.github_token = github_token
        self.api_base = "https://api.github.com"
        self.headers = {
            "Authorization": f"token {github_token}",
            "Accept": "application/vnd.github.v3+json"
        }
        self.available_labels = {}  # Cache for repository labels
        
    def fetch_available_labels(self) -> Dict[str, Dict]:
        """Fetch all available labels from the repository"""
        print("📋 Fetching available repository labels...")
        
        url = f"{self.api_base}/repos/{self.repo_owner}/{self.repo_name}/labels"
        all_labels = {}
        page = 1
        
        while True:
            try:
                params = {"per_page": 100, "page": page}
                response = requests.get(url, headers=self.headers, params=params, timeout=30)
                response.raise_for_status()
                
                labels = response.json()
                if not labels:
                    break
                
                for label in labels:
                    label_name = label["name"]
                    all_labels[label_name.lower()] = {
                        "name": label_name,
                        "color": label.get("color", ""),
                        "description": label.get("description", "")
                    }
                
                page += 1
                
            except requests.exceptions.RequestException as e:
                print(f"⚠️  Error fetching labels: {e}")
                break
        
        self.available_labels = all_labels
        print(f"✅ Found {len(all_labels)} labels in repository")
        return all_labels
    
    def get_pr_details(self, pr_number: int) -> Dict:
        """Fetch PR details including title, description, and current labels"""
        print(f"\n🔍 Fetching PR #{pr_number} details...")
        
        url = f"{self.api_base}/repos/{self.repo_owner}/{self.repo_name}/pulls/{pr_number}"
        
        try:
            response = requests.get(url, headers=self.headers, timeout=30)
            response.raise_for_status()
            pr_data = response.json()
            
            print(f"   Title: {pr_data.get('title', 'N/A')}")
            print(f"   State: {pr_data.get('state', 'N/A')}")
            print(f"   Draft: {pr_data.get('draft', False)}")
            
            current_labels = [label["name"] for label in pr_data.get("labels", [])]
            print(f"   Current Labels: {current_labels if current_labels else 'None'}")
            
            return pr_data
            
        except requests.exceptions.RequestException as e:
            print(f"❌ Error fetching PR details: {e}")
            sys.exit(1)
    
    def get_pr_files(self, pr_number: int) -> List[Dict]:
        """Fetch list of changed files in the PR"""
        print(f"📁 Fetching changed files for PR #{pr_number}...")
        
        url = f"{self.api_base}/repos/{self.repo_owner}/{self.repo_name}/pulls/{pr_number}/files"
        all_files = []
        page = 1
        
        while True:
            try:
                params = {"per_page": 100, "page": page}
                response = requests.get(url, headers=self.headers, params=params, timeout=30)
                response.raise_for_status()
                
                files = response.json()
                if not files:
                    break
                
                all_files.extend(files)
                page += 1
                
            except requests.exceptions.RequestException as e:
                print(f"⚠️  Error fetching files: {e}")
                break
        
        print(f"   Found {len(all_files)} changed files")
        return all_files
    
    def analyze_title(self, title: str) -> Set[str]:
        """Extract label keywords from PR title"""
        title_lower = title.lower()
        detected_labels = set()
        
        # Type keywords mapping
        type_keywords = {
            "bug": ["fix", "bug", "issue", "error", "crash", "defect"],
            "feature": ["feat", "feature", "add", "new", "implement"],
            "enhancement": ["enhance", "improve", "update", "upgrade"],
            "documentation": ["doc", "docs", "documentation", "readme"],
            "test": ["test", "testing", "unittest", "unit test"],
            "refactor": ["refactor", "cleanup", "clean up", "restructure"],
            "security": ["security", "vulnerability", "cve", "exploit"],
            "performance": ["perf", "performance", "optimize", "speed"],
        }
        
        # Priority keywords
        priority_keywords = {
            "priority:high": ["urgent", "critical", "high priority", "blocker", "hotfix"],
            "priority:medium": ["medium priority", "important"],
            "priority:low": ["low priority", "nice to have", "minor"],
        }
        
        # Status keywords
        status_keywords = {
            "work-in-progress": ["wip", "work in progress", "draft"],
        }
        
        # Check type keywords
        for label, keywords in type_keywords.items():
            if label in self.available_labels:
                for keyword in keywords:
                    if keyword in title_lower:
                        detected_labels.add(label)
                        break
        
        # Check priority keywords
        for label, keywords in priority_keywords.items():
            if label in self.available_labels:
                for keyword in keywords:
                    if keyword in title_lower:
                        detected_labels.add(label)
                        break
        
        # Check status keywords
        for label, keywords in status_keywords.items():
            if label in self.available_labels:
                for keyword in keywords:
                    if keyword in title_lower:
                        detected_labels.add(label)
                        break
        
        return detected_labels
    
    def analyze_description(self, description: str) -> Set[str]:
        """Extract label keywords from PR description"""
        if not description:
            return set()
        
        desc_lower = description.lower()
        detected_labels = set()
        
        # Look for breaking changes
        if "breaking change" in desc_lower and "breaking-change" in self.available_labels:
            detected_labels.add("breaking-change")
        
        # Look for priority indicators
        if any(word in desc_lower for word in ["urgent", "critical", "high priority", "blocker"]):
            if "priority:high" in self.available_labels:
                detected_labels.add("priority:high")
        
        # Look for security mentions
        if any(word in desc_lower for word in ["security", "vulnerability", "cve"]):
            if "security" in self.available_labels:
                detected_labels.add("security")
        
        return detected_labels
    
    def analyze_files(self, files: List[Dict]) -> Set[str]:
        """Analyze changed files to determine component and type labels"""
        if not files:
            return set()
        
        detected_labels = set()
        component_counts = defaultdict(int)
        total_files = len(files)
        
        # Component mapping based on directory paths
        component_map = {
            "HAL": ["HAL/"],
            "core": ["core/"],
            "engine": ["engine/"],
            "network": ["network/"],
            "security": ["security/"],
            "player": ["player/"],
            "metadata": ["metadata/"],
            "system": ["system/"],
        }
        
        # Type detection patterns
        doc_patterns = [".md", "docs/", "README", "documentation/"]
        test_patterns = ["test/", "_test.", "test_", "/test/", "tests/"]
        workflow_patterns = [".github/workflows/", ".yml", ".yaml"]
        script_patterns = ["scripts/", ".sh", ".py"]
        
        for file_info in files:
            filename = file_info.get("filename", "")
            
            # Check for documentation files
            if any(pattern in filename for pattern in doc_patterns):
                if "documentation" in self.available_labels:
                    detected_labels.add("documentation")
            
            # Check for test files
            if any(pattern in filename for pattern in test_patterns):
                if "test" in self.available_labels:
                    detected_labels.add("test")
            
            # Check for workflow files
            if any(pattern in filename for pattern in workflow_patterns):
                if "workflow" in self.available_labels:
                    detected_labels.add("workflow")
            
            # Check for script files
            if any(pattern in filename for pattern in script_patterns):
                if "tooling" in self.available_labels:
                    detected_labels.add("tooling")
            
            # Count component occurrences
            for component, patterns in component_map.items():
                if any(filename.startswith(pattern) for pattern in patterns):
                    component_counts[component] += 1
        
        # Add component labels if they represent significant portion of changes
        for component, count in component_counts.items():
            # Assign component label if >30% of files are in that component
            if count / total_files >= 0.3 and component.lower() in self.available_labels:
                detected_labels.add(component.lower())
        
        return detected_labels
    
    def determine_labels(self, pr_data: Dict, files: List[Dict]) -> List[str]:
        """Determine which labels to assign based on all analysis"""
        print("\n🤔 Analyzing PR content...")
        
        title = pr_data.get("title", "")
        description = pr_data.get("body", "")
        is_draft = pr_data.get("draft", False)
        
        # Collect labels from different sources
        title_labels = self.analyze_title(title)
        desc_labels = self.analyze_description(description)
        file_labels = self.analyze_files(files)
        
        print(f"   From title: {title_labels if title_labels else 'None'}")
        print(f"   From description: {desc_labels if desc_labels else 'None'}")
        print(f"   From files: {file_labels if file_labels else 'None'}")
        
        # Combine all detected labels
        all_detected = title_labels | desc_labels | file_labels
        
        # Add work-in-progress label if draft
        if is_draft and "work-in-progress" in self.available_labels:
            all_detected.add("work-in-progress")
        
        # Convert to actual label names (case-sensitive)
        final_labels = []
        for label_key in all_detected:
            if label_key in self.available_labels:
                final_labels.append(self.available_labels[label_key]["name"])
        
        # Limit to max 5 labels to avoid over-labeling
        if len(final_labels) > 5:
            # Prioritize: type labels > component labels > priority labels
            final_labels = final_labels[:5]
        
        return final_labels
    
    def assign_labels(self, pr_number: int, labels: List[str], dry_run: bool = False) -> bool:
        """Assign labels to the PR"""
        if not labels:
            print("\n⚠️  No labels to assign")
            return False
        
        print(f"\n🏷️  Labels to assign: {labels}")
        
        if dry_run:
            print("   [DRY RUN] Would assign these labels")
            return True
        
        url = f"{self.api_base}/repos/{self.repo_owner}/{self.repo_name}/issues/{pr_number}/labels"
        
        try:
            response = requests.post(url, headers=self.headers, json={"labels": labels}, timeout=30)
            response.raise_for_status()
            print("✅ Labels successfully assigned!")
            return True
            
        except requests.exceptions.RequestException as e:
            print(f"❌ Error assigning labels: {e}")
            if hasattr(e.response, 'text'):
                print(f"   Response: {e.response.text}")
            return False
    
    def should_label_pr(self, pr_data: Dict) -> bool:
        """Determine if PR should be labeled"""
        # Skip if PR is closed or merged
        if pr_data.get("state") != "open":
            print(f"⏭️  Skipping: PR is {pr_data.get('state')}")
            return False
        
        # Check if PR already has labels
        current_labels = pr_data.get("labels", [])
        if current_labels:
            print(f"⏭️  Skipping: PR already has {len(current_labels)} label(s)")
            return False
        
        return True
    
    def process_pr(self, pr_number: int, dry_run: bool = False) -> bool:
        """Main processing logic for a PR"""
        print(f"\n{'='*60}")
        print(f"🚀 Processing PR #{pr_number}")
        print(f"{'='*60}")
        
        # Fetch available labels
        if not self.available_labels:
            self.fetch_available_labels()
        
        if not self.available_labels:
            print("❌ No labels available in repository. Please create some labels first.")
            return False
        
        # Get PR details
        pr_data = self.get_pr_details(pr_number)
        
        # Check if we should label this PR
        if not self.should_label_pr(pr_data):
            return False
        
        # Get changed files
        files = self.get_pr_files(pr_number)
        
        # Determine appropriate labels
        labels = self.determine_labels(pr_data, files)
        
        if not labels:
            print("\n⚠️  No appropriate labels found for this PR")
            return False
        
        # Assign labels
        success = self.assign_labels(pr_number, labels, dry_run)
        
        return success


def main():
    parser = argparse.ArgumentParser(
        description="Automatically assign labels to GitHub pull requests"
    )
    parser.add_argument(
        "--pr-number",
        type=int,
        required=True,
        help="Pull request number to label"
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="Perform analysis without actually assigning labels"
    )
    parser.add_argument(
        "--repo",
        type=str,
        help="Repository in format 'owner/name' (default: from GITHUB_REPOSITORY env)"
    )
    parser.add_argument(
        "--token",
        type=str,
        help="GitHub token (default: from GITHUB_TOKEN env)"
    )
    
    args = parser.parse_args()
    
    # Get repository info
    repo = args.repo or os.environ.get("GITHUB_REPOSITORY")
    if not repo or "/" not in repo:
        print("❌ Error: Repository must be specified as 'owner/name'")
        print("   Use --repo or set GITHUB_REPOSITORY environment variable")
        sys.exit(1)
    
    repo_owner, repo_name = repo.split("/", 1)
    
    # Get GitHub token
    github_token = args.token or os.environ.get("GITHUB_TOKEN")
    if not github_token:
        print("❌ Error: GitHub token is required")
        print("   Use --token or set GITHUB_TOKEN environment variable")
        sys.exit(1)
    
    # Create agent and process PR
    agent = PRLabelAgent(repo_owner, repo_name, github_token)
    
    try:
        success = agent.process_pr(args.pr_number, args.dry_run)
        
        print(f"\n{'='*60}")
        if success:
            print("✅ PR labeling completed successfully!")
        else:
            print("⚠️  PR labeling completed with warnings")
        print(f"{'='*60}\n")
        
        sys.exit(0 if success else 1)
        
    except Exception as e:
        print(f"\n❌ Unexpected error: {e}")
        import traceback
        traceback.print_exc()
        sys.exit(1)


if __name__ == "__main__":
    main()
