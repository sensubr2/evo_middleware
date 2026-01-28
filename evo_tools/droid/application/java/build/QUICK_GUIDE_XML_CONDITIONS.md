# Quick Guide: Adding New XML Files and Conditions

## Adding New XML Files for Conditional Test Processing

### Step 1: Add XML File to Processing Array
**File**: `generate_run_links.sh`
**Location**: Around line 103

```bash
# Apply conditional filtering to test case XML files
XML_FILES=(
    "$(dirname "$0")/../bin/asset/config/TestRuns/ChannelZapping.xml"
    "$(dirname "$0")/../bin/asset/config/TestRuns/Audio.xml"
    "$(dirname "$0")/../bin/asset/config/TestRuns/YourNewFile.xml"    # Add your XML here
    # Add more XML files here as needed
)
```

### Step 2: Add XML File to Master_RUN_LINK.xml (if needed)
**File**: `Master_RUN_LINK.xml`

```xml
<link name="config/TestRuns/YourNewFile.xml" desc="Description" enable="true" run="All" if="YOUR_CONDITION"/>
```

## Adding New Condition Support

### Step 1: Add Condition to filter_xml_testcases Function
**File**: `generate_run_links.sh`  
**Location**: Around line 37 in the function

```bash
elif [ "$cond2" = "YOUR_NEW_CONDITION" ]; then
    cond_value="$YOUR_NEW_CONDITION"
```

### Step 2: Add Condition to Main Script Logic
**File**: `generate_run_links.sh`  
**Location**: Around line 200 in main processing loop

```bash
elif [ "$cond2" = "YOUR_NEW_CONDITION" ]; then
    cond_value="$YOUR_NEW_CONDITION"
```

## Example: Adding a New Feature Flag

### 1. target.sh
```bash
export NEW_FEATURE=on
```

### 2. makefile
```makefile
ifeq ($(NEW_FEATURE), on)
    export JAVA_NEW_FEATURE:=on
else
    export JAVA_NEW_FEATURE:=off
endif
```

### 3. build.xml
```xml
<property name="NEW_FEATURE_ON" value="${buildenvironment.JAVA_NEW_FEATURE}" />
<condition property="NEW_FEATURE_ENABLED" value="true" else="false">
  <equals arg1="${NEW_FEATURE_ON}" arg2="on" casesensitive="false" trim="true" />
</condition>
<env key="NEW_FEATURE_ON" value="${NEW_FEATURE_ENABLED}" />
```

### 4. generate_run_links.sh
Add to both condition evaluation sections:
```bash
elif [ "$cond2" = "NEW_FEATURE_ON" ]; then
    cond_value="$NEW_FEATURE_ON"
```

### 5. XML Files
Use in test cases:
```xml
<testcase name="MyNewTest" enable="true" desc="Test description" if="NEW_FEATURE_ON"/>
```

## Quick Reference: Current Supported Conditions

- `HEVC_ON` - HEVC support
- `PVR_TEST_SUITE_ENABLE` - PVR functionality  
- `FEATURE_GSA_ON` - Global Search
- `FEATURE_XTV_TWO_STEP_INIT_ON` - XTV two-step init
- `EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED_ON` - Alphabet sorting
- `STANDBY_SUITE_ENABLE` - Standby tests
- `FEATURE_HD_OSD_ON` - HD OSD support
- `AUDIO_SUITE_ENABLE` - Audio tests
- `IP_SUITE_ENABLE` - IP suite functionality (TataPlay targets)

## File Locations

| Component | File Path |
|-----------|-----------|
| Project Config | `evo_build/projects/TSkyHDZapper/tszhb1_v/target.sh` |
| Native Build | `evo_tools/droid/application/native/makefile` |
| Java Build | `evo_tools/droid/application/java/build/build.xml` |
| Script | `evo_tools/droid/application/java/build/generate_run_links.sh` |
| Master XML | `evo_tools/droid/application/java/build/Master_RUN_LINK.xml` |
| Test XMLs | `evo_tools/droid/application/java/bin/asset/config/TestRuns/` |

## Common Patterns

### For Feature Flags:
- Variable: `FEATURE_NAME` (target.sh) → `JAVA_FEATURE_NAME` (makefile) → `FEATURE_NAME_ON` (build.xml/script)
- Values: `on`/`off` → `on`/`off` → `true`/`false`

### For Test Suites:
- Variable: `SUITE_NAME_ENABLE`
- Values: `true`/`false` throughout the chain

---
**Last Updated**: October 29, 2025  
**Quick Start**: Just add your XML to the array and your condition to both evaluation sections!