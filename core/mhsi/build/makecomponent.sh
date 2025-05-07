#!/bin/bash
#set -x  # Bash debugging: trace mode
#set -u  # report undefined variable usage
#  Copyright (c) NDS Limited 2010
#
#  P R O P R I E T A R Y  & C O N F I D E N T I A L
#
#  The copyright of this code and related documentation together with
#  any other associated intellectual property rights are vested in
#  NDS Limited and may not be used except in accordance with the terms
#  of the licence that you have entered into with NDS Limited.
#  Use of this material without an express licence from NDS Limited
#  shall be an infringement of copyright and any other intellectual
#  property rights that may be incorporated with this material.

# =======================================================
# Parameters Determining what gets built by default
# =======================================================
# set the default options...

CLEANBUILD=0
SHOWERRORSANDWARNINGS=1
SHOWSTDOUTBUILDOUTPUT=1
MAKE_STBS_LINT_XML=0
OVERRIDE_BUILDROOT=""
BUILD_AND_RUN=NO
STBS_RUNNING=NO
RUN_GCOV=NO
RUN_LINT=NO
RUN_KW=NO
NDS_KW_STRING=
NDS_GCOV_STRING=
NDS_LINT_STRING=
LINT_OUT=
NDS_KW_OUT=
PLATFORM_ARGS=
GCOV_STRING=
KW_STRING=
LINT_STRING=
NDS_KW_PROFILE=
NDS_KW_CONFIG=
PARALLEL_BUILD=NO
KILL_KERNEL=NO
REBASE=NO

TESTOTRON_URL=http://murdock.uk.nds.com/testotron
TESTOTRON_GROUP=CF1First
TESTOTRON_TIMEOUT=60

# Types
MAKE_TYPES=""

# Selected platforms
SELECTED_PLATFORMS=""

# Defines
MAKE_DEFINES="NDS_DEFINES=\"\""

# Debug options
SCRIPT_TEST_MODE_FORCE_CLEAN_AFTER_BUILD=0
SCRIPT_TEST_MODE_DONT_BUILD=0

# Valid platforms/builds for command line checking
TARGET_LINE_LENGTH=6

# Length of MHSI Shortcut entry
MHSI_SHORTCUT_LENGTH=2

# MHSI box names lookup table
MHSI_SHORTCUT_LOOKUP=(xsi_hound      skpd-sam0203
                     xsi_stbs       fupd-sbs0102
                     dvb_stbs       fupv-sbs0102
                     xsi_product    fupd-pac0302
                     dvb_product    fupv-pac0302
                     xsi_flip       skpd-flp0101
                     dvb_flip       pmpv-flp0101
                    )

VALID_PLATFORMS=""
VALID_BUILDS="debug,release,release_dbg,all,d,r,rd,a"

# Read the generic build targets
source targets.sh
elem=0
while [ $elem -lt ${#NDS_TARGET_PLATFORMS[@]} ] ; do
  VALID_PLATFORMS="$VALID_PLATFORMS,${NDS_TARGET_PLATFORMS[$elem]}"
  elem=$(($elem+${TARGET_LINE_LENGTH}))
done

# show usage function
usage()
{
  echo "usage.."
  echo
  echo "makecomponent.sh [ -p or --platform  <platform>    ]"
  echo "                 [ -t or --buildtype <buildtype>   ]"
  echo "                 [ -r or --buildroot <buildroot>   ]"
  echo "                 [ -d or --define    <defines>     ]"
  echo "                 [ -c or --clean                   ]"
  echo "                 [ -l or --lint                    ]"
  echo "                 [ -o or --lint-out  <output type> ]"
  echo "                 [ -k or --klocwork                ]"
  echo "                 [       --kw-out    <output type> ]"
  echo "                 [       --kwf       <filename>    ]"
  echo "                 [ -v or --verbose                 ]"
  echo "                 [ -q or --quiet                   ]"
  echo "                 [ -g or --gcov                    ]"
  echo "                 [       --run                     ]"
  echo "                 [ -h    --help                    ]"
  echo "                 [       --kk                      ]"
  echo "                 [       --rb                      ]"
  echo
  echo "platforms = skpd-sam0203/xsi_hound (xsi_unit - samsungHound) [default]"
  echo "platforms = fupd-sbs0102/skpd-sbs0102/xsi_stbs (xsi_unit - stbs5)"
  echo "platforms = fupv-sbs0102/dvb_stbs (dvb_unit - stbs5)"
  echo "platforms = fupd-pac0302/xsi_product (xsi_unit - product 7335 box)"
  echo "platforms = fupv-pac0302/dvb_product (dvb_unit - product 7335 box)"
  echo "platforms = fug1-sam0601 (dvb_unit - Samsung Groveland)"
  echo "platforms = [TBD]/dvb_7335 (dvb_unit - Pace 7335 gpvr hardware)"
  echo "platforms = [TBD]/dvb_5100 (dvb_unit - Philips 5100)"
  echo "platforms = [TBD]/xsi_7401 (xsi_unit - Samsung 7401)"
  echo "platforms = [TBD]/xsi_flip (xsi_unit - Linux Flip)"
  echo "platforms = [TBD]/dvb_flip (dvb_unit - Linux Flip)"
  echo "buildtype = debug | release | release_dbg [default] | all "
  echo "buildroot = Override default build root"
  echo "defines   = Any extra #defines required, comma delimited"
  echo "clean     = clean build"
  echo "lint      = builds for lint"
  echo "lint-out  = LINT output type (xml, text, stdout) default is xml"
  echo "klocwork  = Run Klockwork on the build, default profile is MISRA"
  echo "kw-out    = Klockwork output type (xml, text, stdout) default is xml"
  echo "verbose   = shows all warnings and errors associate with MHSI"
  echo "quiet     = hides the stdout required by CI"
  echo "gcov      = produce GCOV output"
  echo "run       = Add build to Test-O-Tron and run, or just run STBS builds"
  echo "help      = display this screen"
  echo "kk        = Kills the Kernel process, if running"
  echo "rb        = Rebases the stream"
  echo
  echo "for example...."
  echo
  echo "Darwin STBS Debug Build     makecomponent.sh xsi_stbs debug"
  echo "Darwin Hound Release Build  makecomponent.sh xsi_hound release"
  echo "Clean DVB STBS Debug Build  makecomponent.sh dvb_stbs debug -c"
  echo "XSI Hound GCOV Build        makecomponent.sh xsi_hound release -g"
  echo "Multiple STBS Builds        makecomponent.sh xsi_stbs,dvb_stbs debug,release"
  echo
}

#
# Looks up a valid platform name from a MHSI shortcut name.
#
shortcut_lookup()
{
    elem=0
    while [ $elem -lt ${#MHSI_SHORTCUT_LOOKUP[@]} ] ; do
      if [ "${MHSI_SHORTCUT_LOOKUP[$elem]}" = "$1" ];
        then
        LOOKUP_VALUE=${MHSI_SHORTCUT_LOOKUP[$((elem+1))]}
        break;
      fi
      elem=$(($elem+${MHSI_SHORTCUT_LENGTH}))
    done
}

#
# If no specific Klockwork argument is defined, set Klockwork to be run on all
# libraries in the src directory
#
get_kw_args()
{
    NDS_KW=`pwd -L`
    if [ "xx" = "x${NDS_KW_STRING}x" ] ; then
        NDS_KW_STRING=NDS_KW\=$NDS_KW
    fi
    echo "Building for Klockwork"
}

#
# If no specific GCOV argument is defined, set GCOV to be run on all
# libraries in the src directory
#
get_gcov_args()
{
    # !! IMPORTANT !!
    # Function overridden from gen_make_component. (Hence name mismatch)

    NDS_GCOV_STRING="NDS_GCOV_mhsi=YES"
    echo "Building for GCOV"
}

#
# If no specific LINT argument is defined, set LINT to be run on all
# libraries in the src directory and processes in the test directory
#
get_lint_args()
{
  # !! IMPORTANT !!
  # Function overridden from gen_make_component. (Hence name mismatch)

  NDS_LINT_STRING="NDS_LINT_mhsi:=${LINT_OUT}"
  echo "Building for lint"
}

#
# Get the command line parameters
#
while [ $# -gt 0 ]; do
    case "$1" in
    "-h" | "--help")
      usage
      exit
      ;;
    "-p" | "--platform")
      # ignore this, as it's picked up by the default handler
      ;;
    "-t" | "--buildtype")
      # ignore this, as it's picked up by the default handler
      ;;
    "-r" | "--buildroot")
      OVERRIDE_BUILDROOT=""
      OVERRIDE_BUILDROOT=${OVERRIDE_BUILDROOT}"${2}"
      shift
      ;;
    "-c" | "--clean")
      CLEANBUILD=1
      ;;
    "-d" | "--define" | "--defines")
      MAKE_DEFINES="NDS_DEFINES="
      SELECTED_DEFINES=${2}
      for define in `echo $SELECTED_DEFINES | sed -e 's/,/ /g'`
      do
        MAKE_DEFINES=${MAKE_DEFINES}"$define "
      done
      shift
      ;;
    "-l" | "--lint")
      RUN_LINT="YES"
      ;;
    "-v" | "--verbose")
      SHOWERRORSANDWARNINGS=1
      ;;
    "--run")
      BUILD_AND_RUN=YES
      ;;
    "-q" | "--quiet")
      # This is to turn off CI mode, where all build output is sent to stdout.
      # Using -q will revert the script to the overall build info and run line output.
      SHOWSTDOUTBUILDOUTPUT=0
      ;;
    "-g" | "--gcov")
      RUN_GCOV="YES"
      ;;
    "--rb")
      REBASE="YES"
      ;;
    "--kk")
      KILL_KERNEL="YES"
      ;;
    "-k" | "--klockwork")
      RUN_KW="YES"
      NDS_KW_PROFILE="MISRA"
      ;;
    "-k="* | "--klockwork="*)
      RUN_KW="YES"
      NDS_KW_PROFILE=`echo $1|cut -d "=" -f2`
      ;;
    "-kwf" | "--klockwork-file")
      NDS_KW_CONFIG="${2}"
      shift
      ;;
    "-o" | "--lint-out")
      LINT_OUT="${2}"
      echo LINT_OUT = $LINT_OUT
      shift
      ;;
    "--kw-out")
      NDS_KW_OUT="${2}"
      shift
      ;;
    *)
      PARAMETER=${1}
      for option in `echo $PARAMETER | sed -e 's/,/ /g'`
      do
        # Lookup values against MHSI Shortcut names
        LOOKUP_VALUE=$option
        shortcut_lookup $option
        option=$LOOKUP_VALUE

        for type in `echo $VALID_PLATFORMS | sed -e 's/,/ /g'`
        do
          if [ "$type" = "$option" ]
          then
            SELECTED_PLATFORMS=${SELECTED_PLATFORMS}"$option "
            break
          fi
        done
        for type in `echo $VALID_BUILDS | sed -e 's/,/ /g'`
        do
          if [ "$type" = "$option" ]
          then
            case $type in
              "d")
                MAKE_TYPES=${MAKE_TYPES}"debug "
                ;;
              "r")
                MAKE_TYPES=${MAKE_TYPES}"release "
                ;;
              "rd")
                MAKE_TYPES=${MAKE_TYPES}"release_dbg "
                ;;
              "a" | "all")
                MAKE_TYPES="debug release release_dbg "
                ;;
              *)
                MAKE_TYPES=${MAKE_TYPES}"$option "
                ;;
            esac
            break
          fi
        done
      done
      ;;
    esac
    shift
done

echo $SELECTED_PLATFORMS
echo $MAKE_TYPES
echo

# Add the default options
if [[ "$SELECTED_PLATFORMS" = "" ]]
then
  SELECTED_PLATFORMS="xsi_hound"
fi

if [[ $MAKE_TYPES = "" ]]
then
  MAKE_TYPES="release_dbg"
fi

if [ ${SHOWSTDOUTBUILDOUTPUT} = 0 ]
then
  echo
  echo MAKE_PROJECTS - \"${SELECTED_PLATFORMS}\"
  echo MAKE_TYPES - \"${MAKE_TYPES}\"
  echo ${MAKE_DEFINES}

  if [ "${OVERRIDE_BUILDROOT}" != "" ]
  then
    echo MAKE_BUILDROOT - \"${OVERRIDE_BUILDROOT}\"
  fi

  if [ ${SHOWERRORSANDWARNINGS} = 1 ]
  then
    echo "Showing compiler warnings and errors"
  fi

  echo "Suppressing STDOUT build output"
  echo
fi

# =======================================================
# Store platform parameters
# =======================================================
PLATFORM_STBS=NDS_INTEL_X86_WIN_STBS_02
PLATFORM_SAMSUNG_7401=SAM_BCM_MIPS4K_LNUX_DARWIN_02
PLATFORM_SAMSUNG_HOUND=SAM_BCM_MIPS4K_LNUX_DARWIN_03
PLATFORM_PACE_7335=PACE_BCM_MIPS4K_LNUX_GPVR_02
PLATFORM_PRODUCT_7335=FUSION_PACE865_BCM7335_LNUX_01
PLATFORM_ST_5100=PHI_STM_ST20_OS20_GNS_01
PLATFORM_FLIP=NDS_INTEL_X86_LNUX_FLIP_01
PLATFORM_GROVELAND=UPCH_SAMVGW_INTELGRV_LNUX_01

# =======================================================
# Get the name of the platform we are building on
# =======================================================
MHSI_BUILD_PLATFORM=`uname -o`

# =======================================================
# Set up some host information
# =======================================================
if [ $MHSI_BUILD_PLATFORM = "Cygwin" ]
then
  BUILD_SERVER_IP="localhost"
  MHSI_BUILD_ROOT=w:/buildroot
  MHSI_BUILD_HOST=win32
  MAKE_NICE=""

  if [ $KILL_KERNEL = "YES" ]
  then
      taskkill /F /IM kernel.exe
      taskkill /F /IM traceviewer.exe
  fi
else
  CURRENT_VIEW="`cleartool lsview -cview -s 2>/dev/null`"
  BUILD_SERVER_IP=$(dig +short `hostname`)

  MHSI_BUILD_ROOT=~/$CURRENT_VIEW/buildroot
  MHSI_BUILD_HOST=linux
  MAKE_NICE="nice -n0"
fi

if [ $REBASE = "YES" ]
then
  cleartool update -ove -force
fi

if [ "$OVERRIDE_BUILDROOT" != "" ]
then
  MHSI_BUILD_ROOT=$OVERRIDE_BUILDROOT
fi

# =======================================================
# Disag is now always 'sync'
# =======================================================
DIAG_MODE=sync

# =======================================================
# Terminal Colour definitions
# =======================================================
GREEN="\033[32m"
RED="\033[31m"
BLUEISH="\033[1;34mm"
PURPLE="\033[35m"
YELLOW="\033[33m"
RESET="\033[0m"

RETURN_VALUE=0

# =======================================================
# Removes the target build area
# =======================================================
CleanBuildArea()
{
  if [ ${CLEANBUILD} = 1 ]
  then
    if [ -z "$1" ]
    then
      echo "Invalid base directory"
      return
    fi
    if [ -z "$2" ]
    then
      echo "Invalid target directory"
      return
    fi

    cleandatetime=$(date)
    if [ -d $1/$2 ]
    then
      echo -n "${cleandatetime} - Cleaning output directory $1/$2"
      pushd $1 > /dev/null
      rm -rf ./$2
      popd  > /dev/null
      echo " - Done"
    else
      echo "${cleandatetime} - Directory location $1/$2 doesn't exist"
    fi
  fi
}

# =======================================================
# Removes the target build area
# =======================================================
ForceCleanBuildArea()
{
  if [ -z "$1" ]
  then
    echo "Invalid base directory"
    return
  fi
  if [ -z "$2" ]
  then
    echo "Invalid target directory"
    return
  fi

  if [ -d $1/$2 ]
  then
    pushd $1 > /dev/null
    rm -rf ./$2
    popd  > /dev/null
  fi
}

# =======================================================
# Shows the number of warning, errors and files compiled
# in a consistent manner.
# Param 1 = # Files compiled
# Param 2 = # Compile Warnings
# Param 3 = # Compile Errors
# Param 4 = # Link Warnings
# Param 5 = # Final check if "fusion2_mhsi MAKE COMPLETED" was displayed
# =======================================================
ShowBuildInfo()
{
  echo -en "Files: $1 "
  echo -en "Wrn: "
  if [ $2 -gt 0 ]
  then
    echo -en "${YELLOW}$2${RESET} "
  else
    echo -en "${GREEN}0${RESET} "
  fi

  echo -en "Err: "
  if [ $3 -gt 0 ]
  then
    echo -en "${RED}$3${RESET}"
  else
    echo -en "${GREEN}0${RESET}"
  fi
  echo -en "/"
  if [ $4 -gt 0 ]
  then
    echo -en  "${RED}$4${RESET} "
  else
    echo -en  "${GREEN}0${RESET} "
  fi

  echo -en "Build: "
  if [ $5 = 1 ]
  then
    echo -e  "${GREEN}OK${RESET}"
  else
    echo -e  "${RED}FAILED${RESET}"
  fi
}

# =======================================================
# Encodes a URL to pass to a HTTP server.
# Param 1 = Text string to encode.
# =======================================================
EncodeURL()
{
    result=""
    numchars=${#1}

    for ((index = 1; index <= numchars; index++))
    do
        char=${1:$index-1:1}

        if [ "${char}" == '\' ] && [ $index -le ${#1} ]
        then
            case "${char}${1:$index:1}" in
                '\0' | '\a' | '\b' | '\t' | '\n' | '\v' | '\f' | '\r')
                char=${char}${1:$index:1}
                let "index++"
                ;;
            esac
        fi

        # Escaped characters aren't handled by printf
        if [ ${#char} -eq 2 ]
        then
            case ${char} in
                '\0')
                char="%00"
                ;;
                '\a')
                char="%07"
                ;;
                '\b')
                char="%08"
                ;;
                '\t')
                char="%09"
                ;;
                '\n')
                char="%0a"
                ;;
                '\v')
                char="%0b"
                ;;
                '\f')
                char="%0c"
                ;;
                '\r')
                char="%0d"
                ;;
            esac
        fi

        case "${char}" in
            # First line are reserved characters, second line are unsafe characters
            ';' | '$' | '&' | '+' | ',' | '/' | ':' | ';' | '=' | '?' | '@' | \
            ' ' | '"' | '<' | '>' | '{' | '}' | '|' | '\' | '^' | '~' | '[' | ']' | '`')
            result=${result}$(printf '%%%02x' "'$char")
            ;;
            *)
            result=${result}"${char}"
            ;;
        esac
    done

    echo "$result"
}

# =======================================================
# Shows stb start-up data
# Param 1 = # MHSI_BUILD_ROOT
# Param 2 = # BUILDDIR
# Param 3 = # CURRENT_PLATFORM
# Param 4 = # NDS_PLATFORM_ENDIAN
# Param 5 = # RUN_GCOV
# Param 6 = # Add to Testotron
# Param 7 = # CURRENT_PROJECT
# Param 8 = # CURRENT_BUILDTYPE
# =======================================================
ShowStartUpInformation()
{
  if [ ${MHSI_BUILD_PLATFORM} != "Cygwin" ]
  then
    echo ""
    echo "***********************************************************"
    echo "To run test enter the following from the STB login prompt:"
    echo "root"
    command=""
    pre_command=""

    pre_command=${pre_command}"build_server_ip=${BUILD_SERVER_IP}\n"
    pre_command=${pre_command}"build_server_path=\"$1/$2/$3/$4\"\n"

    if [ "$5" == "YES" ]
    then
      command=${command}"mount \${build_server_ip}:/home /home\n"
      command=${command}"mkdir /data\n"
      command=${command}"ln -s /home /data/home\n"
      command=${command}"ln -s \${build_server_path} /host\n"
    else
      command=${command}"mkdir /host\n"
      command=${command}"mount -o nolock \${build_server_ip}:\${build_server_path} /host\n"
    fi
    command=${command}"cd /host\n"

    if [ "$6" == "YES" ]
    then
      filename="log_$(date +%F_%H_%M_%S).txt"
      pre_command=${pre_command}"filename=${filename}\n"
      command=${command}"echo Outputting debug to /host/\${filename}\n"
      command=${command}"./unified_startup.sh / /host FORMAT > /host/\${filename} 2>&1\n"
      command=${command}"/NDS/bin/mhsi_test_process >> /host/\${filename} 2>&1 \n"
    else
      command=${command}"ulimit -c unlimited\n"
      command=${command}"./unified_startup.sh / /host FORMAT\n"
      command=${command}"/NDS/bin/mhsi_test_process\n"
    fi

    if [ "$5" == "YES" ]
    then
      command=${command}"find /host/ -name \*.gc[dn][ao] -exec chmod 666 {} \;\n"

      # Replace the /host symlink with a real mounted directory to match what unified_stop.sh expects
      command=${command}"rm /host\n"
      command=${command}"mkdir /host\n"
      command=${command}"mount -o nolock \${build_server_ip}:\${build_server_path} /host\n"
    fi
    command=${command}"./check_results.sh\n"
    command=${command}"chmod 777 core.*\n"
    command=${command}"find /NDS/ -name *.DB -exec cp {} /host/ \;\n"
    command=${command}"./unified_stop.sh\n"

    echo -en ${pre_command}
    echo -e ${command}
    echo "***********************************************************"

    if [ "$5" == "YES" ]
    then
      echo "-----------------------------------------------------------"
      echo "To generate the GCOV results in HTML format, execute the following commmand after the test has completed:"
      echo "./collect_gcov_results.sh $1/$2/$3/$4/$8/components/common_middleware/mhsi $1/$2"
      echo "-----------------------------------------------------------"
      echo ""
    fi

    if [ "$6" == "YES" ]
    then
      EMAIL_ADDRESS="$(cat ~/.forward)"
      EMAIL_ADDRESS="$(tr [A-Z] [a-z] <<< "$EMAIL_ADDRESS")"
      EMAIL_ADDRESS="$(tr -d '\r' <<< "$EMAIL_ADDRESS")"
      view="`cleartool lsview -cview -s 2>/dev/null`"
      if [ "$5" == "YES" ]
      then
        ttcmdname="${USER} Generic MHSI GCOV"
        ttjobname="${view} ${7} ${8} ${3} GCOV ${filename}"
      else
        ttcmdname="${USER} Generic MHSI"
        ttjobname="${view} ${7} ${8} ${3} ${filename}"
      fi
      ttcmdname="${ttcmdname} V"`cleartool describe -fmt "%Nd\n" makecomponent.sh`
      echo "Adding build to Test-o-tron"
      echo ""
      echo "Command = \"$ttcmdname\" "
      cmd_exists="`curl -s -S -d "username=$(EncodeURL "$USER")" ${TESTOTRON_URL}/api/cmd/list/ | grep -c \"\\\"$ttcmdname\\\"\" `"
      if [ $cmd_exists = 0 ]
      then
        echo "Sending command to Test-o-tron"
        curl -s -S -d "name=$(EncodeURL "$ttcmdname")&email=$(EncodeURL "$EMAIL_ADDRESS")&aborttime=$TESTOTRON_TIMEOUT&text=$(EncodeURL "${command}")&username=$(EncodeURL "$USER")" ${TESTOTRON_URL}/api/cmd/add/ | grep "status"
      else
        echo "Command exists on Test-o-tron already"
      fi
      echo "Running command on Test-o-tron"
      curl -s -S -d "name=$(EncodeURL "${ttjobname}")&cmdname=$(EncodeURL "$ttcmdname")&group=${TESTOTRON_GROUP}&precmd=$(EncodeURL "${pre_command}")&stbtype=$(EncodeURL "$3")" ${TESTOTRON_URL}/api/job/add/ | grep "status"
      echo "***********************************************************"
    fi
    echo ""

  fi
}

# =======================================================
# Shows the number of warning, errors and files compiled
# in a consistant manner.
# Param 1 = # Output filename
# =======================================================
ShowMakeInfo()
{
  echo -en "$(date) - Making $1 "
}

# =======================================================
# Generic Builder
# =======================================================
Builder()
{
  BUILDTYPE=""
  BUILD_SUFFIX=""

  CURRENT_PROJECT=${1}
  CURRENT_BUILDTYPE=${2}
  CURRENT_PLATFORM=${3}
  CURRENT_ENDIAN=${4}
  CURRENT_PROFILE=${5}
  CURRENT_MW_PROJ=${6}
  RUNBUILD=${7}
  TARGET_NAME=${8}
  CURRENT_MW_VGV=${9}
  CURRENT_DEFINES=${10}

  # =====================================================
  # Set the build suffix based on the platform.
  # =====================================================
  if [ ${CURRENT_PLATFORM} = ${PLATFORM_STBS} ]
  then
    BUILD_SUFFIX=stbs
  elif [ ${CURRENT_PLATFORM} = ${PLATFORM_SAMSUNG_7401} ]
  then
    BUILD_SUFFIX=samsung_7401
  elif [ ${CURRENT_PLATFORM} = ${PLATFORM_SAMSUNG_HOUND} ]
  then
    BUILD_SUFFIX=samsung_hound
  elif [ ${CURRENT_PLATFORM} = ${PLATFORM_PACE_7335} ]
  then
    BUILD_SUFFIX=pace_7335
  elif [ ${CURRENT_PLATFORM} = ${PLATFORM_PRODUCT_7335} ]
  then
      BUILD_SUFFIX=product_7335
      if [ "$TARGET_NAME" = "fuze-pac0302" ]
      then
          # There are two types of 7335 build on Build-O-Tron.
          # Ensure that their output goes to separate files.
          BUILD_SUFFIX=${BUILD_SUFFIX}_ip_client
      fi
  elif [ ${CURRENT_PLATFORM} = ${PLATFORM_ST_5100} ]
  then
    BUILD_SUFFIX=st_5100
  elif [ ${CURRENT_PLATFORM} = ${PLATFORM_FLIP} ]
  then
    BUILD_SUFFIX=flip
  elif [ ${CURRENT_PLATFORM} = ${PLATFORM_GROVELAND} ]
  then
    BUILD_SUFFIX=groveland
  else
    BUILD_SUFFIX=generic
  fi

  # =====================================================
  #set the output path and trace filename up
  # =====================================================
  OUTPUTFILE=build.mhsi
  OUTPUTFILE=${OUTPUTFILE}.${BUILD_SUFFIX}

  if [ -n ${CURRENT_ENDIAN} ]
  then
    OUTPUTFILE=${OUTPUTFILE}.${CURRENT_ENDIAN}
  fi

  OUTPUTFILE=${OUTPUTFILE}.${CURRENT_PROJECT}
  OUTPUTFILE=${OUTPUTFILE}.${CURRENT_BUILDTYPE}

  if [ "$RUN_GCOV" == "YES" ]
  then
      OUTPUTFILE=${OUTPUTFILE}.gcov
  fi

  #set the build directory to be the same as the output filename
  #although only on default folder builds, not overrides
  if [[ "$OVERRIDE_BUILDROOT" = "" ]]
  then
    BUILDDIR=${OUTPUTFILE}
  else
    BUILDDIR="/"
  fi

  # =======================================================
  # Perform Parallel builds where possible.
  # Note: Dependency issues exist for update parallel builds.
  #       Windows build slowed during testing.
  # =======================================================
  if [ ${MHSI_BUILD_HOST} = linux ] && [ ${CLEANBUILD} = 1  -o ! -d ${MHSI_BUILD_ROOT}/${BUILDDIR} ]
  then
      PARALLEL_BUILD=YES
  fi

  #append ".txt" to the build results file name
  OUTPUTFILE=${OUTPUTFILE}.txt

  #remove output file if exists
  rm -f ${OUTPUTFILE}

  # =======================================================
  # Invoke neccessary buildrules (only if -q set)
  # =======================================================

  #
  # Adds the loadrule provided
  #
  updateLoadRule()
  {
    echo "cleartool update -add $1" |tee -a ${OUTPUTFILE}
    cleartool update -add $1 >> ${OUTPUTFILE} 2>&1
  }

  # Updates if directory is missing
  checkDirectoryMissing()
  {
    if [[ ! -d $1 ]]; then
      updateLoadRule $1
    fi
  }

  # Updates if file is missing
  checkFileMissing()
  {
    if [[ ! -e $1 ]]; then
      updateLoadRule $1
    fi
  }

  # Only update if "-q" developer mode set
  if [ ${SHOWSTDOUTBUILDOUTPUT} = 0 ]
  then

    CURRENT_OS_VERSION=""
    #
    # Find FUSION OS version
    #
    case ${CURRENT_PLATFORM} in
      "SAM_BCM_MIPS4K_LNUX_DARWIN_02" | "PHI_STM_ST20_OS20_GNS_01")
        CURRENT_OS_VERSION="FUSIONOS"
        ;;
      "NDS_INTEL_X86_WIN_STBS_02" | "NDS_INTEL_X86_LNUX_FLIP_01")
        CURRENT_OS_VERSION="FUSIONOS_2"
        ;;
      "PACE_BCM_MIPS4K_LNUX_GPVR_02" | "SAM_BCM_MIPS4K_LNUX_DARWIN_03")
        CURRENT_OS_VERSION="FUSIONOS_3"
        ;;
      "FUSION_PACE865_BCM7335_LNUX_01")
        CURRENT_OS_VERSION="FUSIONOS_4"
        ;;
      "UPCH_SAMVGW_INTELGRV_LNUX_01")
        CURRENT_OS_VERSION="FUSIONOS_5"
        ;;
    esac

    #
    # If OS Version found update loadrules
    #
    if [ -z "${CURRENT_OS_VERSION}" ]
    then
        echo "Cannot add loadrule for ${CURRENT_PLATFORM} - don't know where to find it."
    else
      #Path known except for the prefix which depends upon platform
      RULES_PATH="${CURRENT_OS_VERSION}/BLD_${CURRENT_PLATFORM}/platform_cfg/${MHSI_BUILD_HOST}"
      STBS_PATH="FUSIONOS_INPUT_DEL_2/DEL_${CURRENT_PLATFORM}"

      # Easiest to do this in directory containing VOBS since each
      # user stores their view in a different location and this also
      # copes with different build platforms.

      echo pushd ../../..
      pushd ../../.. > /dev/null

      #
      # Load required directories and files
      #
      checkDirectoryMissing "${RULES_PATH}"

      # Check STBS only rules
      if [ ${CURRENT_PLATFORM} = ${PLATFORM_STBS} ] && [ ${MHSI_BUILD_HOST} = win32 ]
      then
        # Load only required STBS files
        checkDirectoryMissing "${STBS_PATH}/STBS/Copper"
        checkDirectoryMissing "${STBS_PATH}/doc"
        checkFileMissing      "${STBS_PATH}/Licence.dat"
        checkFileMissing      "${STBS_PATH}/Root.dmx"
      fi

      echo popd
      popd > /dev/null
      echo
    fi
  fi

  # =====================================================
  # Clean the previous build away.
  # =====================================================
  CleanBuildArea ${MHSI_BUILD_ROOT} ${BUILDDIR}

  # =====================================================
  # Show what we are about to build to the user
  # =====================================================
  if [ ${SHOWSTDOUTBUILDOUTPUT} = 0 ]
  then
    ShowMakeInfo ${OUTPUTFILE}
  fi

  if [ ${SCRIPT_TEST_MODE_DONT_BUILD} = 1 ]
  then
    echo
    return
  fi

  # =====================================================
  # Call make!
  # =====================================================
  BUILDLINE="${MAKE_NICE} \
             make NDS_BUILD_ROOT:=${MHSI_BUILD_ROOT}/${BUILDDIR} \
                  NDS_PLATFORM:=${CURRENT_PLATFORM} \
                  NDS_BUILD_PROJECT:=${CURRENT_PROFILE} \
                  ${PLATFORM_ARGS} \
                  NDS_BUILD_TYPE:=${CURRENT_BUILDTYPE} \
                  NDS_PLATFORM_ENDIAN:=${CURRENT_ENDIAN} \
                  NDS_OS_BUILD_TYPE:=release \
                  NDS_HOST:=${MHSI_BUILD_HOST} \
                  NDS_DIAG_MODE:=${DIAG_MODE} \
                  NDS_BOOT_PROCESS:=SCD_Process \
                  NDS_VGV_PROJECT:=${CURRENT_MW_VGV} \
                  NDS_MW_PROJECT:=${CURRENT_MW_PROJ} \
                  NDS_USE_SHORT_INCLUDE_PATH:=NO \
                  NDS_USE_PARALLEL_BUILD:=${PARALLEL_BUILD} \
                  ${CURRENT_DEFINES}"

  if [ ${SHOWSTDOUTBUILDOUTPUT} = 0 ]
  then
    ${BUILDLINE} >> ${OUTPUTFILE} 2>&1
  else
    # CI requires build.txt, MHSI uses build details in the filename.
    ${BUILDLINE} | tee build.txt ${OUTPUTFILE} 2>&1
  fi

  # =====================================================
  # Get the build error counts etc they differ in
  # style between each platform.
  # =====================================================
  if [ ${CURRENT_PLATFORM} = ${PLATFORM_FLIP} -a ${MHSI_BUILD_HOST} = linux ]
  then
    FILES=$(grep -c "g++ -MM" ${OUTPUTFILE})
  elif [ ${CURRENT_PLATFORM} = ${PLATFORM_ST_5100} ]
  then
    FILES=$(grep -c "st20cc -g" ${OUTPUTFILE})
  else
    FILES=$(grep -c "gcc -MM" ${OUTPUTFILE})
  fi

  # =====================================================
  # Get warning and error strings that differ in
  # style between each platform.
  # =====================================================
  if [ ${CURRENT_PLATFORM} = ${PLATFORM_ST_5100} ]
  then
      WARNSTRING="Warning-st20icc"
      CERRSTRING="Error-st20icc"
      LERRSTRING="Error-st20link"
  else
      WARNSTRING="(^|/)(mhsi|test)_.*: warning"
      CERRSTRING="(^|/)(mhsi|test)_.*: error"
      LERRSTRING="] Error "

      if [ ${CURRENT_PLATFORM} != ${PLATFORM_STBS} ]
      then
          WARNSTRING+=":"
          CERRSTRING+=":"
      fi
  fi
  WARNS=$(grep -cE "${WARNSTRING}" ${OUTPUTFILE})
  CERRORS=$(grep -cE "${CERRSTRING}" ${OUTPUTFILE})
  LERRORS=$(grep -cE "${LERRSTRING}" ${OUTPUTFILE})

  FINAL_COMPLETE=$(grep -c "${NDS_PROJECT} MAKE COMPLETED" ${OUTPUTFILE})

  if [ $FINAL_COMPLETE = 0 ]
  then
    RETURN_VALUE=1
  fi

  # =====================================================
  # Show the build information
  # =====================================================
  if [ ${SHOWSTDOUTBUILDOUTPUT} = 0 ]
  then
    ShowBuildInfo ${FILES} ${WARNS} ${CERRORS} ${LERRORS} ${FINAL_COMPLETE}

    if [ ${SHOWERRORSANDWARNINGS} = 1 ]
    then
      grep --colour -nE "${WARNSTRING}" ${OUTPUTFILE}
      grep --colour -nE "${CERRSTRING}" ${OUTPUTFILE}
      grep --colour -nE "${LERRSTRING}" ${OUTPUTFILE}
    fi
  fi

  # Uncomment the following to remove unrequired databases before running on test-o-tron
  # echo "Removing: ${MHSI_BUILD_ROOT}/${BUILDDIR}/${CURRENT_PLATFORM}/${CURRENT_ENDIAN}/fs/NDS/test/upc_db"
  # rm -rf ${MHSI_BUILD_ROOT}/${BUILDDIR}/${CURRENT_PLATFORM}/${CURRENT_ENDIAN}/fs/NDS/test/upc_db/partition 2>/dev/null
  

  # =====================================================
  # Display some helpful startup information
  # =====================================================
  #if [ ${SCRIPT_TEST_MODE_FORCE_CLEAN_AFTER_BUILD} = 0 -a $FINAL_COMPLETE -gt 0 ]
  #then
  #  if [ ${SHOWSTDOUTBUILDOUTPUT} = 0 -o "${RUNBUILD}" == "YES" ]
  #  then
  #    if [ ${CURRENT_PLATFORM} != ${PLATFORM_STBS} -a ${CURRENT_PLATFORM} != ${PLATFORM_ST_5100} -a ${CURRENT_PLATFORM} != ${PLATFORM_FLIP} ]
  #    then
  #      ShowStartUpInformation ${MHSI_BUILD_ROOT} ${BUILDDIR} ${CURRENT_PLATFORM} ${CURRENT_ENDIAN} ${RUN_GCOV} ${RUNBUILD} ${CURRENT_PROJECT} ${CURRENT_BUILDTYPE}
  #    fi
  #    if [ ${CURRENT_PLATFORM} == ${PLATFORM_STBS} -a "${STBS_RUNNING}" == "NO" -a "${RUNBUILD}" == "YES" ]
  #    then
  #      STBS_RUNNING=YES
  #      ${MHSI_BUILD_ROOT}/${BUILDDIR}/${CURRENT_PLATFORM}/${CURRENT_ENDIAN}/STBS/sim.bat &
  #    fi
  #  fi
  #fi

  if [ ${SCRIPT_TEST_MODE_FORCE_CLEAN_AFTER_BUILD} = 0 -a $FINAL_COMPLETE -gt 0 ]
  then
     ShowStartUpInformation ${MHSI_BUILD_ROOT} ${BUILDDIR} ${CURRENT_PLATFORM} ${CURRENT_ENDIAN} ${RUN_GCOV} ${RUNBUILD} ${CURRENT_PROJECT} ${CURRENT_BUILDTYPE}
  fi

  if [ ${SCRIPT_TEST_MODE_FORCE_CLEAN_AFTER_BUILD} = 1 ]
  then
    ForceCleanBuildArea ${MHSI_BUILD_ROOT} ${BUILDDIR}
  fi

}

# Schedule all the builds
for TARGET_NAME in `echo $SELECTED_PLATFORMS | sed -e 's/,/ /g'`
do
  # Get build parameters for the chosen platform
  source targets.sh
  # Decide which unit test profile to build
  # And override the MW_PROJ to make it build as MHSI expects.
  project=dvb_unit
  profile="fusion2_mhsi"

  #case ${MW_PROJ} in
  #"PRODUCT_XSI_HD_PVR" | "BSKYB_HD_PVR" | "BSKYB_PROACTIVE" | "SKIT_HD_PVR")
  #MW_PROJ=PRODUCT_XSI_HD_PVR
  #project=xsi_unit
  #profile="fusion2_sim_PROFILE_A"
  #;;
  #"PRODUCT_DVB_MH_HD_PVR_2" | "PRODUCT_DVB_MH_HD_PVR" | "PRODUCT_IP_CLIENT" | "UPC_GATEWAY" | "UPC_GATEWAY_MHSI" | "UPC_INTERACTIVE_X" | "UPC_IPCLIENT" | "SUNRISE" | "SKYD_HD_PVR" | "TOTT")
  #MW_PROJ=PRODUCT_DVB_MH_HD_PVR_2
  #project=dvb_unit
  #profile="fusion2_sim_PROFILE_B"
  #;;
  #*)
  #echo "Don't know which unit test profile to build for MW profile ${MW_PROJ}"
  #exit -1
  #;;
  #esac


  if [ "xx" = "x${LINT_OUT}x" ] ; then
      LINT_OUT=xml
  fi

  if [ "xx" = "x${NDS_KW_OUT}x" ] ; then
      NDS_KW_OUT=xml
  fi

  # =======================================================
  # Decide if we are going to run GCov or not.
  # =======================================================
  if [ "$RUN_GCOV" == "YES" ] ; then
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

  # =======================================================
  # Decide if we are going to run Klockwork or not.
  # =======================================================
  if [ "$RUN_KW" == "YES" ] ; then
      # Get Klockwork string and append to platform args.
      get_kw_args
      if [ "xx" = "x${KW_STRING}x" ] ; then
          KW_STRING=${NDS_KW_STRING}
      fi
      if [ "x${PLATFORM_ARGS}" = "x" ]; then
          PLATFORM_ARGS=${KW_STRING/%/ NDS_KW_PROFILE:=$NDS_KW_PROFILE NDS_KW_OUT:=$NDS_KW_OUT NDS_KW_CONFIG:=$NDS_KW_CONFIG NDS_TARGET_NAME:=$TARGET_NAME}
      else
          PLATFORM_ARGS=${PLATFORM_ARGS/%/ $KW_STRING/%/ NDS_KW_PROFILE:=$NDS_KW_PROFILE NDS_KW_OUT:=$NDS_KW_OUT NDS_KW_CONFIG:=$NDS_KW_CONFIG NDS_TARGET_NAME:=$TARGET_NAME}
      fi
  fi

  # =======================================================
  # Decide if we are going to Lint or not.
  # =======================================================
  if [ "$RUN_LINT" == "YES" ] ; then
      # Get LINT string and append to platform args.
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

  # Set endianness
  if [ $TARGET_NAME = "skpd-sam0203" ] ;
  then
    endian="BigEndian"
  else
    endian="LittleEndian"
  fi

  # Do the builds
  for type in $MAKE_TYPES
  do
    Builder ${project} ${type} ${NDS_PLATFORM} ${endian} ${profile} ${MW_PROJ} ${BUILD_AND_RUN} ${TARGET_NAME} ${VGV_ARGS} ${MAKE_DEFINES}
  done
done

exit $RETURN_VALUE

