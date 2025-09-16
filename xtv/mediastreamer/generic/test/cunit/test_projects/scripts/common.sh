#!/bin/bash

if [ -z $NIGHT ] ; then
    USER_WINDOWS_RESULTS_DIR=\\\\leon.il.nds.com\\$USER\\cunit\\results # used for email report since logs will be accessed from windows.
    USER_LINUX_RESULTS_DIR=~/cunit/results
else
    if [ $NIGHT -eq 1 ] ; then
    # used for email report since logs will be accessed from windows.
	USER_WINDOWS_RESULTS_DIR=\\\\leon.il.nds.com\\mnt_ms\\stb_storage\\7401_fs\\build\\ms\\nigthly_auto_run_output\\$(date +"%d-%m-%y")
	USER_LINUX_RESULTS_DIR=/mnt/ms/stb_storage/7401_fs/build/ms/nigthly_auto_run_output/$(date +"%d-%m-%y")
    else
	USER_WINDOWS_RESULTS_DIR=\\\\leon.il.nds.com\\$USER\\cunit\\results # used for email report since logs will be accessed from windows.
	USER_LINUX_RESULTS_DIR=~/cunit/results
    fi
fi
LOG_NAME=cunit_mw.log

STB_MAP_FILE=/users/ms/bin/stb_map.sh
LOCKS_FOLDER=/mnt/ms/stb_storage/tmp

HOST_STB_RUN_OUTPUT_PATH="/mnt/ms/stb_storage/7401_fs/build/ms/stb_running_output"
HOST_STB_RUN_OUTPUT_MNT="10.63.7.58:/ms/stb_storage/7401_fs/build/ms/stb_running_output"
ROOT_PATH=""
if [ "$STB_TYPE" = "dbs" ] ; then
    ROOT_PATH="/NDS"
fi
TARGET_STB_RUN_OUTPUT_PATH=$ROOT_PATH"/stb_running_output"
BUILD_OUTPUT_PATH=$ROOT_PATH"/build"
FIFO_OUTPUT_PATH=$ROOT_PATH"/fifo"
NDS_OUTPUT_PATH="/NDS"

DEBUGGIN=0 # when wish to debug the scripts themself run wth debugging

# files that are create by the cunit itself will start with this prefix 
# currently the files are : status file .st and result .xml
CUNIT_FILES_PREFIX="mscunit"

#echo "LOG_NAME=$LOG_NAME"
export LOG_NAME=$LOG_NAME

# Generic functions + reads default parameters

ReadYOrN()
{
    prompt=$1
    default=$2

    if [ "$default" = "y" ] || [ "$default" = "n" ] ; then
	if [ ! -z "$prompt" ] ; then
	    echo -n "$prompt [$default] "
	fi
	read ans
	while [ "$ans" != "y" ] && [ "$ans" != "n" ] && [ ! -z "$ans" ] ; do
	    echo -n "Please enter y/n [$default] "	
	    read ans
	done
	if [ -z "$ans" ] ; then
	    ans=$default
	fi	
    else
	if [ ! -z "$prompt" ] ; then
	    echo -n "$prompt"
	fi
	read ans
	while [ "$ans" != "y" ] && [ "$ans" != "n" ] ; do
	    echo -n "Please enter y/n "	    
	    read ans
	done
    fi

    if [ $ans = "y" ] ; then 
	return 1
    else
	return 0
    fi
}

ReadNum()
{
    min=$1
    max=$2
    default=$3 # if not null - there is default
    no_prompt=$4 # if not null - do no print prompt

    if [ -z $no_prompt ] ; then
	echo -n "> "
	if [ ! -z "$default" ] ; then
	    echo -n "[$default] "
	fi
    fi
    read ans
    nodigits="$(echo $ans | sed 's/[[:digit:]]//g')"
    if [ -z $ans ] && [ ! -z $default ] ; then
	repeat=n
    elif [ ! -z $ans ] && [ -z $nodigits ] && [ $ans -ge $min ] && [ $ans -le $max ] ; then
	repeat=n
    else
	repeat=y
    fi

    while [ $repeat == y ] ; do
        echo "\"$ans\" is not valid, please answer enter a valid option"
	echo -n "> "
	read ans
	nodigits="$(echo $ans | sed 's/[[:digit:]]//g')"
	if [ -z $ans ] && [ ! -z $default ] ; then
	    repeat=n
	elif [ ! -z $ans ] && [ -z $nodigits ] && [ $ans -ge $min ] && [ $ans -le $max ] ; then
	    repeat=n
	else
	    repeat=y
	fi
    done

    if [ -z $ans ] ; then
	ReturnVal=$default
    else
	ReturnVal=$ans
    fi
    return 0
}

# read multiple lines of text and sends them to the standard output.
# Accepts a "header" string and prints it also to the standard output (before the first line), 
# but only in the case where the text is not empty (i.e. if the first input is not ".").
ReadAndEchoMultilineText()
{
    header=$1
    header_printed="false"

    line="start"
    while [ "$line" != "." ] ; do
	read line
	if [ "$line" != "." ] ; then
	    if [ $header_printed == "false" ] ; then
		echo $header
		header_printed="true"
	    fi
	    echo $line
	fi
    done
}

CountDown()
{
    time=$1
    message=$2

    i=$time
    
    while [ $i -ge 1 ] ; do
	printf "\r"
	printf "$message" $i
	sleep 1
	i=$(($i-1))
    done
    
    printf "\r\n"
}

SetTestProjectArg()
{
    # verify that we are in a folder under test_projects
    parent=`$VOBS_DIR/CMS_MEDIA_SERVICES/Media_Streamer/generic/tools/bin/realpath ..`

    TEST_PROJECT=""

    if [ "$parent" == "$VOBS_DIR/CMS_MEDIA_SERVICES/Media_Streamer/generic/test/cunit/test_projects" ]; then
	TEST_PROJECT=`pwd | sed 's|.*/\(.*\)|\1|g'`
    fi

    if [ "$TEST_PROJECT" == "scripts" ] || [ "$TEST_PROJECT" == "" ]; then 
	echo "SetTestProjectArg must be run from a test project directory. Exiting"
	exit 1
    fi
}


SetHostAndBinPath()
{
    MW_TYPE=$1

    #for PLATFORM name and ENDIAN
    StbTypeToPlatform $2

    BUILD_ROOT_EXTENTION=$3
    if [ "$BUILD_ROOT_EXTENTION" != "" ] ; then
	BUILD_ROOT_EXTENTION="_$BUILD_ROOT_EXTENTION"
    fi
    
    # This function relies on proj_params being already "sourced" to this script and "TEST_PROJECT" being set.

    if [ "$TEST_PROJECT" == "" ] || [ "$BUILD_TYPE" == "" ] || [ "$PLATFORM" == "" ] ; then	
	echo "TEST_PROJECT=$TEST_PROJECT, MSL_RELEASE=$MSL_RELEASE, BUILD_TYPE=$BUILD_TYPE, PLATFORM=$PLATFORM, ENDIAN=$ENDIAN"
	echo "not all arguments required for SetHostPath are set."
	exit 1
    fi
    
    if [ "$MW_TYPE" == "fusion" ] ; then
	if [ $ENDIAN == "" ] ; then 
	    echo "ENDIAN=$ENDIAN"
	    echo "ENDIAN is not set"
	    exit 1
	fi
	HOST_MNT_BASE="10.63.7.58:/ms/stb_storage/7401_fs/build/$USER/cunit/$TEST_PROJECT$BUILD_ROOT_EXTENTION"
	HOST_PATH_BASE="/mnt/ms/stb_storage/7401_fs/build/$USER/cunit/$TEST_PROJECT$BUILD_ROOT_EXTENTION"

	BUILD_ROOT=$HOST_PATH_BASE
	BUILD_ENDIAN_PATH=$BUILD_ROOT/$PLATFORM/$ENDIAN
	HOST_MSL_AUTOMATION_PATH="/mnt/ms/stb_storage/7401_fs/build/$USER/cunit/$TEST_PROJECT/automation"
	HOST_BIN_PATH="$BUILD_ROOT/$PLATFORM/$ENDIAN/fs/NDS/bin"

	# HOST_MNT is the nfs path on which the target (i.e. the STB) should mount
	HOST_MNT="$HOST_MNT_BASE/$PLATFORM/$ENDIAN"
	# TARGET_BIN_PATH is the way the target (the STB) sees the path to the binary once the HOST_MNT was mounted on /host
	TARGET_BIN_PATH="/host/fs/NDS/bin"

    elif [ "$MW_TYPE" == "mor" ] ; then
	HOST_MNT="10.63.7.58:/ms/stb_storage/7401_fs/build/$USER/cunit/$TEST_PROJECT/NDS"
	HOST_BIN_PATH="/mnt/ms/stb_storage/7401_fs/build/$USER/cunit/$TEST_PROJECT/NDS/bin"
	TARGET_BIN_PATH="/NDS/bin"
    else
	echo "Error: MW type $MW_TYPE not supported ..."
	exit 1
    fi
}

DeletePdmVersionFile()
{
# this is a file that is created by the new msl env and has to be deleted in order to compile the old msl env
# Always try to delete this file (even if it does not exist)
    echo "delete file pdm_version.c that was generated by build scripts"
    echo "rm -f $vobs_dir/CMS_INTEGRATION/msa/build/components/system_resource_management/pdm/src/pdm_version.c"
    rm -f $VOBS_DIR/CMS_INTEGRATION/msa/build/components/system_resource_management/pdm/src/pdm_version.c
}

DeleteSomeFiles()
{

    echo -n "removing some files ..."

# Remove files that may have been created during run.
# These files cause build to fail because some high level makefile tries to chmod
# all files in these directories. Since this is not done with "-f" flag, it fails becuase of permissions.
    rm -f $HOST_BIN_PATH/../config/bsysconfig.bin

# workaround - delete some file that is sometime accidently created and causes problems
    DeletePdmVersionFile

    echo "\tdone"

}

exec_print()
{
    echo $1
    eval $1
}

GetTime()
{
    GetTimeResult=`date +%H:%M:%S`
}

# print the given message with the current time in the beginning.
PrintWithTime()
{
    message=$1
    GetTime  
    printf "$GetTimeResult $message\r\n" 
}

killtree() 
{ 
    local _pid=$1
    for _child in $(ps -o pid --no-headers --ppid ${_pid}); do
	killtree ${_child}
    done
    echo kill ${_pid} 
    kill ${_pid} 
} 

StbTypeToPlatform()
{
    STB_TARGET=$1
   
# resolve build platform according to target STB
    if [ "$STB_TARGET" == "viasat_m6" ] ; then
	PLATFORM=vtppb1	
    elif [ "$STB_TARGET" == "dbs" ] ; then
	PLATFORM=enpab2
    elif [ "$STB_TARGET" == "topd-pac0305" ] ; then
	PLATFORM=SUNRISE_PACE865_BCM7335_LNUX_01
	ENDIAN=LittleEndian
    elif [ "$STB_TARGET" == "pmpv-pac0307" ] ; then
	PLATFORM=SKYD_PACE866S_BCM7335_LNUX_01
  	ENDIAN=LittleEndian
    elif [ "$STB_TARGET" == "fupv-pac0302" ] ; then
	PLATFORM=FUSION_PACE865_BCM7335_LNUX_01
  	ENDIAN=LittleEndian
    elif [ "$STB_TARGET" == "fupd-pac0302" ] ; then
	PLATFORM=FUSION_PACE865_BCM7335_LNUX_01
	ENDIAN=LittleEndian
    elif [ "$STB_TARGET" == "upze-sam0401" ] ; then
	PLATFORM=UPCH_SAMVGW_INTELGRV_LNUX_01
	ENDIAN=LittleEndian
    elif [ "$STB_TARGET" == "upgw-sam0601" ] ; then
	PLATFORM=UPCH_SAMVGW_INTELGRV_LNUX_01
	ENDIAN=LittleEndian
    elif [ "$STB_TARGET" == "skad-ams0201" ] ; then
	PLATFORM=AMS_BCM_MIPS4K_LNUX_DARWIN_01
	ENDIAN=BigEndian
    elif [ "$STB_TARGET" == "CANALD-KAON7356-01" ] ; then
	PLATFORM=CANALD_KAONCO1200C_BCM7356_LNUX_01
	ENDIAN=LittleEndian
    elif [ "$STB_TARGET" == "cgdv-bcm0702" ] ; then
	PLATFORM=REF_BCM97425_BCM7425_LNUX_01
	ENDIAN=LittleEndian
    elif [ "$STB_TARGET" == "CANALD-KAON7424-01" ] ; then
	PLATFORM=CANALD_KAONCO1200S_BCM7424_LNUX_01
	ENDIAN=LittleEndian
    elif [ "$STB_TARGET" == "skad-nds0201" ]  ; then
	PLATFORM=NDS_INTEL_X86_NATIVE
	ENDIAN=LittleEndian
    elif [ "$STB_TARGET" == "fupd-nds0201" ]  ; then
	PLATFORM=NDS_INTEL_X86_NATIVE
	ENDIAN=LittleEndian
    else
	echo "Error: STB type $STB_TARGET not supported yet..."
	exit 1
    fi

    echo "STB_TARGET = $STB_TARGET, PLATFORM = $PLATFORM, ENDIAN = $ENDIAN"

}


# if [ -z "$STB_IP" ] ; then
#     echo -n "Enter STB IP address (to skip export STB_IP) : "
#     read STB_IP
#     ReadYOrN "IP is $STB_IP is this correct? " "y"
#     while [ $? -eq 0 ] ; do
# 	echo -n "Enter STB IP address: "
# 	read STB_IP
# 	ReadYOrN "IP is $STB_IP is this correct? " "y"
#     done
# fi
# 
# if [ -z "$STB_RPC" ] ; then
#     ReadYOrN "Is the STB connected to RPC socket (for cold reboots)? " "y"
#     if [ $? -eq 1 ] ; then
# 	echo -n "Enter STB RPC socket number (to skip export STB_RPC) : "
# 	ReadNum 1 8
# 	STB_RPC=$ReturnVal
# 	ReadYOrN "RPC socket number is $STB_RPC is this correct? " "y"
# 	while [ $? -eq 0 ] ; do
# 	    echo -n "Enter STB RPC socket number (to skip export STB_RPC) : "
# 	    ReadNum 1 8
# 	    STB_RPC=$ReturnVal
# 	    ReadYOrN "RPC socket number is $STB_RPC is this correct? " "y"
# 	done
#     fi
# fi
