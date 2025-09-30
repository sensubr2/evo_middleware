#! /bin/bash

##
# Based on example makecomponent.sh script (@@/main/BUILD_TOOLS_MAIN_Int/2)
# (c)2011 NDS Ltd
#
# Authors Steve Williams & Rob Webb
##

# defaults for items that will not change for this component
NDS_BUILD_TYPE="release_dbg"

# Load common make settings
source makesettings.sh

# Default the build root in case anyone forgets it
if [ `uname` != "Linux" ]; then
    NDS_BUILD_ROOT="/cygdrive/w/buildroot/ums"
else
    NDS_BUILD_ROOT=`pwd`/buildroot/ums
fi

#
# PLATFORM CONFIGS
# Params here are build_name, platform name, target args, vgv project, configuration profile, MW project
# In this place you can define your own targets or override the existing if they are different from the
# generic ones (eg, special args are needed for a target, configuration profile is a specific one, etc...)
# All generic targets are handled by the build system in the $(NDS_ROOT)/targets.sh script.
#
# PLEASE UPDATE THE FOLLOWING AND UNCOMMENT ONLY IF NECESSARY
#TARGET_PLATFORMS=(skpd-sbs0102 NDS_INTEL_X86_WIN_STBS_02 " " darwin default_STBS BSKYB_HD_PVR
#                  fupv-pac0302 FUSION_PACE865_BCM7335_LNUX_01 " " gpvr default_7335  PRODUCT_DVB_MH_HD_PVR)
TARGET_LINE_LENGTH=6

#
# Check which platform we're being told to build for
#
get_target_platform()
{
    for elem in $(seq 0 $((${#TARGET_PLATFORMS[@]} - 1))) ; do

        if [ "${TARGET_PLATFORMS[$elem]}" = "${TARGET_NAME}" ] ; then
            NDS_PLATFORM=${TARGET_PLATFORMS[$((elem+1))]}
            TARGET_ARGS=${TARGET_PLATFORMS[$((elem+2))]}
            VGV_ARGS=${TARGET_PLATFORMS[$((elem+3))]}
            CONFIG_PROFILE=${CONFIG_PROFILE/%/ ${TARGET_PLATFORMS[$((elem+4))]}}
            MW_PROJ=${TARGET_PLATFORMS[$((elem+5))]}
        fi

    done
    # Check in the list of targets defined by the generic build system
    if [ -z "${NDS_PLATFORM}" ] ; then
        if [ -e targets.sh ] ; then
            source targets.sh
        else
            echo "To get all the existing targets,"
            echo "Please create a symlink to BUILD_SYSTEM/COMMON_MAKEFILES/targets.sh in your build directory"
        fi
    fi

    if [ -z "${NDS_PLATFORM}" ] ; then
        echo "Unknown target ${TARGET_NAME}"
        exit -1
    fi
}


#
# Usage
#
usage()
{
    echo "makecomponent.sh - build component script"
    echo ""
    echo "Parameters :-"
    echo "    --buildroot (-b) <buildroot>: Specify buildroot (default to $NDS_BUILD_ROOT)"
    echo "    --clean (-c) : cleans the build"
    echo "    --gcov (-g) : add GCOV to the build (Linux only)"
    echo "    --lint (-l) : add LINT to the build"
    echo "    --klocwork (-k)[=KW_PROFILE] : Run Klocwork on the build, default profile is MISRA"
    echo "    --kwf=<FILENAME> : Klocwork options file"
    echo "    --define (-d) <defines> : add <defines> to the build line"
    echo "    --platform (-p) : specify the platform. Mandatory unless using -i"
    echo "    --buildtype (-t) <type> : override build type"
    echo "    --extra (-e) \"extra options\" : add any other option to your build"
    echo "    --help (-h) :  show this help"
    echo ""
    PLATFORM_LINE="Available user platforms :-"
    elem3=0

    while [ $elem3 -le $((${#TARGET_PLATFORMS[@]} - 1)) ] ; do
        TARGET=( ${TARGET_PLATFORMS[$elem3]} ${TARGETS[@]} )
        PLATFORM_LINE="$PLATFORM_LINE $TARGET"
        elem3=$(($elem3+${TARGET_LINE_LENGTH}))
    done
    echo "$PLATFORM_LINE"
    if [ -e targets.sh ]; then
      source targets.sh
      PLATFORM_LINE="Available generic platforms :-"
      elem3=0
      while [ $elem3 -le $((${#NDS_TARGET_PLATFORMS[@]} - 1)) ] ; do
        TARGET=( ${NDS_TARGET_PLATFORMS[$elem3]} ${TARGETS[@]} )
        PLATFORM_LINE="$PLATFORM_LINE $TARGET"
        elem3=$(($elem3+${TARGET_LINE_LENGTH}))
      done
      echo "$PLATFORM_LINE"
    fi
    exit 0
}

#
# Get the command line parameters
#
EXTRA=""
RUN_KW=0
while [ $# -gt 0 ]; do
    case "$1" in
    "-c" | "--clean")
        CLEAN="clean"
    ;;
    "-g" | "--gcov")
        if [ `uname` == "Linux" ]; then
           PLATFORM_ARGS="${PLATFORM_ARGS} ${GCOV_STRING}"
        fi
    ;;

    # klocwork may be misspelt as klockwork
    "-k" | "--klocwork" | "--klockwork")
        RUN_KW=1
        KW_PROFILE="MISRA"
        shift
    ;;
    "-k="* | "--klocwork="* | "--klockwork="*)
        RUN_KW=1
        KW_PROFILE=`echo $1|cut -d "=" -f2`
    ;;
    "-kwf" | "--klocwork-file" | "--klockwork-file")
        KW_CONFIG="${2}"
        shift
    ;;
    "-l" | "--lint")
        LINT_STRING="NDS_LINT:=xml"
        PLATFORM_ARGS="${PLATFORM_ARGS} ${LINT_STRING}"
    ;;
    "-d" | "--define")
        # Insert the new define at the end of the string
        NDS_DEFINES="${NDS_DEFINES} NDS_DEFINES+=\"${2}\""
        shift
    ;;
    "-b" | "--buildroot")
        NDS_BUILD_ROOT="${2}"
        shift
        echo NDS_BUILD_ROOT = $NDS_BUILD_ROOT
    ;;
    "-t" | "--buildtype")
        NDS_BUILD_TYPE="${2}"
        shift
        echo NDS_BUILD_TYPE = $NDS_BUILD_TYPE
    ;;
    "-p" | "--platform")
        TARGET_NAME="${2}"
        shift
        echo TARGET_NAME = $TARGET_NAME
    ;;
    "-h" | "--help")
        usage
    ;;
    "-e" | "--extra")
        EXTRA="${2}"
        shift
    ;;
    esac
    shift
done

if [ ${RUN_KW} -eq 1 ] ; then
  # Append KW arguments to PLATFORM_ARGS
  KW_STRING="NDS_KW=UMS NDS_KW_OUT:=xml NDS_KW_PROFILE=${KW_PROFILE} NDS_KW_CONFIG=${KW_CONFIG} NDS_TARGET_NAME:=${TARGET_NAME}"
  PLATFORM_ARGS="${PLATFORM_ARGS} ${KW_STRING}"
fi

# from the target name we got from the command line, work out all the
# other parameters we need for this build such as the VGV project, the config
# profile etc
get_target_platform

# check if we need to clean up before the build
if [ "${CLEAN}" != "" ] ; then
   rm -rf ${NDS_BUILD_ROOT}
fi

# Form up the parameters for the make command and call make
echo Start `date` > build_timings.txt

CMD="make NDS_BUILD_ROOT:=${NDS_BUILD_ROOT} \
     NDS_PLATFORM:=${NDS_PLATFORM} \
     NDS_BUILD_PROJECT:=${NDS_BUILD_PROJECT} \
     ${TARGET_ARGS} ${PLATFORM_ARGS} \
     ${NDS_DEFINES} \
     NDS_BUILD_TYPE=${NDS_BUILD_TYPE} \
     NDS_VGV_PROJECT:=${VGV_ARGS} \
     NDS_MW_PROJECT:=${MW_PROJ} \
     ${EXTRA}"

# When using the STBS platform, turn on the SHORT_INCLUDE_PATH setting
# to avoid command line length issues.
if [ ${NDS_PLATFORM/%[0-9][0-9]/} = "NDS_INTEL_X86_WIN_STBS_" ] ; then
  CMD="${CMD} NDS_USE_SHORT_INCLUDE_PATH:=YES"
fi

echo "${CMD}"
eval ${CMD}

if [ $? -eq 0 ] ; then
    BUILD_FAILED=0
else
    BUILD_FAILED=1
fi
echo End `date` >> build_timings.txt

exit ${BUILD_FAILED}
