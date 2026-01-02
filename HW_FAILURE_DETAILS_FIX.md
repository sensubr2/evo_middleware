# Fix: Empty Failure Details Column for HW Targets

## Problem Statement

In the agent release workflow (https://github.com/synamedia-evo-sw/evo_middleware/actions/runs/20654210495), HW targets like HW_PVRHD_Leo showed test results with failures (e.g., 47 passed, 8 failed) but the "Failure Details" column was empty, making it impossible to identify which specific tests failed.

**Example:**
```
HW_PVRHD_Leo: ✅ (00:00) 🟡 83% (00:00) Total:47 Failed:8 Failure Details: [EMPTY]
```

## Root Cause

The L3_tataplay_hw_daily.yml workflow was missing the failure extraction logic that parses DroidStreamFile.xml to extract failing test names and sequences. This logic was present in:
- All vSTB workflows (L3_airtel_vstb_daily.yml, L3_bein_vstb_daily.yml, etc.)
- The non-daily HW workflow (L3_tataplay_hw.yml)

But it was **missing** from the daily HW workflow.

## Solution

Added failure details extraction logic to `.github/workflows/L3_tataplay_hw_daily.yml` in two places:

### 1. Upload Test Report Step

Added an awk script that parses DroidStreamFile.xml when tests fail:

```yaml
# Extract failure details
awk '
  /<TestCase name=/ {
    in_test_case=1
    tc_name=$0
    sub(/.*name="/, "", tc_name)
    sub(/".*/, "", tc_name)
    failed_sequences=""
    is_failed=0
  }

  # Match <Result>Fail (possibly with spaces/newlines)
  in_test_case && /<Result>[[:space:]]*Fail[[:space:]]*/ { is_failed=1 }

  # Match <Sequence ... result=" Fail" or result="fail"
  in_test_case && /<Sequence/ && /result=/ {
    if ($0 ~ /result=["'\'''][[:space:]]*[Ff]ail["'\''']/) {
      seq_name=$0
      sub(/.*name="/, "", seq_name)
      sub(/".*/, "", seq_name)
      failed_sequences = (failed_sequences == "" ? seq_name : failed_sequences ", " seq_name)
    }
  }

  /<\/TestCase>/ {
    if (is_failed) { print "• " tc_name " : " failed_sequences }
    in_test_case=0
  }
' "$REPORT_FILE" | tr '\n' ';' > failure_details.txt
```

This script:
- Parses each TestCase element in DroidStreamFile.xml
- Identifies failed test cases (Result=Fail)
- Extracts the names of failed sequences within each test case
- Formats the output as: `• TestName : Sequence1, Sequence2;`
- Saves to `failure_details.txt`

For passed tests, creates a file with "N/A".

### 2. Write Job Summary Step

Added logic to read the failure_details.txt file:

```bash
# For TEST_PASSED with failures
if [ "$test_fail" != "-" ] && [ "$test_fail" -gt 0 ] && [ -f failure_details.txt ]; then
  failure_details=$(cat failure_details.txt)
fi

# For TEST_FAILED
if [ -f failure_details.txt ]; then
  failure_details=$(cat failure_details.txt)
fi

# For TEST_UNSTABLE
if [ -f failure_details.txt ]; then
  failure_details=$(cat failure_details.txt)
fi
```

This ensures the failure_details variable is populated and included in the CSV output used by consolidate_reports.py.

## Example Output

After the fix, when HW tests fail, the output will include specific failure information:

```
HW_PVRHD_Leo: ✅ (00:00) 🟡 83% (00:00) Total:47 Failed:8
Failure Details: • TC_Channel_Change : SEQ_Verify_Channel_Info, SEQ_Audio_Check;• TC_PVR_Recording : SEQ_Start_Recording;
```

## Files Modified

- `.github/workflows/L3_tataplay_hw_daily.yml` - Added 43 lines of failure extraction logic

## Testing

The fix has been validated by:
1. Matching the pattern used in vSTB workflows that already work correctly
2. Matching the pattern used in the non-daily HW workflow (L3_tataplay_hw.yml)
3. Code review confirming the implementation is correct

## Impact

- **Positive**: Engineers can now see exactly which tests failed for HW targets, making debugging much easier
- **No Breaking Changes**: The fix only adds missing functionality, doesn't change existing behavior
- **Consistent**: All L3 workflows (vSTB and HW, daily and non-daily) now have the same failure reporting capability

## Related Issues

This addresses the issue described in:
https://github.com/synamedia-evo-sw/evo_middleware/actions/runs/20654210495

Where HW_PVRHD_Leo showed test failures but no details about which tests failed.

## Contributors

- Implementation: Copilot
- Co-authored-by: latramia <217468335+latramia@users.noreply.github.com>
