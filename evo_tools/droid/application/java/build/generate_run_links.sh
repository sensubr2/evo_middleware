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
if [[ "${TARGET,,}" == *_v ]]; then
    # For vSTB: set enable="false" for hwOnly="true" testcases and remove hwOnly attribute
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
else
    # For hardware: remove hwOnly attribute, keep enable as is
    awk '{gsub(/ hwOnly="true"/, ""); print;}' "$AUDIO_XML" > "$AUDIO_XML_TMP"
    mv "$AUDIO_XML_TMP" "$AUDIO_XML"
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
# Apply conditional filtering to test case XML files
# This will filter individual testcases based on their if conditions
# NOTE: Must be called AFTER HEVC_ON and other variables are initialized
# NOTE: Below xml files should have a newline at the end to ensure proper processing.
XML_FILES=(
    "$(dirname "$0")/../bin/asset/config/TestRuns/ChannelZapping.xml"
    "$(dirname "$0")/../bin/asset/config/TestRuns/SignalLock.xml"
    "$(dirname "$0")/../bin/asset/config/TestRuns/Settings.xml"
    # Add more XML files here as needed
)

for xml_file in "${XML_FILES[@]}"; do
    if [ -f "$xml_file" ]; then
        filter_xml_testcases "$xml_file"
    fi
done

echo '<project name="COMMIT_RUN_Link">' > "$COMMIT_XML"
echo '<project name="DAILY_RUN_Link">' > "$DAILY_XML"
echo '<project name="STRESS_RUN_Link">' > "$STRESS_XML"

 # Extract <link> entries and sort them
grep '<link ' "$MASTER_XML" | while read -r line; do
    ENABLE=$(echo "$line" | grep -o 'enable="[^"]*"' | cut -d'"' -f2)
    RUN=$(echo "$line" | grep -o 'run="[^"]*"' | cut -d'"' -f2 | tr '[:upper:]' '[:lower:]')
    # Support multiple if attributes (comma or space separated)
    IF_ATTRS=$(echo "$line" | grep -o 'if="[^"]*"' | sed 's/if="\([^"]*\)"/\1/g')
    
    # Check if run attribute is missing
    if ! echo "$line" | grep -q 'run="[^"]*"'; then
        echo "[ERROR] <link> entry missing mandatory run attribute: $line" >&2
        exit 1
    fi
    # Remove run and if parameters from the line
    line_no_run_if=$(echo "$line" | sed 's/ *run="[^"]*"//g' | sed 's/ *if="[^"]*"//g')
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
                elif [ "$cond2" = "STANDBY_SUITE_ENABLE" ]; then
                    cond_value="$STANDBY_SUITE_ENABLE"
                elif [ "$cond2" = "FEATURE_HD_OSD_ON" ]; then
                    cond_value="$FEATURE_HD_OSD_ON"
                elif [ "$cond2" = "TATAPLAY_TARGET" ]; then
                    cond_value="$TATAPLAY_TARGET"
                elif [ "$cond2" = "HEVC_ON" ]; then
                    cond_value="$HEVC_ON"
                fi
                if [ "$cond_value" != "true" ]; then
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
