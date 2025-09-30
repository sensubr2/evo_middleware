#!/bin/bash
set -e

DAI_SDK_ROOT=$(pwd)

LCOV=lcov
GENHTML=genhtml


function echo_red() {
  printf "\033[0;31m" # Red font
  printf "$*"         # Text to print
  printf "\033[0m"    # Back to normal color
}

function usage() {
  echo_red "$*"
  cat <<EOF

Usage: `basename $0` --build-dir <build-output-directory> --test-dir <test-output-directory>
  Example: `basename $0` --build-dir output_ct_LINUX_PC_X86_64BIT/dai-sdk-asdm/components --test-dir output_ct_LINUX_PC_X86_64BIT/dai-sdk-asdm/gcov-report
  Options:
    -b | --build-dir     Path to the build output directory ( ie: output_ct_LINUX_PC_X86_64BIT/dai-sdk-asdm/components )
    -o | --output-dir    Path to the output directory ( ie: output_ct_LINUX_PC_X86_64BIT/dai-sdk-asdm/gcov-report )
    -h | --help          Dislay this message

EOF
}


#
# Parse arguments
#
while [ $# -gt 0 ]
do
    case "$1" in
        --build-dir|-b)
            BUILD_OUTPUT_DIR="$2"
            shift
            ;;
        --output-dir|-o)
            OUTPUT_DIR="$2"
            shift
            ;;
        --help|-h)
            usage
            exit 0
            ;;
        *)
            usage "Unknown option $1"
            exit 1
            ;;
    esac
    shift
done


#
# Require --build-dir
#
if [ -z "$BUILD_OUTPUT_DIR" ];
then
    usage "Missing parameter - specify --build-dir"
    exit 1
fi

if ! [ -z "$BUILD_OUTPUT_DIR" ]; then
  if ! [ -d "$BUILD_OUTPUT_DIR" ]; then
    usage "Invalid parameter - build output directory is not a directory or path is invalid"
    exit 1
  fi
fi

#
# Require --output-dir
#
if [ -z "$OUTPUT_DIR" ]; then
    usage "Missing parameter - specify test output directory (--output-dir)"
    exit 1
fi

# Convert to absolute path
BUILD_OUTPUT_DIR=$(readlink -f $(dirname ${BUILD_OUTPUT_DIR}))/$(basename ${BUILD_OUTPUT_DIR})
OUTPUT_DIR=$(readlink -f $(dirname ${OUTPUT_DIR}))/$(basename ${OUTPUT_DIR})

LCOV_TRACEFILE=${OUTPUT_DIR}/lcov-tracefile.info
GCOV_TOOL=gcov
GENHTML_REPORT_DIR=${OUTPUT_DIR}/genhtml-report

#
# Prepare output directory
#
rm -rf ${OUTPUT_DIR}
mkdir -p ${OUTPUT_DIR}

#
# Generate TRACEFILE
#
echo "+++ Using lcov to generate tracefile"
$LCOV -c -f --gcov-tool ${GCOV_TOOL} --directory ${BUILD_OUTPUT_DIR} --output-file ${LCOV_TRACEFILE}

#
# Generate HTML
#
echo "+++ Using genhtml to generate HTML report"
$GENHTML ${LCOV_TRACEFILE} --output-directory ${GENHTML_REPORT_DIR} --prefix ${BUILD_OUTPUT_DIR} --ignore-errors source --show-details

#
# Print some infos, so users know where to find results.
#
echo "#####################################################################################"
echo "## GCOV based Code Coverage Report generated                                        #"
echo "#####################################################################################"

echo "#####################################################################################"
echo "## tracefile: ${LCOV_TRACEFILE}"
echo "## html: ${GENHTML_REPORT_DIR}/index.html"
echo "#####################################################################################"

