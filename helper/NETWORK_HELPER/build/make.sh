#!/bin/sh

NDS_PLATFORM=$1
if [ $# -gt 1 ]; then
    NDS_OTHER_OPTIONS=`echo $*|cut -f 2- -d ' '`
    for OPTION in ${NDS_OTHER_OPTIONS}
    do
        TRY_NDS_OPTION=`echo ${OPTION}|grep 'NDS_BUILD_TYPE='|cut -f 2 -d '='`
        if [ ! -z "${TRY_NDS_OPTION}" ]; then
            NDS_BUILD_TYPE=${TRY_NDS_OPTION}
        else
            TRY_NDS_OPTION=`echo ${OPTION}|grep 'NDS_OS_BUILD_TYPE='|cut -f 2 -d '='`
            if [ ! -z "${TRY_NDS_OPTION}" ]; then
                NDS_OS_BUILD_TYPE=${TRY_NDS_OPTION}
# Ignore the NDS_BUILD_TYPE_network_helper_api
                break
            else
                TRY_NDS_OPTION=`echo ${OPTION}|grep 'NDS_BUILD_TYPE_network_helper_api='|cut -f 2 -d '='`
                if [ ! -z "${TRY_NDS_OPTION}" ]; then
                    NDS_BUILD_TYPE_network_helper_api=${TRY_NDS_OPTION}
                else
                    TRY_NDS_OPTION=`echo ${OPTION}|grep 'NDS_BUILD_TYPE_network_osi_utilities_api='|cut -f 2 -d '='`
                    if [ ! -z "${TRY_NDS_OPTION}" ]; then
                        NDS_BUILD_TYPE_network_osi_utilities_api=${TRY_NDS_OPTION}
                    fi
                fi
            fi
        fi
    done
else
    NDS_OTHER_OPTIONS=
fi
if [ -z "${NDS_BUILD_TYPE}" ]; then
    if [ -z "${NDS_OS_BUILD_TYPE}" ]; then
        if [ -z "${NDS_BUILD_TYPE_network_helper_api}" ]; then
            NDS_BUILD_TYPE_network_helper_api=debug
            NDS_BUILD_TYPE_network_osi_utilities_api=debug
#           NDS_OTHER_OPTIONS="${NDS_OTHER_OPTIONS} NDS_BUILD_TYPE_network_helper_api=debug"
        fi
    else
        NDS_BUILD_TYPE_network_helper_api=${NDS_OS_BUILD_TYPE}
        NDS_BUILD_TYPE_network_osi_utilities_api=${NDS_OS_BUILD_TYPE}
    fi
else
    NDS_BUILD_TYPE_network_helper_api=${NDS_BUILD_TYPE}
    NDS_BUILD_TYPE_network_osi_utilities_api=${NDS_BUILD_TYPE}
fi

case `uname` in
    Linux)
        NDS_VIEW_NAME=`/opt/rational/clearcase/bin/cleartool pwv|grep "Working directory view: "|cut -f 2 -d ':'|cut -f 2 -d ' '`
        OUTDIR=$PWD
        HOST=linux;;
    *)
        NDS_VIEW_NAME=`/cygdrive/d/Program\ Files/Rational/ClearCase/bin/cleartool pwv|grep "Working directory view: "|cut -f 2 -d ':'|cut -f 2 -d ' '`
        OUTDIR=d:/build
        HOST=win32;;
esac
OUTDIR=${OUTDIR}/NETWORK_HELPER/${NDS_VIEW_NAME}/${NDS_BUILD_TYPE_network_helper_api}

sh make_platform.sh             \
NDS_BUILD_ROOT=${OUTDIR}        \
NDS_PLATFORM=${NDS_PLATFORM}    \
NDS_HOST=${HOST}                \
NDS_BUILD_TYPE_network_helper_api=${NDS_BUILD_TYPE_network_helper_api} \
NDS_BUILD_TYPE_network_osi_utilities_api=${NDS_BUILD_TYPE_network_osi_utilities_api} \
${NDS_OTHER_OPTIONS}
