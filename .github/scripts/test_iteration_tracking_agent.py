#!/usr/bin/env python3
"""
Test script for Iteration Tracking Agent
Validates basic functionality without requiring actual GitHub API access
"""

import os
import sys
import json
import tempfile
import shutil
from datetime import datetime
import pytz

# Add the scripts directory to path
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

try:
    from iteration_tracking_agent import IterationTrackingAgent
except ImportError:
    print("Error: Could not import iteration_tracking_agent")
    sys.exit(1)


class MockIterationTrackingAgent(IterationTrackingAgent):
    """Mock agent for testing without real API calls"""
    
    def __init__(self):
        # Don't call parent __init__ to avoid needing real token
        self.org_name = "test-org"
        self.project_number = 1
        self.github_token = "fake-token"
        self.graphql_url = "https://api.github.com/graphql"
        self.api_base = "https://api.github.com"
        self.test_dir = tempfile.mkdtemp()
        self.tracking_data_file = os.path.join(self.test_dir, "tracking_data.json")
        self.reports_dir = self.test_dir
    
    def cleanup(self):
        """Clean up test directory"""
        if os.path.exists(self.test_dir):
            shutil.rmtree(self.test_dir)
    
    def get_mock_snapshot(self):
        """Create a mock snapshot for testing"""
        return {
            "project_title": "Test Project",
            "items": [
                {
                    "number": 101,
                    "title": "Feature A",
                    "state": "CLOSED",
                    "created_at": "2025-11-01T10:00:00Z",
                    "closed_at": "2025-11-15T10:00:00Z",
                    "url": "https://github.com/test-org/test-repo/issues/101",
                    "repository": "test-org/test-repo",
                    "labels": ["feature"],
                    "project_fields": {
                        "Status": "Done",
                        "Iteration": {
                            "title": "Sprint 1",
                            "startDate": "2025-11-01",
                            "duration": 14
                        }
                    },
                    "prs": [
                        {"number": 201, "title": "Implement Feature A", "state": "closed", "merged": True}
                    ]
                },
                {
                    "number": 102,
                    "title": "Feature B",
                    "state": "OPEN",
                    "created_at": "2025-11-02T10:00:00Z",
                    "closed_at": None,
                    "url": "https://github.com/test-org/test-repo/issues/102",
                    "repository": "test-org/test-repo",
                    "labels": ["feature"],
                    "project_fields": {
                        "Status": "In Progress",
                        "Iteration": {
                            "title": "Sprint 1",
                            "startDate": "2025-11-01",
                            "duration": 14
                        }
                    },
                    "prs": [
                        {"number": 202, "title": "WIP: Feature B", "state": "open", "merged": False},
                        {"number": 203, "title": "Update Feature B", "state": "open", "merged": False}
                    ]
                },
                {
                    "number": 103,
                    "title": "Feature C",
                    "state": "CLOSED",
                    "created_at": "2025-11-03T10:00:00Z",
                    "closed_at": "2025-11-14T10:00:00Z",
                    "url": "https://github.com/test-org/test-repo/issues/103",
                    "repository": "test-org/test-repo",
                    "labels": ["bug"],
                    "project_fields": {
                        "Status": "Done",
                        "Iteration": {
                            "title": "Sprint 1",
                            "startDate": "2025-11-01",
                            "duration": 14
                        }
                    },
                    "prs": []
                }
            ],
            "snapshot_time": datetime.now(pytz.UTC).isoformat()
        }


def test_ensure_directories():
    """Test directory creation"""
    print("Testing directory creation...")
    agent = MockIterationTrackingAgent()
    
    agent.ensure_directories()
    assert os.path.exists(agent.reports_dir), "Reports directory should be created"
    
    agent.cleanup()
    print("✓ Directory creation test passed")


def test_save_and_load_tracking_data():
    """Test saving and loading tracking data"""
    print("Testing save and load...")
    agent = MockIterationTrackingAgent()
    agent.ensure_directories()
    
    # Test empty data
    data = agent.load_tracking_data()
    assert data == {"snapshots": [], "iterations": {}}, "Should return empty structure"
    
    # Test saving data
    test_data = {
        "snapshots": [{"test": "data"}],
        "iterations": {"Sprint 1": {"issues": {}}}
    }
    agent.save_tracking_data(test_data)
    
    # Test loading saved data
    loaded_data = agent.load_tracking_data()
    assert loaded_data == test_data, "Loaded data should match saved data"
    
    agent.cleanup()
    print("✓ Save and load test passed")


def test_add_snapshot():
    """Test adding a snapshot"""
    print("Testing snapshot addition...")
    agent = MockIterationTrackingAgent()
    agent.ensure_directories()
    
    snapshot = agent.get_mock_snapshot()
    tracking_data = agent.add_snapshot(snapshot)
    
    # Verify snapshot was added
    assert len(tracking_data["snapshots"]) == 1, "Should have one snapshot"
    
    # Verify iteration data was created
    assert "Sprint 1" in tracking_data["iterations"], "Sprint 1 should be tracked"
    iteration_data = tracking_data["iterations"]["Sprint 1"]
    assert len(iteration_data["issues"]) == 3, "Should track 3 issues"
    
    # Add another snapshot
    snapshot2 = agent.get_mock_snapshot()
    tracking_data = agent.add_snapshot(snapshot2)
    assert len(tracking_data["snapshots"]) == 2, "Should have two snapshots"
    
    agent.cleanup()
    print("✓ Snapshot addition test passed")


def test_generate_iteration_report():
    """Test iteration report generation"""
    print("Testing iteration report generation...")
    agent = MockIterationTrackingAgent()
    agent.ensure_directories()
    
    # Add a snapshot
    snapshot = agent.get_mock_snapshot()
    agent.add_snapshot(snapshot)
    
    # Generate report
    report = agent.generate_iteration_report("Sprint 1")
    
    # Verify report content
    assert "Sprint 1" in report, "Report should include iteration name"
    assert "**Total Issues:** 3" in report, "Should show 3 issues"
    assert "**Completed:** 2" in report, "Should show 2 completed"
    assert "**Spillover:** 1" in report, "Should show 1 spillover"
    assert "test-org/test-repo#101" in report, "Should list issue 101"
    assert "test-org/test-repo#102" in report, "Should list issue 102"
    assert "test-org/test-repo#103" in report, "Should list issue 103"
    
    agent.cleanup()
    print("✓ Iteration report generation test passed")


def test_list_iterations():
    """Test listing iterations"""
    print("Testing iteration listing...")
    agent = MockIterationTrackingAgent()
    agent.ensure_directories()
    
    # Add snapshot
    snapshot = agent.get_mock_snapshot()
    agent.add_snapshot(snapshot)
    
    # List iterations
    iterations = agent.list_iterations()
    assert "Sprint 1" in iterations, "Should list Sprint 1"
    
    agent.cleanup()
    print("✓ Iteration listing test passed")


def test_generate_summary_report():
    """Test summary report generation"""
    print("Testing summary report generation...")
    agent = MockIterationTrackingAgent()
    agent.ensure_directories()
    
    # Add snapshot
    snapshot = agent.get_mock_snapshot()
    agent.add_snapshot(snapshot)
    
    # Generate summary
    summary = agent.generate_summary_report()
    
    # Verify summary content
    assert "Iteration Tracking Summary" in summary, "Should have summary title"
    assert "**Total Iterations Tracked:** 1" in summary, "Should show 1 iteration"
    assert "Sprint 1" in summary, "Should list Sprint 1"
    
    agent.cleanup()
    print("✓ Summary report generation test passed")


def test_pr_count_calculation():
    """Test PR count calculation in reports"""
    print("Testing PR count calculation...")
    agent = MockIterationTrackingAgent()
    agent.ensure_directories()
    
    snapshot = agent.get_mock_snapshot()
    agent.add_snapshot(snapshot)
    
    report = agent.generate_iteration_report("Sprint 1")
    
    # Issue 101 has 1 PR, issue 102 has 2 PRs, issue 103 has 0 PRs = 3 total
    assert "**Total PRs Created:** 3" in report, "Should show 3 total PRs"
    
    agent.cleanup()
    print("✓ PR count calculation test passed")


def run_all_tests():
    """Run all tests"""
    print("=" * 50)
    print("Running Iteration Tracking Agent Tests")
    print("=" * 50)
    print()
    
    tests = [
        test_ensure_directories,
        test_save_and_load_tracking_data,
        test_add_snapshot,
        test_generate_iteration_report,
        test_list_iterations,
        test_generate_summary_report,
        test_pr_count_calculation
    ]
    
    passed = 0
    failed = 0
    
    for test in tests:
        try:
            test()
            passed += 1
        except AssertionError as e:
            print(f"✗ Test failed: {e}")
            failed += 1
        except Exception as e:
            print(f"✗ Test error: {e}")
            failed += 1
        print()
    
    print("=" * 50)
    print(f"Test Results: {passed} passed, {failed} failed")
    print("=" * 50)
    
    return failed == 0


if __name__ == "__main__":
    success = run_all_tests()
    sys.exit(0 if success else 1)
