#!/bin/bash

MASTER_XML=$(dirname "$0")/Master_RUN_LINK.xml
OUT_DIR=$(dirname "$0")/../bin/asset/config/CI/masterTargetXML/
COMMIT_XML=$OUT_DIR/COMMIT_RUN_Link.xml
DAILY_XML=$OUT_DIR/DAILY_RUN_Link.xml
STRESS_XML=$OUT_DIR/STRESS_RUN_Link.xml

if [ ! -d "$OUT_DIR" ]; then
    mkdir -p "$OUT_DIR"
fi

AUDIO_XML="$(dirname "$0")/../bin/asset/config/TestRuns/Audio.xml"
AUDIO_XML_TMP="${AUDIO_XML}.tmp"

DIAGNOSTICS_XML="$(dirname "$0")/../bin/asset/config/TestRuns/Diagnostics.xml"
DIAGNOSTICS_XML_TMP="${DIAGNOSTICS_XML}.tmp"

# Function to filter testcases within XML files based on if conditions
filter_xml_testcases() {
    local xml_file="$1"
    local xml_tmp="${xml_file}.tmp"

    # Process the XML file line by line
    while IFS= read -r line; do
        # Check if this is a testcase line with an if condition
        if echo "$line" | grep -q '<testcase.*if="[^"]*"'; then
            # Extract the if condition
            if_condition=$(echo "$line" | grep -o 'if="[^"]*"' | sed 's/if="\([^"]*\)"/\1/')

            # Evaluate the condition
            include_testcase=true
            if [ -n "$if_condition" ]; then
                # Split on comma or space for multiple conditions
                OLD_IFS="$IFS"; IFS=','
                for cond in $if_condition; do
                    for cond2 in $cond; do
                        cond2=$(echo "$cond2" | xargs) # trim
                        cond_value="true"
                        if [ "$cond2" = "HEVC_ON" ]; then
                            cond_value="$HEVC_ON"
                        fi
                        if [ "$cond2" = "BEIN_TARGET" ]; then
                            cond_value="$BEIN_TARGET"
                        fi
                        if [ "$cond2" = "IP_SUITE_ENABLE" ]; then
                            cond_value="$IP_SUITE_ENABLE"
                        fi
                        if [ "$cond2" = "PVR_TARGETS" ]; then
                            cond_value="$PVR_TARGETS"
                        fi
                        if [ "$cond2" = "FEATURE_TIME_BASED_BLOCK" ]; then
                            cond_value="$FEATURE_TIME_BASED_BLOCK"
                        fi
                        if [ "$cond2" = "FEATURE_APPSTORE" ]; then
                            cond_value="$FEATURE_APPSTORE"
                        fi
                        if [ "$cond2" = "TATAPLAY_TARGET" ]; then
                            cond_value="$TATAPLAY_TARGET"
                        fi
                        if [ "$cond2" = "STATENGINE_WATCHED_CHANNEL_SUPPORTED" ]; then
                            cond_value="$STATENGINE_WATCHED_CHANNEL_SUPPORTED"
                        fi
                        if [ "$cond2" = "IRIS_SDK" ]; then
                            cond_value="$IRIS_SDK"
                        fi

                        if [ "$cond_value" != "true" ]; then
                            include_testcase=false
                        fi
                    done
                done
                IFS="$OLD_IFS"
            fi

            # Include or exclude the testcase based on condition evaluation
            if [ "$include_testcase" = true ]; then
                # Remove the if attribute and include the testcase
                filtered_line=$(echo "$line" | sed 's/ *if="[^"]*"//g')
                echo "$filtered_line"
            fi
        else
            # Not a testcase with if condition, include as-is
            echo "$line"
        fi
    done < "$xml_file" > "$xml_tmp"

    # Replace original file with filtered version
    mv "$xml_tmp" "$xml_file"
}

# Determine if target is vSTB (ends with _v)
if [[ "${TARGET,,}" == *_v || "${TARGET,,}" == *_v_iris ]]; then
    # For vSTB: set enable="false" for hwOnly="true" testcases and remove hwOnly attribute
    if [ -f "$AUDIO_XML" ]; then
        awk '{
            if ($0 ~ /<testcase / && $0 ~ /hwOnly="true"/) {
                gsub(/enable="true"/, "enable=\"false\"");
                gsub(/ hwOnly="true"/, "");
            } else {
                gsub(/ hwOnly="true"/, "");
            }
            print;
        }' "$AUDIO_XML" > "$AUDIO_XML_TMP"
        mv "$AUDIO_XML_TMP" "$AUDIO_XML"
    fi
    if [ -f "$DIAGNOSTICS_XML" ]; then
        awk '{
            if ($0 ~ /<testcase / && $0 ~ /hwOnly="true"/) {
                gsub(/enable="true"/, "enable=\"false\"");
                gsub(/ hwOnly="true"/, "");
            } else {
                gsub(/ hwOnly="true"/, "");
            }
            print;
        }' "$DIAGNOSTICS_XML" > "$DIAGNOSTICS_XML_TMP"
        mv "$DIAGNOSTICS_XML_TMP" "$DIAGNOSTICS_XML"
    fi
else
    # For hardware: remove hwOnly attribute, keep enable as is
    if [ -f "$AUDIO_XML" ]; then
        awk '{gsub(/ hwOnly="true"/, ""); print;}' "$AUDIO_XML" > "$AUDIO_XML_TMP"
        mv "$AUDIO_XML_TMP" "$AUDIO_XML"
    fi
    if [ -f "$DIAGNOSTICS_XML" ]; then
        awk '{gsub(/ hwOnly="true"/, ""); print;}' "$DIAGNOSTICS_XML" > "$DIAGNOSTICS_XML_TMP"
        mv "$DIAGNOSTICS_XML_TMP" "$DIAGNOSTICS_XML"
    fi
fi

# Disable S20_T8_AudioVolumeMuteOniTVServiceTest for BEIN_TARGET
if [[ "${BEIN_TARGET,,}" == "true" ]]; then
    # For BEIN targets: set enable="false" for S20_T8_AudioVolumeMuteOniTVServiceTest
    awk '{
        if ($0 ~ /<testcase / && $0 ~ /name="S20_T8_AudioVolumeMuteOniTVServiceTest"/) {
            gsub(/enable="true"/, "enable=\"false\"");
        }
        print;
    }' "$AUDIO_XML" > "$AUDIO_XML_TMP"
    mv "$AUDIO_XML_TMP" "$AUDIO_XML"
fi

# Remove existing output files if present
if [ -f "$COMMIT_XML" ]; then
    rm "$COMMIT_XML"
fi
if [ -f "$DAILY_XML" ]; then
    rm "$DAILY_XML"
fi
if [ -f "$STRESS_XML" ]; then
    rm "$STRESS_XML"
fi

#Read environment variables
if [[ "${BOX_TYPE,,}" == "xtv" && "${FEATURE_USB_CAM,,}" == "off" ]]; then
    PVR_TEST_SUITE_ENABLE=true
else
    PVR_TEST_SUITE_ENABLE=false
fi

if [[ "${FEATURE_GLOBAL_SEARCH,,}" == "on" ]]; then
    FEATURE_GSA_ON=true
else
    FEATURE_GSA_ON=false
fi

if [[ "${FEATURE_XTV_TWO_STEP_INIT,,}" == "on" ]]; then
    FEATURE_XTV_TWO_STEP_INIT_ON=true
else
    FEATURE_XTV_TWO_STEP_INIT_ON=false
fi

if [[ "${EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED,,}" == "on" ]]; then
    EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED_ON=true
else
    EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED_ON=false
fi

if [[ "${FEATURE_HD_OSD,,}" == "on" ]]; then
    FEATURE_HD_OSD_ON=true
else
    FEATURE_HD_OSD_ON=false
fi

# Normalize HEVC_ON to boolean
if [[ "${HEVC_ON,,}" == "true" ]]; then
    HEVC_ON=true
else
    HEVC_ON=false
fi

if [[ "${FEATURE_TIME_BASED_BLOCK,,}" == "on" ]]; then
    FEATURE_TIME_BASED_BLOCK=true
else
    FEATURE_TIME_BASED_BLOCK=false
fi

if [[ "${FEATURE_HDMI_CEC_SUPPORT,,}" == "on" ]]; then
    FEATURE_HDMI_CEC_SUPPORT_ON=true
else
    FEATURE_HDMI_CEC_SUPPORT_ON=false
fi

if [[ "${FEATURE_FP_MONITORING,,}" == "on" ]]; then
    FEATURE_FP_MONITORING_ON=true
else
    FEATURE_FP_MONITORING_ON=false
fi

# Normalize FEATURE_APPSTORE to boolean
if [[ "${FEATURE_APPSTORE,,}" == "on" ]]; then
    FEATURE_APPSTORE=true
else
    FEATURE_APPSTORE=false
fi

# Normalize FEATURE_CHANNEL_SEGMENTATION to boolean
if [[ "${FEATURE_CHANNEL_SEGMENTATION,,}" == "on" ]]; then
    FEATURE_CHANNEL_SEGMENTATION_ON=true
else
    FEATURE_CHANNEL_SEGMENTATION_ON=false
fi

# Normalize IRIS_SDK to boolean
if [[ "${IRIS_SDK,,}" == "on" ]]; then
    IRIS_SDK=true
else
    IRIS_SDK=false
fi

# Configuration: Test cases to disable for specific targets and run types
# Format: "TARGET_PATTERN|RUN_TYPE|TEST_CASE_NAME"
# - TARGET_PATTERN: Pattern to match against TARGET variable (supports wildcards, e.g., tsppb2*)
# - RUN_TYPE: commit, daily, stress, or all (intended run type, for documentation)
# - TEST_CASE_NAME: Full test case name in format SuiteName.TestCaseName
#
# NOTE: Currently all run types are affected due to shared XML files. To implement true per-run-type
# filtering, the architecture would need modification to process XML files separately for each run type.
#
# To extend: Add new entries in the same format below
DISABLED_TESTCASES=(
    "tsppb2*|commit|ChannelZapping.TuneToFTAChannelInHomeTS"
    "tsppb2*|commit|liveView.S1_T1_LiveView"
    "tsppb2*|daily|ChannelZapping.TuneToFTAChannelInHomeTS"
    "tsppb2*|daily|liveView.S1_T1_LiveView"
    # Add more entries here as needed:
    # "target_pattern*|run_type|SuiteName.TestCaseName"
)

# Function to disable specific test cases based on TARGET matching
disable_testcases_for_target() {
    # Skip if TARGET is not set
    if [ -z "$TARGET" ]; then
        echo "[WARNING] TARGET variable not set, skipping test case disabling" >&2
        return
    fi
    
    for entry in "${DISABLED_TESTCASES[@]}"; do
        IFS='|' read -r target_pattern run_type testcase_name <<< "$entry"
        
        # Check if current TARGET matches the pattern (case-insensitive comparison)
        if [[ "${TARGET,,}" == ${target_pattern,,} ]]; then
            # Extract suite name and test name
            # Expected format: "SuiteName.TestCaseName"
            suite_name=$(echo "$testcase_name" | cut -d'.' -f1)
            test_name=$(echo "$testcase_name" | cut -d'.' -f2-)
            xml_file="$(dirname "$0")/../bin/asset/config/TestRuns/${suite_name}.xml"
            
            if [ -f "$xml_file" ]; then
                xml_tmp="${xml_file}.tmp"
                # Use awk to find and disable the specific test case
                awk -v testname="$test_name" '
                {
                    if ($0 ~ /<testcase / && $0 ~ ("name=\"" testname "\"")) {
                        gsub(/enable *= *"true"/, "enable=\"false\"");
                    }
                    print;
                }' "$xml_file" > "$xml_tmp"
                mv "$xml_tmp" "$xml_file"
                echo "[INFO] Disabled test case '$testcase_name' for TARGET '$TARGET' (intended for: $run_type)" >&2
                # If all test cases in the suite are disabled, disable the suite itself
                enabled_count=$(awk -v suite="$suite_name" '
                BEGIN { in_suite = 0; count = 0 }
                {
                    if ($0 ~ /<suite / && $0 ~ ("name=\"" suite "\"")) {
                        in_suite = 1
                    }
                    if (in_suite && $0 ~ /<\/suite>/) {
                        in_suite = 0
                    }
                    if (in_suite && $0 ~ /<testcase / && $0 ~ /enable *= *"true"/) {
                        count++
                    }
                }
                END { print count }
                ' "$xml_file")
                if [ "$enabled_count" -eq 0 ]; then
                    awk -v suite="$suite_name" '
                    {
                        if ($0 ~ /<suite / && $0 ~ ("name=\"" suite "\"")) {
                            gsub(/enable *= *"true"/, "enable=\"false\"");
                        }
                        print;
                    }' "$xml_file" > "$xml_tmp"
                    mv "$xml_tmp" "$xml_file"
                    echo "[INFO] Disabled suite '$suite_name' for TARGET '$TARGET' as all test cases are disabled" >&2
                fi
            else
                echo "[WARNING] Cannot disable '$testcase_name' - XML file not found: $xml_file" >&2
            fi
        fi
    done
}

# Apply conditional filtering to test case XML files
# This will filter individual testcases based on their if conditions
# NOTE: Must be called AFTER HEVC_ON and other variables are initialized
# NOTE: Below xml files should have a newline at the end to ensure proper processing.
XML_FILES=(
    "$(dirname "$0")/../bin/asset/config/TestRuns/ChannelZapping.xml"
    "$(dirname "$0")/../bin/asset/config/TestRuns/SignalLock.xml"
    "$(dirname "$0")/../bin/asset/config/TestRuns/Settings.xml"
    "$(dirname "$0")/../bin/asset/config/TestRuns/Diagnostics.xml"
    # Add more XML files here as needed
)

for xml_file in "${XML_FILES[@]}"; do
    if [ -f "$xml_file" ]; then
        filter_xml_testcases "$xml_file"
    fi
done

# Disable specific test cases for matching targets
disable_testcases_for_target

echo '<project name="COMMIT_RUN_Link">' > "$COMMIT_XML"
echo '<project name="DAILY_RUN_Link">' > "$DAILY_XML"
echo '<project name="STRESS_RUN_Link">' > "$STRESS_XML"

 # Extract <link> entries and sort them
grep '<link ' "$MASTER_XML" | while read -r line; do
    ENABLE=$(echo "$line" | grep -o 'enable="[^"]*"' | cut -d'"' -f2)
    RUN=$(echo "$line" | grep -o 'run="[^"]*"' | cut -d'"' -f2 | tr '[:upper:]' '[:lower:]')
    # Support multiple if attributes (comma or space separated)
    IF_ATTRS=$(echo "$line" | grep -o 'if="[^"]*"' | sed 's/if="\([^"]*\)"/\1/g')
    # Extract unless attributes (links excluded when these conditions are true)
    UNLESS_ATTRS=$(echo "$line" | grep -o 'unless="[^"]*"' | sed 's/unless="\([^"]*\)"/\1/g')
    
    # Check if run attribute is missing
    if ! echo "$line" | grep -q 'run="[^"]*"'; then
        echo "[ERROR] <link> entry missing mandatory run attribute: $line" >&2
        exit 1
    fi
    # Remove run, if, and unless parameters from the line
    line_no_run_if=$(echo "$line" | sed 's/ *run="[^"]*"//g' | sed 's/ *if="[^"]*"//g' | sed 's/ *unless="[^"]*"//g')
    #
    # Evaluate all if conditions (supporting multiple, separated by comma or space)
    include_link=true
    if [ -n "$IF_ATTRS" ]; then
        # Split on comma or space
        OLD_IFS="$IFS"; IFS=','
        for cond in $IF_ATTRS; do
            # Also split on space if needed
            for cond2 in $cond; do
                cond2=$(echo "$cond2" | xargs) # trim
                cond_value="true"
                if [ "$cond2" = "PVR_TEST_SUITE_ENABLE" ]; then
                    cond_value="$PVR_TEST_SUITE_ENABLE"
                elif [ "$cond2" = "FEATURE_GSA_ON" ]; then
                    cond_value="$FEATURE_GSA_ON"
                elif [ "$cond2" = "FEATURE_XTV_TWO_STEP_INIT_ON" ]; then
                    cond_value="$FEATURE_XTV_TWO_STEP_INIT_ON"
                elif [ "$cond2" = "EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED_ON" ]; then
                    cond_value="$EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED_ON"
                elif [ "$cond2" = "HARDWARE_TARGETS" ]; then
                    cond_value="$HARDWARE_TARGETS"
                elif [ "$cond2" = "FEATURE_HD_OSD_ON" ]; then
                    cond_value="$FEATURE_HD_OSD_ON"
                elif [ "$cond2" = "TATAPLAY_TARGET" ]; then
                    cond_value="$TATAPLAY_TARGET"
                elif [ "$cond2" = "HEVC_ON" ]; then
                    cond_value="$HEVC_ON"
                elif [ "$cond2" = "FEATURE_HDMI_CEC_SUPPORT_ON" ]; then
                    cond_value="$FEATURE_HDMI_CEC_SUPPORT_ON"
                elif [ "$cond2" = "FEATURE_FP_MONITORING_ON" ]; then
                    cond_value="$FEATURE_FP_MONITORING_ON"
                elif [ "$cond2" = "GLOBAL_SEARCH_ON_TATAPLAY" ]; then
                    cond_value="$GLOBAL_SEARCH_ON_TATAPLAY"
                elif [ "$cond2" = "FEATURE_APPSTORE" ]; then
                    cond_value="$FEATURE_APPSTORE"
                elif [ "$cond2" = "STATENGINE_WATCHED_CHANNEL_SUPPORTED" ]; then
                    cond_value="$STATENGINE_WATCHED_CHANNEL_SUPPORTED"
                elif [ "$cond2" = "FEATURE_CHANNEL_SEGMENTATION_ON" ]; then
                    cond_value="$FEATURE_CHANNEL_SEGMENTATION_ON"
                elif [ "$cond2" = "IRIS_SDK" ]; then
                    cond_value="$IRIS_SDK"
                fi
                if [ "$cond_value" != "true" ]; then
                    include_link=false
                fi
            done
        done
        IFS="$OLD_IFS"
    fi
    
    # Evaluate all unless conditions (supporting multiple, separated by comma or space)
    # unless conditions EXCLUDE the link when TRUE (inverse of if)
    if [ -n "$UNLESS_ATTRS" ]; then
        # Split on comma or space
        OLD_IFS="$IFS"; IFS=','
        for cond in $UNLESS_ATTRS; do
            # Also split on space if needed
            for cond2 in $cond; do
                cond2=$(echo "$cond2" | xargs) # trim
                cond_value="true"
                if [ "$cond2" = "PVR_TEST_SUITE_ENABLE" ]; then
                    cond_value="$PVR_TEST_SUITE_ENABLE"
                elif [ "$cond2" = "FEATURE_GSA_ON" ]; then
                    cond_value="$FEATURE_GSA_ON"
                elif [ "$cond2" = "FEATURE_XTV_TWO_STEP_INIT_ON" ]; then
                    cond_value="$FEATURE_XTV_TWO_STEP_INIT_ON"
                elif [ "$cond2" = "EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED_ON" ]; then
                    cond_value="$EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED_ON"
                elif [ "$cond2" = "HARDWARE_TARGETS" ]; then
                    cond_value="$HARDWARE_TARGETS"
                elif [ "$cond2" = "FEATURE_HD_OSD_ON" ]; then
                    cond_value="$FEATURE_HD_OSD_ON"
                elif [ "$cond2" = "TATAPLAY_TARGET" ]; then
                    cond_value="$TATAPLAY_TARGET"
                elif [ "$cond2" = "HEVC_ON" ]; then
                    cond_value="$HEVC_ON"
                elif [ "$cond2" = "FEATURE_HDMI_CEC_SUPPORT_ON" ]; then
                    cond_value="$FEATURE_HDMI_CEC_SUPPORT_ON"
                elif [ "$cond2" = "FEATURE_FP_MONITORING_ON" ]; then
                    cond_value="$FEATURE_FP_MONITORING_ON"
                elif [ "$cond2" = "GLOBAL_SEARCH_ON_TATAPLAY" ]; then
                    cond_value="$GLOBAL_SEARCH_ON_TATAPLAY"
                elif [ "$cond2" = "FEATURE_APPSTORE" ]; then
                    cond_value="$FEATURE_APPSTORE"
                elif [ "$cond2" = "STATENGINE_WATCHED_CHANNEL_SUPPORTED" ]; then
                    cond_value="$STATENGINE_WATCHED_CHANNEL_SUPPORTED"
                elif [ "$cond2" = "FEATURE_CHANNEL_SEGMENTATION_ON" ]; then
                    cond_value="$FEATURE_CHANNEL_SEGMENTATION_ON"
                elif [ "$cond2" = "IRIS_SDK" ]; then
                    cond_value="$IRIS_SDK"
                fi
                # For unless: if condition is true, exclude the link
                if [ "$cond_value" = "true" ]; then
                    include_link=false
                fi
            done
        done
        IFS="$OLD_IFS"
    fi
    if [ "$include_link" = true ] && [ "$ENABLE" = "true" ]; then
        if [ "$RUN" = "commit" ]; then
            #
            echo "    $line_no_run_if" >> "$COMMIT_XML"
        elif [ "$RUN" = "daily" ]; then
            #
            echo "    $line_no_run_if" >> "$DAILY_XML"
        elif [ "$RUN" = "stress" ]; then
            #
            echo "    $line_no_run_if" >> "$STRESS_XML"
        elif [ "$RUN" = "all" ]; then
            #
            echo "    $line_no_run_if" >> "$COMMIT_XML"
            echo "    $line_no_run_if" >> "$DAILY_XML"
        fi
    fi
done

 # Write footers
echo '</project>' >> "$COMMIT_XML"
echo '</project>' >> "$DAILY_XML"
echo '</project>' >> "$STRESS_XML"
