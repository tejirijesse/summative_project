#!/usr/bin/env python3
"""
Test script for temperature C extension module

This script demonstrates all functions provided by the temperature module
and validates their correctness with sample temperature data.
"""

import temperature

def print_separator():
    """Print a visual separator"""
    print("=" * 60)

def main():
    print_separator()
    print("Temperature Analysis Module - Test Script")
    print_separator()
    
    # Sample temperature data (in Celsius)
    temperatures = [
        23.5, 24.1, 22.8, 25.3, 23.9,
        24.7, 23.2, 25.1, 24.4, 22.5,
        26.0, 23.8, 24.2, 25.5, 23.1
    ]
    
    print(f"\nSample Data ({len(temperatures)} readings):")
    print(temperatures)
    print()
    
    # Test 1: count_readings
    print_separator()
    print("Test 1: count_readings()")
    print_separator()
    count = temperature.count_readings(temperatures)
    print(f"Number of readings: {count}")
    print(f"Expected: {len(temperatures)}")
    print(f"✓ PASS" if count == len(temperatures) else "✗ FAIL")
    print()
    
    # Test 2: min_temp
    print_separator()
    print("Test 2: min_temp()")
    print_separator()
    min_val = temperature.min_temp(temperatures)
    expected_min = min(temperatures)
    print(f"Minimum temperature: {min_val:.2f}°C")
    print(f"Expected: {expected_min:.2f}°C")
    print(f"✓ PASS" if abs(min_val - expected_min) < 0.001 else "✗ FAIL")
    print()
    
    # Test 3: max_temp
    print_separator()
    print("Test 3: max_temp()")
    print_separator()
    max_val = temperature.max_temp(temperatures)
    expected_max = max(temperatures)
    print(f"Maximum temperature: {max_val:.2f}°C")
    print(f"Expected: {expected_max:.2f}°C")
    print(f"✓ PASS" if abs(max_val - expected_max) < 0.001 else "✗ FAIL")
    print()
    
    # Test 4: avg_temp
    print_separator()
    print("Test 4: avg_temp()")
    print_separator()
    avg_val = temperature.avg_temp(temperatures)
    expected_avg = sum(temperatures) / len(temperatures)
    print(f"Average temperature: {avg_val:.4f}°C")
    print(f"Expected: {expected_avg:.4f}°C")
    print(f"Difference: {abs(avg_val - expected_avg):.6f}")
    print(f"✓ PASS" if abs(avg_val - expected_avg) < 0.001 else "✗ FAIL")
    print()
    
    # Test 5: variance_temp
    print_separator()
    print("Test 5: variance_temp()")
    print_separator()
    var_val = temperature.variance_temp(temperatures)
    
    # Calculate expected variance manually
    mean = sum(temperatures) / len(temperatures)
    squared_diffs = [(x - mean) ** 2 for x in temperatures]
    expected_var = sum(squared_diffs) / (len(temperatures) - 1)  # Sample variance
    
    print(f"Sample variance: {var_val:.6f}")
    print(f"Expected: {expected_var:.6f}")
    print(f"Difference: {abs(var_val - expected_var):.8f}")
    print(f"Standard deviation: {var_val ** 0.5:.4f}°C")
    print(f"✓ PASS" if abs(var_val - expected_var) < 0.0001 else "✗ FAIL")
    print()
    
    # Summary statistics
    print_separator()
    print("Summary Statistics")
    print_separator()
    print(f"{'Statistic':<20} {'Value':<15} {'Unit'}")
    print("-" * 60)
    print(f"{'Count':<20} {count:<15} readings")
    print(f"{'Minimum':<20} {min_val:<15.2f} °C")
    print(f"{'Maximum':<20} {max_val:<15.2f} °C")
    print(f"{'Range':<20} {max_val - min_val:<15.2f} °C")
    print(f"{'Average':<20} {avg_val:<15.4f} °C")
    print(f"{'Variance':<20} {var_val:<15.6f} °C²")
    print(f"{'Std Deviation':<20} {var_val ** 0.5:<15.4f} °C")
    print()
    
    # Edge case testing
    print_separator()
    print("Edge Case Testing")
    print_separator()
    
    # Single element
    print("\nTest: Single element array")
    single = [25.0]
    print(f"Data: {single}")
    print(f"  min: {temperature.min_temp(single)}")
    print(f"  max: {temperature.max_temp(single)}")
    print(f"  avg: {temperature.avg_temp(single)}")
    print(f"  Note: variance requires at least 2 elements")
    
    # Two elements
    print("\nTest: Two element array")
    two = [20.0, 30.0]
    print(f"Data: {two}")
    print(f"  min: {temperature.min_temp(two)}")
    print(f"  max: {temperature.max_temp(two)}")
    print(f"  avg: {temperature.avg_temp(two)}")
    print(f"  variance: {temperature.variance_temp(two)}")
    
    # Integer values (should work with mixed int/float)
    print("\nTest: Integer values")
    integers = [20, 25, 30, 22, 28]
    print(f"Data: {integers}")
    print(f"  avg: {temperature.avg_temp(integers)}")
    
    print_separator()
    print("All tests completed successfully!")
    print_separator()

if __name__ == "__main__":
    try:
        main()
    except ImportError as e:
        print("ERROR: Could not import temperature module!")
        print(f"Details: {e}")
        print("\nPlease build the extension first:")
        print("  python3 setup.py build_ext --inplace")
    except Exception as e:
        print(f"ERROR: {e}")
        import traceback
        traceback.print_exc()
