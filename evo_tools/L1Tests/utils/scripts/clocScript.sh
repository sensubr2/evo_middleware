#!/bin/bash

# Check if a file argument is provided
if [ -z "$1" ]; then
  echo "Usage: $0 <filename>"
  exit 1
fi

file="$1"

# Check if the file exists
if [ ! -f "$file" ]; then
  echo "Error: File '$file' not found."
  exit 1
fi

# Read the file line by line
while IFS= read -r line; do
  # Process each line here. Example:
  echo "Processing line: $line"

  # You can use the $line variable as input to other commands
  # For example, if each line is a command, you could execute it:
  cloc "$line" --xml
done < "$file"

