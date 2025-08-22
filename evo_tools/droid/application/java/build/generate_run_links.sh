#!/bin/bash

MASTER_XML=$(dirname "$0")/Master_RUN_LINK.xml
OUT_DIR=$(dirname "$0")/../bin/asset/config/CI/masterTargetXML/
COMMIT_XML=$OUT_DIR/COMMIT_RUN_Link.xml
DAILY_XML=$OUT_DIR/DAILY_RUN_Link.xml
STRESS_XML=$OUT_DIR/STRESS_RUN_Link.xml

if [ ! -d "$OUT_DIR" ]; then
    mkdir -p "$OUT_DIR"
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


echo '<project name="COMMIT_RUN_Link">' > "$COMMIT_XML"
echo '<project name="DAILY_RUN_Link">' > "$DAILY_XML"
echo '<project name="STRESS_RUN_Link">' > "$STRESS_XML"

 # Extract <link> entries and sort them
grep '<link ' "$MASTER_XML" | while read -r line; do
    ENABLE=$(echo "$line" | grep -o 'enable="[^"]*"' | cut -d'"' -f2)
    RUN=$(echo "$line" | grep -o 'run="[^"]*"' | cut -d'"' -f2 | tr '[:upper:]' '[:lower:]')
    IF_ATTR=$(echo "$line" | grep -o 'if="[^"]*"' | cut -d'"' -f2)
    # Check if run attribute is missing
    if ! echo "$line" | grep -q 'run="[^"]*"'; then
        echo "[ERROR] <link> entry missing mandatory run attribute: $line" >&2
        exit 1
    fi
    # Remove run and if parameters from the line
    line_no_run_if=$(echo "$line" | sed 's/ *run="[^"]*"//g' | sed 's/ *if="[^"]*"//g')
    #
    # Evaluate if condition using computed values
    include_link=true
    if [ -n "$IF_ATTR" ]; then
        cond_value=""
        if [ "$IF_ATTR" = "PVR_TEST_SUITE_ENABLE" ]; then
            cond_value="$PVR_TEST_SUITE_ENABLE"
        elif [ "$IF_ATTR" = "FEATURE_GSA_ON" ]; then
            cond_value="$FEATURE_GSA_ON"
        elif [ "$IF_ATTR" = "FEATURE_XTV_TWO_STEP_INIT_ON" ]; then
            cond_value="$FEATURE_XTV_TWO_STEP_INIT_ON"
        elif [ "$IF_ATTR" = "EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED_ON" ]; then
            cond_value="$EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED_ON"
        else
            cond_value="true" # Default to true for unknown conditions
        fi
        if [ "$cond_value" != "true" ]; then
            include_link=false
        fi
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
