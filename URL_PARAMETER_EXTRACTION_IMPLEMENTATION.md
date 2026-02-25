# URL Parameter Extraction Enhancement for Ad Events

## Summary

Updated `NotifyAdBreakStartEvent()` and `NotifyAdBreakEndEvent()` functions in `/home/runner/work/evo_middleware/evo_middleware/cmaf/logging_client/media_event_logger.c` to extract ad parameters (adId, adType, adTitle) from URL in `adEventInfo->message` field instead of using hardcoded values.

## Changes Made

### 1. Added Helper Function: `ExtractUrlParameter()`

**Location:** Lines 1412-1486 in media_event_logger.c

**Purpose:** Extracts parameter values from URL query strings

**Signature:**
```c
static int ExtractUrlParameter(const char* url,
                               size_t urlLength,
                               const char* paramName,
                               char* output,
                               size_t outputSize)
```

**Features:**
- Uses SafeC functions (`strstr_s`, `strncpy_s`, `memset_s`, `strnlen_s`) for safe string operations
- Validates all input parameters before processing
- Finds parameter by name (e.g., "adId=", "adType=", "adTitle=")
- Extracts value until next '&' delimiter or end of string
- Returns 0 on success, -1 on failure
- Properly null-terminates output buffer

### 2. Updated `NotifyAdBreakStartEvent()` Function

**Location:** Lines 1488-1644 in media_event_logger.c

**Changes:**
- Added local variables for extracted parameters:
  - `char extractedAdId[256]`
  - `char extractedAdType[128]`
  - `char extractedAdTitle[256]`
  - `int extractionResult`

- Added URL parsing logic (lines 1527-1578):
  1. Checks if `adEventInfo->message` is valid and has length > 0
  2. Attempts to extract `adId` from URL
     - Falls back to `adEventInfo->id` if extraction fails
  3. Attempts to extract `adType` from URL
     - Falls back to "client-side" (default) if extraction fails
  4. Attempts to extract `adTitle` from URL
     - Remains empty string if extraction fails

- Updated `snprintf()` call (line 1622) to include adTitle:
  - Added `"#adTitle=", extractedAdTitle,` to the format string

**Metrics Payload Format:**
```
#contentType=...#contentId=...#assetName=Ad#streamUrl=...#adType=<extracted>#adId=<extracted>#adTitle=<extracted>#adPosition=...#adBreakStartPosition=...#adBreakEndPosition=...#adDuration=...#currentPosition=...#sessionId=...
```

### 3. Updated `NotifyAdBreakEndEvent()` Function

**Location:** Lines 1646-1802 in media_event_logger.c

**Changes:** Identical to `NotifyAdBreakStartEvent()`:
- Added same local variables for extracted parameters
- Added same URL parsing logic (lines 1685-1736)
- Updated `snprintf()` call (line 1780) to include adTitle

## Example URL Format

The implementation handles URLs in this format:
```
https://vod-dai-ott-apb.ssai.iris.synamedia.com/tenant/astrostg/report?event=start&originalUrl=...&adSystem=GDFP&adTitle=TEST_AA_KEOGZ&sid=abr-vod-...&adId=GDFP_138417926925&adType=pre-roll
```

**Extracted Values:**
- `adId`: GDFP_138417926925
- `adType`: pre-roll
- `adTitle`: TEST_AA_KEOGZ

## Error Handling

### Graceful Fallbacks:
1. **If message is NULL or messageLength is 0:**
   - Falls back to using `adEventInfo->id` for adId
   - Uses default "client-side" for adType
   - Uses empty string for adTitle

2. **If URL parameter extraction fails:**
   - adId: Falls back to `adEventInfo->id` field
   - adType: Uses default "client-side"
   - adTitle: Uses empty string

3. **If both message and id are unavailable:**
   - adId: Empty string
   - adType: "client-side" (default)
   - adTitle: Empty string

### Validation:
- All input parameters validated before use
- Buffer sizes checked to prevent overflows
- SafeC functions used throughout for security
- Proper null termination ensured

## Debug Logging

Added debug logs to trace extraction process:
```c
LOGGER_DBG(("Attempting to extract ad parameters from URL message"));
LOGGER_DBG(("Extracted adId from URL: %s", adId));
LOGGER_DBG(("Using adId from id field: %s", adId));
LOGGER_DBG(("Extracted adType from URL: %s", adType));
LOGGER_DBG(("Extracted adTitle from URL: %s", extractedAdTitle));
LOGGER_DBG(("No URL message available, using adId from id field: %s", adId));
```

## Code Quality

### Follows evo_middleware Coding Standards:
- ✓ 4-space indentation (no tabs)
- ✓ Lines under 80 characters
- ✓ C-style comments only (`/* */`)
- ✓ Proper bracket placement (same level)
- ✓ Lowercase variable names
- ✓ Proper error handling with SafeC functions
- ✓ Input validation for all parameters
- ✓ Memory safety (no buffer overflows)

### Security Features:
- Uses SafeC library for all string operations
- Validates all input parameters
- Checks buffer boundaries
- Prevents buffer overflows with size checks
- Proper null termination

## Testing

Created test program (`test_url_extraction.c`) to verify extraction logic:

**Test Results:**
```
Testing URL parameter extraction
URL: https://vod-dai-ott-apb.ssai.iris.synamedia.com/tenant/astrostg/report?...

Extract adId: GDFP_138417926925 (result: 0)
Extract adType: pre-roll (result: 0)
Extract adTitle: TEST_AA_KEOGZ (result: 0)

✓ All tests PASSED!
```

## Benefits

1. **Dynamic Ad Metadata:** Ad parameters now extracted from actual URL data instead of hardcoded values
2. **Better Tracking:** adType reflects actual ad type from URL (pre-roll, mid-roll, post-roll)
3. **Enhanced Metrics:** adTitle now included in Conviva metrics for better ad identification
4. **Backward Compatible:** Falls back to existing behavior if URL parsing fails
5. **Secure:** Uses SafeC functions throughout
6. **Maintainable:** Clear error handling and debug logging

## Impact

- **Modified Files:** 1 file (`cmaf/logging_client/media_event_logger.c`)
- **Lines Added:** ~150 lines (helper function + URL parsing logic)
- **Lines Modified:** 2 lines (snprintf calls for metrics payload)
- **API Changes:** None (internal implementation change only)
- **Backward Compatibility:** Fully maintained

## Next Steps

1. **Code Review:** Review changes for correctness and style compliance
2. **Security Analysis:** Run CodeQL security checks
3. **Unit Testing:** Create L1 unit tests for ExtractUrlParameter() function
4. **Integration Testing:** Test with actual ad events in live environment
5. **Documentation:** Update any relevant design documentation

## Files Changed

- `/home/runner/work/evo_middleware/evo_middleware/cmaf/logging_client/media_event_logger.c`
  - Added `ExtractUrlParameter()` helper function
  - Updated `NotifyAdBreakStartEvent()` function
  - Updated `NotifyAdBreakEndEvent()` function

## Test Files Created

- `/home/runner/work/evo_middleware/evo_middleware/test_url_extraction.c`
  - Standalone test program to verify URL extraction logic
  - Can be compiled and run independently
  - All tests passing ✓
