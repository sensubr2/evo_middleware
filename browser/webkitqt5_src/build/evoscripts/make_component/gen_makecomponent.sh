#! /bin/bash

#############################################################################################################
# All the generic targets that may be used when running makecomponent.sh are now listed in projects/evolution2/Targets.ini
#############################################################################################################

TARGET_LINE_LENGTH=7

#############################################################################################################
# Here are defined all the generic targets and build types that will be built
# when using the -a or --all option if not already defined in the makecomponent.sh script
#############################################################################################################
if [ -z "${all_build_types}" ]; then
    all_build_types='debug release_dbg release'
fi

if [ -z "${all_targets}" ]; then
    all_targets='fupd-pac0302
              	 fupv-pac0302
                 fug1-sam0601'
fi

#############################################################################################################
#
#############################################################################################################
get_value()
{
    _ini_file=$1
    _section="$2"
    _keyword="$3"
    _value_name="$4"
    # The 7401 version of sed doesn't support \t and \r so use tr instead
    _line=`tr -d '\r' < $_ini_file |
           tr -d '\t' |
           sed -e 's/^[ ][ ]*//
                   s/[ ][ ]*$//' |
           awk '/^#/ {next}
                /\[.*\]/ {section=$1}
                (section != "['$_section']") {next}
                {printf("%s\n",$0)}' |
           grep "$_keyword[ ]*="`

    _value=`echo $_line | sed "s/${_keyword}[ ]*=[ ]*//"`

    eval "$_value_name=\"$_value\""
}
#############################################################################################################
# Check which platform we're being told to build for
#############################################################################################################
get_target_platform()
{
	if [ "xx" = "x${TARGET_VARIANT}x" ] ; then
        TARGET_VARIANT=0
        variant_suffix=
    else
	if [ "x0x" = "x${TARGET_VARIANT}x" ] ; then
	    variant_suffix=
	else
        variant_suffix="_${TARGET_VARIANT}"
    fi
    fi

    for elem in $(seq 0 $((${#TARGET_PLATFORMS[@]} - 1))) ; do
        if [ "${TARGET_PLATFORMS[$elem]}" = "${TARGET_NAME}" ] ; then
            if [ "${TARGET_PLATFORMS[$((elem+1))]}" = "${TARGET_VARIANT}" ]; then
                NDS_PLATFORM=${TARGET_PLATFORMS[$((elem+2))]}
                TARGET_ARGS=${TARGET_PLATFORMS[$((elem+3))]}
                VGV_ARGS=${TARGET_PLATFORMS[$((elem+4))]}
                if [ "${CONFIG_PROFILE}" = "" ]; then
                    CONFIG_PROFILE=${TARGET_PLATFORMS[$((elem+5))]}
                else
                    CONFIG_PROFILE=${CONFIG_PROFILE/%/ ${TARGET_PLATFORMS[$((elem+5))]}}
                fi
                NDS_MW_PROJECT=${TARGET_PLATFORMS[$((elem+6))]}
            fi
        fi
    done
    # Check in the list of targets defined by the generic build system
    if [ "xx" = "x${NDS_PLATFORM}x" ] ; then
        get_value ${targets_ini_file} "target:${TARGET_NAME}" "NDS_MW_PROJECT" "NDS_MW_PROJECT"
        get_value ${targets_ini_file} "target:${TARGET_NAME}" "MOR_DRIVER_VOB" "MOR_DRIVER_VOB"
        get_value ${targets_ini_file} "target:${TARGET_NAME}" "NDS_PLATFORM" "NDS_PLATFORM"
    fi

    if [ "xx" = "x${NDS_PLATFORM}x" ] ; then
        if [ "${TARGET_VARIANT}" != "0" ] ; then
            VARIANT_TEXT="with variant ${TARGET_VARIANT}"
        fi
        echo "Unknown target ${TARGET_NAME} ${VARIANT_TEXT}"
        exit 1
    fi
}

#############################################################################################################
# This function is used to display all available targets when using -i or --interactive option.
#############################################################################################################
print_target()
{
    PLATFORM_LINE="User available platforms :-"
    elem3=0
    while [ $elem3 -le $((${#TARGET_PLATFORMS[@]} - 1)) ] ; do
        TARGET=( ${TARGET_PLATFORMS[$elem3]} ${TARGETS[@]} )
        PLATFORM_LINE="$PLATFORM_LINE $TARGET"
        elem3=$(($elem3+${TARGET_LINE_LENGTH}))
    done
    echo "$PLATFORM_LINE"
    PLATFORM_LINE="Generic available platforms :-"
    PLATFORM_LIST=`cat ${targets_ini_file} |grep '^\[target:'|sed -e 's/\[target:\(.*\)\]/\1/'|sed ':a;N;$!ba;s/\n/ /g'`
    echo "$PLATFORM_LINE $PLATFORM_LIST"
}

#############################################################################################################
# If no specific GCOV argument is defined, set GCOV to be run on all
# libraries in the src directory
#############################################################################################################
get_gcov_args()
{
    for i in `find ../src -name makefile ${follow}|xargs grep ^COMPONENT_NAME|tr -d '\r'|sed 's/.*COMPONENT_NAME\s*:=\s*//'|cut -d " " -f 1`
    do
        if [ "xx" = "x${NDS_GCOV_STRING}x" ] ; then
            NDS_GCOV_STRING=NDS_GCOV_$i\=YES
        else
            NDS_GCOV_STRING=${NDS_GCOV_STRING/%/ NDS_GCOV_$i\=YES}
        fi
    done
}

#############################################################################################################
# If no specific LINT argument is defined, set LINT to be run on all
# libraries in the src directory and processes in the test directory
#############################################################################################################
get_kw_args()
{
    if [ "xx" = "x${NDS_KW}x" ] ; then
        NDS_KW=`pwd -L`
    fi
    if [ "xx" = "x${NDS_KW_STRING}x" ] ; then
        NDS_KW_STRING=NDS_KW\=$NDS_KW
    fi
}

#############################################################################################################
# If no specific LINT argument is defined, set LINT to be run on all
# libraries in the src directory and processes in the test directory
#############################################################################################################
get_lint_args()
{
    for i in `find ../src -name makefile ${follow}|xargs grep ^COMPONENT_NAME|tr -d '\r'|sed 's/.*COMPONENT_NAME\s*:=\s*//'|cut -d " " -f 1`
    do
        if [ "xx" = "x${NDS_LINT_STRING}x" ] ; then
            NDS_LINT_STRING=NDS_LINT_$i\=$LINT_OUT
        else
            NDS_LINT_STRING=${NDS_LINT_STRING/%/ NDS_LINT_$i\=$LINT_OUT}
        fi
    done
    for i in `find ../test -name makefile |xargs grep ^COMPONENT_NAME|tr -d '\r'|sed 's/.*COMPONENT_NAME\s*:=\s*//'|cut -d " " -f 1`
    do
        NDS_LINT_STRING=${NDS_LINT_STRING/%/ NDS_LINT_$i\=$LINT_OUT}
    done
}

#############################################################################################################
# If lint is set, display lint results
#############################################################################################################
display_lint()
{
    if [ "xml" = "${LINT_OUT}" ] ; then
        echo "**********************************************************"
        echo "Lint and Misra counts:"
        scripts/make_component/parselint.pl $NDS_BUILD_ROOT/lint ../src
        for elem in $LINT_SUB_COMPS ; do
            if [ -d "../src/$elem" ]; then
                echo '---------------------------------------------'
                echo $elem :
                echo '---------------------------------------------'
                scripts/make_component/parselint.pl $NDS_BUILD_ROOT/lint ../src/$elem
            fi
        done
        echo "**********************************************************"
        echo
    else
        echo "**********************************************************"
        echo "lint and misra counts display is only available when using xml lint output"
        echo "**********************************************************"
        echo
    fi
}

#############################################################################################################
# With the -i or --interactive option, enable the user to choose which platform to use in a list
# The list is made of the generic taregts defined in this script as well as the targets defined
# in the makecomponent.sh script
#############################################################################################################
run_interactive()
{
    elem1=0
    elem2=0

    while [ $elem1 -le $((${#TARGET_PLATFORMS[@]} - 1)) ] ; do
        TARGET_IDS=( "${TARGET_PLATFORMS[$elem1]}_v${TARGET_PLATFORMS[$elem1+1]}_(user)" ${TARGET_IDS[@]} )
        elem1=$(($elem1+${TARGET_LINE_LENGTH}))
    done
    PLATFORM_LIST=`cat ${targets_ini_file} |grep '^\[target:'|sed -e 's/\[target:\(.*\)\]/\1/'`
    TARGET_IDS="$TARGET_IDS $PLATFORM_LIST"

    echo "WARNING: a user target will always override the generic one if they have same name and same variant"
    PS3='Select target platform: '
    select TARGET_ID in ${TARGET_IDS[*]} "None of the above"
    do
        TARGET_NAME=$(echo $TARGET_ID |cut -d "_" -f 1)
        TARGET_VARIANT=$(echo $TARGET_ID |cut -d "_" -f 2)
        if [ "${TARGET_NAME}" = "${TARGET_VARIANT}" ]; then
            TARGET_VARIANT=0
        else
            TARGET_VARIANT=$(echo $TARGET_ID |cut -d "_" -f 2 |cut -d "v" -f 2)
        fi
        if [ "X${TARGET_NAME}X" = "XX" ] ; then
            echo "Invalid selection"
            exit 1
        else
            if [ "$TARGET_NAME" = "None of the above" ] ; then
                break
            fi
        fi
        break
    done
}

#############################################################################################################
# This function can be overriden in the makecomponent.sh script
# By default it displays the below message to run tests
#############################################################################################################
display_test()
{
    # if we are on Linux, we'll get the host IP to use later for launch strings
    if [ `uname` == "Linux" ]; then
        HOST_IP=`/sbin/ifconfig eth0 | awk '/addr:(\w)/ {print $2}' | awk -F":" '{print $2}'`
    fi
    echo ""
    echo "**********************************************************"
    echo "To run test enter the following from the STB login prompt:"
    echo "root"
    echo "mkdir /host"
    echo "mount ${HOST_IP}:${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN} /host"
    echo "/host/fs/NDS/bin/FusionConfigExport /host/fs/NDS/config/ /host/fs/NDS/config/ /host/fs/NDS/config/memman_test_harness_config.xml ${CONFIG_PROFILE}"
    echo "ulimit -c unlimited"
    echo "/host/unified_startup.sh \"\" /host NORUN"
    echo "/NDS/bin/SCD_Process"
    echo "**********************************************************"
    echo ""
}

#############################################################################################################
# Define a default component_settings function in case
# it is not define in the component makecomponent.sh script
#############################################################################################################
component_settings()
{
  return 0
}

#############################################################################################################
# Define a default postbuild function in case
# it is not define in the component makecomponent.sh script
#############################################################################################################
postbuild()
{
  echo gen postbuild
  return 0
}

#############################################################################################################
# run_one_make is called by the run_make function after
# all variables have been set
#############################################################################################################
run_one_make()
{
    if [ "XYES" = "X${COMPONENT_USE_SYMLINKS}" ]; then
        follow="-follow"
    else
        follow=""
    fi
    if [ "$RUN_GCOV" == "yes" ] ; then
        get_gcov_args
        if [ "xx" = "x${GCOV_STRING}x" ] ; then
            GCOV_STRING=$NDS_GCOV_STRING
        fi
        if [ "x${PLATFORM_ARGS}" = "x" ]; then
            PLATFORM_ARGS=$GCOV_STRING
        else
            PLATFORM_ARGS=${PLATFORM_ARGS/%/ $GCOV_STRING}
        fi
    fi
    if [ "$RUN_KW" == "yes" ] ; then
        get_kw_args
        if [ "xx" = "x${KW_STRING}x" ] ; then
             KW_STRING=${NDS_KW_STRING}
        fi
        if [ "x${PLATFORM_ARGS}" = "x" ]; then
            PLATFORM_ARGS=${KW_STRING/%/ NDS_KW_PROFILE=$NDS_KW_PROFILE NDS_KW_OUT=$NDS_KW_OUT NDS_KW_CONFIG=$NDS_KW_CONFIG NDS_TARGET_NAME=$TARGET_NAME}
        else
            PLATFORM_ARGS=${PLATFORM_ARGS/%/ $KW_STRING/%/ NDS_KW_PROFILE=$NDS_KW_PROFILE NDS_KW_OUT=$NDS_KW_OUT NDS_KW_CONFIG=$NDS_KW_CONFIG NDS_TARGET_NAME=$TARGET_NAME}
        fi
    fi

    # user can specify NDS_BUILD_TYPE *OR* NDS_BUILD_TYPE_DEFAULT
    # if he defines both- need to throw error
    # if he doesn't define anything- NDS_BUILD_TYPE_DEFAULT=release_dbg will be defined by the make system later
    if [ "${NDS_BUILD_TYPE}" != "" ] ; then
        if [ "${NDS_BUILD_TYPE_DEFAULT}" != "" ] ; then
            echo "You can't define both NDS_BUILD_TYPE and NDS_BUILD_TYPE_DEFAULT!"
            echo "Please specify only one of them..."
            exit 1
        else
            NDS_BUILD_TYPE_FOR_MAKE="NDS_BUILD_TYPE=${NDS_BUILD_TYPE}"
            NDS_BUILD_TYPE_FOR_LOG=${NDS_BUILD_TYPE}
        fi
    else
        if [ "${NDS_BUILD_TYPE_DEFAULT}" != "" ] ; then
            NDS_BUILD_TYPE_FOR_MAKE="NDS_BUILD_TYPE_DEFAULT=${NDS_BUILD_TYPE_DEFAULT}"
            NDS_BUILD_TYPE_FOR_LOG=${NDS_BUILD_TYPE_DEFAULT}
        else
            NDS_BUILD_TYPE_FOR_LOG="release_dbg"
        fi
    fi

    build_timings=build_timings_${TARGET_NAME}_${NDS_BUILD_TYPE_FOR_LOG}.txt
    build_log=build_${TARGET_NAME}_${NDS_BUILD_TYPE_FOR_LOG}${variant_suffix}.txt

    if [ "$RUN_LINT" == "yes" ] ; then
        get_lint_args
        if [ "xx" = "x${LINT_STRING}x" ] ; then
             LINT_STRING=$NDS_LINT_STRING
        fi
        if [ "x${PLATFORM_ARGS}" = "x" ]; then
            PLATFORM_ARGS=$LINT_STRING
        else
            PLATFORM_ARGS=${PLATFORM_ARGS/%/ $LINT_STRING}
        fi
    fi
    if [ "${NDS_BOOT_PROCESS}" != "" ] ; then
         BOOT_PROCESS="NDS_BOOT_PROCESS=${NDS_BOOT_PROCESS}"
    else
         BOOT_PROCESS=""
    fi
    if [ "${VGV_ARGS}" != "" ] ; then
         VGV_PROJECT="NDS_VGV_PROJECT=${VGV_ARGS}"
    else
         VGV_PROJECT=""
    fi
    # Form up the parameters for the make command and call make
    echo Start `date` > ${build_timings}

    # check if we need to clean up before the build
    if [ "${CLEAN}" != "" ] ; then
        rm -rf ${NDS_BUILD_ROOT}
    fi

    if [ -z ${QTWEBKIT} ]
    then
        echo "WARN : Build webkit not set, defaulting to  no icu and no qtwebkit"
        QTWEBKIT="no"
    else
        echo "INFO : gen_makecomponent.sh, Building with QTWEBKIT as $QTWEBKIT "
    fi


    echo "make NDS_BUILD_ROOT=${NDS_BUILD_ROOT} NDS_PLATFORM=${NDS_PLATFORM} NDS_BUILD_PROJECT=${NDS_BUILD_PROJECT} ${BOOT_PROCESS} ${TARGET_ARGS} ${PLATFORM_ARGS} ${NDS_DEFINES} ${NDS_BUILD_TYPE_FOR_MAKE} ${VGV_PROJECT} NDS_MW_PROJECT=${NDS_MW_PROJECT} QTWEBKIT=${QTWEBKIT} ${EXTRA} 2>&1 |tee ${build_log}"
    eval make -f evomakefile NDS_BUILD_ROOT=${NDS_BUILD_ROOT} NDS_PLATFORM=${NDS_PLATFORM} MOR_DRIVER_VOB=${MOR_DRIVER_VOB} NDS_BUILD_PROJECT=${NDS_BUILD_PROJECT} ${BOOT_PROCESS} ${TARGET_ARGS} ${PLATFORM_ARGS} ${NDS_DEFINES} ${NDS_BUILD_TYPE_FOR_MAKE} ${VGV_PROJECT} NDS_MW_PROJECT=${NDS_MW_PROJECT} QTWEBKIT=${QTWEBKIT} ${EXTRA} 2>&1 |tee ${build_log}
    echo End `date` >> ${build_timings}

    res_file=res_${TARGET_NAME}_${NDS_BUILD_TYPE}.txt
    echo `date` results > ${res_file}

    # output some handy copy/paste stuff to get the build running on the box
    if [ "`grep "${NDS_PROJECT} MAKE COMPLETED" ${build_log}`" != "" ] ; then
        if [ "`find ../../../MOROS_2/BLD_${NDS_PLATFORM}/platform_cfg/* -name setenv.mk |xargs grep "NDS_PLATFORM_ENDIAN.*=.*LittleEndian"`" != "" ] ; then
            NDS_PLATFORM_ENDIAN=LittleEndian
        else
            NDS_PLATFORM_ENDIAN=BigEndian
        fi
        if [ "$RUN_LINT" == "yes" ] ; then
            display_lint
        fi
        check_xmls
        # Calling the component's postbuild function and check its return value.
        postbuild
        postbuild_return_value=$?
        if [ $postbuild_return_value != 0 ]; then
            echo "target: ${TARGET_NAME} build type: ${NDS_BUILD_TYPE}" >> ${res_file}
            echo "Oops! - Post build seems to have failed with error $postbuild_return_value!" >> ${res_file}
            exit_status
        fi
        # Display message to explain how to run the test
        display_test
    else
        echo ""
        echo "target: ${TARGET_NAME} build type: ${NDS_BUILD_TYPE}" >> ${res_file}
        echo "Oops! - Make seems to have failed!" >> ${res_file}
        echo ""
    fi

    if [ "$DISPLAY_WARNING" == "yes" ] ; then
        run_warning_count
    fi
}

#############################################################################################################
# If any the build failed, displays which one and exit with code error 1
#############################################################################################################
exit_status()
{
    if [ "`grep "Oops" ${res_file}`" != "" ] ; then
        cat ${res_file}
        exit 1
    else
        exit 0
    fi
}

#############################################################################################################
# run_make is the function called by makecmoponent.sh script
# if -a or --all is called, calls run_one_make for each target and build type
#############################################################################################################
run_make()
{
    if [ "$ALL_MODE" == "yes" ] ; then
        for target in ${all_targets}
        do
            for mode in ${all_build_types}
            do
                TARGET_NAME=${target}
                NDS_BUILD_TYPE=${mode}
                NDS_PLATFORM=
                get_target_platform
                component_settings
                run_one_make
            done
        done
    else
        component_settings
        run_one_make
    fi
    exit_status
}

#############################################################################################################
# Get the command line parameters
#############################################################################################################
targets_ini_file=projects/evolution2/Evolution_Targets.ini
while [ $# -gt 0 ]; do
    case "$1" in
    "-c" | "--clean")
        CLEAN="clean"
    ;;
    "-g" | "--gcov")
    if [ `uname` == "Linux" ]; then
        RUN_GCOV="yes"
    fi
    ;;
    "-k" | "--klockwork")
        RUN_KW="yes"
        NDS_KW_PROFILE="MISRA"
    ;;
    "-k="* | "--klockwork="*)
        RUN_KW="yes"
        NDS_KW_PROFILE=`echo $1|cut -d "=" -f2`
    ;;
    "-kwf" | "--klockwork-file")
        NDS_KW_CONFIG=`readlink -m ${2}`
        echo NDS_KW_CONFIG = $NDS_KW_CONFIG
    ;;
    "-kwc" | "--klocwork-comp")
        NDS_KW="${2}"
    ;;
    "-l" | "--lint")
        RUN_LINT="yes"
    ;;
    "-o" | "--lint-out" | "--kw-out")
        LINT_OUT="${2}"
        NDS_KW_OUT="${2}"
        echo LINT_OUT = $LINT_OUT
    ;;
    "-d" | "--define")
        if [ "x${NDS_DEFINES}" = "x" ]; then
            NDS_DEFINES="NDS_DEFINES+=\"${2}\""
        else
            # Insert the new define at the end of the string
            NDS_DEFINES="$NDS_DEFINES NDS_DEFINES+=\"${2}\""
        fi
        shift
    ;;
    "-b" | "--buildroot")
        NDS_BUILD_ROOT="${2}"
        echo NDS_BUILD_ROOT = $NDS_BUILD_ROOT
    ;;
    "-t" | "--buildtype")
        NDS_BUILD_TYPE="${2}"
        echo NDS_BUILD_TYPE = $NDS_BUILD_TYPE
    ;;
    "-td" | "--buildtypedefault")
        NDS_BUILD_TYPE_DEFAULT="${2}"
        echo NDS_BUILD_TYPE_DEFAULT = $NDS_BUILD_TYPE_DEFAULT
    ;;
    "-p" | "--platform" | "--target")
        TARGET_NAME="${2}"
        echo TARGET_NAME = $TARGET_NAME
    ;;
    "-v" | "--variant")
        TARGET_VARIANT="${2}"
        echo TARGET_VARIANT = $TARGET_VARIANT
    ;;
    "-e" | "--extra")
        EXTRA="${2}"
        echo EXTRA ARGUMENTS = $EXTRA
    ;;
    "-i" | "--interactive")
        INTERACTIVE_MODE="yes"
    ;;
    "-ini" | "--initargets")
        targets_ini_file="${2}"
        echo targets_ini_file = ${targets_ini_file}
    ;;
    "-wk" | "--webkit")
        QTWEBKIT="${2}"
        echo QTWEBKIT = $QTWEBKIT
    ;;
    "-a" | "--all")
        ALL_MODE="yes"
    ;;
    "-w" | "--warning")
        DISPLAY_WARNING="yes"
    ;;
    "-h" | "--help")
        HELP_INVOKED="yes"
        echo "makecomponent.sh - build component script"
        echo ""
        echo "Parameters :-"
        echo "    --platform (-p) : specify the target. MANDATORY unless using --target or -i or -a"
        echo "    --target : specify the target. MANDATORY unless using --platform or -i or -a"
        echo "    --all (-a) : run builds for all targets listed in all_targets in all build types defined in all_build_types"
        echo "          Default target values are fupd-pac0302, fupv-pac0302, fug1-sam0601"
        echo "          Default build mode values are debug, release_dbg, release"
        echo "          Default all_targets and all_build_types lists may be overriden in the makecomponent.sh script"
        echo "    --buildroot (-b) <buildroot>: Specify buildroot (default to $NDS_BUILD_ROOT)"
        echo "    --clean (-c) : running a clean build (removing the NDS_BUILD_ROOT directory AND building)"
        echo "    --gcov (-g) : add GCOV to the build (only on linux platforms)"
        echo "    --lint (-l) : add LINT to the build"
        echo "    --lint-out (-o) : LINT output type (xml, text, stdout) default is xml"
        echo "    --klocwork (-k)[=KW_PROFILE] : Run Klocwork on the build, default profile is MISRA"
        echo "    --klockwork-file (-kwf) <FILENAME> : Klocwork options file"
        echo "    --klocwork-comp (-kwc) <COMPONENT PATH> : Run Klocwork on diffrent component directory. need to specify full path to the build directory of the component"
        echo "    --kw-out (-o) : Klocwork output type (xml, text, stdout) default is xml"
        echo "    --define (-d) <defines> : add <defines> to NDS_DEFINES on the make command line"
        echo "    --buildtype (-t) <type> : override build type (NDS_BUILD_TYPE)"
        echo "    --buildtypedefault (-td) <default type> : override build type default (NDS_BUILD_TYPE_DEFAULT)"
        echo "    --webkit (-wk) specify 'yes'/'no' to build with/without icu and qtwebkit, defaults to no icu, no qtwebkit"
        echo "    --interactive (-i) : use interactive platform specification"
        echo "          Choose the appropriate number in the list displayed"
        echo "          Generic targets are diplayed first"
        echo "          User targets are displayed at the end with their variant number and (user) prefix"
        echo "          User target with variant 0 will always override the generic target with the same name"
        echo "    --initargets (-ini) <path to ini file> : retrieving the targets from private targets ini. need to supply full path or relatively to build directory. please see projects/evolution2/Evolution_Targets.ini as reference template"
        echo "    --variant (-v) <#> : build for variant # of target platform. Variants are defined in user makecomponent.sh script"
        echo "    --extra (-e) \'extra options\' : add any other option to your build"
        echo "    --warning (-w) : display warning count for each compilation type"
        echo "    --help (-h) :  show this help"
        echo ""
        print_target
        declare -F local_help && local_help
        break
    ;;
    esac
    shift
done

# check if we invoked the help - if so then don't do any building
if [ "$HELP_INVOKED" == "" ] ; then

    if [ "$INTERACTIVE_MODE" == "yes" ] ; then
        run_interactive
    fi

    if [ ! -f ${targets_ini_file} ] ; then
        echo "${targets_ini_file} doesn't exist!"
        exit 1
    fi

    # from the target name we got from the command line, work out all the
    # other parameters we need for this build such as the VGV project, the config
    # profile etc
    if [ "$ALL_MODE" != "yes" ] ; then
        get_target_platform
        component_settings
    fi

    # Set default values
    if [ "xx" = "x${LINT_OUT}x" ] ; then
        LINT_OUT=xml
    fi

    if [ "xx" = "x${NDS_KW_OUT}x" ] ; then
        NDS_KW_OUT=xml
    fi
else
    # help invoked should return ok
    exit 0
fi

#############################################################################################################
# Parse build log for warning count
#############################################################################################################
run_warning_count()
{
	echo "Running parse compiler warnings script... (NOTE: RUNNING PARSE WARNINGS SCRIPT WORKS ONLY ON CLEAN BUILDS)"

	compiler_warnings_csv=${NDS_BUILD_ROOT}/warnings/compiler_warnings_in_${TARGET_NAME}-${NDS_BUILD_TYPE}.csv
	compiler_warnings_count=${NDS_BUILD_ROOT}/warnings/compiler_warnings_count_in_${TARGET_NAME}-${NDS_BUILD_TYPE}.txt
	current_dir=`pwd`
	component_name=`echo ${current_dir}|rev|cut -d "/" -f 2|rev`

	rm -rf ${NDS_BUILD_ROOT}/warnings
	mkdir ${NDS_BUILD_ROOT}/warnings
	chmod 777 scripts/make_component/mips_3.4.6-uclibc-0.9.28_to_csv.awk
	chmod 777 ${current_dir}/${build_log}

	cd scripts/make_component
	cat ${current_dir}/${build_log} | ./mips_3.4.6-uclibc-0.9.28_to_csv.awk | dos2unix > ${compiler_warnings_csv}
	perl countwarnings.pl ${compiler_warnings_csv} ${current_dir} ${component_name} > ${compiler_warnings_count}
	perl separate_warnings.pl ${compiler_warnings_csv} ${current_dir} ${TARGET_NAME} ${component_name}
	cd ../..

	echo "Please look for the results at ${NDS_BUILD_ROOT}/warnings"
}

#############################################################################################################
# Running FusionConfigExport tool on component config xml
#############################################################################################################
check_xmls()
{
    if [ -f ${NDS_BUILD_ROOT}/FusionConfig/FusionConfigExport ] ; then

        FusionConfigExportReturnValue=0
        for i in `ls --directory ./../inc/config/*.xml 2>/dev/null`
        do
            echo "******************************************************"
            echo "Doing a trial configuration export on config xml $i..."
            echo ${NDS_BUILD_ROOT}/FusionConfig/FusionConfigExport AUTO /tmp/ $i ${CONFIG_PROFILE}
            ${NDS_BUILD_ROOT}/FusionConfig/FusionConfigExport AUTO /tmp/ $i ${CONFIG_PROFILE}
            returnValue=$?

            if [ ${returnValue} -ne 0 ]
            then
                FusionConfigExportReturnValue=${returnValue}
                echo "$i export failed."
            else
                echo "$i export OK."
            fi

            echo "******************************************************"
        done
        export FusionConfigExportReturnValue
    fi
}
