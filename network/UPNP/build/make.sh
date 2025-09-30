#!/bin/sh

NDS_PLATFORM=$1
if [ $# -gt 1 ]; then
    NDS_OTHER_OPTIONS=`echo $*|cut -f 2- -d ' '`
    for OPTION in ${NDS_OTHER_OPTIONS}
    do
        TRY_NDS_OPTION=`echo ${OPTION}|grep 'NDS_BUILD_TYPE_upnp='|cut -f 2 -d '='`
        if [ ! -z "${TRY_NDS_OPTION}" ]; then
            NDS_BUILD_TYPE_upnp=${TRY_NDS_OPTION}
            continue
        fi
        TRY_NDS_OPTION=`echo ${OPTION}|grep 'NDS_BUILD_TYPE='|cut -f 2 -d '='`
        if [ ! -z "${TRY_NDS_OPTION}" ]; then
            NDS_BUILD_TYPE=${TRY_NDS_OPTION}
            continue
        fi
        TRY_NDS_OPTION=`echo ${OPTION}|grep 'NDS_CODE_ORIGIN='|cut -f 2 -d '='`
        if [ ! -z "${TRY_NDS_OPTION}" ]; then
            NDS_CODE_ORIGIN=${TRY_NDS_OPTION}
            continue
        fi
    done
else
    NDS_OTHER_OPTIONS=
fi
if [ -z "${NDS_BUILD_TYPE}" ]; then
    if [ -z "${NDS_BUILD_TYPE_ncm_server}" ]; then
        NDS_BUILD_TYPE_upnp=debug
#        NDS_OTHER_OPTIONS="${NDS_OTHER_OPTIONS} NDS_BUILD_TYPE_ncm_server=debug"
    fi
else
# NDS_BUILD_TYPE overwrites NDS_BUILD_TYPE_upnp
    NDS_BUILD_TYPE_upnp=${NDS_BUILD_TYPE}
fi
if [ -z "${NDS_CODE_ORIGIN}" ]; then
    NDS_OTHER_OPTIONS="${NDS_OTHER_OPTIONS} NDS_CODE_ORIGIN=TF"
fi

case `uname` in
    Linux)
        NDS_VIEW_NAME=`/opt/rational/clearcase/bin/cleartool pwv|grep "Working directory view: "|cut -f 2 -d ':'|cut -f 2 -d ' '`
        OUTDIR=/local
        HOST=linux;;
    *)
        NDS_VIEW_NAME=`/cygdrive/c/Program\ Files/Rational/ClearCase/bin/cleartool pwv|grep "Working directory view: "|cut -f 2 -d ':'|cut -f 2 -d ' '`
        OUTDIR=d:/build
        HOST=win32;;
esac
OUTDIR=${OUTDIR}/${NDS_VIEW_NAME}/${NDS_BUILD_TYPE_upnp}

make                            \
NDS_BUILD_ROOT=${OUTDIR}        \
NDS_PLATFORM=${NDS_PLATFORM}    \
NDS_BOOT_PROCESS:=upnp_tests    \
NDS_PROJECT=fusion2_upnp        \
NDS_HOST=${HOST}                \
${NDS_OTHER_OPTIONS}
