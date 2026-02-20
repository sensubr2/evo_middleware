#!/usr/bin/env python3
"""
Workflow YAML Validation Script

This script validates GitHub Actions workflow files to ensure they are syntactically
correct and follow best practices. It checks for:
1. Valid YAML syntax
2. Presence of required fields (name, on, jobs)
3. At least one job defined under 'jobs' section
4. Valid job structure
5. Valid triggers
"""

import os
import sys
import yaml
import glob
from pathlib import Path
from typing import List, Dict, Any, Tuple


class WorkflowValidator:
    """Validates GitHub Actions workflow YAML files"""
    
    def __init__(self, workflow_dir: str = ".github/workflows"):
        self.workflow_dir = workflow_dir
        self.errors: List[str] = []
        self.warnings: List[str] = []
        self.validated_files = 0
        self.failed_files = 0
    
    def validate_yaml_syntax(self, filepath: str) -> Tuple[bool, Any]:
        """Validate YAML syntax"""
        try:
            with open(filepath, 'r') as f:
                content = yaml.safe_load(f)
            return True, content
        except yaml.YAMLError as e:
            self.errors.append(f"❌ {filepath}: YAML syntax error - {str(e)}")
            return False, None
        except Exception as e:
            self.errors.append(f"❌ {filepath}: Failed to read file - {str(e)}")
            return False, None
    
    def validate_required_fields(self, filepath: str, content: Dict[Any, Any]) -> bool:
        """Validate presence of required fields"""
        if content is None:
            self.errors.append(f"❌ {filepath}: Empty workflow file")
            return False
        
        # Note: YAML parser converts 'on' to boolean True, so we need to check for both
        required_fields = ['name', 'jobs']
        missing_fields = [field for field in required_fields if field not in content]
        
        # Check for 'on' trigger field (can be 'on' or True in parsed YAML)
        has_trigger = 'on' in content or True in content
        if not has_trigger:
            missing_fields.append('on')
        
        if missing_fields:
            self.errors.append(
                f"❌ {filepath}: Missing required fields: {', '.join(missing_fields)}"
            )
            return False
        
        return True
    
    def validate_jobs_section(self, filepath: str, content: Dict[Any, Any]) -> bool:
        """Validate jobs section has at least one job"""
        jobs = content.get('jobs')
        
        if jobs is None:
            self.errors.append(f"❌ {filepath}: 'jobs' section is None")
            return False
        
        if not isinstance(jobs, dict):
            self.errors.append(f"❌ {filepath}: 'jobs' section must be a dictionary")
            return False
        
        if len(jobs) == 0:
            self.errors.append(
                f"❌ {filepath}: 'jobs' section is empty - at least one job must be defined"
            )
            return False
        
        # Check if all jobs are commented out by checking if any job has actual content
        has_valid_job = False
        for job_name, job_config in jobs.items():
            if isinstance(job_config, dict) and job_config:
                has_valid_job = True
                break
        
        if not has_valid_job:
            self.warnings.append(
                f"⚠️  {filepath}: All jobs appear to be empty or invalid"
            )
        
        return True
    
    def validate_trigger_section(self, filepath: str, content: Dict[Any, Any]) -> bool:
        """Validate workflow trigger section"""
        # Note: YAML parser converts 'on' to boolean True
        triggers = content.get('on') or content.get(True)
        
        if triggers is None:
            self.errors.append(f"❌ {filepath}: 'on' (trigger) section is missing")
            return False
        
        # 'on' can be a string, list, or dict
        if not isinstance(triggers, (str, list, dict)):
            self.errors.append(
                f"❌ {filepath}: 'on' section must be a string, list, or dictionary"
            )
            return False
        
        return True
    
    def validate_job_structure(self, filepath: str, content: Dict[Any, Any]) -> bool:
        """Validate individual job structures"""
        jobs = content.get('jobs', {})
        
        for job_name, job_config in jobs.items():
            if not isinstance(job_config, dict):
                self.errors.append(
                    f"❌ {filepath}: Job '{job_name}' must be a dictionary"
                )
                return False
            
            # Check if job uses another workflow (workflow_call pattern)
            if 'uses' in job_config:
                # This is a reusable workflow call
                if not isinstance(job_config['uses'], str):
                    self.errors.append(
                        f"❌ {filepath}: Job '{job_name}' 'uses' must be a string"
                    )
                    return False
            # Otherwise, it should have either 'runs-on' or be a composite job
            elif 'runs-on' not in job_config:
                self.warnings.append(
                    f"⚠️  {filepath}: Job '{job_name}' missing 'runs-on' or 'uses' field"
                )
        
        return True
    
    def validate_file(self, filepath: str) -> bool:
        """Validate a single workflow file"""
        print(f"Validating: {filepath}")
        
        # Skip disabled workflows
        if filepath.endswith('.disabled') or '.disabled.' in filepath:
            print(f"  ⏭️  Skipped (disabled)")
            return True
        
        # Validate YAML syntax
        is_valid, content = self.validate_yaml_syntax(filepath)
        if not is_valid:
            return False
        
        # Validate required fields
        if not self.validate_required_fields(filepath, content):
            return False
        
        # Validate trigger section
        if not self.validate_trigger_section(filepath, content):
            return False
        
        # Validate jobs section
        if not self.validate_jobs_section(filepath, content):
            return False
        
        # Validate job structure
        if not self.validate_job_structure(filepath, content):
            return False
        
        print(f"  ✅ Valid")
        return True
    
    def validate_all(self, pattern: str = "*.yml") -> bool:
        """Validate all workflow files matching pattern"""
        workflow_path = Path(self.workflow_dir)
        
        if not workflow_path.exists():
            print(f"❌ Workflow directory not found: {self.workflow_dir}")
            return False
        
        workflow_files = sorted(workflow_path.glob(pattern))
        
        if not workflow_files:
            print(f"⚠️  No workflow files found matching pattern: {pattern}")
            return True
        
        print(f"\n🔍 Validating {len(workflow_files)} workflow file(s)...\n")
        
        for workflow_file in workflow_files:
            self.validated_files += 1
            if not self.validate_file(str(workflow_file)):
                self.failed_files += 1
        
        # Print summary
        print("\n" + "="*70)
        print("VALIDATION SUMMARY")
        print("="*70)
        print(f"Total files validated: {self.validated_files}")
        print(f"Passed: {self.validated_files - self.failed_files}")
        print(f"Failed: {self.failed_files}")
        
        if self.warnings:
            print(f"\n⚠️  Warnings ({len(self.warnings)}):")
            for warning in self.warnings:
                print(f"  {warning}")
        
        if self.errors:
            print(f"\n❌ Errors ({len(self.errors)}):")
            for error in self.errors:
                print(f"  {error}")
            print("\n" + "="*70)
            return False
        
        print("\n✅ All workflow files are valid!")
        print("="*70)
        return True


def main():
    """Main entry point"""
    import argparse
    
    parser = argparse.ArgumentParser(
        description="Validate GitHub Actions workflow YAML files"
    )
    parser.add_argument(
        '--workflow-dir',
        default='.github/workflows',
        help='Directory containing workflow files (default: .github/workflows)'
    )
    parser.add_argument(
        '--pattern',
        default='*.yml',
        help='File pattern to match (default: *.yml)'
    )
    parser.add_argument(
        '--file',
        help='Validate a specific file instead of all files'
    )
    
    args = parser.parse_args()
    
    validator = WorkflowValidator(args.workflow_dir)
    
    if args.file:
        # Validate specific file
        success = validator.validate_file(args.file)
        if not success:
            print("\n❌ Validation failed!")
            if validator.errors:
                for error in validator.errors:
                    print(f"  {error}")
    else:
        # Validate all files
        success = validator.validate_all(args.pattern)
    
    sys.exit(0 if success else 1)


if __name__ == '__main__':
    main()
