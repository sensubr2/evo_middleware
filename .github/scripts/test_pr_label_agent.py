#!/usr/bin/env python3
"""
Unit tests for PR Label Agent

Tests the label assignment logic, keyword detection, and file analysis.
Run with: python3 -m pytest test_pr_label_agent.py
Or: python3 test_pr_label_agent.py
"""

import unittest
from unittest.mock import Mock, MagicMock, patch
import sys
import os

# Add parent directory to path to import the agent
sys.path.insert(0, os.path.dirname(__file__))

# Import the agent class
from pr_label_agent import PRLabelAgent


class TestPRLabelAgent(unittest.TestCase):
    """Test suite for PR Label Agent"""
    
    def setUp(self):
        """Set up test fixtures"""
        self.agent = PRLabelAgent("test_owner", "test_repo", "test_token")
        
        # Mock available labels
        self.agent.available_labels = {
            "bug": {"name": "bug", "color": "d73a4a", "description": "Bug fixes"},
            "feature": {"name": "feature", "color": "0e8a16", "description": "New features"},
            "enhancement": {"name": "enhancement", "color": "84b6eb", "description": "Improvements"},
            "documentation": {"name": "documentation", "color": "0075ca", "description": "Documentation"},
            "test": {"name": "test", "color": "1d76db", "description": "Tests"},
            "hal": {"name": "HAL", "color": "fbca04", "description": "HAL component"},
            "core": {"name": "core", "color": "fbca04", "description": "Core component"},
            "network": {"name": "network", "color": "fbca04", "description": "Network component"},
            "security": {"name": "security", "color": "ee0701", "description": "Security"},
            "priority:high": {"name": "priority:high", "color": "b60205", "description": "High priority"},
            "work-in-progress": {"name": "work-in-progress", "color": "ededed", "description": "WIP"},
            "breaking-change": {"name": "breaking-change", "color": "b60205", "description": "Breaking"},
            "workflow": {"name": "workflow", "color": "bfdadc", "description": "Workflows"},
        }
    
    def test_analyze_title_bug_keywords(self):
        """Test bug keyword detection in titles"""
        titles = [
            "Fix memory leak in module",
            "Bug in network connection",
            "Fixing crash on startup",
            "Error handling improvement"
        ]
        
        for title in titles:
            with self.subTest(title=title):
                labels = self.agent.analyze_title(title)
                self.assertIn("bug", labels, f"Should detect 'bug' in: {title}")
    
    def test_analyze_title_feature_keywords(self):
        """Test feature keyword detection in titles"""
        titles = [
            "Add new authentication mechanism",
            "Feature: User management",
            "Implement caching layer",
            "New logging system"
        ]
        
        for title in titles:
            with self.subTest(title=title):
                labels = self.agent.analyze_title(title)
                self.assertIn("feature", labels, f"Should detect 'feature' in: {title}")
    
    def test_analyze_title_documentation_keywords(self):
        """Test documentation keyword detection in titles"""
        titles = [
            "Update README",
            "Documentation improvements",
            "Add API docs",
            "Fix docs typos"
        ]
        
        for title in titles:
            with self.subTest(title=title):
                labels = self.agent.analyze_title(title)
                self.assertIn("documentation", labels, f"Should detect 'documentation' in: {title}")
    
    def test_analyze_title_priority_keywords(self):
        """Test priority keyword detection in titles"""
        title = "URGENT: Fix critical security vulnerability"
        labels = self.agent.analyze_title(title)
        
        self.assertIn("priority:high", labels)
        self.assertIn("security", labels)
    
    def test_analyze_title_case_insensitive(self):
        """Test that title analysis is case-insensitive"""
        titles = [
            "FIX memory leak",
            "fix memory leak",
            "Fix Memory Leak",
            "FIX MEMORY LEAK"
        ]
        
        for title in titles:
            with self.subTest(title=title):
                labels = self.agent.analyze_title(title)
                self.assertIn("bug", labels, "Should be case-insensitive")
    
    def test_analyze_description_breaking_change(self):
        """Test breaking change detection in description"""
        description = "This PR introduces a BREAKING CHANGE to the API"
        labels = self.agent.analyze_description(description)
        
        self.assertIn("breaking-change", labels)
    
    def test_analyze_description_priority_indicators(self):
        """Test priority detection in description"""
        descriptions = [
            "This is urgent and needs immediate attention",
            "Critical bug that affects all users",
            "High priority security fix"
        ]
        
        for desc in descriptions:
            with self.subTest(description=desc):
                labels = self.agent.analyze_description(desc)
                self.assertIn("priority:high", labels)
    
    def test_analyze_description_security(self):
        """Test security keyword detection in description"""
        description = "Fixes CVE-2024-12345 vulnerability in authentication"
        labels = self.agent.analyze_description(description)
        
        self.assertIn("security", labels)
    
    def test_analyze_description_empty(self):
        """Test analysis with empty description"""
        labels = self.agent.analyze_description("")
        self.assertEqual(len(labels), 0, "Empty description should return no labels")
        
        labels = self.agent.analyze_description(None)
        self.assertEqual(len(labels), 0, "None description should return no labels")
    
    def test_analyze_files_documentation(self):
        """Test documentation file detection"""
        files = [
            {"filename": "README.md"},
            {"filename": "docs/installation.md"},
            {"filename": "CONTRIBUTING.md"}
        ]
        
        labels = self.agent.analyze_files(files)
        self.assertIn("documentation", labels)
    
    def test_analyze_files_tests(self):
        """Test test file detection"""
        files = [
            {"filename": "test/test_module.c"},
            {"filename": "src/module_test.cpp"},
            {"filename": "tests/unit/test_core.c"}
        ]
        
        labels = self.agent.analyze_files(files)
        self.assertIn("test", labels)
    
    def test_analyze_files_workflows(self):
        """Test workflow file detection"""
        files = [
            {"filename": ".github/workflows/ci.yml"},
            {"filename": ".github/workflows/deploy.yaml"}
        ]
        
        labels = self.agent.analyze_files(files)
        self.assertIn("workflow", labels)
    
    def test_analyze_files_component_hal(self):
        """Test HAL component detection"""
        files = [
            {"filename": "HAL/src/module.c"},
            {"filename": "HAL/include/header.h"},
            {"filename": "HAL/test/test.c"}
        ]
        
        labels = self.agent.analyze_files(files)
        self.assertIn("hal", labels, "Should detect HAL component")
    
    def test_analyze_files_component_threshold(self):
        """Test component detection respects threshold"""
        # 10 files total, 2 in network (20% < 30% threshold)
        files = [
            {"filename": "network/conn.c"},
            {"filename": "network/socket.c"},
            {"filename": "core/main.c"},
            {"filename": "core/util.c"},
            {"filename": "core/helper.c"},
            {"filename": "engine/process.c"},
            {"filename": "engine/handler.c"},
            {"filename": "security/auth.c"},
            {"filename": "player/decode.c"},
            {"filename": "player/render.c"}
        ]
        
        labels = self.agent.analyze_files(files)
        # Network should NOT be included (only 20%)
        self.assertNotIn("network", labels, "Should not detect network (below threshold)")
        
        # Now test with 3+ files in network (30%+)
        files = [
            {"filename": "network/conn.c"},
            {"filename": "network/socket.c"},
            {"filename": "network/protocol.c"},
            {"filename": "core/main.c"},
            {"filename": "core/util.c"},
            {"filename": "core/helper.c"},
            {"filename": "engine/process.c"},
            {"filename": "security/auth.c"},
            {"filename": "player/decode.c"},
            {"filename": "player/render.c"}
        ]
        
        labels = self.agent.analyze_files(files)
        self.assertIn("network", labels, "Should detect network (above threshold)")
    
    def test_analyze_files_multiple_components(self):
        """Test detection of multiple components"""
        files = [
            {"filename": "core/main.c"},
            {"filename": "core/util.c"},
            {"filename": "core/helper.c"},
            {"filename": "core/init.c"},
            {"filename": "network/conn.c"},
            {"filename": "network/socket.c"},
            {"filename": "network/protocol.c"}
        ]
        
        labels = self.agent.analyze_files(files)
        self.assertIn("core", labels, "Should detect core component")
        self.assertIn("network", labels, "Should detect network component")
    
    def test_analyze_files_empty(self):
        """Test analysis with no files"""
        labels = self.agent.analyze_files([])
        self.assertEqual(len(labels), 0, "Empty file list should return no labels")
    
    def test_should_label_pr_open_no_labels(self):
        """Test PR should be labeled when open and unlabeled"""
        pr_data = {
            "state": "open",
            "labels": []
        }
        
        result = self.agent.should_label_pr(pr_data)
        self.assertTrue(result, "Should label open PR with no labels")
    
    def test_should_label_pr_closed(self):
        """Test PR should not be labeled when closed"""
        pr_data = {
            "state": "closed",
            "labels": []
        }
        
        result = self.agent.should_label_pr(pr_data)
        self.assertFalse(result, "Should not label closed PR")
    
    def test_should_label_pr_already_labeled(self):
        """Test PR should not be labeled when it already has labels"""
        pr_data = {
            "state": "open",
            "labels": [{"name": "bug"}]
        }
        
        result = self.agent.should_label_pr(pr_data)
        self.assertFalse(result, "Should not label PR that already has labels")
    
    def test_determine_labels_bug_fix(self):
        """Test label determination for bug fix PR"""
        pr_data = {
            "title": "Fix memory leak in network module",
            "body": "Fixes issue with memory not being freed",
            "draft": False,
            "labels": []
        }
        
        files = [
            {"filename": "network/connection.c"},
            {"filename": "network/socket.c"}
        ]
        
        labels = self.agent.determine_labels(pr_data, files)
        
        self.assertIn("bug", labels, "Should include bug label")
        self.assertIn("network", labels, "Should include network label")
    
    def test_determine_labels_feature_with_tests(self):
        """Test label determination for feature PR with tests"""
        pr_data = {
            "title": "Add new authentication feature",
            "body": "Implements new auth mechanism",
            "draft": False,
            "labels": []
        }
        
        files = [
            {"filename": "security/auth.c"},
            {"filename": "security/auth.h"},
            {"filename": "security/test/test_auth.c"}
        ]
        
        labels = self.agent.determine_labels(pr_data, files)
        
        self.assertIn("feature", labels, "Should include feature label")
        self.assertIn("security", labels, "Should include security label")
        self.assertIn("test", labels, "Should include test label")
    
    def test_determine_labels_documentation_only(self):
        """Test label determination for documentation PR"""
        pr_data = {
            "title": "Update README and docs",
            "body": "Documentation improvements",
            "draft": False,
            "labels": []
        }
        
        files = [
            {"filename": "README.md"},
            {"filename": "docs/install.md"},
            {"filename": "docs/usage.md"}
        ]
        
        labels = self.agent.determine_labels(pr_data, files)
        
        self.assertIn("documentation", labels, "Should include documentation label")
    
    def test_determine_labels_draft_pr(self):
        """Test label determination for draft PR"""
        pr_data = {
            "title": "WIP: New feature",
            "body": "Work in progress",
            "draft": True,
            "labels": []
        }
        
        files = [
            {"filename": "core/feature.c"}
        ]
        
        labels = self.agent.determine_labels(pr_data, files)
        
        self.assertIn("work-in-progress", labels, "Should include work-in-progress label")
    
    def test_determine_labels_max_limit(self):
        """Test that max 5 labels are assigned"""
        pr_data = {
            "title": "Fix urgent security bug with tests and docs",
            "body": "BREAKING CHANGE: Critical security fix with high priority",
            "draft": False,
            "labels": []
        }
        
        files = [
            {"filename": "security/auth.c"},
            {"filename": "security/test/test_auth.c"},
            {"filename": "docs/security.md"},
            {"filename": "README.md"}
        ]
        
        labels = self.agent.determine_labels(pr_data, files)
        
        # Should detect: bug, security, test, documentation, priority:high, breaking-change
        # But limited to max 5
        self.assertLessEqual(len(labels), 5, "Should not assign more than 5 labels")


class TestPRLabelAgentIntegration(unittest.TestCase):
    """Integration tests with mocked API calls"""
    
    @patch('pr_label_agent.requests.get')
    def test_fetch_available_labels(self, mock_get):
        """Test fetching labels from repository"""
        # Mock API response
        mock_response = Mock()
        mock_response.json.return_value = [
            {"name": "bug", "color": "d73a4a", "description": "Bug fixes"},
            {"name": "feature", "color": "0e8a16", "description": "New features"}
        ]
        mock_response.raise_for_status = Mock()
        mock_get.return_value = mock_response
        
        agent = PRLabelAgent("test_owner", "test_repo", "test_token")
        labels = agent.fetch_available_labels()
        
        self.assertEqual(len(labels), 2)
        self.assertIn("bug", labels)
        self.assertIn("feature", labels)
        self.assertEqual(labels["bug"]["name"], "bug")
    
    @patch('pr_label_agent.requests.post')
    def test_assign_labels_success(self, mock_post):
        """Test successful label assignment"""
        # Mock API response
        mock_response = Mock()
        mock_response.raise_for_status = Mock()
        mock_post.return_value = mock_response
        
        agent = PRLabelAgent("test_owner", "test_repo", "test_token")
        result = agent.assign_labels(123, ["bug", "feature"])
        
        self.assertTrue(result)
        mock_post.assert_called_once()
    
    @patch('pr_label_agent.requests.post')
    def test_assign_labels_dry_run(self, mock_post):
        """Test dry run mode doesn't make API calls"""
        agent = PRLabelAgent("test_owner", "test_repo", "test_token")
        result = agent.assign_labels(123, ["bug", "feature"], dry_run=True)
        
        self.assertTrue(result)
        mock_post.assert_not_called()


def run_tests():
    """Run all tests"""
    loader = unittest.TestLoader()
    suite = unittest.TestSuite()
    
    # Add all test classes
    suite.addTests(loader.loadTestsFromTestCase(TestPRLabelAgent))
    suite.addTests(loader.loadTestsFromTestCase(TestPRLabelAgentIntegration))
    
    # Run tests
    runner = unittest.TextTestRunner(verbosity=2)
    result = runner.run(suite)
    
    # Return exit code
    return 0 if result.wasSuccessful() else 1


if __name__ == "__main__":
    sys.exit(run_tests())
