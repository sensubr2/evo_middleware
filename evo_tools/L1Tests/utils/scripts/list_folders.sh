#!/bin/bash

# Usage: ./list_folders.sh /path/to/component_folder output.txt
# Example: ./list_folders.sh ../../../AppEngine src_paths.mk

COMPONENT_PATH="$1"
OUTPUT_FILE="$2"

echo "DEBUG: COMPONENT_PATH is '$COMPONENT_PATH'"

if [[ -z "$COMPONENT_PATH" || -z "$OUTPUT_FILE" ]]; then
    echo "Usage: $0 <component_folder_path> <output_txt_file>"
    exit 1
fi

if [[ ! -d "$COMPONENT_PATH" ]]; then
    echo "Error: $COMPONENT_PATH is not a directory."
    exit 2
fi

# Get the relative path from the current directory to the component path
BASE_DIR="$(cd "$COMPONENT_PATH" && pwd)"
CUR_DIR="$(pwd)"

# Find all directories recursively, exclude unwanted folders, and write relative paths to output file
find "$BASE_DIR" -type d \
    ! -path "*/.git*" \
    ! -path "*/test*" \
    ! -path "*/unittest*" \
    ! -path "*/Java*" \
    ! -path "*/build*" \
	! -path "*/Build*" \
    ! -path "*/Tools*" \
    ! -path "*/include*" \
    ! -path "*/inc*" \
    ! -path "*/mqtt*" \
    ! -path "*/config*" \
    ! -path "*/xmppserver*" \
    ! -path "*/bugtracking*" \
    ! -path "*/Release*" \
    ! -path "*/third_party*" \
    ! -path "*/xp_tests*" | while read -r absdir; do
    python3 -c "import os.path; print(os.path.relpath('$absdir', '$CUR_DIR'))"
done | sort > "$OUTPUT_FILE"

echo "All folder paths (relative, excluding unwanted folders) written to $OUTPUT_FILE"