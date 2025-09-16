#!/bin/bash

## File: makecomponent.sh
## Author: various
## Module: XTVFS
## Description: script to run compile xtvfs module and other utilities
## The valid compilations are, parameter for script:
## module only: KO
## module + format utility + cunit: no argument
## xtvfs utility only: UTIL
## module + cunit: BT
## module + format utility: FMT


##################################################################################################################
# When using the -a or --all option, it is possible to override the default list of targets and build types
# that will be run for the different builds.
# To do so, uncomment the below lists, and fill them with the required values
##################################################################################################################
all_targets='upgw-sam0601 fupd-sam0203 pmpv-pac0307 fupd-pac0302 fupv-pac0302 skpd-ams0102'
all_build_types='debug release_dbg release'
NDS_BUILD_TYPE=debug

help_xtvfs()
{
    echo ""
    echo "****************************************************************"
    echo "**                         xtvfs help                         **"
    echo "****************************************************************"
    echo "makecomponent build:"
    echo "          The script can build:"
    echo "          1. both xtvfs module, xtvfs format and xtvfs_process (by default)."
    echo "XTVFS private options (prefebly be after -x arguments):"
    echo "          KO - build xtvfs module only."
    echo "          FMT - build xtvfs format + module."
    echo "          BT - build xtvfs cunit test + module."
    echo "          UTIL - build  xtvfs utils only."
    echo "          ENDIAN <BE|LE>   - force endian."
    echo "          3TB - enable 3TB support."
    echo "common paltforms:"
    echo "          SAM_BCM_MIPS4K_LNUX_DARWIN_03 --> fupd-sam0203"
    echo "          SKYD_PACE866S_BCM7335_LNUX_01 --> pmpv-pac0307"
    echo "          UPCH_SAMVGW_INTELGRV_LNUX_01 --> upgw-sam0601"
    echo "          FUSION_PACE865_BCM7335_LNUX_01 --> fupd-pac0302"
    echo "          AMS_BCM_MIPS4K_LNUX_DARWIN_01 --> skpd-ams0201"
    echo "          AMS_NXP_ARM9_LNUX_DARWIN_03 --> skpd-ams0102"
    echo "-a (all) option:"
    echo "          Target values are ${all_targets}."
    echo "          Build mode values are ${all_build_types}."
    echo "buildtype:"
    echo "          <debug | release | release_dbg>. Default is debug."
    echo "kernel path:"
    echo "          If the variable NDS_KERNEL_PATH is set and exported, it will be used for the kernel root directory,"
    echo "          otherwise the kernel root directory will be ~/tmp."
    echo "results:"
    echo "          Build result can be found in build_result.txt file. Its useful in -a (all) option."
    echo    ""
    echo "****************************************************************"
    echo "**                      general help                          **"
    echo "****************************************************************"
}

##################################################################################################################
# XTVFS parsing 
##################################################################################################################
DISKSIZE=2TB
IS3TB=
# utils always build by itself
UTILS=NO
WITH_FORMAT=YES
KO=YES
BT=YES

arg=($@)
for((i=0 ; $# - $i ; i++))
do
    case ${arg[$i]} in
    "3TB")
	DISKSIZE=3TB
	IS3TB=3TB
    echo BUILD with 3TB support
    ;;
    "UTIL")
	UTILS=YES ; WITH_FORMAT=NO ; KO=NO ; BT=NO
    echo Build XTVFS utility only
    ;;
    "KO")
	UTILS=NO ; WITH_FORMAT=NO ; BT=NO
    echo Build XTVFS module only
    ;;
    "BT")
	UTILS=NO ; WITH_FORMAT=NO
    echo Build XTVFS proccess only
    ;;
    "FMT")
	UTILS=NO ; CUNIT=NO
    echo Build xtvfs_format only
    ;;
    "ENDIAN")
    if [ "${arg[$i+1]}" == "BE" ]; then	
		PLATFORM_ENDIAN="BigEndian"
    elif [ "${arg[$i+1]}" == "LE" ]; then	
		PLATFORM_ENDIAN="LittleEndian"
    fi
    ;;
    ### USED FOR MOR ONLY in CI ###
    "-b" | "--buildroot")
    NDS_BUILD_ROOT="${arg[$i+1]}"
    echo NDS_BUILD_ROOT = $NDS_BUILD_ROOT
    ;;
    "-t" | "--buildtype")
    NDS_BUILD_TYPE="${arg[$i+1]}"
    echo NDS_BUILD_TYPE = $NDS_BUILD_TYPE
    ;;
    "-p" | "--platform" | "--target")
    TARGET_NAME="${arg[$i+1]}"
    echo TARGET_NAME = $TARGET_NAME
    ;;
    "-c" | "--clean")
    CLEAN="clean"
    ;;
    
    ###
    esac
done
echo



# display additional help info regarding xtvfs
if [ "$1" == "-h" ]; then
    help_xtvfs
fi


#####################################################
# FOR MOR COMPILATION in CI
# TARGET MOR-KAON7424-01 is to compile MOR to run on KAON7424-01, the compilation is vtppb1 but the kernel is from CANAL_D-KAON
if [ "${TARGET_NAME}" == "MOR-PACE7335-01"  -o "${TARGET_NAME}" == "MOR-KAON7424-01" ]; then
    pushd ../../../XTV_Low_Level_VOB/XTVFS_Comp/
    if [ x$NDS_BUILD_TYPE == "x" ]
    then
        NDS_BUILD_TYPE=debug
    fi
    echo running: ./compile_mor_cunit.sh $NDS_BUILD_TYPE vtppb1 $IS3TB $CLEAN
    ./compile_mor_cunit.sh $NDS_BUILD_TYPE vtppb1 $IS3TB $CLEAN
    
    #compile xtvfs_format
    if [ "$WITH_FORMAT" == "YES" ]
    then
        ./compile_mor_xtvfs_tools.sh format $NDS_BUILD_TYPE vtppb1 $IS3TB $CLEAN
    fi
    popd
    
    #copy output
    targ=${NDS_BUILD_ROOT}/FUSION_PACE865_BCM7335_LNUX_01/LittleEndian/fs/NDS/bin/
    mkdir -p  $targ
    cp -f ../../../MHC_BUILD/MHC_BuildTree/build/vtppb1/epg/$NDS_BUILD_TYPE/PACE_BCM_MIPS4K_LNUX_VIASAT_01/fs/NDS/bin/xtvfs_process $targ
    chmod 777 $targ/xtvfs_process
    
    #copy xtvfs_format
    if [ "$WITH_FORMAT" == "YES" ]
    then
        cp -f ../../../MHC_BUILD/MHC_BuildTree/build/vtppb1/xtvfs_format/$NDS_BUILD_TYPE/components/processes/xtvfs_format $targ
        chmod 777 $targ/xtvfs_format
    fi
       
    #copy kernel
    mkdir -p $targ/../../../drivers/
	if [ "${TARGET_NAME}" == "MOR-PACE7335-01"  ]; then
		cp -f ../../../FUSIONOS_OUTPUT_DEL_4/KERN_FUSION_PACE865_BCM7335_LNUX_01/LittleEndian/$NDS_BUILD_TYPE/BootImage/vmlinuz $targ/../../../drivers/
	fi
	# for MOR-KAON7424-01 copy the kernel from CANAL_D
	if [ "${TARGET_NAME}" == "MOR-KAON7424-01" ]; then
		cp -f ../../../FUSIONOS_OUTPUT_DEL_8/KERN_CANALD_KAONCO1200S_BCM7424_LNUX_01/LittleEndian/$NDS_BUILD_TYPE/BootImage/vmlinuz $targ/../../../drivers/
	fi
	
    #copy component_startup.sh    
    cp -f ./component_startup.sh $targ/../../../
    
    #copy cunit
    cunit=../../../MHC_BUILD/MHC_BuildTree/components/tools/CUnit-2.0-2
    src=../../../MHC_BUILD/MHC_BuildTree/components/xtv/xtvser/xtvfs
    mkdir -p $targ/groups
    mkdir -p $targ/suites
    chmod -R 777 $targ/groups
    chmod -R 777 $targ/suites
    cp -u $cunit/Share/CUnit-Run.* $targ
    cp -u $cunit/Share/CUnit-List.* $targ
    cp -u $src/test/cunit/groups/*.grp $targ/groups/
    cp -u $src/test/cunit/suites/*.sut $targ/suites/
    cp -u $src/test/cunit/scripts/*.* $targ/
 
    echo "NDS_BUILD_PROJECT = mor"
    exit 0
fi

# Define NDS_SPK_VARIANT for platforms that need it. 
case $TARGET_NAME in 
	fug1-sam0601)
		export NDS_SPK_VARIANT=debug.initramfs
	;;
	upgw-sam0601)
		export NDS_SPK_VARIANT=debug.initramfs
	;;
	UPC-SAMGRVGW*) 
		export NDS_SPK_VARIANT=debug.initramfs
	;;
	CANALD-KAON7424-01)
		export NDS_SPK_VARIANT=debug
	;;
esac
##################################################################################################################
# It is possible to define one's own targets. 
# Targets which have the same name and variant as existing ones WILL OVERRIDE the ones defined by the generic build system
# This may be necessary in case one needs to use a different NDS_MW_PROJECT for instance
# variant may be used to run different builds and tests on the same configuration (in this case it will usually be the 
# NDS_MW_PROJECT which will changed)
# 
# It is possible to create component specific NDS_MW_PROJECT. Templates are available in the build/scripts/templates directory
# Make sure that the name is not the same as an official NDS_MW_PROJECT and store it in the $(NDS_BUILD_PROJECT) directory
#
# Params here are target name, variant, NDS_PLATFORM, target args, NDS_VGV_PROJECT, configuration profile, NDS_MW_PROJECT
#
##################################################################################################################
#TARGET_PLATFORMS=(skpd-sbs0102 1 NDS_INTEL_X86_WIN_STBS_02 " " darwin BASESET BSKYB_HD_PVR
#                  fupd-nat0302 0 NDS_INTEL_X86_NATIVE " " darwin BASESET PRODUCT_XSI_HD_PVR
#                  fupv-pac0302 2 FUSION_PACE865_BCM7335_LNUX_01 " " gpvr BASESET  PRODUCT_DVB_MH_HD_PVR)

# DO NOT REMOVE THIS LINE
source scripts/make_component/gen_makecomponent.sh


##################################################################################################################
# Parameters that may depend on the target can be defined here
# At this stage, TARGET_NAME, NDS_PLATFORM, NDS_VGV_PROJECT and NDS_MW_PROJECT are available:
#
##################################################################################################################
component_settings()
{
    # clean result file only once
    if [ "xx" = "x${FIRST_CALL}x"  ]; then
        echo "" > build_result.txt
        FIRST_CALL=done
    fi 
    
    if [ "YES" == $UTILS ]; then
        # project for building xtvfs_utils
        NDS_BUILD_PROJECT="xtvfs_utils"
        MOREARGS+=" NDS_DEFINES+=XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB"
    else
		# project for building xtvfs.ko and xtvfs_format (if enabled)
		NDS_BUILD_PROJECT="xtvfs_format_and_module"
    fi
        
    # if NDS_BUILD_TYPE is not set default build type is release_dbg.
    # (it defines in build\makefile in param NDS_BUILD_TYPE_DEFAULT)
    # we want default NDS_BUILD_TYPE to be debug so if NDS_BUILD_TYPE 
    # was not set we set it ourself with debug
    if [ x$NDS_BUILD_TYPE == "x" ]
    then
        NDS_BUILD_TYPE=debug
    fi

    # in case -all option was set, component_settings will be called several times
    # and we need to update NDS_PLATFORM and NDS_BUILD_TYPE
    if [ "$BUILD_ROOT_SET" == "yes" ] ; then
        NDS_BUILD_ROOT=$HOME/FusionXtvfs/$NDS_PLATFORM/$NDS_BUILD_TYPE
    fi
    
    # Default build root in case anyone forgets it
    if [ "xx" = "x${NDS_BUILD_ROOT}x" ] ; then
        BUILD_ROOT_SET="yes"
        # in order to avoid compilation error of "ERROR: Inconsistency in DEFINES" 
        # of build types we added to NDS_BUILD_ROOT path the NDS_BUILD_TYPE.
        NDS_BUILD_ROOT=$HOME/FusionXtvfs/$NDS_PLATFORM/$NDS_BUILD_TYPE
    fi 
            
    get_nds_kernel_path
    
    # in EXTRA we set xtvfs comp params to be passed in the make call
    if [ x$PLATFORM_ENDIAN != "x" ]; then
        EXTRA="NDS_PLATFORM_ENDIAN="$PLATFORM_ENDIAN
    fi
    EXTRA=${EXTRA}" NDS_KERNEL_PATH=$NDS_KERNEL_PATH PLATFORM_HELPER_LIBS:= WITH_FORMAT=$WITH_FORMAT"	
    EXTRA=${EXTRA}" XTVFS_3TB=$DISKSIZE"
}

get_nds_kernel_path()
{
    if [ x$NDS_KERNEL_PATH == "x" ]
        then
        export NDS_KERNEL_PATH=~/tmp
    fi
    echo --- NDS_KERNEL_PATH = $NDS_KERNEL_PATH
}

##################################################################################################################
# If you have a component THAT DOES NOT FOLLOW THE USUAL RULES for LINT or GCOV
# (run Lint on files in src and test subdirectories, run GCOV on files in src subdirectories)
# you can specify your LINT or GCOV string.
#
# PLEASE MAKE SURE THIS IS REALLY NECESSARY FOR YOUR COMPONENT
#
##################################################################################################################
#LINT_STRING="NDS_LINT_memman=$LINT_OUT"
#GCOV_STRING="NDS_GCOV_memman=YES"


##################################################################################################################
# In case the generic text displayed to run your test
# is not convenient, it is possible to override it
# in a display_test function
##################################################################################################################
display_test()
{
    # do nothing
    return 0
}

##################################################################################################################
# It is possible to define here actions to perform after the build
# By returning a value different from 0 in case of error,
# the global script will exit with the same error number
# Please don't use the code error 1, which is already used for
# build failure
##################################################################################################################
postbuild()
{   
	if [ "YES" == $BT ] ; then
    	echo "building unit test"
     	export NDS_BUILD_ROOT
		./bt.sh ${NDS_PLATFORM} "${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/bin" $IS3TB 2>&1 | tee build_unit_test_${TARGET_NAME}_${NDS_BUILD_TYPE}.txt
	fi

	rm -rf ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/drivers/xtvfs.ko
	cp -f ${NDS_BUILD_ROOT}/xtvfs/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/${NDS_BUILD_TYPE}/components/file_systems/xtvfs/src/xtvfs.ko ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/drivers/xtvfs.ko
	
	if [ $WITH_FORMAT == YES ]
	then
    	rm -rf ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/bin/xtvfs_format
		cp -f ${NDS_BUILD_ROOT}/XtvfsFormat/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/bin/xtvfs_format ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/bin/xtvfs_format
	fi

	chmod 777 "${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/bin"
	cp -f ./component_startup.sh ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/
	result | tee -a build_result.txt
	return $RESULT_RET 
}

result()
{	
    RESULT_RET=0
	echo ""
    echo "***********************************************************************" 
    echo "${NDS_PLATFORM}, ${NDS_BUILD_TYPE}:"
    
    # NDS_PLATFORM_ENDIAN is figured form the platform_cfg. 
    # if we set the andian - we set our endian
    if [ x$PLATFORM_ENDIAN != "x" ] ; then
        NDS_PLATFORM_ENDIAN=$PLATFORM_ENDIAN 
    fi

    if [ "YES" == $UTILS ] ; then
		if [ -e ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/bin/xtvfs_utils ]
		then
        	echo ""
        	echo "The xtvfs utility that was created is xtvfs_utils, and is located in:"
        	echo "${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/bin/xtvfs_utils"
		else
			echo "Failed to build xtvfs_utils!!"
			RESULT_RET=1;
		fi
    else
        if [ $WITH_FORMAT == YES ] ; then
            if [ -e ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/bin/xtvfs_format ]
			then
				echo ""
            	echo "The format utility that was created is xtvfs_format, and is located in:"
            	echo "${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/bin/xtvfs_format"
			else
				echo "Failed to build xtvfs_format!!"
				RESULT_RET=1;
			fi
        fi
        if [ "YES" == $BT ] ; then
            if [ -e ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/bin/xtvfs_process ]
			then
            	echo ""
            	echo "The xtvfs process that was created is xtvfs_process, and is located in:"
           		echo "${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/bin/xtvfs_process"
			else
				echo "Failed to build xtvfs_process!!"
				RESULT_RET=1;
			fi
        fi
		if [ -e ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/drivers/xtvfs.ko ]
		then
			echo ""
	        echo "The kernel module that was created during the compilation is xtvfs.ko and is in:"
    	    echo "${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/drivers/xtvfs.ko"
		else
			echo "Failed to build xtvfs.ko"
			RESULT_RET=1;
		fi
    fi

    echo ""
    echo "***********************************************************************"  
    echo ""
	return $RESULT_RET
}

# DO NOT REMOVE THIS LINE

run_make

