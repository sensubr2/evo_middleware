#!/bin/sh 

if [ $# != 4 ]
then
  echo "Usage : ./nds_build.sh (target) (build_type) (version) (profile)"
  echo " "
  echo "  Target    - biphb1|bizmys1|bizhwb1|bizhwb2|bizkb1|bizths1"
  echo "  BuildType - dbg|rel"
  echo "  Version   - 3.5|3.5.3|4.2"
  echo "  Profile   - general|hdi|general_hbbtv|general_alt|general_alt_pixmap|hdi_alt|general_alt_hbbtv|general_alt_pixmap_hbbtv"
  echo " "
  exit 1
fi


echo
echo "#####################################"
echo "# Building NetFront library for NDS #"
echo "#####################################"
echo 


################# Configure This ##################
#VERSION=3_5
VERSION=4_2
##################################################


MAKER=make


CONFIGS=""
OUTPUT_DIR=""
WORKING_DIR=.
SINGLE_BINARY="YES"
BUILD_MIPS="0" 
BUILD_WIN32="0"
BUILD_ALL="NO" 
BUILD_ST40="0"
BUILD_ARM="0"
BUILD_STBS="0"

BUILD_DEBUG="NO" 

###############################################################################
###############################################################################
##################### TARGET ##################################################
#################### BUILD TYPE ###############################################
if [ $2 = "dbg" ]
then
	BUILD_DEBUG="YES" 

else
	BUILD_DEBUG="NO"
fi

#################### VERSION ##################################################
if [ $3 = "3.5" ]
then
	VERSION=3_5

elif [ $3 = "3.5.3" ]
then
	VERSION=3_5_3

elif [ $3 = "4.2" ]
then
	VERSION=4_2

else
	echo version not defined assuming 4.2
	VERSION=4_2
fi

#################### PROFILE CONFIG ###########################################
if [ $4 = "hdi" ]
then
	PROFILE_DIR=nds_config_hdi
	TANK=1

elif [ $4 = "general_hbbtv" ]
then
	PROFILE_DIR=nds_config_general_hbbtv
	TANK=1

elif [ $4 = "general_alt_hbbtv" ]
then
	PROFILE_DIR=nds_config_general_alt_hbbtv
	TANK=0

elif [ $4 = "general_alt" ]
then
	PROFILE_DIR=nds_config_general_alt
	TANK=0

elif [ $4 = "general_alt_pixmap" ]
then
	PROFILE_DIR=nds_config_general_alt_pixmap
	TANK=0

elif [ $4 = "general_alt_pixmap_hbbtv" ]
then
	PROFILE_DIR=nds_config_general_alt_pixmap_hbbtv
	TANK=0

elif [ $4 = "hdi_alt" ]
then
	PROFILE_DIR=nds_config_hdi_alt
	TANK=0

else
	PROFILE_DIR=nds_config_general
	TANK=1
fi

###############################################################################
###############################################################################
TARGET=$1
echo TARGET=$TARGET
case "$TARGET" in

    biphb1)
    	#Bharti Project - HC7335
	PLATFORM="HOMECAST_BCM_MIPS4K_LNUX_BHARTI_01"
    ;;
    bizmys1)
    	#Bharti Project - MyBox
	PLATFORM="MYBOX_STM_ST40_LNUX_BHARTI_01"
    ;;
    bizhwb1)
        #Bharti Project - HU7325
	PLATFORM="HUAWEI_BCM_MIPS4K_LNUX_BHARTI_01"
    ;;
    bizhwb2)
        #Bharti Project - HU7358
	PLATFORM="HUAWEI_BCM_MIPS4K_LNUX_BHARTI_02"
    ;;
    bizkb1)
        #Bharti Project - KA7325
	PLATFORM="KAON_BCM_MIPS4K_LNUX_BHARTI_01"
    ;;
    bizths1)
        #Bharti Project - TC7111
	PLATFORM="BHARTI_TECHNICOLOR_STM7111_LNUX_01"
    ;;
    *)
	echo 
        echo "ERROR: Unexpected arg 1: Target = $TARGET"
	echo 
        Usage
        exit 1
esac

# PLATFORM variable expected by target/<TARGET>.mk
export PLATFORM
if [ "${PLATFORM}_" == "_" ] 
then
	echo 
        echo "ERROR: PLATFORM variable cannot be empty "
	echo 
        exit 1
fi

TARGET_MK="target/$TARGET.mk"

OUTPUT_DIR="$TARGET/$PLATFORM"

###############################################################################


#echo
#echo "Cleaning output files ..."
#find . -name "*.[od]" | xargs rm -f

echo "=> TARGET=$TARGET "
echo "=> PLATFORM=$PLATFORM "
echo "=> TARGET_MK=$TARGET_MK"
echo "=> VERSION=$VERSION "
echo "=> PROFILE=$PROFILE_DIR "
echo "=> OUTPUT_DIR=$OUTPUT_DIR "
echo "=> BUILD_DEBUG=$BUILD_DEBUG "
echo "=> TANK=$BUILD_DEBUG "
echo

###############################################################################
#   Main Execution
###############################################################################


if [ -f "target/$TARGET.mk" ]
then
	if ./single_target_build.sh $MAKER $TARGET_MK $VERSION $PROFILE_DIR $OUTPUT_DIR $BUILD_DEBUG $TANK;
	then
		echo "Compiled library version $VERSION for $PLATFORM/$TARGET target Succssfully !!!"
		echo "Output directory: $PROFILE_DIR/$OUTPUT_DIR"
	else
		echo "____________________________________________________________"
		echo
		echo "Compilation failed for $TARGET_MK !!!"
		echo "____________________________________________________________"
		echo
		exit 1
	fi
else
	echo "____________________________________________________________"
	echo
	echo "ERROR: File target/$TARGET.mk not exist !!!"	
	echo "____________________________________________________________"
	echo
	exit 1
fi




