#!/bin/bash
#set -x
# =========================================================================
# Name    : generic_makemhacomponent.sh
# =========================================================================
# Role    : This scripts provides all basic set of functions to build
#           - a Middleware Component
#           - an external library component
#           
#           In addition, for Middleware Components, this script prepares
#           the required data for running associated tests in CI
#           
# =========================================================================
# Input data:
#           - combination of PTMF or given CI matching target 
#             (e.g. ZON_ST40_CC14_0_1 matches ZON/ST40_CC14_0_1/vanilla/release_dbg)
#           - output folder that must be writable
#           - Optionnally: 
#               - a given reference MVM (to get all missing dependencies)
#               - a given target binary build (default is dynamically determined from ini files)
# =========================================================================
# Output data:
#           - output folder will contain build output and CI data for tests
# =========================================================================
# Prerequisite: 
#           - This script must be SOURCED from a makemhacomponent.sh
# =========================================================================
# Scripts called :
#           - get_build_target.sh (from MHA_TEST_ENV component) 
# =========================================================================
   
#######################################
######## ENVIRONMENT VARIABLES ########
#######################################
#Absolute path of component root
COMPONENT_ROOT=`cd "${PWD}/../.."; pwd`

#Overload WEBKITQT component
export SRC_COMPO_OF_WEBKITQT48_BLD=WEBKITQT48_SRC
export SRC_COMPO_OF_WEBKITQT5_BLD=WEBKITQT5_SRC


# List of valid targets available within CI
# Raise a CI mantis call to add new ones (and then update this list once ok)
# CiTarget 				PROJECT_NAME	TARGET		FLAVOR	MODE CLIENT 
ci_targets=(ST40_CC11_0_2		none 		ST40_CC11_0_2 	none	release_dbg none
ST40_CC12_0_0				none		ST40_CC12_0_0	none	release_dbg none
ST40_CC12_0_1				none		ST40_CC12_0_1	none	release_dbg none
ST40_CC12_0_2				none		ST40_CC12_0_2	none	release_dbg none
ST40_CC14_0_0				none		ST40_CC14_0_0	none	release_dbg none
ST40_CC14_0_1				none		ST40_CC14_0_1	none	release_dbg none
ST40_CC15_0_0				none		ST40_CC15_0_0	none	release_dbg none
ST40_CC15_0_2				none		ST40_CC15_0_2	none	release_dbg none
ST40_CC17_1_0               none        ST40_CC17_1_0   none    release_dbg none
BCM_LNX_1_0_0				none		BCM_LNX_1_0_0	none	release_dbg none
BCM_LNX_1_0_1 				none 		BCM_LNX_1_0_1 	none 	release_dbg none
BCM_LNX_1_0_2 				none 		BCM_LNX_1_0_2 	none 	release_dbg none
BCM_LNX_4_5_4 				none 		BCM_LNX_4_5_4 	none 	release_dbg none
BCM_LNX_4_5_4_ARM               none        BCM_LNX_4_5_4_ARM   none    release_dbg none
REF-CISC7900-RDK            none        REF-CISC7900-RDK    none    release_dbg none
INTEL_CC_1_0_0				none		INTEL_CC_1_0_0	none	release_dbg none
CANALD-KAON7356-01          none        CANALD-KAON7356-01  none    release_dbg none
CANALD-KAON7424-01          none        CANALD-KAON7424-01  none    release_dbg none
CSATG5_ST40_CC14_0_0			CSATG5		ST40_CC14_0_0 	vanilla	release_dbg none
CSATG5_ST40_CC15_0_0			CSATG5		ST40_CC15_0_0 	vanilla	release_dbg none
OPENCSATG5_ST40_CC14_0_0		OPENCSATG5	ST40_CC14_0_0 	vanilla	release_dbg none
OPENCSATG5_ST40_CC15_0_0		OPENCSATG5	ST40_CC15_0_0 	vanilla	release_dbg none
CSATG5_ST40_CC14_0_0_GCOV		CSATG5		ST40_CC14_0_0 	vanilla	release_dbg CODECOVE
CSATG5_ST40_CC15_0_0_GCOV		CSATG5		ST40_CC15_0_0 	vanilla	release_dbg CODECOVE
OPENCSATG5_ST40_CC14_0_0_GCOV		OPENCSATG5	ST40_CC14_0_0 	vanilla	release_dbg CODECOVE
OPENCSATG5_ST40_CC15_0_0_GCOV		OPENCSATG5	ST40_CC15_0_0 	vanilla	release_dbg CODECOVE
CSATG5_ST40_CC14_0_0_SAMSUNG		CSATG5		ST40_CC14_0_0	samsung	release_dbg none
CSATG5_ST40_CC15_0_0_SAMSUNG		CSATG5		ST40_CC15_0_0	samsung	release_dbg none
OPENCSATG5_ST40_CC14_0_0_SAMSUNG	OPENCSATG5	ST40_CC14_0_0	samsung	release_dbg none
OPENCSATG5_ST40_CC15_0_0_SAMSUNG	OPENCSATG5	ST40_CC15_0_0	samsung	release_dbg none
CSATG5_ST40_CC14_0_0_SAMSUNG_GCOV	CSATG5		ST40_CC14_0_0	samsung	release_dbg CODECOVE
CSATG5_ST40_CC15_0_0_SAMSUNG_GCOV	CSATG5		ST40_CC15_0_0	samsung	release_dbg CODECOVE
OPENCSATG5_ST40_CC14_0_0_SAMSUNG_GCOV	OPENCSATG5	ST40_CC14_0_0	samsung	release_dbg CODECOVE
OPENCSATG5_ST40_CC15_0_0_SAMSUNG_GCOV	OPENCSATG5	ST40_CC15_0_0	samsung	release_dbg CODECOVE
KDGPVR_BCM_LNX_1_0_0 			KDGPVR		BCM_LNX_1_0_0 	vanilla release_dbg none
OPENKDGPVR_BCM_LNX_1_0_0 		OPENKDGPVR	BCM_LNX_1_0_0 	vanilla release_dbg none
KDGPVR_BCM_LNX_1_0_0_GCOV		KDGPVR		BCM_LNX_1_0_0 	vanilla release_dbg CODECOVE
OPENKDGPVR_BCM_LNX_1_0_0_GCOV		OPENKDGPVR	BCM_LNX_1_0_0 	vanilla release_dbg CODECOVE
KDGHDZ_ST40_CC14_0_1 			KDGHDZ		ST40_CC14_0_1 	vanilla release_dbg none
OPENKDGHDZ_ST40_CC14_0_1 		OPENKDGHDZ	ST40_CC14_0_1 	vanilla release_dbg none
KDGHDZ_ST40_CC14_0_1_GCOV		KDGHDZ		ST40_CC14_0_1 	vanilla release_dbg CODECOVE
OPENKDGHDZ_ST40_CC14_0_1_GCOV		OPENKDGHDZ	ST40_CC14_0_1 	vanilla release_dbg CODECOVE
KDGPVR_FLIP	 			KDGPVR		flip	 	vanilla release_dbg none
KDGPVR_LINUX2_2         KDGPVR      flip        vanilla release_dbg none
KDGPVR_LINUX2_2_GCOV    KDGPVR      flip        vanilla release_dbg CODECOVE
KDGPVR_LINUX2_2_GCOV_VGRI KDGPVR    flip        vanilla release_dbg VALGRIND:CODECOVE
KDGPVR_LINUX2_2_VGRI    KDGPVR      flip        vanilla release_dbg VALGRIND
KDGPVR_ST40_CC11_0_2 			KDGPVR		ST40_CC11_0_2 	vanilla release_dbg none
KDGPVR_ST40_CC11_0_2_GCOV		KDGPVR		ST40_CC11_0_2 	vanilla release_dbg CODECOVE
KDGPVR_ST40_CC12_0_0 			KDGPVR 		ST40_CC12_0_0 	vanilla release_dbg none
KDGPVR_ST40_CC12_0_0_GCOV		KDGPVR 		ST40_CC12_0_0 	vanilla release_dbg CODECOVE
KDGPVR_ST40_CC14_0_1 			KDGPVR 		ST40_CC14_0_1 	vanilla release_dbg none
OPENKDGPVR_ST40_CC14_0_1 		OPENKDGPVR 	ST40_CC14_0_1 	vanilla release_dbg none
KDGPVR_ST40_CC14_0_1_GCOV		KDGPVR 		ST40_CC14_0_1 	vanilla release_dbg CODECOVE
OPENKDGPVR_ST40_CC14_0_1_GCOV		OPENKDGPVR 	ST40_CC14_0_1 	vanilla release_dbg CODECOVE
VODAFONE_ST40_CC11_0_2 			VODAFONE	ST40_CC11_0_2 	vanilla release_dbg none
OPENVODAFONE_ST40_CC11_0_2 		OPENVODAFONE	ST40_CC11_0_2 	vanilla release_dbg none
VODAFONE_ST40_CC11_0_2_GCOV		VODAFONE	ST40_CC11_0_2 	vanilla release_dbg CODECOVE
OPENVODAFONE_ST40_CC11_0_2_GCOV		OPENVODAFONE	ST40_CC11_0_2 	vanilla release_dbg CODECOVE
ZON_ST40_CC11_0_2 			ZON 		ST40_CC11_0_2 	vanilla release_dbg none
OPENZON_ST40_CC11_0_2 			OPENZON 	ST40_CC11_0_2 	vanilla release_dbg none
UPC-CISGRVGW-01                 none        UPC-CISGRVGW-01 none    release_dbg none
UPC-SAMGRVCL-01                 none        UPC-SAMGRVCL-01 none    release_dbg none
UPC-SAMGRVCL-02                 none        UPC-SAMGRVCL-02 none    release_dbg none
upph-sam0501                    none        upph-sam0501    none    release_dbg none
upph-sam0502                    none        upph-sam0502    none    release_dbg none
upgw-sam0601                    none        upgw-sam0601    none    release_dbg none
upgw-sam0602                    none        upgw-sam0602    none    release_dbg none
ZON_ST40_CC11_0_2_GCOV 			ZON 		ST40_CC11_0_2 	vanilla release_dbg CODECOVE
OPENZON_ST40_CC11_0_2_GCOV 		OPENZON 	ST40_CC11_0_2 	vanilla release_dbg CODECOVE
ZON_ST40_CC14_0_1 			ZON 		ST40_CC14_0_1 	vanilla release_dbg none
OPENZON_ST40_CC14_0_1 			OPENZON 	ST40_CC14_0_1 	vanilla release_dbg none
ZON_ST40_CC14_0_1_GCOV 			ZON 		ST40_CC14_0_1 	vanilla release_dbg CODECOVE
OPENZON_ST40_CC14_0_1_GCOV 		OPENZON		ST40_CC14_0_1 	vanilla release_dbg CODECOVE
ZONHDZ_ST40_CC14_0_1 			ZONHDZ 		ST40_CC14_0_1 	vanilla release_dbg none
ZONHDZ_ST40_CC14_0_1_GCOV		ZONHDZ 		ST40_CC14_0_1 	vanilla release_dbg CODECOVE
VIDEOGW-CISCOG8-01              none        VIDEOGW-CISCOG8-01  none release_dbg    none
IPVOC-CISC7428-01              none        IPVOC-CISC7428-01  none    release_dbg none    
VOO-CISC7241-01                 none        VOO-CISC7241-01 none    release_dbg none
GENERIC					none		GENERIC		none	release_dbg none
LINUX2_2				none		LINUX2_2	none	release_dbg none
enphub1                         none        enphub1         none       release_dbg  none
enphub3                         none        enphub3         none       release_dbg  none
svzsb1                          none        svzsb1          none       release_dbg  none
BSKYB-SKY97425-01		none		BSKYB-SKY97425-01	none	release_dbg  none
BSKYB-SKY97445-01       none        BSKYB-SKY97445-01   none    release_dbg  none
DESKTOP none DESKTOP    none  release_dbg none)

# List of valid targets available within CC
authorized_targets=(ST40_CC11_0_2 $COMPONENT_ROOT/../../SYSTEM_BIN_3/st40_gcc_x86_linux_02/STLinux-2.3/devkit/sh4_uclibc/
           ST40_CC12_0_0 $COMPONENT_ROOT/../../SYSTEM_BIN_3/st40_gcc_x86_linux_03/STLinux-2.3/devkit/sh4_uclibc/
           ST40_CC12_0_1 $COMPONENT_ROOT/../../SYSTEM_BIN_3/st40_gcc_x86_linux_03/STLinux-2.3/devkit/sh4_uclibc/
           ST40_CC12_0_2 $COMPONENT_ROOT/../../SYSTEM_BIN_3/st40_gcc_x86_linux_09/STLinux-2.3/devkit/sh4_uclibc/
           ST40_CC14_0_0 $COMPONENT_ROOT/../../SYSTEM_BIN_3/st40_gcc_x86_linux_04/STLinux-2.3/devkit/sh4_uclibc/
           ST40_CC14_0_1 $COMPONENT_ROOT/../../SYSTEM_BIN_3/st40_gcc_x86_linux_04/STLinux-2.3/devkit/sh4_uclibc/
           ST40_CC15_0_0 $COMPONENT_ROOT/../../SYSTEM_BIN_3/st40_gcc_x86_linux_06/STLinux-2.4/devkit/sh4_uclibc/
           ST40_CC15_0_2 $COMPONENT_ROOT/../../SYSTEM_BIN_3/st40_gcc_x86_linux_06/STLinux-2.4/devkit/sh4_uclibc/
           ST40_CC17_1_0 $COMPONENT_ROOT/../../SYSTEM_BIN_3/st40_gcc_x86_linux_12/STLinux-2.3/devkit/sh4_uclibc/
           BCM_LNX_1_0_0 $COMPONENT_ROOT/../../SYSTEM_BIN_2/mips4k_gcc_x86_linux_kdg/
           BCM_LNX_1_0_2 $COMPONENT_ROOT/../../SYSTEM_BIN_2/mips4k_gcc_x86_linux_kdg/
	       BCM_LNX_4_5_4 $COMPONENT_ROOT/../../SYSTEM_BIN_3/mips4k_gcc_x86_linux_25/
           BCM_LNX_4_5_4_ARM $COMPONENT_ROOT/../../SYSTEM_BIN_3/mips4k_gcc_x86_linux_26/
           REF-CISC7900-RDK $COMPONENT_ROOT/../../SYSTEM_BIN_3/mips4k_gcc_x86_linux_24/
           CANALD-KAON7356-01 $COMPONENT_ROOT/../../SYSTEM_BIN_3/mips4k_gcc_x86_linux_22/
           CANALD-KAON7424-01 $COMPONENT_ROOT/../../SYSTEM_BIN_3/mips4k_gcc_x86_linux_22/
           INTEL_CC_1_0_0 $COMPONENT_ROOT/../../SYSTEM_BIN_3/i686_gcc_x86_linux_03/i686-linux-elf/
           UPC-CISGRVGW-01 $COMPONENT_ROOT/../../SYSTEM_BIN_2/i686_gcc_x86_linux_01/root
           UPC-SAMGRVCL-01 $COMPONENT_ROOT/../../SYSTEM_BIN_2/i686_gcc_x86_linux_01/root
           UPC-SAMGRVCL-02 $COMPONENT_ROOT/../../SYSTEM_BIN_2/i686_gcc_x86_linux_01/root
           upph-sam0501 $COMPONENT_ROOT/../../SYSTEM_BIN_2/i686_gcc_x86_linux_01/root
           upph-sam0502 $COMPONENT_ROOT/../../SYSTEM_BIN_2/i686_gcc_x86_linux_01/root
           upgw-sam0601 $COMPONENT_ROOT/../../SYSTEM_BIN_2/i686_gcc_x86_linux_01/root
           upgw-sam0602 $COMPONENT_ROOT/../../SYSTEM_BIN_2/i686_gcc_x86_linux_01/root
           VOO-CISC7241-01 $COMPONENT_ROOT/../../SYSTEM_BIN_3/mips4k_gcc_x86_linux_22/
           VIDEOGW-CISCOG8-01 $COMPONENT_ROOT/../../SYSTEM_BIN_3/mips4k_gcc_x86_linux_22/
           IPVOC-CISC7428-01 $COMPONENT_ROOT/../../SYSTEM_BIN_3/mips4k_gcc_x86_linux_22/
           GENERIC ""
           flip /usr/
           LINUX2_2 /usr/
           enphub1      $COMPONENT_ROOT/../../SYSTEM_BIN_2/mips4k_gcc_x86_linux_11/
           enphub3      $COMPONENT_ROOT/../../SYSTEM_BIN_3/stbgcc-4.8-0.5/
           svzsb1       $COMPONENT_ROOT/../../SYSTEM_BIN_2/mips4k_gcc_x86_linux_06/
	       BSKYB-SKY97425-01 $COMPONENT_ROOT/../../SYSTEM_BIN_3/mips4k_gcc_x86_linux_22/
           BSKYB-SKY97445-01 $COMPONENT_ROOT/../../SYSTEM_BIN_3/bskyb_gcc_x86_linux_02/
           DESKTOP "")

#Lists of existing Profiles/Flavors/Modes for build system
authorized_profiles=(CSATG5 enphub1 enphub3 OPENCSATG5 KDGHDZ OPENKDGHDZ KDGPVR OPENKDGPVR OPENPRISAYPLUS MHAP svzsb1 VODAFONE OPENVODAONE VODAP1  ZON OPENZON OPENZONHDZ ZONHDZ none)
authorized_flavors=(vanilla vanilla_msm pace samsung samsung_msm humax pace_plus_dtt pace_plus sagem none)
authorized_modes=(debug release release_dbg none)


#color
warning='\033[1;36m'
error='\e[0;31m'
standard='\e[0m'




help()
{
	echo
	echo " NAME : $0 - builds a MHA component" 
	echo "--------------------------------------------------------------------------"
	echo " SYNOPSIS:"
	echo "        $0 -ci_target CI_TGT -ref VM_REF -o OUTPUT"
	echo "        $0 -p PROFILE -t TARGET -f FLAVOR -m MODE -ref VM_REF -o OUTPUT"
	echo "        $0 builds current component using optional VM_REF as part of PROJPATH."
	echo "           You may use a known CI target (CI_TGT) or full combination for PROFILE,"
	echo "           TARGET, FLAVOR and MODE value"
	echo " "
	echo " CI USAGE:"
	echo "        [-o|--output]     Path to output folder (can be relative)"
	echo "        [-ci_target]      CI target full name (e.g. ZON_ST40_CC11_0_2_GCOV)"
	echo "                          This choice will automatically set Profile, Target & Flavor" 
	echo "        [-ref]            Reference MVM (to be used as last part of PROJPATH and as PROJECT_ROOT)" 
	echo " "
	echo " Manual SPECIFIC usage: "
	echo "        [-p|--profile]    Profile name"
	echo "        [-t|--target]     Target"
	echo "        [-f|--flavor]     Flavor"
	echo "        [-m|--mode]       Mode"
	echo "        [-ref]            Reference MVM (to be used as last part of PROJPATH and as PROJECT_ROOT)" 
	echo "        [-b|--bin]        Binary list to build (use COMMA separated values)"
    echo "        [-a|--add_mhake_args] Additional args for mhake"
	echo " "
	echo " Help:"
	echo "        [-h|--help]       Display this helps"
	echo ;
}

get_mhake_arg()
{
    if [ "${mhake_opt_arg}" == "none" ]
    then 
        echo ""
    else
        echo "$mhake_opt_arg"   
    fi
}

#Check if PROJPATH is empty in user environment
check_projpath()
{
    if [ ! -z ${PROJPATH} ]
    then
        echo -e "${warning} *** WARNING: your PROJPATH is not empty."
        echo -e "             \$PROJPATH=$PROJPATH${standard}"
    fi
}



# This function is called to check that a given reference MVM (through "-ref" input argument) is valid or not
# ERROR is returned if the folder doesn't exist
check_reference_VM()
{
	if [ -d $ref_arg ]
	then
		echo " *** Found VM complement to be part of PROJPATH "
		PROJPATH=$PROJPATH:$ref_arg
		PROJECT_ROOT=$ref_arg
	else
		if [ $ref_arg != "none" ]
		then
			echo -e "${error}*** ERROR: couldn't find VM complement for CI build under $ref_arg${standard}"
			exit 1
		fi
	fi
}


# This function is called to check that target (given by "-t" input argument or determined from "-ci_target" argument)
# is part of authorized targets ($authorized_targets)
#
#  ERROR is returned if the target is not defined in $authorized_targets
#  If target exists then :
#     TARGET variable is set (to be used by MHA MW build system later on)
#     CC_DIR is determined   (variable that will determine where to find the compiler within ClearCase) except if "-no_compiler" option has been provided
check_target()
{
	target_ok=0
	if [ $target_arg ]
	then
		for elem in $(seq 0 $((${#authorized_targets[@]} -1)))
		do
		 	if [ "${authorized_targets[$elem]}" == $target_arg ]
			then 
				target_ok=1
				echo " *** $target_arg is part of authorized platforms !"
				TARGET=${authorized_targets[$elem]}
				CC_DIR=${authorized_targets[$((elem+1))]}
				if [ $no_compiler_arg != 1 ]
				then
					if [ -d $CC_DIR ] 
					then
						if [ $TARGET != "GENERIC" ]
						then
							CC_DIR_ABSOLUTE=`cd "${CC_DIR}"; pwd`
						fi
					else
						echo -e "${error} *** ERROR : \$CC_DIR= $CC_DIR unavailable"
						echo -e " *** Please upate your stream configuration to retrieve expected compiler !${standard}"
						exit 1
					fi
				else
					echo " *** Continuing with empty compiler path"
					CC_DIR=""
					CC_DIR_ABSOLUTE=""
					
				fi
			fi
		done
	else
		echo -e "${error} *** ERROR : Missing target.${standard}"
	fi
}

# This function is called to check that flavor (given by "-f" input argument or determined from "-ci_target" argument)
# is part of authorized flavors ($authorized_flavors)
#  ERROR is returned if value is not part of $authorized_flavors
#  If flavor exists then :
#     FLAVOR variable is set (to be used by MHA MW build system later on)
check_flavor()
{
	value_ok=0
	if [ $flavor_arg ]
	then
		for i in ${authorized_flavors[@]}
		do 
			if [ $i == $flavor_arg ]
			then
				value_ok=1
				FLAVOR=$flavor_arg
			fi
		done
		if [ $value_ok == 0 ]
		then
			echo -e " ${warning} *** WARNING : $flavor_arg is NOT part of authorized Flavors.${standard}"
		fi
	else
		echo -e "${warning} *** WARNING : Missing Flavor${standard}"
	fi
}

# This function is called to check that profile (given by "-p" input argument or determined from "-ci_target" argument)
# is part of authorized profiles ($authorized_profiles)
#  ERROR is returned if value is not part of $authorized_profiles
#  If profile exists then :
#     PROFILE variable is set (to be used by MHA MW build system later on)
check_profile()
{
	value_ok=0
	if [ $profile_arg ]
	then
		for i in ${authorized_profiles[@]}
		do 
			if [ $i == $profile_arg ]
			then
				value_ok=1
				PROFILE=$profile_arg
			fi
		done
		if [ $value_ok == 0 ]
		then
			echo -e "${warning} *** WARNING : $profile_arg is NOT part of authorized Profiles.${standard}"
		fi
	else
		echo -e "${warning} *** WARNING : Missing Profile${standard}"
	fi
}



# This function is called to parse the binary list given as input argument (-bin)
# It sorts out the list by replacing commas ',' by spaces ' '
check_bin()
{
	if [ $bin_arg ]
	then
		binary_list=`echo $bin_arg | sed 's/,/ /g'`
	else 
		binary_list=""
	fi
	echo $binary_list;
}

# This function is called to check that mode (given by "-m" input argument or determined from "-ci_target" argument)
# is part of authorized modes ($authorized_modes)
#  ERROR is returned if value is not part of $authorized_modes
#  If mode exists then :
#     MODE variable is set (to be used by MHA MW build system later on)
check_mode()
{
	value_ok=0
	if [ $mode_arg ]
	then
		for i in ${authorized_modes[@]}
		do 
			if [ $i == $mode_arg ]
			then
				value_ok=1
				MODE=$mode_arg
			fi
		done
		if [ $value_ok == 0 ]
		then
			echo -e "${warning} *** WARNING : $mode_arg is NOT part of authorized Modes.${standard}"
		fi
	else
		echo -e "${warning} *** WARNING : Missing Mode${standard}"
	fi
}

# This function is called to determined the list of binary to build from the INI files
# INI files are stored in $COMPONENT_ROOT/CI/ini/ 
# Their names must follow "TEST_*.ini" convention
# WARNING: IT MUST NOT BE CALLED FOR AN EXTERNAL LIBRARY BUILD (ONLY FOR MIDDLEWARE COMPONENTS)
get_target_from_ini_files()
{
	final_list=""
	BUILD_TYPE="BASIC"
	if [ -f $BUILD_OUTPUT_ABSOLUTE/gcov_mode ] 
	then 
		BUILD_TYPE="GCOV"
	fi
	
	# Let's check if we have some TEST ini files availables (redirecting error output to null to clean output messages)
	\ls $COMPONENT_ROOT/CI/ini/TEST_*.ini &>/dev/null 
	if [ $? == 0 ]
	then
		for i in $(grep "binary_base_name=" $COMPONENT_ROOT/CI/ini/TEST_*.ini | sed 's/.*=//')
		do 
			real_name=$($COMPONENT_ROOT/CI/generic_scripts/ci_scripts/bin/get_build_target.sh $PROFILE $i $BUILD_TYPE)
			final_list="$real_name,$final_list"
		done
	else 
		final_list="NO_TEST"
	fi
	
	echo $final_list
}

get_cpio_arg()
{
#####this modification is temporary because flip does not build with CPIO activated#####
if [ $TARGET != "flip" ]
then
   binary_name=`echo $1 | cut -d '.' -f1`
   echo $binary_name.cpio
fi
}

# This function is called to build a given target binary list through MHA Middleware build system
# WARNING: IT MUST NOT BE CALLED FOR AN EXTERNAL LIBRARY BUILD (ONLY FOR MIDDLEWARE COMPONENTS)
build_targets ()
{
	list=$(echo $1 | sed 's/,/ /g')
	for tgt in $list
	do
		MHA_MHAKE_ADDITIONAL_ARG2=`get_cpio_arg ${tgt}`
		echo ${tgt} $MHA_MHAKE_ADDITIONAL_ARG2
		# Building MHA MW component using mhake and overriding path to compilers within CC !
		mhake ${tgt} WRAPPER_BASE=$CC_DIR TOOLCHAIN_DIR=$CC_DIR $MHA_MHAKE_ADDITIONAL_ARG $MHA_MHAKE_ADDITIONAL_ARG2 2>&1
		check_status
	done
}


# This function is called to build a given target binary list through MHA Middleware build system
# IN ADDITION TO build_targets function, it will create an XML output file that will sum up the PASS/FAIL build results for each binary
# WARNING: IT MUST NOT BE CALLED FOR AN EXTERNAL LIBRARY BUILD (ONLY FOR MIDDLEWARE COMPONENTS)
build_targets_and_create_report ()
{
	# preparing XML result file
 	BUILD_REPORT=$BUILD_OUTPUT_ABSOLUTE/MHA_BUILD_result.xml
	if [ -f $BUILD_REPORT ]
	then
		rm -f $BUILD_REPORT
	fi
	echo "<?xml version=\"1.0\" encoding='ISO-8859-1' standalone='yes' ?>" > ${BUILD_REPORT}
	echo "<?xml-stylesheet type=\"text/xsl\" href=\"MHA_BUILD_result.xsl\" ?>" >> ${BUILD_REPORT}
	echo "<BuildResult>" >> ${BUILD_REPORT}

	RETURN_CODE=1
	list=$(echo $1 | sed 's/,/ /g')
    
    #CI build parameters
    generate_platform_details
	
	for tgt in $list
	do
		MHA_MHAKE_ADDITIONAL_ARG2=`get_cpio_arg ${tgt}`

		echo ${tgt}  $MHA_MHAKE_ADDITIONAL_ARG2
        
        
		 
		tgt_c=$(echo ${tgt} | sed 's/.NDSfs//g')
		binary_basename=$(echo ${tgt_c}|sed 's/_codecov//g'|sed 's/.mhapelf//g')

        #generate env file for each binary
	ls $COMPONENT_ROOT/CI/ini/TEST_*.ini >> $BUILD_OUTPUT_ABSOLUTE/output/log/make.txt
        echo "grep -l binary_base_name=${binary_basename}$ $COMPONENT_ROOT/CI/ini/TEST_*.ini" >> $BUILD_OUTPUT_ABSOLUTE/output/log/make.txt
        ini_file=`grep -l binary_base_name=${binary_basename}$ $COMPONENT_ROOT/CI/ini/TEST_*.ini`
	
        if [ ! -f ${ini_file} ]
        then
            echo -e "$error*** ERROR: Can't find ${ini_file}"
            exit 1
        fi
	
	echo "ini_file=${ini_file}" >> $BUILD_OUTPUT_ABSOLUTE/output/log/make.txt

        if [ -f $COMPONENT_ROOT/CI/generic_scripts/ci_scripts/bin/generate_binary_env.sh ]
        then
            $COMPONENT_ROOT/CI/generic_scripts/ci_scripts/bin/generate_binary_env.sh ${ini_file}  ${platform_details} "${tgt}.env"
        else
            echo -e "$error*** ERROR: Can't find $COMPONENT_ROOT/CI/generic_scripts/ci_scripts/bin/generate_binary_env.sh"
            exit 1
        fi


		RET_GREP=`grep -c "<name>${tgt_c}</name>" $USER_PROJECT_ROOT/build/$PROJECT_NAME/$TARGET/$FLAVOR/$MODE/doc/report.xml`
		if [ "${RET_GREP}" = "0" ]
		then
			RETURN_CODE=0
			echo "  <Build>" >> ${BUILD_REPORT}
			echo "    <Name>${tgt}</Name>" >> ${BUILD_REPORT}
			echo "    <BinaryBaseName>${binary_basename}</BinaryBaseName>">> ${BUILD_REPORT}
			echo "    <Status>N/A</Status>" >> ${BUILD_REPORT}
			echo "  </Build>" >> ${BUILD_REPORT}
		else
			mhake ${tgt} WRAPPER_BASE=$CC_DIR TOOLCHAIN_DIR=$CC_DIR $MHA_MHAKE_ADDITIONAL_ARG $MHA_MHAKE_ADDITIONAL_ARG2 2>&1
			RET_VAL=$?
			if [ "${RET_VAL}" = "0" ]
			then
				RETURN_CODE=0
				echo "  <Build>" >> ${BUILD_REPORT}
				echo "    <Name>${tgt}</Name>" >> ${BUILD_REPORT}
				echo "    <BinaryBaseName>${binary_basename}</BinaryBaseName>">> ${BUILD_REPORT}
				echo "    <Status>PASS</Status>" >> ${BUILD_REPORT}
				echo "  </Build>" >> ${BUILD_REPORT}
			else
				echo "  <Build>" >> ${BUILD_REPORT}
				echo "    <Name>${tgt}</Name>" >> ${BUILD_REPORT}
				echo "    <BinaryBaseName>${binary_basename}</BinaryBaseName>">> ${BUILD_REPORT}
				echo "    <Status>FAIL</Status>" >> ${BUILD_REPORT}
				echo "  </Build>" >> ${BUILD_REPORT}
			fi
		fi
	done
	echo "</BuildResult>" >> ${BUILD_REPORT}

	# Copying xsl to be used for display MVM build results 
	if [ -f $COMPONENT_ROOT/CI/generic_scripts/ci_scripts/xsl/MHA_BUILD_result.xsl ]
	then
		cp -f $COMPONENT_ROOT/CI/generic_scripts/ci_scripts/xsl/MHA_BUILD_result.xsl $BUILD_OUTPUT_ABSOLUTE/
	fi

	return $RETURN_CODE

}


# This function is called to generate a file with build parameters for TU
generate_platform_details()
{
    if [ -d $BUILD_OUTPUT_ABSOLUTE ]
    then
        platform_details="$BUILD_OUTPUT_ABSOLUTE/platform_details"
        echo "CI_TARGET=$CI_TARGET
TARGET=$TARGET
PROFILE=$PROFILE
MODE=$MODE
FLAVOR=$FLAVOR
CLIENT=$CI_CLIENT" > $platform_details
    else
        echo -e "$error*** ERROR: BUILD_OUTPUT_ABSOLUTE: $BUILD_OUTPUT_ABSOLUTE doesn t exist"
        exit 1
    fi
            
}

# This function is called to build a MHA Middleware component 
# This fucntion must be provided one argument = "scope" of the component
#        the scope is the arborescence of the component to be built (MHAP_DEVICE or MHAP_PLAYER, etc..)
# WHAT'S DONE:
#      1 - Build the middleware libraries for the given scope (function fails if this failed)
#      2 - Then, build a binary list:
#           2.a - provided as input argument through "-b" option
#           2.b - if not provided as 2.a, then list is determined by reading $COMPONENT_ROOT>/CI/ini/TEST_*.ini files
# 
#
# WARNING: IT MUST NOT BE CALLED FOR AN EXTERNAL LIBRARY BUILD (ONLY FOR MIDDLEWARE COMPONENTS)
build_MW_component ()
{

	## START build commands
	if [ -z "$MODE" -a "${MODE+xxx}" = "xxx" ] 
	then 
		export MODE="release_dbg"
	fi
	cd $USER_PROJECT_ROOT
	
	print_mhake_env
	# saving build environment to be reused by CI
	save_mhake_env
	
	# replacing Absolute PROJPATH by relative ones within mhake.env
	if [ -f $BUILD_OUTPUT_ABSOLUTE/mhake.env ]
	then
	   sed -i "s/${COMPONENT_ROOT//\//\\/}/\${COMPONENT_ROOT}\//g" mhake.env
	   if [ "$?" -ne "0" ]
	   then
     	      echo "WARNING $0: mhake.env can not be modified to put COMPONENT_ROOT"
	   fi
	else
	   echo "WARNING $0: mhake.env is not found"
	fi
	
	mkdir -p $BUILD_OUTPUT_ABSOLUTE/output/log/
	echo "build-report is launched" >> $BUILD_OUTPUT_ABSOLUTE/output/log/make.txt
	mhake build-report TOOLCHAIN_DIR=$CC_DIR $MHA_MHAKE_ADDITIONAL_ARG 2>&1
	echo "build-report is ended with status ... $?"   >> $BUILD_OUTPUT_ABSOLUTE/output/log/make.txt

	# BUILDING LIBRARIES for given scope
	mhake build-libs scope=$1 TOOLCHAIN_DIR=$CC_DIR $MHA_MHAKE_ADDITIONAL_ARG 2>&1
	check_status
	
	
	# if no binary list has been given in argument (argument= "-bin")
	# we will take the list from the "TEST_*.ini" files in <$COMPONENT_ROOT>/CI/ini folder
	if [ -z "$build_target_list" ]
	then 
		echo "Looking for binary list to be built from ini files..."
		target_list_to_build=$(get_target_from_ini_files)
		if [ $target_list_to_build != "NO_TEST" ]
		then
			build_targets_and_create_report $target_list_to_build
		else			
			echo "No binary to build from ini files."
		fi
	else
		target_list_to_build=$build_target_list
		build_targets $target_list_to_build
	fi

	check_status
	build_epilogue

}


# This function is called to check the previous return value ($?)
# In case the previous return value differs from zero, it will exit the script returning ERROR (value=1)
check_status()
{
	RETVAL=$?
	if [ $RETVAL -ne 0 ]
	then
		echo -e "${error}======> EXITING ($RETVAL) : $1"
		exit 1
	fi
}


# Obsolete function
declare_test()
{
	# Argument must be:
	# $1 = script name to create
	# $2 = binary name to run
	# $3 = additional preparation script before running binay
	if [ -z "$1" -a "${1+xxx}" = "xxx" ] 
	then 
		echo " ***Warning***: No script name given! No test being declared "
	else
		if [ -z "$2" -a "${2+xxx}" = "xxx" ]
		then
			echo " ***Warning***: No binary name given! No test being declared for $1 script "
		else
			if [ $3 ]
			then
				echo $3 > $BUILD_OUTPUT_ABSOLUTE/bin/$1
			fi
			echo /mnt/nfs/bin/$2 >> $BUILD_OUTPUT_ABSOLUTE/bin/$1
		fi
	fi
}
# Obsolete function


check_result()
{
    if [ ! $? == 0 ]
    then
        echo -e "${error}$1"
        exit 1
    fi

}

# build_epilogue function has to be called at the end of makemhacomponent in order to copy important files to be used
# by CI at running tests and/or publishing data to artifactory
build_epilogue()
{
	# COPY ivy.xml file to output dir in order to allow publication if all succeeds
	if [ -f $COMPONENT_ROOT/build/nds/ivy.xml ]
	then
		cp $COMPONENT_ROOT/build/nds/ivy.xml $BUILD_OUTPUT_ABSOLUTE/$(basename $COMPONENT_ROOT)/dist/
	fi
	chmod -R ugo+rwx $BUILD_OUTPUT_ABSOLUTE/$(basename $COMPONENT_ROOT)/dist
	if [ $USER_PROJECT_ROOT ]
	then
		echo "$USER_PROJECT_ROOT" > $USER_PROJECT_ROOT/scripts/old_USER_PROJECT_ROOT.txt
	fi
	if [ -d $COMPONENT_ROOT/CI/generic_scripts/ ]
	then 
		cp -rf $COMPONENT_ROOT/CI/generic_scripts/* $BUILD_OUTPUT_ABSOLUTE/scripts/ 
	fi


	# Copying component source tree to output to allow test to find some resources (image, db, or any file needed by test)
	if [ -d $COMPONENT_ROOT/src ]
	then
		cp -raf $COMPONENT_ROOT/src/* $BUILD_OUTPUT_ABSOLUTE/
	fi

	if [ -d $USER_PROJECT_ROOT/build/$PROJECT_NAME/$TARGET/$FLAVOR/$MODE/work/allbins/ ]
	then
		cp -f $USER_PROJECT_ROOT/build/$PROJECT_NAME/$TARGET/$FLAVOR/$MODE/work/allbins/* $USER_PROJECT_ROOT/bin/
	fi
	if [ $PROJECT_NAME ]
	then
		if [ -d $ref_arg/"$PROJECT_NAME"_boot/kernel ]
		then
			cp -rf $ref_arg/"$PROJECT_NAME"_boot/kernel $USER_PROJECT_ROOT
		fi
	fi

    if [ "$TARGET" == "flip" ]
    then
        fakeroot_dirname="$BUILD_OUTPUT_ABSOLUTE/TOOLS/FAKEROOT/"
        if [ ! -d $fakeroot_dirname ]
        then
            \mkdir -p $fakeroot_dirname
            check_status "Can't create $fakeroot_dirname"
        fi
        if [ -L $COMPONENT_ROOT/build/tools_links/fakeroot ]
        then
            \rsync -aq --delete-excluded $COMPONENT_ROOT/build/tools_links/fakeroot/* $fakeroot_dirname
            check_status "Can't copy $COMPONENT_ROOT/build/tools_links/fakeroot"
        else
            echo -e "${error}*** ERROR: can't find symlink $COMPONENT_ROOT/build/tools_links/fakeroot"
            exit 1
        fi
	
	fakechroot_dirname="$BUILD_OUTPUT_ABSOLUTE/TOOLS/FAKECHROOT/"
        if [ ! -d $fakechroot_dirname ]
        then
            \mkdir -p $fakechroot_dirname
            check_status "Can't create $fakechroot_dirname"
        fi
        if [ -L $COMPONENT_ROOT/build/tools_links/fakechroot ]
        then
            \rsync -aq --delete-excluded $COMPONENT_ROOT/build/tools_links/fakechroot/* $fakechroot_dirname
            check_status "Can't copy $COMPONENT_ROOT/build/tools_links/fakechroot"
        else
            echo -e "${error}*** ERROR: can't find symlink $COMPONENT_ROOT/build/tools_links/fakechroot"
            exit 1
        fi
    fi

    if [ $MHA_VALGRIND_MODE ]
    then
        valgrind_dirname="$BUILD_OUTPUT_ABSOLUTE/TOOLS/VALGRIND/"
        if [ ! -d $valgrind_dirname ]
        then
            \mkdir -p $valgrind_dirname
            check_status "Can't create $valgrind_dirname"
        fi
        if [ -L $COMPONENT_ROOT/build/tools_links/VALGRIND ]
        then
            #\cp -rp $COMPONENT_ROOT/build/components_links/VALGRIND/* $BUILD_OUTPUT_ABSOLUTE/TOOLS/VALGRIND
            \rsync -aq --delete-excluded $COMPONENT_ROOT/build/tools_links/VALGRIND/* $BUILD_OUTPUT_ABSOLUTE/TOOLS/VALGRIND
            check_status "Can't copy $COMPONENT_ROOT/build/tools_links/VALGRIND"
        else
            echo -e "${error}*** ERROR: can't find symlink $COMPONENT_ROOT/build/tools_links/VALGRIND"
            exit 1
        fi
    fi
	
}

####################################
######## ARGUMENT PARSING ##########
####################################
if [ $# == 0 ]
then
	help
	exit 1
fi

# Setting default values for arguments
ref_arg="none";
profile_arg="none";
target_arg="none";
flavor_arg="vanilla";
mode_arg="none";
binary_list="none";
bin_arg="";
no_compiler_arg=0;

mhake_opt_arg="none";

CI_CLIENT="none";

# Loop on all arguments
while [ $# -gt 0 ]
 do
  case "$1" in
		-o|--output)
		   shift; build_output_arg=$1;;
		-ci_target)
		   shift; ci_target_arg=$1;;
		-ref)
		   shift; ref_arg=$1;;
		-p|--profile)
		   shift; profile_arg=$(echo $1 | tr '[:lower:]' '[:upper:]');;
		-t|--target)
		   shift; target_arg=$(echo $1);;
		-f|--flavor)
		   shift; flavor_arg=$(echo $1 | tr '[:upper:]' '[:lower:]');;
		-m|--mode)
		   shift; mode_arg=$(echo $1 | tr '[:upper:]' '[:lower:]');;
		-b|--bin)
		   shift; bin_arg=$(echo $1);;
		-no_compiler)
		   no_compiler_arg=1;;
        -a|--add_mhake_args)
           shift;mhake_opt_arg=$1;;
		*)
		   # Wrong arg :
		   echo " *** $0 : Wrong parameter(s) "
		   help
		   exit 1;;
		   esac
		
  # get to next parameter
  shift
done


# Checking if output folder is available
# 	create it if needed
# 	Creates some subfolders
if [ $build_output_arg ] 
then
	# Ensuring that 2 following directories are created:
	#	- $build_output_arg
	# 	- $build_output_arg/$(basename $COMPONENT_ROOT)/dist
	if [ ! -d $build_output_arg ]
	then 
		echo " *** Creating output folder : $build_output_arg" 
		mkdir -p $build_output_arg
		if [ $? -ne 0 ]
		then
			echo -e "${error} *** ERROR: output folder $build_output_arg could not be created${standard}"
			exit 1
		fi
	else
		echo " *** Output folder: $build_output_arg already exists!"
		echo " *** Cleaning it..."
		rm -rf $build_output_arg/MHAP_*  $build_output_arg/classes
	fi
	mkdir -p $build_output_arg/$(basename $COMPONENT_ROOT)/dist
	check_status "ERROR: output folder $build_output_arg/$(basename $COMPONENT_ROOT)/dist could not be created"


	mkdir -p $build_output_arg/bin
	check_status " ERROR: output folder $build_output_arg/bin could not be created"
	mkdir -p $build_output_arg/scripts
	check_status " ERROR: output folder $build_output_arg/scripts could not be created"
else
	echo -e "${error} *** ERROR: No output directory given!${standard}"
	exit 1
fi

BUILD_OUTPUT=$build_output_arg
BUILD_OUTPUT_ABSOLUTE=`cd "${build_output_arg}"; pwd -P`

MHA_MHAKE_ADDITIONAL_ARG=$(get_mhake_arg)


# Check calling mode 
# CI -> only ci_target is required
# manual -> full build combination must be given (profile + target + flavor + mode)
ci_mode=0
if [ $ci_target_arg ]
then
	ci_mode=1
fi

# Check value of CI_target and find potential build combinations
if [ $ci_mode == "1" ]
then
	ci_target_ok=0
	for elem in $(seq 0 $((${#ci_targets[@]} -1)))
	do
	 	if [ ${ci_targets[$elem]} = $ci_target_arg ]
		then
			ci_target_ok=1
			echo " *** CI Target $ci_target_arg is available in CI"
			CI_TARGET=$ci_target_arg
			profile_arg=${ci_targets[$((elem+1))]}
			echo $profile_arg > $BUILD_OUTPUT_ABSOLUTE/profile
			target_arg=${ci_targets[$((elem+2))]}
			echo $target_arg > $BUILD_OUTPUT_ABSOLUTE/target
			flavor_arg=${ci_targets[$((elem+3))]}
			mode_arg=${ci_targets[$((elem+4))]}
#			gcov_mode=$(echo $CI_TARGET | grep  'GCOV$' )
            gcov_mode=$(echo $CI_TARGET | grep  'GCOV' )
			if [ $gcov_mode ] 
			then
				MHA_GCOV_MODE="yes"
				echo "GCOV" > $BUILD_OUTPUT_ABSOLUTE/gcov_mode
			fi
            valgrind_mode=$(echo $CI_TARGET | grep  'VGRI')
            if [ $valgrind_mode ]
            then 
                MHA_VALGRIND_MODE="yes"
            fi
            CI_CLIENT=${ci_targets[$((elem+5))]}
			echo -e "${warning} *** WARNING : CI Target has been given so any profile/target/flavor/mode are IGNORED & OVERRIDEN !${standard}"
			break
		fi
	done
	if [ $ci_target_ok == 0 ]
	then 
		echo -e "${error} *** ERROR : $ci_target_arg is NOT part of available target in CI.${standard}"
		exit 1
	fi
fi

check_projpath
check_target
check_mode
check_profile
check_flavor
check_reference_VM
check_bin


#### export all variables set ####
export_if_not_none()
{
	if [ "$2" ]
	then	
		if [ "$2" != "none" ]
		then
			export $1="$2"
		else
			export $1=""
		fi
	fi
}

if [ -d $COMPONENT_ROOT/build/tools_links/REPOSITORY_TOOLS/tamias ]
then
	PATH=$COMPONENT_ROOT/build/tools_links/REPOSITORY_TOOLS/tamias:$PATH
fi

if [ -f $COMPONENT_ROOT/build/tools_links/fakeroot/rhel5/fakeroot ]
then
	PATH=$COMPONENT_ROOT/build/tools_links/fakeroot/rhel5/:$PATH
fi

if [ -d $COMPONENT_ROOT/build/components_links ]
then
	PROJPATH=$COMPONENT_ROOT/build/components_links:$COMPONENT_ROOT/build/components_links/bo_classes:$COMPONENT_ROOT/build/components_links/bn_classes:$PROJPATH
fi

PROJPATH_list=$(echo $PROJPATH | sed 's/:/ /g')
found_mhakerc=0
for i in $PROJPATH_list
do 
	if [ -f $i/MHAP_BUILDTOOLS/MHAKE/.mhakerc ]
	then 
		tosource="$i/MHAP_BUILDTOOLS/MHAKE/.mhakerc"
		found_mhakerc=1
	fi
done

if [ $found_mhakerc == 1 ]
then
	source $tosource
fi


export NO_MHAKACHE=yes
export_if_not_none MODE $MODE
export_if_not_none COMPONENT_ROOT $COMPONENT_ROOT
export_if_not_none BUILD_OUTPUT $BUILD_OUTPUT
export_if_not_none BUILD_OUTPUT_ABSOLUTE $BUILD_OUTPUT_ABSOLUTE
export_if_not_none PROJECT_ROOT $PROJECT_ROOT
export_if_not_none USER_PROJECT_ROOT $BUILD_OUTPUT_ABSOLUTE
export_if_not_none PROJPATH $COMPONENT_ROOT/src/:$PROJPATH
export_if_not_none PROJECT_NAME $PROFILE
export_if_not_none build_target_list "$binary_list"
export_if_not_none CI_MODE $ci_mode
export_if_not_none MHA_GCOV_MODE $MHA_GCOV_MODE
export_if_not_none MHA_VALGRIND_MODE $MHA_VALGRIND_MODE
export_if_not_none PROFILE $PROFILE
export_if_not_none CMTTARGET $TARGET
export_if_not_none FLAVOR $FLAVOR
export_if_not_none MODE $MODE
export_if_not_none CC_DIR $CC_DIR
export_if_not_none CC_DIR_ABSOLUTE $CC_DIR_ABSOLUTE
export_if_not_none WRAPPER_BASE $CC_DIR_ABSOLUTE
export_if_not_none MHAKE_MAKE $COMPONENT_ROOT/../../SYSTEM_BIN_3/GNU_MAKE/bin/make
export_if_not_none MHA_JAVAC $COMPONENT_ROOT/../../SYSTEM_BIN/j2sdk_1.4.2_linux/bin/javac
export_if_not_none MHA_MHAKE_ADDITIONAL_ARG "$MHA_MHAKE_ADDITIONAL_ARG"


echo " ************** BUILD ENVIRONMENT **************"
echo " Here is resulting environement for starting your build:"
echo " \$COMPONENT_ROOT             = $COMPONENT_ROOT"
echo " \$BUILD_OUTPUT               = $BUILD_OUTPUT"
echo " \$BUILD_OUTPUT_ABSOLUTE      = $BUILD_OUTPUT_ABSOLUTE"
echo " \$PROJPATH                   = $PROJPATH"
echo " \$PROJECT_ROOT               = $PROJECT_ROOT"
echo " \$USER_PROJECT_ROOT          = $USER_PROJECT_ROOT"
echo " \$PROFILE                    = $PROFILE"
echo " \$CMTTARGET                  = $CMTTARGET"
echo " \$FLAVOR                     = $FLAVOR"
echo " \$MODE                       = $MODE"
echo " \$build_target_list          = $build_target_list"
echo " \$CI_MODE                    = $CI_MODE"
echo " \$MHA_GCOV_MODE              = $MHA_GCOV_MODE"
echo " \$MHA_VALGRIND_MODE          = $MHA_VALGRIND_MODE"
echo " \$CC_DIR                     = $CC_DIR"
echo " \$CC_DIR_ABSOLUTE            = $CC_DIR_ABSOLUTE"
echo " \$MHA_MHAKE_ADDITIONAL_ARG   = $MHA_MHAKE_ADDITIONAL_ARG"
echo -e "\n"



#SRC_DIR_comp to be used from $COMPONENT_ROOT/$SRC_DIRC_comp
export OUTPUT_DIR_APITRACE=$BUILD_OUTPUT_ABSOLUTE"/APITRACE"
export SRC_DIR_APITRACE=$COMPONENT_ROOT"/../../SYSTEM_BIN_3/APITRACE"

export OUTPUT_DIR_BZIP2=$BUILD_OUTPUT_ABSOLUTE"/BZIP2"
export SRC_DIR_BZIP2=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBRARIES/BZIP2"

export OUTPUT_DIR_CDI_INC=$BUILD_OUTPUT_ABSOLUTE"/CDI_INC"
export SRC_DIR_CDI_INC=$COMPONENT_ROOT"/../../FUSION_OS/CDI_INC"

export OUTPUT_DIR_FFMPEG=$BUILD_OUTPUT_ABSOLUTE"/FFMPEG"
export SRC_DIR_FFMPEG=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBRARIES/FFMPEG"

export OUTPUT_DIR_FREETYPE2=$BUILD_OUTPUT_ABSOLUTE"/FREETYPE2"
export SRC_DIR_FREETYPE2=$COMPONENT_ROOT"/../../CMS_SYSTEM_INFRASTRUCTURE/FREETYPE2"

export OUTPUT_DIR_GRAPHICSMAGICK=$BUILD_OUTPUT_ABSOLUTE"/GRAPHICSMAGICK"
export SRC_DIR_GRAPHICSMAGICK=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBRARIES/GRAPHICSMAGICK"

export OUTPUT_DIR_JPEG=$BUILD_OUTPUT_ABSOLUTE"/JPEG"
export SRC_DIR_JPEG=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBRARIES/JPEG"

export OUTPUT_DIR_LIBCARES=$BUILD_OUTPUT_ABSOLUTE"/LIBCARES"
export SRC_DIR_LIBCARES=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBRARIES/LIBCARES"

export OUTPUT_DIR_LIBCURL=$BUILD_OUTPUT_ABSOLUTE"/LIBCURL"
export SRC_DIR_LIBCURL=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBRARIES/LIBCURL"

export OUTPUT_DIR_LIBICU=$BUILD_OUTPUT_ABSOLUTE"/LIBICU"
export SRC_DIR_LIBICU=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBS_2/LIBICU"

export OUTPUT_DIR_LIBICU48=$BUILD_OUTPUT_ABSOLUTE"/LIBICU48"
export SRC_DIR_LIBICU48=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBS_2/LIBICU48"

export OUTPUT_DIR_LIBXML2=$BUILD_OUTPUT_ABSOLUTE"/LIBXML2"
export SRC_DIR_LIBXML2=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBRARIES/LIBXML2"

export OUTPUT_DIR_LIBXMLRPC=$BUILD_OUTPUT_ABSOLUTE"/LIBXMLRPC"
export SRC_DIR_LIBXMLRPC=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBRARIES/LIBXMLRPC"

export OUTPUT_DIR_LIBWEBSOCKET=$BUILD_OUTPUT_ABSOLUTE"/LIBWEBSOCKET"
export SRC_DIR_LIBWEBSOCKET=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBRARIES/LIBWEBSOCKET"

export OUTPUT_DIR_MHA_NETFRONT_LIBS=$BUILD_OUTPUT_ABSOLUTE"/MHA_NETFRONT_LIBS"
export SRC_DIR_MHA_NETFRONT_LIBS=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBRARIES/MHA_NETFRONT_LIBS"

export OUTPUT_DIR_MINIZIP=$BUILD_OUTPUT_ABSOLUTE"/MINIZIP"
export SRC_DIR_MINIZIP=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBRARIES/MINIZIP"

export OUTPUT_DIR_MODP_B64=$BUILD_OUTPUT_ABSOLUTE"/MODP_B64"
export SRC_DIR_MODP_B64=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBS_2/MODP_B64"

export OUTPUT_DIR_MONGOOSE=$BUILD_OUTPUT_ABSOLUTE"/MONGOOSE"
export SRC_DIR_MONGOOSE=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBS_2/MONGOOSE"

export OUTPUT_DIR_MSM_MHA=$BUILD_OUTPUT_ABSOLUTE"/MSM_MHA"
export SRC_DIR_MSM_MHA=$COMPONENT_ROOT"/../../CMS_MEDIA_SERVICES/MSM_MHA"

export OUTPUT_DIR_OPENSSL=$BUILD_OUTPUT_ABSOLUTE"/OPENSSL"
export SRC_DIR_OPENSSL=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBRARIES/OPENSSL"

export OUTPUT_DIR_PACE_NAND_DRIVER_BACKGROUND=$BUILD_OUTPUT_ABSOLUTE"/PACE_NAND_DRIVER_BACKGROUND"
export SRC_DIR_PACE_NAND_DRIVER_BACKGROUND=$COMPONENT_ROOT"/../../FUSIONOS_6/PACE_NAND_DRIVER_BACKGROUND"

export OUTPUT_DIR_PANORAMA_AGENT=$BUILD_OUTPUT_ABSOLUTE"/PANORAMA_AGENT"
export SRC_DIR_PANORAMA_AGENT=$COMPONENT_ROOT"/../../STB_CONNECTIVITY/PANORAMA_AGENT"

export OUTPUT_DIR_PNG=$BUILD_OUTPUT_ABSOLUTE"/PNG"
export SRC_DIR_PNG=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBRARIES/PNG"

export OUTPUT_DIR_QT48_LIBS=$BUILD_OUTPUT_ABSOLUTE"/QT48_LIBS"
export SRC_DIR_QT48_LIBS=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBRARIES/QT48_LIBS"

export OUTPUT_DIR_SMAKE_TOOLS=$BUILD_OUTPUT_ABSOLUTE"/SMAKE_TOOLS"
export SRC_DIR_SMAKE_TOOLS=$COMPONENT_ROOT"/../../FUSIONOS/SMAKE_TOOLS"

export OUTPUT_DIR_TWONKY=$BUILD_OUTPUT_ABSOLUTE"/TWONKY"
export SRC_DIR_TWONKY=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBRARIES/TWONKY"

export OUTPUT_DIR_WEBDRIVER=$BUILD_OUTPUT_ABSOLUTE"/WEBDRIVER"
export SRC_DIR_WEBDRIVER=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBS_2/WEBDRIVER"

export OUTPUT_DIR_WEBKITQT48_SRC=$BUILD_OUTPUT_ABSOLUTE"/WEBKITQT48_SRC"
export SRC_DIR_WEBKITQT48_SRC=$COMPONENT_ROOT"/../../COMMON_MIDDLEWARE/WEBKITQT48_SRC"

export OUTPUT_DIR_WEBKITQT5_SRC=$BUILD_OUTPUT_ABSOLUTE"/WEBKITQT5_SRC"
export SRC_DIR_WEBKITQT5_SRC=$COMPONENT_ROOT"/../../COMMON_MIDDLEWARE/WEBKITQT5_SRC"

export OUTPUT_DIR_ZLIB=$BUILD_OUTPUT_ABSOLUTE"/ZLIB"
export SRC_DIR_ZLIB=$COMPONENT_ROOT"/../../CMS_SYSTEM_INFRASTRUCTURE/ZLIB"

export OUTPUT_DIR_EXPAT=$BUILD_OUTPUT_ABSOLUTE"/EXPAT"
export SRC_DIR_EXPAT=$COMPONENT_ROOT"/../../COMMON_MIDDLEWARE/EXPAT"

export OUTPUT_DIR_FONTCONFIG=$BUILD_OUTPUT_ABSOLUTE"/FONTCONFIG"
export SRC_DIR_FONTCONFIG=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBS_2/FONTCONFIG"

export OUTPUT_DIR_LIBLINUX_PAM=$BUILD_OUTPUT_ABSOLUTE"/LIBLINUX_PAM"
export SRC_DIR_LIBLINUX_PAM=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBS_2/LIBLINUX_PAM"

export OUTPUT_DIR_LIBGPG_ERROR=$BUILD_OUTPUT_ABSOLUTE"/LIBGPG_ERROR"
export SRC_DIR_LIBGPG_ERROR=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBS_2/LIBGPG_ERROR"

export OUTPUT_DIR_LIBCAP=$BUILD_OUTPUT_ABSOLUTE"/LIBCAP"
export SRC_DIR_LIBCAP=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBS_2/LIBCAP"

export OUTPUT_DIR_LIBGCRYPT=$BUILD_OUTPUT_ABSOLUTE"/LIBGCRYPT"
export SRC_DIR_LIBGCRYPT=$COMPONENT_ROOT"/../../THIRD_PARTY_LIBS_2/LIBGCRYPT"
