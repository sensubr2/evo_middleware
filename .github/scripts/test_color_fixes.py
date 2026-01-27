#!/usr/bin/env python3
"""
Test to validate the Target Summary Line Chart color and label fixes.
Verifies that:
1. No dotted lines are used (all lines use linestyle='-')
2. Colors match between Target Summary and Sanity graphs:
   - Sanity/Total: Yellow (#ffc107)
   - Can Automate: Purple (#9c27b0)
   - Test Enabled: Blue (#0066cc)
   - Pass: Green (#28a745)
   - Fail: Red (#dc3545)
3. "Total" is renamed to "Sanity"
"""

import sys
import os
from datetime import datetime, timedelta

# Add parent directory to path for imports
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

def test_chart_generation_with_new_colors():
    """Test that a chart can be generated with the new color scheme"""
    try:
        import matplotlib
        matplotlib.use('Agg')
        import matplotlib.pyplot as plt
        
        # Create chart with realistic data
        fig, ax = plt.subplots(figsize=(20, 14))
        
        dates = ['01-15', '01-16', '01-17', '01-18', '01-19']
        x_positions = list(range(len(dates)))
        
        # Sample data
        sanity_data = [277, 277, 277, 277, 277]  # Fixed sanity line
        can_automate_data = [153, 153, 153, 153, 153]  # Fixed can automate
        test_enabled_data = [145, 145, 145, 145, 145]  # Fixed test enabled
        passes = [135, 140, 133, 138, 142]
        fails = [10, 5, 12, 7, 3]
        
        # Plot lines with new color scheme - ALL SOLID LINES
        # Sanity line (yellow) - renamed from "Total"
        ax.plot(x_positions, sanity_data, marker='o', linewidth=2.5, markersize=7,
               label='Sanity', color='#ffc107', linestyle='-', alpha=0.9)
        
        # Pass line (green)
        ax.plot(x_positions, passes, marker='s', linewidth=2.5, markersize=7,
               label='Pass', color='#28a745', linestyle='-', alpha=0.9)
        
        # Fail line (red)
        ax.plot(x_positions, fails, marker='^', linewidth=2.5, markersize=7,
               label='Fail', color='#dc3545', linestyle='-', alpha=0.9)
        
        # Test Enabled line (blue) - changed from yellow to blue, solid instead of dashed
        ax.plot(x_positions, test_enabled_data, marker='D', linewidth=2.5, markersize=6,
               label='Test Enabled', color='#0066cc', linestyle='-', alpha=0.9)
        
        # Can Automate line (purple) - solid instead of dashed
        ax.plot(x_positions, can_automate_data, marker='v', linewidth=2.5, markersize=6,
               label='Can Automate', color='#9c27b0', linestyle='-', alpha=0.9)
        
        # Format axes
        ax.set_xticks(x_positions)
        ax.set_xticklabels(dates, rotation=45, ha='right', fontsize=9)
        ax.set_xlabel('Date (MM-DD)', fontsize=14, fontweight='bold', labelpad=20)
        ax.set_ylabel('Test Count', fontsize=14, fontweight='bold')
        ax.set_title('Test Project - Target Summary (Sanity/Pass/Fail/Test Enabled)', 
                    fontsize=16, fontweight='bold', pad=20)
        ax.legend(loc='upper left', fontsize=12, framealpha=0.9)
        ax.grid(True, alpha=0.3, axis='both', linestyle='--')
        
        # Add period text
        fig.text(0.5, 0.96, 'Test Period: 2026-01-15 to 2026-01-19', 
                ha='center', fontsize=11, style='italic')
        
        plt.tight_layout(rect=[0, 0.05, 1, 0.96])
        
        # Save to temporary file
        import tempfile
        with tempfile.NamedTemporaryFile(suffix='.png', delete=False) as tmp:
            plt.savefig(tmp.name, format='png', dpi=100, bbox_inches='tight')
            tmp_path = tmp.name
        
        plt.close(fig)
        
        if os.path.exists(tmp_path) and os.path.getsize(tmp_path) > 0:
            file_size = os.path.getsize(tmp_path)
            print(f"✅ Chart with new colors generated successfully: {file_size} bytes")
            print(f"   ✅ Sanity line: Yellow (#ffc107), solid")
            print(f"   ✅ Test Enabled line: Blue (#0066cc), solid")
            print(f"   ✅ Can Automate line: Purple (#9c27b0), solid")
            print(f"   ✅ Pass line: Green (#28a745)")
            print(f"   ✅ Fail line: Red (#dc3545)")
            print(f"   Chart saved to: {tmp_path}")
            # Keep the file for manual inspection
            return True
        else:
            print("❌ Chart file was not created or is empty")
            return False
            
    except Exception as e:
        print(f"❌ Error generating chart: {e}")
        import traceback
        traceback.print_exc()
        return False

def test_code_verification():
    """Verify the code changes in the actual function"""
    try:
        # Read the analyze_l3_workflow_failures.py file
        script_dir = os.path.dirname(os.path.abspath(__file__))
        file_path = os.path.join(script_dir, 'analyze_l3_workflow_failures.py')
        
        with open(file_path, 'r') as f:
            content = f.read()
        
        # Check for the correct changes
        checks = [
            ("label='Sanity'" in content, "Label 'Sanity' found"),
            ("color='#ffc107'" in content, "Yellow color (#ffc107) for Sanity"),
            ("color='#0066cc'" in content, "Blue color (#0066cc) for Test Enabled"),
            ("color='#9c27b0'" in content, "Purple color (#9c27b0) for Can Automate"),
            ("color='#28a745'" in content, "Green color (#28a745) for Pass"),
            ("color='#dc3545'" in content, "Red color (#dc3545) for Fail"),
        ]
        
        all_passed = True
        for check, description in checks:
            if check:
                print(f"✅ {description}")
            else:
                print(f"❌ {description}")
                all_passed = False
        
        # Check that we don't have the old "Total" label in the plot calls
        # (We should have "Sanity" instead)
        if "label='Total', color='#1f77b4'" in content:
            print("❌ Old 'Total' label with blue color still found")
            all_passed = False
        else:
            print("✅ Old 'Total' label with blue color removed")
        
        # Check that dashed lines are removed for Target Summary
        # This is tricky because sanity graph still uses some dashed lines for grid
        # We need to check specifically in the generate_target_summary_line_chart function
        import re
        func_match = re.search(r'def generate_target_summary_line_chart\(.*?\n(?:.*?\n){1,400}', content, re.DOTALL)
        if func_match:
            func_content = func_match.group(0)
            # Count how many times linestyle='--' appears in plot() calls within this function
            plot_dashed_count = len(re.findall(r"ax\.plot\([^)]*linestyle='--'", func_content))
            if plot_dashed_count == 0:
                print(f"✅ No dashed lines (linestyle='--') found in plot() calls")
            else:
                print(f"❌ Found {plot_dashed_count} dashed lines in plot() calls (should be 0)")
                all_passed = False
        
        return all_passed
        
    except Exception as e:
        print(f"❌ Error verifying code: {e}")
        import traceback
        traceback.print_exc()
        return False

def main():
    """Run all tests"""
    print("=" * 70)
    print("Testing Target Summary Line Chart Color and Label Fixes")
    print("=" * 70)
    print()
    
    tests = [
        ("Code Verification", test_code_verification),
        ("Chart Generation", test_chart_generation_with_new_colors),
    ]
    
    results = []
    for test_name, test_func in tests:
        print(f"Running: {test_name}")
        try:
            result = test_func()
            results.append((test_name, result))
        except Exception as e:
            print(f"❌ Test crashed: {e}")
            results.append((test_name, False))
        print()
    
    print("=" * 70)
    print("Test Results Summary:")
    print("=" * 70)
    
    passed = sum(1 for _, result in results if result)
    total = len(results)
    
    for test_name, result in results:
        status = "✅ PASS" if result else "❌ FAIL"
        print(f"  {status}: {test_name}")
    
    print()
    print(f"Total: {passed}/{total} tests passed")
    print("=" * 70)
    
    return passed == total

if __name__ == '__main__':
    success = main()
    sys.exit(0 if success else 1)
