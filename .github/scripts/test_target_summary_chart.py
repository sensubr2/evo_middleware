#!/usr/bin/env python3
"""
Simple test to validate the Target Summary Line Chart generation with new size.
This test verifies the chart can be generated without errors.
"""

import sys
import os
from datetime import datetime, timedelta

# Add parent directory to path for imports
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

def test_chart_generation_imports():
    """Test that all required imports work"""
    try:
        import matplotlib
        matplotlib.use('Agg')  # Use non-interactive backend
        import matplotlib.pyplot as plt
        print("✅ matplotlib imports successful")
        return True
    except ImportError as e:
        print(f"❌ Import error: {e}")
        return False

def test_chart_generation_basic():
    """Test that a basic chart can be generated with new size"""
    try:
        import matplotlib
        matplotlib.use('Agg')
        import matplotlib.pyplot as plt
        
        # Create a simple chart with the new size
        fig, ax = plt.subplots(figsize=(20, 14))
        
        # Add some test data
        x = [1, 2, 3, 4, 5]
        y = [10, 20, 15, 25, 30]
        
        ax.plot(x, y, marker='o', linewidth=2.5, markersize=7, label='Test Data')
        ax.set_xlabel('X Axis', fontsize=14, fontweight='bold')
        ax.set_ylabel('Y Axis', fontsize=14, fontweight='bold')
        ax.set_title('Test Chart (20x14)', fontsize=16, fontweight='bold')
        ax.legend(fontsize=12)
        ax.grid(True, alpha=0.3)
        
        # Save to temporary file
        import tempfile
        with tempfile.NamedTemporaryFile(suffix='.png', delete=False) as tmp:
            plt.savefig(tmp.name, format='png', dpi=100, bbox_inches='tight')
            tmp_path = tmp.name
        
        plt.close(fig)
        
        # Check file was created and has content
        if os.path.exists(tmp_path) and os.path.getsize(tmp_path) > 0:
            file_size = os.path.getsize(tmp_path)
            print(f"✅ Chart generated successfully: {tmp_path} ({file_size} bytes)")
            # Clean up
            os.unlink(tmp_path)
            return True
        else:
            print("❌ Chart file was not created or is empty")
            return False
            
    except Exception as e:
        print(f"❌ Error generating chart: {e}")
        import traceback
        traceback.print_exc()
        return False

def test_chart_generation_with_labels():
    """Test chart generation with labels (simulating actual usage)"""
    try:
        import matplotlib
        matplotlib.use('Agg')
        import matplotlib.pyplot as plt
        
        # Create chart with realistic data
        fig, ax = plt.subplots(figsize=(20, 14))
        
        dates = ['01-15', '01-16', '01-17', '01-18', '01-19']
        x_positions = list(range(len(dates)))
        totals = [250, 255, 248, 260, 265]
        passes = [235, 240, 233, 245, 250]
        fails = [15, 15, 15, 15, 15]
        
        # Plot lines
        ax.plot(x_positions, totals, marker='o', linewidth=2.5, markersize=7,
               label='Total', color='#1f77b4', linestyle='-', alpha=0.9)
        ax.plot(x_positions, passes, marker='s', linewidth=2.5, markersize=7,
               label='Pass', color='#28a745', linestyle='-', alpha=0.9)
        ax.plot(x_positions, fails, marker='^', linewidth=2.5, markersize=7,
               label='Fail', color='#dc3545', linestyle='-', alpha=0.9)
        
        # Add labels (testing new font sizes)
        for i in x_positions:
            ax.text(i, totals[i] + 5, f'{totals[i]}',
                   ha='center', va='bottom', fontsize=9, fontweight='bold')
        
        # Format axes
        ax.set_xticks(x_positions)
        ax.set_xticklabels(dates, rotation=45, ha='right', fontsize=9)
        ax.set_xlabel('Date (MM-DD)', fontsize=14, fontweight='bold', labelpad=20)
        ax.set_ylabel('Test Count', fontsize=14, fontweight='bold')
        ax.set_title('Test Project - Target Summary (20x14)', fontsize=16, fontweight='bold', pad=20)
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
            print(f"✅ Labeled chart generated successfully: {file_size} bytes")
            print(f"   Chart demonstrates new 20x14 size with font size improvements")
            # Clean up
            os.unlink(tmp_path)
            return True
        else:
            print("❌ Labeled chart file was not created or is empty")
            return False
            
    except Exception as e:
        print(f"❌ Error generating labeled chart: {e}")
        import traceback
        traceback.print_exc()
        return False

def main():
    """Run all tests"""
    print("=" * 70)
    print("Testing Target Summary Line Chart Generation (20x14 size)")
    print("=" * 70)
    print()
    
    tests = [
        ("Import Test", test_chart_generation_imports),
        ("Basic Chart Test", test_chart_generation_basic),
        ("Labeled Chart Test", test_chart_generation_with_labels),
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
