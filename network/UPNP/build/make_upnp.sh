#!/bin/bash

##
# Example make_upnp.sh script. This one is built around UPnP.
# (c)2010 NDS Ltd
#
# Authors Sylvain MARTIENNE
##

NDS_DEBUG_DEFINES="no"
NDS_BUILD_TYPE="release_dbg"
NDS_ADDED_ARGS=""


parse_args()
{
    while [ $# -gt 0 ]; do
        case "$1" in
        "-d" | "--define")
            if [ "${2}" = "UPNP_DEBUG" ]; then
                NDS_DEBUG_DEFINES="yes"
            fi
            shift
        ;;    
        "-b" | "--buildroot")
            NDS_BUILD_ROOT="${2}"
#            echo NDS_BUILD_ROOT = $NDS_BUILD_ROOT
        ;;
        "-t" | "--buildtype")
            NDS_BUILD_TYPE="${2}"
#            echo NDS_BUILD_TYPE = $NDS_BUILD_TYPE
        ;;
        "-p" | "--platform")
            TARGET_NAME="${2}"
#            echo TARGET_NAME = $TARGET_NAME
        ;;
        esac
    shift
    done
}

parse_args $@
case `uname` in
    Linux)
        NDS_VIEW_NAME=`/opt/rational/clearcase/bin/cleartool pwv -s`
        NDS_OUTPUT_DIR="/local"
        HOST=linux;;
    *)
        NDS_VIEW_NAME=`/cygdrive/d/Program\ Files/Rational/ClearCase/bin/cleartool pwv -s`
        NDS_OUTPUT_DIR="d:/build"
        HOST=win32;;
esac
if [ "${NDS_BUILD_ROOT}" == "" ]; then
    NDS_OUTPUT_DIR=${NDS_OUTPUT_DIR}/build/${NDS_VIEW_NAME}/${NDS_BUILD_TYPE}_${TARGET_NAME}
    NDS_ADDED_ARGS=${NDS_ADDED_ARGS/%/ -b ${NDS_OUTPUT_DIR}}
#    echo ${NDS_ADDED_ARGS}
fi
if [ "${NDS_DEBUG_DEFINES}" != "yes" ]; then
    NDS_ADDED_ARGS=${NDS_ADDED_ARGS/%/ -d UPNP_DEBUG}
#    echo ${NDS_ADDED_ARGS}
fi

# NDS_ADDED_ARGS starts always with a " ".
# So, no problem to stick it to the name of the sript.
echo "sh makecomponent.sh${NDS_ADDED_ARGS} $*"
sh makecomponent.sh${NDS_ADDED_ARGS} $*
