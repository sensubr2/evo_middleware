#!/bin/bash

###############################################################################
# gcov_collect_and_report.sh
#
# Script to build, test, collect .gcda/.gcno files, and generate HTML coverage
# reports for each component listed in L2components.md.
#
# Usage: Run from any directory. Assumes script is in utils/scripts subfolder.
###############################################################################

# Set build root and output directories
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
UTILS_DIR="$SCRIPT_DIR/.."
# Updated path: now includes evo_middleware in the hierarchy
BUILD_ROOT="$UTILS_DIR/../../L2Tests/build"
CONSOLIDATED_DIR="$UTILS_DIR/consolidated_gcda"
COMPONENTS_FILE="$UTILS_DIR/../../L2components.md"
COMP_WISE_HTML_DIR="$UTILS_DIR/comp_wise_html"

# Remove output directories which already exist
rm -rf "$CONSOLIDATED_DIR"
rm -rf "$COMP_WISE_HTML_DIR"

# Ensure output directories exist
mkdir -p "$CONSOLIDATED_DIR"
mkdir -p "$COMP_WISE_HTML_DIR"
mkdir -p "$BUILD_ROOT"

# Read component names from L2components.md (skip markdown/comment lines, trim whitespace)
COMPONENTS=()
while IFS= read -r line || [ -n "$line" ]; do
    comp="$(echo "$line" | tr -d '\r' | xargs)"  # Remove carriage returns and trim whitespace
    case "$comp" in
        ""|\#*|'<!--'*)
            continue
            ;;
        *)
            COMPONENTS+=("$comp")
            ;;
    esac
done < "$COMPONENTS_FILE"

###############################################################################
# Collect .gcda and .gcno files for each component
###############################################################################
echo "Copying .gcda and .gcno files for components: ${COMPONENTS[*]}"
for comp in "${COMPONENTS[@]}"; do
    find "$BUILD_ROOT" -type f -path "*/$comp/*" \( -name "*.gcda" -o -name "*.gcno" \) | while read -r file; do
        rel_path="${file#$BUILD_ROOT/}"
        dest_dir="$CONSOLIDATED_DIR/$(dirname "$rel_path")"
        mkdir -p "$dest_dir"
        cp "$file" "$dest_dir/"
    done
done

echo "All .gcda and .gcno files consolidated in $CONSOLIDATED_DIR (with structure)"

###############################################################################
# Generate component-wise HTML coverage reports
###############################################################################
for comp in "${COMPONENTS[@]}"; do
    echo "Processing component: '$comp'"
    HTML_OUT="$COMP_WISE_HTML_DIR/${comp}_coverage_html"
    mkdir -p "$HTML_OUT"

    # The build root contains all .gcda/.gcno and source files in correct structure
    SRC_ROOT="$BUILD_ROOT/tests/$comp"
    if [ ! -d "$SRC_ROOT" ]; then
        # fallback: try to find the component anywhere under build
        SRC_ROOT=$(find "$BUILD_ROOT" -type d -name "$comp" | head -1)
        [ -z "$SRC_ROOT" ] && echo "Component build dir not found: $comp (searched in $BUILD_ROOT)" && continue
    fi
    echo "Using SRC_ROOT: $SRC_ROOT for component $comp"

    if command -v lcov >/dev/null 2>&1 && command -v genhtml >/dev/null 2>&1; then
        lcov --capture --directory "$SRC_ROOT" --output-file "$HTML_OUT/${comp}_all.info"
        lcov --extract "$HTML_OUT/${comp}_all.info" "*/$comp/*" --output-file "$HTML_OUT/${comp}.info"
        # Remove test files from coverage report
        lcov --remove "$HTML_OUT/${comp}.info" "*/L2Tests/*" "*/tests/*" "*_test.*" "*Test.*" --output-file "$HTML_OUT/${comp}.info"
        # Use --prefix to ensure correct folder structure in HTML output
        genhtml --prefix "$BUILD_ROOT" "$HTML_OUT/${comp}.info" --output-directory "$HTML_OUT"
        echo "HTML coverage report for $comp generated at $HTML_OUT/index.html"
        rm -f "$HTML_OUT/${comp}_all.info"
    elif command -v gcovr >/dev/null 2>&1; then
        gcovr -r "$BUILD_ROOT" \
            --html --html-details -o "$HTML_OUT/index.html" \
            --filter ".*$comp.*"
        echo "HTML coverage report for $comp generated at $HTML_OUT/index.html"
    else
        echo "Neither gcovr nor lcov/genhtml found. Please install one to generate HTML reports."
    fi
done

echo "Component-wise HTML coverage reports are available in $COMP_WISE_HTML_DIR"
echo "Coverage collection and reporting complete."

###############################################################################
# Generate main summary HTML page for all components
###############################################################################
SUMMARY_HTML="$COMP_WISE_HTML_DIR/coverage_summary.html"

echo "<!DOCTYPE html>" > "$SUMMARY_HTML"
echo "<html><head><meta charset=\"UTF-8\"><title>Coverage Summary</title>" >> "$SUMMARY_HTML"
echo "<style>body{font-family:sans-serif;} table{border-collapse:collapse;} th,td{border:1px solid #ccc;padding:8px;} th{background:#eee;}</style>" >> "$SUMMARY_HTML"
echo "</head><body>" >> "$SUMMARY_HTML"
echo "<h1>Component-wise Coverage Summary</h1>" >> "$SUMMARY_HTML"
echo "<table>" >> "$SUMMARY_HTML"
echo "<tr><th>Component</th><th>Coverage Report</th></tr>" >> "$SUMMARY_HTML"

for comp in "${COMPONENTS[@]}"; do
    HTML_OUT="${comp}_coverage_html"
    if [ -f "$COMP_WISE_HTML_DIR/$HTML_OUT/index.html" ]; then
        echo "<tr><td>$comp</td><td><a href=\"$HTML_OUT/index.html\">View Coverage</a></td></tr>" >> "$SUMMARY_HTML"
    else
        echo "<tr><td>$comp</td><td><em>No report found</em></td></tr>" >> "$SUMMARY_HTML"
    fi
done

echo "</table>" >> "$SUMMARY_HTML"
echo "<hr><p>Generated on $(date)</p>" >> "$SUMMARY_HTML"
echo "</body></html>" >> "$SUMMARY_HTML"

echo "Main coverage summary generated at $SUMMARY_HTML"
echo "Coverage collection and reporting complete."

###############################################################################
# Enhance component HTML reports: Remove unwanted links and add "Back to Summary"
###############################################################################
for comp in "${COMPONENTS[@]}"; do
    HTML_OUT="$COMP_WISE_HTML_DIR/${comp}_coverage_html/index.html"
    if [ -f "$HTML_OUT" ]; then
        # Remove any table rows or links for *.cpp in CMakeFiles/Evo_<component>_Test.dir and mocks
        sed -i.bak "/CMakeFiles\/Evo_${comp}_Test\.dir\/.*\.cpp/d" "$HTML_OUT"
        sed -i.bak "/CMakeFiles\/Evo_${comp}_Test\.dir\/.*\/mocks\/.*\.cpp/d" "$HTML_OUT"
        # Remove empty table rows that may result
        sed -i.bak '/<tr>[[:space:]]*<\/tr>/d' "$HTML_OUT"
        #Add a "Back to Coverage Summary" button at the top
        sed -i.bak 's|<body>|<body><div style="margin:20px 0;"><a href="../coverage_summary.html" style="background:#1976d2;color:#fff;padding:8px 16px;text-decoration:none;border-radius:4px;font-weight:bold;">&#8592; Back to Coverage Summary</a></div>|' "$HTML_OUT"
        rm -f "$HTML_OUT.bak"
    fi
done

###############################################################################
# Generate main summary HTML page for all components (colorful & user friendly)
###############################################################################
SUMMARY_HTML="$COMP_WISE_HTML_DIR/coverage_summary.html"

cat > "$SUMMARY_HTML" <<EOF
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <title>Coverage Summary</title>
    <style>
        body { font-family: 'Segoe UI', Arial, sans-serif; background: #f4f6fb; margin: 0; padding: 0; }
        h1 { background: #1976d2; color: #fff; margin: 0; padding: 24px 0 16px 0; text-align: center; }
        table { border-collapse: collapse; margin: 32px auto; background: #fff; box-shadow: 0 2px 8px #0001; }
        th, td { border: 1px solid #e0e0e0; padding: 12px 24px; text-align: left; }
        th { background: #2196f3; color: #fff; font-size: 1.1em; }
        tr:nth-child(even) { background: #f7fbff; }
        tr:hover { background: #e3f2fd; }
        .noreport { color: #b71c1c; font-style: italic; }
        .viewlink { background: #43a047; color: #fff; padding: 6px 16px; border-radius: 4px; text-decoration: none; font-weight: bold; }
        .viewlink:hover { background: #388e3c; }
        footer { text-align: center; color: #888; margin: 40px 0 20px 0; }
    </style>
</head>
<body>
    <h1>L2 Component-wise Coverage Summary</h1>
    <table>
        <tr>
            <th>Component</th>
            <th>Coverage %</th>
            <th>Coverage Report</th>
        </tr>
EOF

for comp in "${COMPONENTS[@]}"; do
    HTML_OUT="${comp}_coverage_html"
    COVERAGE_PCT="N/A"
    HTML_INDEX="$COMP_WISE_HTML_DIR/$HTML_OUT/index.html"
    if [ -f "$HTML_INDEX" ]; then
        # Try to extract the line coverage percentage in a tool-specific way
        if grep -qi 'gcovr' "$HTML_INDEX"; then
            # gcovr HTML: look for a summary like "lines: XX.YY%"
            COVERAGE_PCT=$(grep -m1 -oE 'lines:[^0-9]*[0-9]+\.[0-9]+%' "$HTML_INDEX" | \
                           sed -E 's/.*([0-9]+\.[0-9]+%).*/\1/')
        elif grep -qi 'LCOV - code coverage report' "$HTML_INDEX"; then
            # genhtml (LCOV) HTML: Look for the line after "headerItem">Lines:</td>"
            # The percentage is in a headerCovTableEntry* cell a few lines after
            COVERAGE_PCT=$(grep -A 3 'headerItem">Lines:</td>' "$HTML_INDEX" | \
                           grep -oE '[0-9]+\.[0-9]+ %' | head -1 | tr -d ' ')
        fi

        # Fallback: use the first percentage in the report if tool-specific parsing failed
        if [ -z "$COVERAGE_PCT" ]; then
            COVERAGE_PCT=$(grep -m1 -oE '[0-9]+\.[0-9]+ *%' "$HTML_INDEX" | head -1 | tr -d ' ')
        fi
        [ -z "$COVERAGE_PCT" ] && COVERAGE_PCT="N/A"
        echo "        <tr><td>$comp</td><td>$COVERAGE_PCT</td><td><a class=\"viewlink\" href=\"$HTML_OUT/index.html\">View Coverage</a></td></tr>" >> "$SUMMARY_HTML"
    else
        echo "        <tr><td>$comp</td><td class=\"noreport\">N/A</td><td class=\"noreport\">No report found</td></tr>" >> "$SUMMARY_HTML"
    fi
done

cat >> "$SUMMARY_HTML" <<EOF
    </table>
    <footer>
        <hr>
        <p>Generated on $(date)</p>
    </footer>
</body>
</html>
EOF

echo "Main coverage summary generated at $SUMMARY_HTML"
echo "Coverage collection and reporting complete."
