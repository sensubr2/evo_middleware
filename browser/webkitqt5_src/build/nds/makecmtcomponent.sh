#!/bin/bash
# =========================================================================
# Name    : makecmtcomponent.sh
# =========================================================================
# Input data:
#           - <Output folder>
#           - <Target name>
# =========================================================================
# Output data:
#           - Output source tree in given <output folder>
#           - Cleaned up data in <output folder>/dist
# =========================================================================
# Prerequisite: This script must be called within a CMT ClearCase component
#           from <COMPONENT_ROOT>/build/nds/ 
# =========================================================================

source ./generic_makecmtcomponent.sh

function replace_2_by_3_in_file_4_and_echo_1
{
        echo -e "$1 in $4"

        #Proceed to substitution
        sed -i 's;'$2';'$3';g' $4
        check_status "Error while applying sed for $4"

}

function CheckToolAndVersion
{
	TmpTool=$1
	eval which $TmpTool
	RETVAL=$?
	if [ $RETVAL -ne 0 ]
	then	echo "======> $TmpTool not in Path"
	else	WhichTmpTool=`which $TmpTool`
		echo "## Which $TmpTool : $WhichTmpTool"
		echo "## Version of $TmpTool : `eval $WhichTmpTool --version`"
	fi

}

function CleanDirIfExists
{
	if [ -d $1 ]
	then runCmdAndCheck "find $1 -maxdepth 1 -mindepth 1 -exec rm -rf {} \;" "0"
	fi
}

function CreateDirIfDoesNOTexist
{
	if [ ! -d $1 ]
	then runCmdAndCheck "mkdir -p $1" "0"
	fi
}

function runCmdAndCheck
{
	eval $1
	RETVAL=$?
	if [ $RETVAL -ne $2 ]
	then
		echo -e "$(date +%Y%m%d_at_%H%M%S) : $0 : ERROR => Exit value: $RETVAL whereas $2 is expected. \t [cmd = $1]"
		exit $RETVAL
	else
		echo -e "$(date +%Y%m%d_at_%H%M%S) : $0 : OK    => Exit value: $RETVAL and $2 was expected. \t [cmd = $1]"
	fi
}


function GenAndInstallAndCheck
{
	TMP_TARGET=$1
	TMP_MODE=$2
	TMP_PROFILE=$3
	
	echo "Generate $LIBNAME for target $TMP_TARGET in mode $TMP_MODE, profile $TMP_PROFILE"

	# Define, Clean and re-create Build and Installation directories
	DIST_MODE="${DIST_DIR}/$TMP_TARGET/$TMP_MODE/$TMP_PROFILE"
	CleanDirIfExists "$DIST_MODE"
	CreateDirIfDoesNOTexist "$DIST_MODE"

	################
	################
	# DEPENDENCIES #
	################
	################
	runCmdAndCheck "cd $SRC_DIR_WEBKITQT5_SRC/build/nds" "0"
	runCmdAndCheck "./tamias -r -o $BUILD_OUTPUT_ABSOLUTE --target $TMP_TARGET --mode $TMP_MODE" "0"
	#Set, and export LIBICU_PATH
	echo "################################### TMP_TARGET: $TMP_TARGET"
	case $TMP_TARGET in
		 UPC-SAMGRVCL-01|UPC-SAMGRVCL-02|upgw-sam0601|upgw-sam0602|upph-sam0501|upph-sam0502|UPC-CISGRVGW-01)
                    echo "UPC: OUTPUT_DIR_LIBICU is $OUTPUT_DIR_LIBICU" 
   	            export LIBICU_PATH="$OUTPUT_DIR_LIBICU48/dist/$TMP_TARGET/full/$TMP_MODE/usr/local"
                   	;;

		VOO-CISC7241-01|BSKYB-SKY97425-01)
                        echo " OUTPUT_DIR_LIBICU is $OUTPUT_DIR_LIBICU" 
   			export LIBICU_PATH="$OUTPUT_DIR_LIBICU/dist/$TMP_TARGET/full/$TMP_MODE/usr/local"
              		;;

                enphub1 | enphub3)
                        echo " OUTPUT_DIR_LIBICU is $OUTPUT_DIR_LIBICU" 
   			export LIBICU_PATH="$OUTPUT_DIR_LIBICU/dist/$TMP_TARGET/full/$TMP_MODE/usr/local"
              		;;

        esac

        if [ -f "$LIBICU_PATH/lib/libicuio.so" ]
        then
            echo " LIBICU retrieval has been OK"
        else
            echo "Force LIBICU rebuild"
            runCmdAndCheck "cd ../../../../THIRD_PARTY_LIBS_2/LIBICU/build/nds" "0"
            echo " PWD is $PWD "
            runCmdAndCheck "./makecmtcomponent.sh -ci_target $TMP_TARGET -o $BUILD_OUTPUT_ABSOLUTE --mode $NDS_BUILD_TYPE" "0"
            runCmdAndCheck "cd $SRC_DIR_WEBKITQT5_SRC/build/nds" "0"
        fi

 	#Check dependancies have been retrieved, or built.
        runCmdAndCheck "find $LIBICU_PATH/lib/libicuio.so" "0"



	#############
	#############
	# RUN BUILD #
	#############
	#############
	# Set Build Cmd, depending on target
	case $TMP_TARGET in
		VOO-CISC7241-01|BSKYB-SKY97425-01|UPC-SAMGRVCL-01|UPC-SAMGRVCL-02|upgw-sam0601|upgw-sam0602|upph-sam0501|upph-sam0502|UPC-CISGRVGW-01)
			TmpBuildScript="makecomponent.sh"
			;;
		enphub1 | enphub3)
			TmpBuildScript="evomakecomponent.sh"
			;;
	esac
	# Go in 'build' dir, and run build cmd
	runCmdAndCheck "cd ${SRC_DIR_WEBKITQT5_SRC}/build" "0"
	runCmdAndCheck "./$TmpBuildScript --buildroot $DIST_MODE --platform $TMP_TARGET --buildtype $TMP_MODE --extra \"CISCO_PROFILE=$TMP_PROFILE ARTIF=1\" " "0"

	#Checks ALL
	for e in $LIST_QT_CHECKS $LIST_WEBKIT_CHECKS ; do runCmdAndCheck "find $DIST_MODE/$e" "0" ; done
}


###############################################
######## COMPONENT OWNER BUILD SECTION ########
########   PLEASE UPDATE FROM THERE!   ########
###############################################
# Requirements for Component Owners: 
#    - on any problem found, exit your build script returning error code different of 0
#    - USE check_status function to exit when return code is not 0, with a specified message

# Library name and version
LIBNAME="qt5/webkit"
LIST_QT_CHECKS="lib/libQt5Network.so qtglue/include/cmcwebkitqt.h include.tar.gz"
LIST_WEBKIT_CHECKS="lib/libQt5WebKit.so"
LIST_SOURCES_CHECKS="cmcwk/.gitignore cmcwk/cfg/getoptions.sh qtbase/.gitignore qtbase/configure qtwebkit/WebKit.pro qtwebkit/Source/WebKit2/Makefile"

# Supported targets
SUPPORTED_TARGETS="BSKYB-SKY97425-01,VOO-CISC7241-01,enphub1,enphub3,UPC-SAMGRVCL-01,UPC-SAMGRVCL-02,upgw-sam0601,upgw-sam0602,upph-sam0501,upph-sam0502,UPC-CISGRVGW-01"
# Supported modes
SUPPORTED_MODES="release,release_dbg,debug"

# Dirs definition / creation
DIST_DIR="${OUTPUT_DIR_WEBKITQT5_SRC}/dist"
CreateDirIfDoesNOTexist "$DIST_DIR"

target_list=`echo $SUPPORTED_TARGETS | sed -e 's/,/\",\"/g' -e 's/^/\"/g' -e 's/$/\"/g'`
mode_list=`echo $SUPPORTED_MODES | sed -e 's/,/\",\"/g' -e 's/^/\"/g' -e 's/$/\"/g'`



# Check target
if [ $TARGET ]
	then
		targets=($(echo $SUPPORTED_TARGETS | sed 's/,/\n/g' | grep -x $TARGET))
		if [ ! $targets ]
		then
			echo "Target \"$TARGET\" is not supported."
			exit -1;
		fi
	else
		echo "You must specify a target (supported targets are $target_list)."
		exit -1;
fi



###########
# MAIN
###########
export PATH=/usr/bin:/bin



if [ $CI_MODE == "1" ]
then
	###
	### Case ci mode
	###
	GenAndInstallAndCheck "$TARGET" "release_dbg" "hawaii"
	GenAndInstallAndCheck "$TARGET" "release" "hawaii"
else
	###
	### Case manual mode
	###
	GenAndInstallAndCheck "$TARGET" "$MODE" "hawaii"
fi

#Mandatory
build_epilogue
