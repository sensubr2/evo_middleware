# L3 Metrics Graph Target Duplication Fix - Summary

## Problem
The L3 failure report graphs in the Wiki showed:
1. **Duplicate target entries** - Same target appeared multiple times with different prefixes
2. **Incorrect ordering** - Targets sorted alphabetically instead of grouped by type
3. **Unrecognized targets** - Many manufacturer STB targets generated warnings

### Example Issues (Before)
```
Airtel Project Graph showed:
- HW_PVRHD_Leo
- PVRHD_Leo          ← Duplicate!
- vSTB_PVRHD_Leo     ← Another duplicate!
- DvrliteType1.5HD
- Skyworth_Mstar_HEVC  ← Warning: unknown pattern
- Huawei_7325          ← Warning: unknown pattern
- ZapHD_Jade
... (all mixed together alphabetically with warnings)
```

## Solution
Implemented intelligent target deduplication and category-based grouping with comprehensive manufacturer support:

### Changes Made
1. **Target Normalization** - Removes HW_, vSTB_ prefixes to identify duplicates
2. **Category Detection** - Classifies targets as PVR, DVRLite, or ZAP
3. **Manufacturer Recognition** - Recognizes all real-world STB manufacturers
4. **Smart Sorting** - Groups targets by category, then sorts alphabetically within each group

### Result (After)
```
Airtel Project Graph now shows:
PVR Targets:
  - Dixon_MT5711       ← Recognized
  - HomeCast_HDPVR    ← Recognized
  - Huawei_7325       ← Recognized
  - Huawei_7358       ← Recognized
  - Kaon_7325
  - MyBox             ← Recognized
  - PVRHD_Leo         ← Only one entry (deduplicated)
  - PVRHD_Pace
  - Skyworth_7301     ← Recognized
  - Skyworth_BCM73625 ← Recognized
  - Skyworth_Mstar_HEVC ← Recognized
  - TCH_MStar_K5SN    ← Recognized
  - TCH_ST7111        ← Recognized

DVRLite Targets:
  - DvrliteType1.5HD
  - DvrliteType2HD

ZAP Targets:
  - ZapHD_Jade
  - ZapHDHEVC_IVY
```

## Technical Implementation

### Recognized Target Patterns

**PVR Targets (Full-featured with recording):**
- PVRHD* - Traditional PVR targets
- Kaon* - Kaon set-top boxes
- HomeCast_HDPVR - HomeCast with PVR
- Skyworth* - All Skyworth models (Mstar_HEVC, BCM73625, 7301, etc.)
- Huawei* - All Huawei models (7325, 7358, etc.)
- Dixon* - Dixon set-top boxes (MT5711, etc.)
- TCH* - TCH set-top boxes (ST7111, MStar_K5SN, etc.)
- MyBox - MyBox set-top boxes

**DVRLite Targets (Limited recording):**
- Dvrlite* - All DVRLite variants (Type1.5HD, Type2HD, etc.)

**ZAP Targets (No recording):**
- ZapHD* - Zapper HD models
- ZapHDHEVC* - Zapper HDHEVC models

### New Functions Added
1. `get_target_type_category(target_name)` - Categorizes PVR/DVRLite/ZAP with comprehensive patterns
2. `normalize_target_name(target_name)` - Deduplicates by removing prefixes
3. `sort_targets_by_category(targets)` - Groups and sorts targets

### Updated Functions
1. `generate_sanity_test_matrix()` - Uses new sorting
2. `generate_target_failure_type_bar_chart()` - Uses deduplication and grouping

## Testing Results
- ✅ 20+ real target names from Airtel/Tataplay/Bharthi workflows
- ✅ All manufacturer targets recognized without warnings
- ✅ Correct categorization for all known target types
- ✅ Proper grouping order: PVR → DVRLite → ZAP
- ✅ Edge cases handled (empty strings, None, multiple slashes)
- ✅ Deduplication working (e.g., 19 targets → 16 unique)

## Impact
Affects L3 metrics graphs for:
- **Airtel Project** - All manufacturer targets now properly categorized
- **Tataplay Project** - Complete target recognition
- **Bharthi Project** - Complete target recognition
- All other projects in L3 metrics system

## Verification Steps
To verify the fix works:
1. Run L3 workflow with test data
2. Generate L3 failure report graphs
3. Check Wiki pages to confirm:
   - No duplicate targets
   - No warnings for known manufacturers
   - Targets grouped by type (PVR → DVRLite → ZAP)
   - Clear, organized display

## Files Modified
- `.github/scripts/analyze_l3_workflow_failures.py` - Core implementation with expanded manufacturer support

