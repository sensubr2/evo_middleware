#!/bin/bash

# -----------------------------------------------------------------------------
# Script to:  
#   1. Generate src_paths.mk for each component using list_folders.sh
#   2. Run clocScript.sh for each component listed in components.md.
#   3. Parse cloc.xml for C/C++ code lines and write a Consolidated_Data.csv
# -----------------------------------------------------------------------------

# Set up directory variables
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
CODE_ROOT="$(cd "$SCRIPT_DIR/../../../../../../code" && pwd)"
COMPONENTS_MD="$SCRIPT_DIR/../../../components.md"
CLOC_SCRIPT="$SCRIPT_DIR/clocScript.sh"
LIST_FOLDERS_SCRIPT="$SCRIPT_DIR/list_folders.sh"

# Check existence and executability of helper scripts
if [[ ! -x "$CLOC_SCRIPT" ]]; then
    echo "Error: $CLOC_SCRIPT not found or not executable."
    exit 1
fi
if [[ ! -x "$LIST_FOLDERS_SCRIPT" ]]; then
    echo "Error: $LIST_FOLDERS_SCRIPT not found or not executable."
    exit 1
fi

# -----------------------------------------------------------------------------
# Step 1: Generate src_path.mk for each component using list_folders.sh
# -----------------------------------------------------------------------------
# Only run lines if user passes "run_srcmk" as the first argument
#Usage: To run this block "./cloc_components.sh run_srcmk"
if [[ "$1" == "run_srcmk" ]]; then
while IFS= read -r comp || [ -n "$comp" ]; do
    comp="$(echo "$comp" | tr -d '\r' | xargs)"
    [ -z "$comp" ] && continue

    COMPONENT_PATH="$CODE_ROOT/$comp"
    OUTPUT_DIR="$SCRIPT_DIR/../../tests/$comp"
    OUTPUT_SRC_PATHS="$OUTPUT_DIR/src_path.mk"

    mkdir -p "$OUTPUT_DIR"
	
    if [[ "$comp" == "core_4_0" ]]; then
        COMPONENT_PATH="$CODE_ROOT/evo_middleware/core/core_4_0" # Construct the correct absolute path
    fi

    # Always regenerate src_paths.mk on every run
    if [[ -d "$COMPONENT_PATH" ]]; then
        echo "Generating src_paths.mk for $comp..."
        "$LIST_FOLDERS_SCRIPT" "$COMPONENT_PATH" "$OUTPUT_SRC_PATHS"
        echo "src_paths.mk generated at $OUTPUT_SRC_PATHS"
    else
        echo "Component path not found: $COMPONENT_PATH, skipping src_paths.mk generation for $comp."
    fi
done < "$COMPONENTS_MD"

else
    echo "Skipping src_path.mk generation. Pass 'run_srcmk' as the first argument to enable this block."
fi

# -----------------------------------------------------------------------------
# Step 2: Generate cloc.xml for each component if needed
# -----------------------------------------------------------------------------
while IFS= read -r comp || [ -n "$comp" ]; do
    comp="$(echo "$comp" | tr -d '\r' | xargs)"
    [ -z "$comp" ] && continue

    INPUT_FILE="$SCRIPT_DIR/../../tests/$comp/src_path.mk"
    OUTPUT_DIR="$SCRIPT_DIR/../../tests/$comp"
    OUTPUT_XML="$OUTPUT_DIR/cloc.xml"

    # Always regenerate cloc.xml on every run
    if [[ ! -f "$INPUT_FILE" ]]; then
        echo "Input file not found: $INPUT_FILE, skipping $comp."
        continue
    fi

    echo "Running clocScript.sh for $comp..."
    "$CLOC_SCRIPT" "$INPUT_FILE" > "$OUTPUT_XML"
    echo "Output written to $OUTPUT_XML"
done < "$COMPONENTS_MD"

# -----------------------------------------------------------------------------
# Step 3: Parse cloc.xml for each component and consolidate C/C++ code counts.
# -----------------------------------------------------------------------------
while IFS= read -r comp || [ -n "$comp" ]; do
    comp="$(echo "$comp" | tr -d '\r' | xargs)"
    [ -z "$comp" ] && continue

    CLOC_XML="$SCRIPT_DIR/../../tests/$comp/cloc.xml"
    OUTPUT_CSV="$SCRIPT_DIR/../../tests/$comp/Consolidated_Data.csv"

    if [[ ! -f "$CLOC_XML" ]]; then
        echo "cloc.xml not found: $CLOC_XML, skipping $comp."
        continue
    fi

    # Write header to the component's CSV
    echo "Component,C_files_count,C_code,C++_files_count,C++_code,Total_C_CPP_Files,Total_C_CPP_Code" > "$OUTPUT_CSV"

    # Sum C and C++ code and files_count from all XML blocks in cloc.xml
    awk -v xmlstarlet="$(command -v xmlstarlet)" -v comp="$comp" '
        BEGIN {
            C_files_count=0; C_code=0; CPP_files_count=0; CPP_code=0;
            block=""; inblock=0
        }
        /^<\?xml / { block=$0; inblock=1; next }
        inblock { block=block "\n" $0 }
        /<\/results>/ {
            inblock=0
            tmpfile="/tmp/cloc_block_" PROCINFO["pid"] "_" NR ".xml"
            print block > tmpfile
            close(tmpfile)
            # Extract C files_count and code
            cmd = xmlstarlet " sel -t -v \"/results/languages/language[@name=\\\"C\\\"]/@files_count\" -o \",\" -v \"/results/languages/language[@name=\\\"C\\\"]/@code\" " tmpfile
            cmd | getline cdata
            close(cmd)
            split(cdata, arr, ",")
            if (arr[1] != "") C_files_count += arr[1]
            if (arr[2] != "") C_code += arr[2]
            # Extract C++ files_count and code
            cmd = xmlstarlet " sel -t -v \"/results/languages/language[@name=\\\"C++\\\"]/@files_count\" -o \",\" -v \"/results/languages/language[@name=\\\"C++\\\"]/@code\" " tmpfile
            cmd | getline cppdata
            close(cmd)
            split(cppdata, arr2, ",")
            if (arr2[1] != "") CPP_files_count += arr2[1]
            if (arr2[2] != "") CPP_code += arr2[2]
            system("rm -f " tmpfile)
            block=""
        }
        END {
            total_files = C_files_count + CPP_files_count
            total_code = C_code + CPP_code
            print comp "," C_files_count "," C_code "," CPP_files_count "," CPP_code "," total_files "," total_code
        }
    ' "$CLOC_XML" >> "$OUTPUT_CSV"

    echo "Consolidated data written to $OUTPUT_CSV"
done < "$COMPONENTS_MD"
