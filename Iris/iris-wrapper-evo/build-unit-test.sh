#!/bin/bash

set -e  ## make the script to abort on any failure
set -o pipefail # make any pipe subcommand fail the overall pipe status

TARGET_LIST=""
COMP=
MAKE_FLAGS=
RUN_BUILD=true
RUN_TEST=true
GEN_GCOV_REPORT=false
RUN_WITH_GDB=false
RESOLVE_DEPS=false
NO_STRIP=""
BUILD_TYPE="debug"
CURRENT_PATH=$(pwd)
TARGET=""
DEP_PLATFORM="none"

if [ `uname` = "Linux" ]; then
    DAI_HOST="linux"
else
    DAI_HOST="win32"
fi

ALL_BUILD_PROFILES_LIST="ASTRO_DMT4 ASTRO_IVP_DMT6_CENTAUR_V2_ULTRA_PRIME ASTRO_EVO_DMT5_SAM_V2 ASTRO_EVO_HD_ZAPPER_TCH_V3 SIMPLE_SCD_MODE"
DEFAULT_BUILD_PROFILE="ASTRO_DMT4"
BUILD_PROFILE_LIST=""


function usage() {
  cat <<EOF
$*
Usage: $0 [OPTIONS]
Options:
  -c   | --clean : Clean & Compile the component
  -r   | --resolve : resolve dependencies
  -nt  | --no_test : do not run test
  -nb  | --no_build : skip the build phase, just (re)run the test from the current build
  -bt  | --buildtype : build type 'debug' (default), 'release_dbg' or 'release' or 'release_probe'
         --gcov : Generate gcov code coverage report (only PC targets)
                  Note1: compiler optimization is disabled in GCOV builds regardless of 'buildtype'
                  Note2: source files are symlinked to output directory to support gcc version 4.8
         --gdb : Run the component unit test binary under gdb for easier debugging
  -bp  | --buildprofile : build profile to use (default is ${DEFAULT_BUILD_PROFILE})
                          special value 'all' will build all supported profiles

  -t   | --targets : Specify target to build/run test
            PC : LINUX_PC_X86_64BIT, LINUX_PC_32BIT

  Output Directory : output_ct_<TARGET>/<BUILD_PROFILE>/<COMPONENT_NAME>

EOF

  list_build_profiles

  exit 1
}

function list_build_profiles() {
    cat <<EOF
#######################################
### List of possible build profiles ###
#######################################
EOF
    for BUILD_PROFILE in ${ALL_BUILD_PROFILES_LIST}; do
        echo "${BUILD_PROFILE}"
    done
    echo ""
}

function export_vars_for_build_profile() {
    BUILD_PROFILE=$1

    case "$BUILD_PROFILE" in
        ASTRO_DMT4)
        export CUSTOMER="AstroDMT"
        export TARGET="aozhypb2"
        ;;

        SIMPLE_SCD_MODE)
        export CUSTOMER="test"
        export TARGET="scd-simple-mode"
        export IRIS_BUILD_PROFILE_PATH=${CURRENT_PATH}/test/projects/test/scd-simple-mode/build_profile.mk
        ;;

        ASTRO_IVP_DMT6_CENTAUR_V2_ULTRA_PRIME)
        export CUSTOMER="AstroIVP"
        export TARGET="aophysb5_IVP"
        ;;

        ASTRO_EVO_DMT5_SAM_V2)
        export CUSTOMER="AstroHDDVR"
        export TARGET="aophysb2"
        ;;

        ASTRO_EVO_HD_ZAPPER_TCH_V3)
        export CUSTOMER="AstroDMT"
        export TARGET="aoztm1"
        ;;

        esac

    echo "CUSTOMER: ${CUSTOMER}"
    echo "TARGET: ${TARGET}"
}

function targetmapping() {
    echo "Selected Target  : $TARGET_LIST"
          TARGET=$TARGET_LIST

    case "$TARGET_LIST" in
        TSKY_ZAPPER_NOVA)
        TARGET_LIST="BLD_TSKY_TECHNICOLOR_STM_ST40_LNUX_02"
        DAI_PLATFORM="BLD_TSKY_TECHNICOLOR_STM_ST40_LNUX_02"
        ;;

        TSKY_ASLAN)
        TARGET_LIST="BLD_PACE_BCM_MIPS4K_LNUX_TSKY_01"
        DAI_PLATFORM="BLD_PACE_BCM_MIPS4K_LNUX_TSKY_01"
        ;;

        ASTRO_DMT4)
        TARGET_LIST="BLD_PACE_BCM_MIPS4K_LNUX_ASTRO_02"
        DAI_PLATFORM="BLD_PACE_BCM_MIPS4K_LNUX_ASTRO_02"
        ;;

        ASTRO_IVP_DMT5_SAM_V2)
        TARGET_LIST="BLD_SAM_BCM_MIPS4K_LNUX_ASTRO_07"
        DAI_PLATFORM="BLD_SAM_BCM_MIPS4K_LNUX_ASTRO_07"
        ;;

        ASTRO_DMT6)
        TARGET_LIST="BLD_SAM_BCM_AARCH64_LNUX_ASTRO_08"
        DAI_PLATFORM="BLD_SAM_BCM_AARCH64_LNUX_ASTRO_08"
        ;;

        ASTRO_ZAPPER)
        TARGET_LIST="BLD_KAON_BCM73571_AARCH64_LNUX_ASTRO_01"
        DAI_PLATFORM="BLD_KAON_BCM73571_AARCH64_LNUX_ASTRO_01"
        ;;

        ASTRO_EVO_DMT5_SAM_V2)
        TARGET_LIST="BLD_SAM_BCM_MIPS4K_LNUX_ASTRO_05"
        DAI_PLATFORM="BLD_SAM_BCM_MIPS4K_LNUX_ASTRO_05"
        ;;

        TITAN)
        TARGET_LIST="BLD_TITAN_BCM97278_BCM7278_LNUX_01"
        DAI_PLATFORM="BLD_TITAN_BCM97278_BCM7278_LNUX_01"
        ;;

        ASTRO_EVO_DMT5_SAM_V1)
        TARGET_LIST="BLD_SAM_BCM_MIPS4K_LNUX_ASTRO_02"
        DAI_PLATFORM="BLD_SAM_BCM_MIPS4K_LNUX_ASTRO_02"
        ;;

        ASTRO_EVO_DMT5_PACE_V1)
        TARGET_LIST="BLD_PACE_BCM_MIPS4K_LNUX_ASTRO_04"
        DAI_PLATFORM="BLD_PACE_BCM_MIPS4K_LNUX_ASTRO_04"
        ;;

        ASTRO_EVO_HD_ZAPPER_SAM_V2)
        TARGET_LIST="BLD_SAM_BCM_MIPS4K_LNUX_ASTRO_04"
        DAI_PLATFORM="BLD_SAM_BCM_MIPS4K_LNUX_ASTRO_04"
        ;;

        ASTRO_EVO_HD_ZAPPER_TCH_V2)
        TARGET_LIST="BLD_TECHNICOLOR_BCM_MIPS4K_LNUX_ASTRO_02"
        DAI_PLATFORM="BLD_TECHNICOLOR_BCM_MIPS4K_LNUX_ASTRO_02"
        ;;

        ASTRO_EVO_HD_ZAPPER_SAM_V1)
        TARGET_LIST="BLD_SAM_BCM_MIPS4K_LNUX_ASTRO_03"
        DAI_PLATFORM="BLD_SAM_BCM_MIPS4K_LNUX_ASTRO_03"
        ;;

        ASTRO_EVO_HD_ZAPPER_TCH_V1)
        TARGET_LIST="BLD_TECHNICOLOR_BCM_MIPS4K_LNUX_ASTRO_01"
        DAI_PLATFORM="BLD_TECHNICOLOR_BCM_MIPS4K_LNUX_ASTRO_01"
        ;;

        ASTRO_EVO_HD_ZAPPER_TCH_V3)
        TARGET_LIST="BLD_TECHNICOLOR_MSTAR_MIPS4K_LNUX_ASTRO_01"
        DAI_PLATFORM="BLD_TECHNICOLOR_MSTAR_MIPS4K_LNUX_ASTRO_01"
        ;;

        ASTRO_EVO_HD_ZAPPER_CALDERO_V3)
        TARGET_LIST="BLD_CALDERO_MSTAR_MIPS4K_LNUX_ASTRO_01"
        DAI_PLATFORM="BLD_CALDERO_MSTAR_MIPS4K_LNUX_ASTRO_01"
        ;;

        ASTRO_EVO_HD_ZAPPER_SAM_V1_NJOY)
        TARGET_LIST="BLD_SAM_BCM_MIPS4K_LNUX_ASTRO_01"
        DAI_PLATFORM="BLD_SAM_BCM_MIPS4K_LNUX_ASTRO_01"
        DEP_PLATFORM="BLD_SAM_BCM_MIPS4K_LNUX_ASTRO_03"
        ;;

        ASTRO_IVP_HD_ZAPPER_PLUS_KAON)
        TARGET_LIST="BLD_KAON_BCM73571_AARCH64_LNUX_ASTRO_01"
        DAI_PLATFORM="BLD_KAON_BCM73571_AARCH64_LNUX_ASTRO_01"
        ;;

        ASTRO_IVP_DMT6_CENTAUR_V2_ULTRA_PRIME)
        TARGET_LIST="BLD_SAM_BCM72180_AARCH64_LNUX_ASTRO_09"
        DAI_PLATFORM="BLD_SAM_BCM72180_AARCH64_LNUX_ASTRO_09"
        ;;

        esac

    echo "ToolChain Mapping: $TARGET_LIST"
}

function resolvedeps() {
#save current path
    DAI_ROOT=${CURRENT_PATH}

    if [ ! -d "${DAI_BUILD_SYSTEM_DIR}/toolchain/${DAI_PLATFORM}" ]; then
        echo "Git cloning process for ${DAI_PLATFORM} toolchain"
        git clone -b evo_main "ssh://gerrit-bgl01.synamedia.com:29418/${DAI_PLATFORM}" "${DAI_BUILD_SYSTEM_DIR}/toolchain/${DAI_PLATFORM}"
        if [ ${DEP_PLATFORM} != "none" ]; then
            if [ ! -d "${DAI_BUILD_SYSTEM_DIR}/toolchain/${DEP_PLATFORM}" ]; then
                echo "Git cloning process for ${DEP_PLATFORM} toolchain"
                git clone -b evo_main "ssh://gerrit-bgl01.synamedia.com:29418/${DEP_PLATFORM}" "${DAI_BUILD_SYSTEM_DIR}/toolchain/${DEP_PLATFORM}"
            fi
        fi
        echo "Git cloning process completed"
    fi
}

while [ $# -gt 0 ]; do
    case "$1" in
    "-h" | "--help")
        usage
    ;;
    "-r" | "--resolve")
        RESOLVE_DEPS=true
        ;;
    "-c" | "--clean" | "-pb" | "--enable_full_parallel_build")
        MAKE_FLAGS="$1 $MAKE_FLAGS"
        CLEAN="clean"
        ;;
    "-nt" | "--no_test")
        RUN_TEST=false
        ;;
    "-nb" | "--no_build")
        RUN_BUILD=false
        ;;
    "--gcov")
        GEN_GCOV_REPORT=true
        ;;
    "--gdb")
        RUN_WITH_GDB=true
        ;;
    "-bt" | "--buildtype")
        shift
        if [ $# -gt 0 ]; then
            BUILD_TYPE="$1"
        else
            break
        fi
        ;;
    "-bp" | "--buildprofile")
        shift
        if [ $# -gt 0 ]; then
            BUILD_PROFILE="$(echo ${1})"
            if [ "all" == "${BUILD_PROFILE}" ]; then
                BUILD_PROFILE_LIST=${ALL_BUILD_PROFILES_LIST}
            else
                BUILD_PROFILE_LIST+=" ${BUILD_PROFILE}"
            fi
        else
            break
        fi
        ;;
    "-t" | "--targets")
        shift
        if [ $# -gt 0 ]; then
            TARGET_LIST="$1"
            DAI_PLATFORM="$1"
            EXPLICIT_TARGET_LIST=true
            targetmapping
        else
            break
        fi
        ;;
    *)
        usage "#### ERROR: Unknown OPTIONs => $* ####"
    ;;
    esac
    shift
done

if [ "" == "$BUILD_PROFILE_LIST" ]; then
    BUILD_PROFILE_LIST="${DEFAULT_BUILD_PROFILE}"
fi
echo ""
echo "#### INFO: Using build profiles ${BUILD_PROFILE_LIST} ####"
echo ""

# Usage: DAI_SDK_DIR COMP_NAME TARGET is_get_binary_name VAR
# is_get_binary_name is true, it will read the COMPONENT_NAME from test/makefile
# RUN_BUILD : Sets the shell variable $VAR to the relative path below DAI-SDK where a component is stored.
# EG: get_component_directory dai-sdk-daifs
# RUN_TEST : It will set the COMPONENT_NAME specified in makefile under component/test/ to run the binray
# EG: get_component_directory dai-sdk-daifs => COMPONENT_NAME=dai-sdk-daifs-test (in dai-sdk-daifs/test/makefile)

get_component_directory()
{
    local DAI_SDK_DIR="$1"
    local COMP="$2"
    local TARGET="$3"
    local is_get_binary_name="$4"
    local VAR="$5"
    local comp_dir=""
    echo "ROOT PATH:${DAI_SDK_DIR} COMPONENT:${COMP} $VAR"
    eval $VAR=
    local __result
    case "x$COMP" in
      x) echo "Usage: get_component_directory DAI_DIRECTORY COMP_NAME VAR_NAME"
         return 1
         ;;
      x*)
        __result="$(cd $DAI_SDK_DIR && find $(pwd) -iname "$COMP" -not -path "*output_ct_*" -print)"
        echo "Component Directory is Available in ${__result}"

        #ignore the component directory if its in output path,
        #and find the actual source path of given component based on .c,.h availability in directory.
        echo "Identifying Source file Path from above result"
        for comp_dir_path in ${__result}
        do
            find_c_files="$(find ${comp_dir_path} \( -iname \*.c -o -iname \*.h -o -iname \*.cpp \) | wc -l)"
            if [ $find_c_files != 0 ]; then
                echo "Identified Source File Path [${comp_dir_path}]"
                comp_dir="${comp_dir_path}"
                break
            fi
        done
        echo "Component Directory Source File Path is ${comp_dir}"

        if [ "$comp_dir" == "" -o ! -d "$comp_dir" ]; then
            echo "ERROR: Component ($COMP) not found; cannot find exactly one match for $DAI_SDK_DIR/$COMP directory."
            echo "(If component is in a non-standard location, then this shell code needs updating.)"
            return 1
        fi

        if [ ${is_get_binary_name} == true ]; then
            makefile_path="${comp_dir}/test/makefile"
            echo "Makefile Path is ${makefile_path}"
            if [ ! -f ${makefile_path} ]; then
                echo "makefile is not available under ${__result}/test, unable to identify name for image"
                return 1
            fi
            __result=`echo $(grep 'COMPONENT_NAME:=' ${makefile_path} | sed 's/^.*= //')`
            echo "Binary Name is ${__result}"
            __result="${__result%}"
        else
            __result="${comp_dir%}"
        fi
        ;;
    esac
    eval $VAR=\'$__result\'
}

process_component()
{
    BUILD_PROFILE=$1
    COMP="iris-wrapper-evo"

    echo ""
    echo "#### INFO: Processing build profile ${BUILD_PROFILE}"
    export_vars_for_build_profile "${BUILD_PROFILE}"
    echo ""

    BUILD_DIR_PATH="${TARGET_BUILD_DIR_PATH}/${BUILD_PROFILE}"
    DAI_BUILD_ROOT=${BUILD_DIR_PATH}/$COMP
    echo "$COMP: DAI_BUILD_ROOT = $DAI_BUILD_ROOT"
    mkdir -p ${DAI_BUILD_ROOT}

    if $RUN_BUILD; then

        if [ -f ${BUILD_DIR_PATH}/${COMP}_build_timings.txt ]; then
            echo "Deleting ${COMP}_build_timings.txt"
            rm -f ${BUILD_DIR_PATH}/${COMP}_build_timings.txt
        fi

        # Form up the parameters for the make command and call make
        echo Build Start `date +"%F %T,%3N"` > ${BUILD_DIR_PATH}/${COMP}_build_timings.txt

        # check if we need to clean up before the build
        if [ "${CLEAN}" != "" ] ; then
            if [ -d $DAI_BUILD_ROOT ]; then
                echo "Deleting ${DAI_BUILD_ROOT}"
                rm -rf ${DAI_BUILD_ROOT}
            fi
        fi

        echo "Component is [$COMP]"
        get_component_directory ${CURRENT_PATH} ${COMP} ${TARGET_LIST} false COMP_DIR
        if [ "$COMP_DIR" == "" ]; then
            echo "$COMP: Cannot find component $COMP; Aborting."
            exit 1
        fi

        if [ ! -d $DAI_BUILD_ROOT ]; then
            mkdir $DAI_BUILD_ROOT
        fi

        if $RESOLVE_DEPS; then
            resolvedeps
        fi

        # Export required environment variable for HW platform
        if [[ ${DAI_PLATFORM} != *"PC"* ]];then
            RUN_TEST=false
            GEN_GCOV_REPORT=false   # gcov option only supported in PC
            . ${DAI_BUILD_SYSTEM_DIR}/projects/${DAI_PLATFORM}/target.sh
        fi

        if [ -f ${BUILD_DIR_PATH}/build_${COMP}_${DAI_PLATFORM}_${BUILD_TYPE}.log ]; then
            echo "Deleting Existing Log File ${BUILD_DIR_PATH}/build_${COMP}_${DAI_PLATFORM}_${BUILD_TYPE}.log"
            rm -f ${BUILD_DIR_PATH}/build_${COMP}_${DAI_PLATFORM}_${BUILD_TYPE}.log
        fi
        COMP_TEST_DIR=${COMP_DIR}/test
        echo "COMP_DIR $COMP_DIR"

        echo "Component[$COMP] and cd $COMP_TEST_DIR"
        echo "make DAI_BUILD_ROOT:=${DAI_BUILD_ROOT} DAI_HOST:=${DAI_HOST} DAI_BUILD_TYPE=${BUILD_TYPE}"
        cd $COMP_TEST_DIR

        echo "DAI_ROOT:=${DAI_ROOT}"
        echo "DAI_COMP_ROOT:=${COMP_DIR}"
        echo "DAI_COMP_TEST_DIR:=${COMP_TEST_DIR}"
        echo "DAI_BUILD_ROOT:=${DAI_BUILD_ROOT}"
        echo "DAI_HOST:=${DAI_HOST}"
        echo "DAI_PLATFORM:=${DAI_PLATFORM}"
        echo "DAI_BUILD_TYPE:=${BUILD_TYPE}"

        if ${GEN_GCOV_REPORT}; then
            DAI_IS_GCOV_ENABLED="YES"
        else
            DAI_IS_GCOV_ENABLED="NO"
        fi
        echo "DAI_IS_GCOV_ENABLED:=${DAI_IS_GCOV_ENABLED}"

        BUILD_LOG_FILE=${BUILD_DIR_PATH}/build_${COMP}_${DAI_PLATFORM}_${BUILD_TYPE}.log

        (make \
            DAI_COMP_TEST_BUILD:=TRUE \
            DAI_ROOT:=${DAI_ROOT} \
            DAI_COMP_ROOT:=${COMP_DIR} \
            DAI_COMP_TEST_DIR:=${COMP_TEST_DIR} \
            DAI_BUILD_ROOT:=${DAI_BUILD_ROOT} \
            DAI_HOST:=${DAI_HOST} \
            DAI_PLATFORM:=${DAI_PLATFORM} \
            DAI_BUILD_TYPE:=${BUILD_TYPE} \
            DAI_IS_GCOV_ENABLED:=${DAI_IS_GCOV_ENABLED} \
            2>&1 | tee ${BUILD_LOG_FILE})

        if [ $? == 0 ]; then
            echo Build End `date +"%F %T,%3N"` >> ${BUILD_DIR_PATH}/${COMP}_build_timings.txt
            echo "################ BUILD PASSED ##################"
        else
            echo "ERROR: ################ BUILD FAILED ################"
            exit 1
        fi

        # Filter compiler warnings only from component to a separate file and print summary
        # Since we treat warnings as errors in PC targets, this is only useful for HW targets
        COMPILER_WARNING_LOG_FILE=${BUILD_DIR_PATH}/${COMP}-warnings.log
        COMP_SRC_DIR="${COMP_DIR}/src"

        # Note: '|| test $? = 1' is to ignore exit status 1 from grep which means
        # no lines matched the pattern (no warnings).
        awk -v START_PATTERN="make.*[1].*Entering directory.*${COMP_SRC_DIR}" -v END_PATTERN="make.*[1].*Leaving directory.*${COMP_SRC_DIR}" '$0~START_PATTERN,$0~END_PATTERN' ${BUILD_LOG_FILE} | { grep -E 'warning:|error:' || test $? = 1; } > ${COMPILER_WARNING_LOG_FILE}

        echo ""
        echo "Component Directory: ${COMP_SRC_DIR}"
        echo "Total Compiler Warnings from ${COMP}: $(wc -l < ${COMPILER_WARNING_LOG_FILE})"
        echo "Compiler Warnings from ${COMP}: ${COMPILER_WARNING_LOG_FILE}"
        echo ""

    fi

    if $RUN_TEST; then
        echo "################ TEST STARTED ##################"
        if [ ! -d $DAI_BUILD_ROOT ]; then
            echo "ERROR: ################ BUILD DIRECTORY [${DAI_BUILD_ROOT}] NOT AVAILABKE ################"
            exit 1
        fi

        if [ -f ${BUILD_DIR_PATH}/${COMP}_test_timings.txt ]; then
            echo "Deleting ${COMP}_build_timings.txt"
            rm -f ${BUILD_DIR_PATH}/${COMP}_test_timings.txt
        fi

        # Get the binray name to execute it
        get_component_directory ${CURRENT_PATH} ${COMP} ${TARGET_LIST} true COMP_BINARY_NAME

        if [ "$COMP_BINARY_NAME" == "" ]; then
            echo "ERROR- $COMP: Cannot find Binary for $COMP; Aborting."
            exit 1
        fi

        echo "Entering into Build Directory ${DAI_BUILD_ROOT}"
        cd ${DAI_BUILD_ROOT}
        if [ "${COMP_BINARY_NAME}" != "" ]; then

            if [ -f ${COMP_BINARY_NAME} ]; then
                ulimit -c unlimited
                echo Test Start `date +"%F %T,%3N"` >> ${BUILD_DIR_PATH}/${COMP}_test_timings.txt
                if ${RUN_WITH_GDB}; then
                    gdb --ex=run -ex=quit ./${COMP_BINARY_NAME}
                else
                    ./${COMP_BINARY_NAME}
                fi
                echo Test End `date +"%F %T,%3N"` >> ${BUILD_DIR_PATH}/${COMP}_test_timings.txt
                echo "################ TEST COMPLETED ################"

                if ${GEN_GCOV_REPORT}; then
                    echo "##### Generating GCOV Code Coverage Report #####"
                    ${DAI_ROOT}/scripts/generate-gcov-report.sh --build-dir ${BUILD_DIR_PATH}/${COMP}/components --output-dir ${BUILD_DIR_PATH}/${COMP}/gcov-report
                fi
            else
                echo "ERROR: ################ BINARY FILE IS NOT PRESENT in ${DAI_BUILD_ROOT} ################"
            fi
        else
            echo "ERROR: ################ UNABLE IDENTIFY EXE FILE NAME IN ${COMP}/test/makefile ################"
            exit 1
        fi
    fi
}


if [ "" == "$TARGET_LIST" ]; then
    usage "####ERROR: Missing Target Name####"
fi

#save current path
DAI_ROOT=${CURRENT_PATH}
DAI_BUILD_SYSTEM_DIR=${DAI_ROOT}/build/pc/build_system

if [ "${IRIS_CLIENT_PLUGIN_ARCH}" == "used" ]; then
    echo "Checking if required artifact dependencies are present ..."
    ${DAI_ROOT}/scripts/check-deps.sh
fi

TARGET_BUILD_DIR_PATH="$CURRENT_PATH/output_ct_${TARGET_LIST}"
mkdir -p ${TARGET_BUILD_DIR_PATH}

NUM_BUILD_PROFILES=$(echo $BUILD_PROFILE_LIST | wc -w)
if [ "${NUM_BUILD_PROFILES}" == "1" ]; then
    process_component $BUILD_PROFILE_LIST
else
    pid_idx=0
    for BUILD_PROFILE in $BUILD_PROFILE_LIST; do
    {
        process_component ${BUILD_PROFILE} > ${TARGET_BUILD_DIR_PATH}/${BUILD_PROFILE}.log 2>&1 &
        pids[${pid_idx}]=$!
        pid_idx=$((pid_idx+1))
    }
    done

    # wait for all pids
    num_pids=${pid_idx}
    pid_idx=0
    ANY_FAILED=false
    for BUILD_PROFILE in $BUILD_PROFILE_LIST; do
        echo "------------------------------------------------------"
        echo "Build Profile: ${BUILD_PROFILE}"
        echo "------------------------------------------------------"
        echo "Waiting for build and run to complete ..."
        EXIT_CODE=0
        wait ${pids[${pid_idx}]} || EXIT_CODE=$?
        if [ "${EXIT_CODE}" = "0" ]; then
            echo "Result: SUCCESS"
        else
            echo "Result: FAIL - ${EXIT_CODE}"
            ANY_FAILED=true
        fi
        echo "OutputLog: ${TARGET_BUILD_DIR_PATH}/${BUILD_PROFILE}.log"
        echo "------------------------------------------------------"
        echo ""
        pid_idx=$((pid_idx+1))
    done

    if [ "${ANY_FAILED}" = true ]; then
        exit 1
    fi
fi

