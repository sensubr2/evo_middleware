#!/bin/bash

# -----------------------------------------------------------------------------
# Script to consolidate all component "Consolidated_Data.csv" files into one
# "Consolidated_Final.csv" in ../utils/
# Removes duplicate component rows in the final output.
#
# GCOV Coverage Extraction:
# - Extracts coverage data from component-wise HTML reports
# - Uses only top-level index.html to avoid double-counting
# - Test and mock files are excluded during gcov report generation
# -----------------------------------------------------------------------------
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
COMPONENTS_MD="$SCRIPT_DIR/../../../components.md"
OUTPUT_CSV="$SCRIPT_DIR/../Consolidated_Final.csv"
TMP_CSV="$SCRIPT_DIR/../Consolidated_Final_tmp.csv"
OUTPUT_CSV_1="$SCRIPT_DIR/../html_extract_data.csv"

# Remove output file if it exists
rm -f "$OUTPUT_CSV" "$TMP_CSV"

header_written=0

# Read unique, non-empty, trimmed component names
grep -v '^[[:space:]]*$' "$COMPONENTS_MD" | sed 's/[[:space:]]//g' | sort -u | while IFS= read -r comp; do
    [ -z "$comp" ] && continue

    INPUT_CSV="$SCRIPT_DIR/../../tests/$comp/Consolidated_Data.csv"

    if [[ ! -f "$INPUT_CSV" ]]; then
        echo "Input file not found: $INPUT_CSV, skipping $comp."
        continue
    fi

    if [[ $header_written -eq 0 ]]; then
        # Write header from the first file
        head -n 1 "$INPUT_CSV" > "$TMP_CSV"
        header_written=1
    fi

    # Append data (skip header, skip empty lines)
    tail -n +2 "$INPUT_CSV" | grep -v '^[[:space:]]*$' >> "$TMP_CSV"
done

######################################################################
# Extract coverage data from HTML reports
# 
# Previous implementation: Iterated through ALL index.html files (including
# subdirectories) and summed their "Lines" values, causing double-counting
# because parent directory stats include child directory stats.
#
# Current implementation: Reads ONLY the top-level index.html for each
# component, which contains the total coverage for that component.
# Test and mock files are already excluded during lcov/gcovr processing.
######################################################################

COMP_WISE_HTML_BASE="$SCRIPT_DIR/../comp_wise_html"

rm -f "$OUTPUT_CSV_1"
echo "Component,Total Lines Covered" > "$OUTPUT_CSV_1"

find "$COMP_WISE_HTML_BASE" -maxdepth 1 -type d -name "*_coverage_html" | while read -r comp_dir; do
    comp=$(basename "$comp_dir" | sed 's/_coverage_html$//')
    total_lines=0

    # Read the top-level index.html for the component
    # This avoids double-counting from subdirectory index.html files
    idx="$comp_dir/index.html"
    
    if [[ -f "$idx" ]]; then
        # Extract the covered lines from the top-level coverage report
        # In genhtml/gcovr HTML, the Lines row typically has: [total, covered, percentage]
        # We want the second value (covered lines), not the first (total lines)
        lines=$(awk '
            BEGIN { RS="<tr>" }
            /class="headerItem"[^>]*>Lines:/ {
                # Split by headerCovTableEntry tags to get cell values
                # After split: cells[1]=empty, cells[2]=total lines, cells[3]=covered lines, cells[4]=percentage
                n = split($0, cells, /<td[^>]*class="headerCovTableEntry"[^>]*>/)
                # Need at least 3 elements to have cells[3] (covered lines)
                if (n >= 3) {
                    # Extract second cell (covered lines) from cells[3]
                    if (match(cells[3], /([0-9]+)/, arr)) {
                        print arr[1]
                        exit
                    }
                }
            }
        ' "$idx")

        if [[ "$lines" =~ ^[0-9]+$ ]]; then
            total_lines=$lines
        fi
    fi

    echo "$comp,$total_lines" >> "$OUTPUT_CSV_1"
done

# Remove any duplicate rows by component name (just in case)
awk -F, '!a[$1]++' "$OUTPUT_CSV_1" > "${OUTPUT_CSV_1}.tmp" && mv "${OUTPUT_CSV_1}.tmp" "$OUTPUT_CSV_1"

echo "HTML parsing complete. Data written to $OUTPUT_CSV_1"
######################################################################
# Remove duplicate component rows (keep header and first occurrence)
awk -F, '!a[$1]++' "$TMP_CSV" > "$OUTPUT_CSV"
rm -f "$TMP_CSV"

echo "Consolidated data written to $OUTPUT_CSV"

######################################################################
# Merge "Total Lines Covered" from html_extract_data.csv (column B) into Consolidated_Final.csv (column H) by component name
TMP_MERGED="$SCRIPT_DIR/../Consolidated_Final_merged.csv"

awk -F, '
    NR==FNR && FNR>1 { hit[$1]=$2; next }
    FNR==1 {
        OFS=",";
        n=split($0, h, ",");
        # Ensure at least 8 columns for header, set H to "Total Lines Covered"
        for(i=n+1;i<=8;i++) h[i]="";
        h[8]="Total Lines Covered";
        out=h[1];
        for(i=2;i<=8;i++) out=out","h[i];
        for(i=9;i<=n;i++) out=out","h[i];
        print out;
        next
    }
    FNR>1 {
        OFS=",";
        n=split($0, f, ",");
        # Ensure at least 8 columns for data
        for(i=n+1;i<=8;i++) f[i]="";
        f[8]=hit[f[1]]; # Set H column to value from html_extract_data.csv
        out=f[1];
        for(i=2;i<=n;i++) out=out","f[i];
        for(i=n+1;i<=8;i++) out=out","f[i];
        print out;
    }
' "$OUTPUT_CSV_1" "$OUTPUT_CSV" > "$TMP_MERGED"

mv "$TMP_MERGED" "$OUTPUT_CSV"
sed -i '1d' "$OUTPUT_CSV"
echo "Merged Total Lines Covered from html_extract_data.csv into $OUTPUT_CSV (column H)."

#####################################################################
## Add Unit Test Coverage % in Consolidated_Final.csv using G and H columns
TMP_COVERAGE="$SCRIPT_DIR/../Consolidated_Final_with_coverage.csv"

awk -F, '
    NR==1 {
        OFS=",";
        $9="Unit Test Coverage %";
        print;
        next
    }
    NR>1 {
        OFS=",";
        g = ($7 ~ /^[0-9.]+$/) ? $7 : 0;   # G column (7th)
        h = ($8 ~ /^[0-9.]+$/) ? $8 : 0;   # H column (8th)
	g = (g == "" ? 0 : g);
        h = (h == "" ? 0 : h);
        pct = (g > 0) ? (h/g)*100 : 0;
        $9 = sprintf("%.5f", pct);
        print
    }
' "$OUTPUT_CSV" > "$TMP_COVERAGE"

mv "$TMP_COVERAGE" "$OUTPUT_CSV"

echo "Unit Test Coverage % calculated and added to $OUTPUT_CSV (column I)."

rm -rf Consolidated_Final_merged.csv
rm -rf Consolidated_Final_with_coverage.csv
###########################################################################################################
# -----------------------------------------------------------------------------
# Script to generate Component-wise_Coverage_Summary.html by merging
# Consolidated_Final.csv and coverage_summary.html
# -----------------------------------------------------------------------------
HTML_FILE="$SCRIPT_DIR/../comp_wise_html/coverage_summary.html"
OUTPUT_HTML="$SCRIPT_DIR/../Component-wise_Coverage_Summary.html"

# Extract "View Coverage" links for each component from coverage_summary.html
coverage_links=()
in_table=0
row=""
while IFS= read -r line; do
    if [[ $line =~ \<table ]]; then
        in_table=1
        continue
    fi
    if [[ $in_table -eq 1 && $line =~ \<tr ]]; then
        row="$line"
        continue
    fi
    if [[ $in_table -eq 1 && $line =~ \</tr ]]; then
        row="$row $line"
        # Skip header row
        if [[ $row =~ \<th ]]; then
            row=""
            continue
        fi
        # Extract all <td>...</td> fields
        tds=()
        while [[ $row =~ \<td[^\>]*\>(.*?)\</td\> ]]; do
            tds+=("${BASH_REMATCH[1]}")
            row=${row#*</td>}
        done
        # The last <td> should contain the link
        last_td="${tds[-1]}"
        # Extract <a ...>View Coverage</a> from the last <td>
        link=$(echo "$last_td" | grep -oE '<a [^>]+>[^<]+</a>')
        coverage_links+=("$link")
        row=""
        continue
    fi
    if [[ $in_table -eq 1 ]]; then
        row="$row $line"
    fi
    if [[ $line =~ \</table ]]; then
        in_table=0
    fi
done < "$HTML_FILE"

{
    echo "<!DOCTYPE html>"
    echo "<html><head><meta charset=\"UTF-8\"><title>Component-wise Coverage Summary</title>"
    echo "<style>
        body { font-family: Arial, sans-serif; margin: 20px; }
        .table-container { overflow-x: auto; max-width: 100vw; }
        table { border:1px solid #333; border-collapse:collapse; width:100%; max-width:100vw; table-layout:auto; }
        th,td { border:1px solid #333; padding:4px 8px; text-align:left; }
        th { background:#eee; }
        @media (max-width: 900px) {
            table, th, td { font-size: 12px; }
        }
    </style>"
    echo "</head><body>"
    echo "<h2>Component-wise Coverage Summary Table</h2>"
    echo "<div class=\"table-container\"><table>"

    # Print table header, inserting "Coverage Report" after "Unit Test Coverage %"
    IFS= read -r header < "$OUTPUT_CSV"
    IFS=',' read -ra columns <<< "$header"
    echo "<tr>"
    for i in "${!columns[@]}"; do
        echo "<th>$(echo "${columns[$i]}" | sed 's/^[ \t]*//;s/[ \t]*$//')</th>"
        # Insert after the 8th column (index 8, i.e., after "Unit Test Coverage %")
        if [[ $i -eq 8 ]]; then
            echo "<th>Coverage Report</th>"
        fi
    done
    echo "</tr>"

    # Print table rows with "View Coverage" links in the correct column
    row_idx=0
    tail -n +2 "$OUTPUT_CSV" | while IFS=',' read -ra fields; do
        echo "<tr>"
        for i in "${!fields[@]}"; do
            val=$(echo "${fields[$i]}" | sed -e 's/&/\&amp;/g' -e 's/</\&lt;/g' -e 's/>/\&gt;/g')
            echo "<td>$val</td>"
            # Insert after the 8th column (index 8)
            if [[ $i -eq 8 ]]; then
                if [[ ${coverage_links[$row_idx]+_} && -n "${coverage_links[$row_idx]}" ]]; then
                    echo "<td>${coverage_links[$row_idx]}</td>"
                else
                    echo "<td></td>"
                fi
            fi
        done
        echo "</tr>"
        ((row_idx++))
    done

    echo "</table></div>"
    echo "</body></html>"
} > "$OUTPUT_HTML"

echo "Component-wise_Coverage_Summary.html generated at $OUTPUT_HTML"

echo "===================================GCOV Generation Completed Successfully======================================="