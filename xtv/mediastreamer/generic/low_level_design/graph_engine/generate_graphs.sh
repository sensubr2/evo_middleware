#!/bin/bash


#work out base directory to work at .../vobs/CMS_MEDIA_SERVICES/Media_Streamer/generic
ERROR=0
SCRIPT_PATH="`readlink -fsn $0 `" &&
SCRIPT_DIRNAME="`dirname ${SCRIPT_PATH}`" &&
GENERIC_DIR="`readlink -fsn ${SCRIPT_DIRNAME}/../../`" &&
GRAPHS_XML="${GENERIC_DIR}/low_level_design/graph_engine/GRAPHS.XML" &&
GRAPHS_H="${GENERIC_DIR}/inc/graphs.h" &&
GRAPHS_C="${GENERIC_DIR}/src/graphs.c" &&
GRAPHS_DEFINITIONS_H="${GENERIC_DIR}/inc/graphs_definitions.h" &&
GRAPH_ENGINE_CODE_GEN_C="${GENERIC_DIR}/tools/graph_engine_code_gen/src/graph_engine_code_gen.c" &&
GRAPH_ENGINE_CODE_GEN_BINARY="${GENERIC_DIR}/tools/graph_engine_code_gen/src/graph_engine_code_gen" &&
COMPONENT_NAME="MS" ||
ERROR=1

if [ $ERROR -ne 0 ] ; then
    echo "error: an error occurred while working out files and directories names."
    exit ${ERROR} # exit if any previous error
fi

print_usage()
{
    echo ""
    echo "Usage:"
    echo "    $0 [--help]"
    echo ""
    echo "This script will manage Media Streamer graphs code generation. It is the equivalent for linux of generate_graphs.bat. It does not require any input parameters."
    echo "It will read the graphs from the XML file below:"
    echo "    ${GRAPHS_XML}"
    echo ""
    echo "It will handle checking out the files below:"
    echo "    ${GRAPHS_H}"
    echo "    ${GRAPHS_C}"
    echo "    ${GRAPHS_DEFINITIONS_H}"
    echo ""
    echo "The user will need to check-in those files if satisfied with the code that was generated."
    echo ""
    echo "Options: "
    echo "    --help           -Shows this message."
    echo ""
}


# Argument parsing
if [ $# -gt 1 ] ; then
    echo ""
    echo "error: wrong command line."
    ERROR=2
elif [ "${1}" == '--help' ] ; then
    print_usage
    exit 0
else
    # all OK
    ERROR=0
fi

# exit if error
if [ $ERROR -ne 0 ] ; then
    print_usage
    exit ${ERROR}
fi


# compile code generation tool (maximum debug info)
gcc -ggdb3  ${GRAPH_ENGINE_CODE_GEN_C} -o ${GRAPH_ENGINE_CODE_GEN_BINARY}
if [ $? -ne 0 ] ; then
    echo "error: an error occurred while compiling ${GRAPH_ENGINE_CODE_GEN_C}"
    ERROR=3
    exit ${ERROR}
fi

# Run a simple quick git command that will not return anything if outside a git
# Note that the error output is routed to null to avoid alarming the caller if
# it fails.
if [ -z `git rev-parse --show-toplevel 2>>/dev/null` ] ; then
# outside a git - assume clearcase and check-out the files
    cleartool co -nc ${GRAPHS_H} ${GRAPHS_C} ${GRAPHS_DEFINITIONS_H}
    if [ $? -ne 0 ] ; then
        echo "error: an error occurred while checking out code files. They may or may not be all checked out. See --help."
        ERROR=4
        exit ${ERROR}
    fi
else
# in a git - just make the files writeable to test that they exist and there will be no issues later
    echo "in a git - just setting files as writeable"
    chmod -v +w ${GRAPHS_H} ${GRAPHS_C} ${GRAPHS_DEFINITIONS_H}
    if [ $? -ne 0 ] ; then
        echo "error: an error occurred while making files writeable"
        ERROR=5
        exit ${ERROR}
    fi
fi

# executing code generator
 ulimit -c unlimited &&
 ${GRAPH_ENGINE_CODE_GEN_BINARY} ${COMPONENT_NAME} ${GRAPHS_XML} ${GRAPHS_H} ${GRAPHS_C} ${GRAPHS_DEFINITIONS_H}

if [ $? -ne 0 ] ; then
    echo "error: an error occurred while generating the code. Notice that code files may be checked out. See --help."
    ERROR=6
    exit ${ERROR}
else
    # all ok - files check-in is left to the user
    echo "Code was generated successfully. Remember to check-in the files below when tested:"
    echo "    ${GRAPHS_H}"
    echo "    ${GRAPHS_C}"
    echo "    ${GRAPHS_DEFINITIONS_H}"
    ERROR=0
    exit ${ERROR}
fi


