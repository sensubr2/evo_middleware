#! /usr/bin/awk -f

# This awk program extracts compiler warnings from NDS Multi 3.4.6 build output
# and formats comma-separated-value (csv) for easy opening in Excel.
# T. Harris 1-Oct-07
# Notes:
#     1. All warnings are preceded by one or two lines of location information
#       -- need state machine to capture
#     2. Seems not to be any error or warning id. Really need to see Multi
#       compiler documentation to be sure.
# T. Harris 25-Oct-07 adjust to work with vxworks_6_1 as well
# T. Harris 25-Oct-07 also fix bad error: it was cutting off leading digit of line number!
# T. Harris 19-Feb-08 on Fusion VRM 7401 build, found another string for "extra location information"

BEGIN {

# Use default record separator as all messages are on single lines

# Mostly, field separator is a colon ':' but need space afterwards so drive letter colon doesn't disturb
FS = ": "

# Write out a header row, with "na" for errorid that's absent
print "sequence,file,line,severity,errorid, description"
errorid = "na"

#Initialize warning sequence number
sequence_num = 1

#Initialize extra information string
extra_info = ""

}

# Get the warnings records: they, and only they, contain .c or .h file names followed by a colon ":"
/\w*\.[CHch]:/ { 

# Gather up the extra location information
if (match($0, /^In file included from/) || match($0, /In function.*:/) || match($0, /At top level:/)){
    extra_info = $0
    next
}

# If there's another line of extra information, append that too
if (match($0, /from.*:/)){
    extra_info = extra_info " " $0
    next
}


# File name and line number are not separated by a colon-space (the FS), but by colon only ":"
#     and that colon must _not_ be followed by a slash because that can be part of pathname
gsub(/:\//,"~/", $1)
split ($1, file_line_pair,/:/); file = file_line_pair[1]; line = file_line_pair[2];
gsub(/~\//,":/", file)

# The rest of the fields are separated by FS
# Take extra location information and stick it on the end of the description
severity = $2
description = $3 " (" extra_info ")"

# Handle embedded quotes in description by doubling the quotes (see print-out section for handling embedded commas)
gsub(/"/,"\"\"", description)

# Now print out as comma-separated-value
# Handle embedded commas by enclosing description field in single quotes
printf "%s,%s,%s,%s,%s,\"%s\"\n", sequence_num, file, line, severity, errorid, description

# Next warning
sequence_num +=1

}
