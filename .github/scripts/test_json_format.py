#!/usr/bin/env python3
"""
Test script to validate that test_enablement_stats.json and test_enablement_baseline.json
have the same structure and are compatible with each other.
"""

import json
import sys
from pathlib import Path


def validate_json_structure(json_data, filename):
    """Validate that a JSON has the expected structure."""
    errors = []
    
    # Check required top-level keys
    required_keys = ['metadata', 'statistics', 'targets']
    for key in required_keys:
        if key not in json_data:
            errors.append(f"Missing required key: {key}")
    
    # Validate metadata structure
    if 'metadata' in json_data:
        metadata = json_data['metadata']
        required_metadata = ['generated_at', 'source_file', 'description']
        for key in required_metadata:
            if key not in metadata:
                errors.append(f"Missing metadata key: {key}")
    
    # Validate statistics structure
    if 'statistics' in json_data:
        stats = json_data['statistics']
        required_stats = [
            'total_targets', 'total_tests', 'total_enabled', 'total_disabled',
            'overall_enabled_percentage', 'hw_targets_count', 'vstb_targets_count',
            'targets_with_zero_tests'
        ]
        for key in required_stats:
            if key not in stats:
                errors.append(f"Missing statistics key: {key}")
    
    # Validate targets structure
    if 'targets' in json_data:
        targets = json_data['targets']
        if not isinstance(targets, dict):
            errors.append("'targets' should be a dictionary")
        else:
            # Check first target to validate structure
            if targets:
                first_target = next(iter(targets.values()))
                required_target_keys = ['enabled', 'disabled', 'total', 'enabled_percentage']
                for key in required_target_keys:
                    if key not in first_target:
                        errors.append(f"Missing target key: {key}")
                
                # Check that enabled_pct is NOT present (old format)
                if 'enabled_pct' in first_target:
                    errors.append("Found old field 'enabled_pct', should be 'enabled_percentage'")
    
    if errors:
        print(f"❌ Validation errors for {filename}:")
        for error in errors:
            print(f"   - {error}")
        return False
    else:
        print(f"✅ {filename} has valid structure")
        return True


def compare_json_structures(json1, filename1, json2, filename2):
    """Compare two JSON structures to ensure they are compatible."""
    print(f"\n🔍 Comparing {filename1} and {filename2}...")
    
    # Compare top-level keys
    keys1 = set(json1.keys())
    keys2 = set(json2.keys())
    
    if keys1 != keys2:
        print(f"⚠️  Different top-level keys:")
        print(f"   Only in {filename1}: {keys1 - keys2}")
        print(f"   Only in {filename2}: {keys2 - keys1}")
        return False
    
    # Compare statistics keys
    if 'statistics' in json1 and 'statistics' in json2:
        stats1_keys = set(json1['statistics'].keys())
        stats2_keys = set(json2['statistics'].keys())
        
        if stats1_keys != stats2_keys:
            print(f"⚠️  Different statistics keys:")
            print(f"   Only in {filename1}: {stats1_keys - stats2_keys}")
            print(f"   Only in {filename2}: {stats2_keys - stats1_keys}")
            return False
    
    # Compare target structure (check first target)
    if 'targets' in json1 and 'targets' in json2:
        if json1['targets'] and json2['targets']:
            target1 = next(iter(json1['targets'].values()))
            target2 = next(iter(json2['targets'].values()))
            
            keys1 = set(target1.keys())
            keys2 = set(target2.keys())
            
            if keys1 != keys2:
                print(f"⚠️  Different target keys:")
                print(f"   Only in {filename1}: {keys1 - keys2}")
                print(f"   Only in {filename2}: {keys2 - keys1}")
                return False
    
    print(f"✅ {filename1} and {filename2} have compatible structures")
    return True


def main():
    """Main entry point."""
    script_dir = Path(__file__).parent
    
    # Check if both files exist
    baseline_file = script_dir / "test_enablement_baseline.json"
    stats_file = script_dir / "test_enablement_stats.json"
    
    if not baseline_file.exists():
        print(f"⚠️  Baseline file not found: {baseline_file}")
        print("   This is expected if running before workflow completes")
        return 0
    
    if not stats_file.exists():
        print(f"⚠️  Stats file not found: {stats_file}")
        print("   This is expected if running before workflow completes")
        return 0
    
    # Load and validate baseline
    print("📋 Validating test_enablement_baseline.json...")
    with open(baseline_file, 'r') as f:
        baseline_data = json.load(f)
    
    baseline_valid = validate_json_structure(baseline_data, "test_enablement_baseline.json")
    
    # Load and validate stats
    print("\n📊 Validating test_enablement_stats.json...")
    with open(stats_file, 'r') as f:
        stats_data = json.load(f)
    
    stats_valid = validate_json_structure(stats_data, "test_enablement_stats.json")
    
    # Compare structures
    if baseline_valid and stats_valid:
        structures_match = compare_json_structures(
            baseline_data, "test_enablement_baseline.json",
            stats_data, "test_enablement_stats.json"
        )
        
        if structures_match:
            print("\n✅ All validations passed! JSON formats are compatible.")
            return 0
        else:
            print("\n❌ JSON structures are not compatible")
            return 1
    else:
        print("\n❌ Validation failed")
        return 1


if __name__ == "__main__":
    sys.exit(main())
