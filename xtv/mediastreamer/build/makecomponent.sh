#! /bin/bash

# Variables that need default values for comparison purposes
NUMCLIENTS=0
CUR_CLIENT=0
COPY_BOOT=0
COPY_AUTOMATION=0
FRAGTOOL=0
PYTHON=0
BINARY_DIAG=0
DIAG_BIN_USE_SSH=0

unset GREP_OPTIONS

# TODO: Remove this definition, and symlink everything
VOB_ROOT="`pwd`/../../../"

if echo `uname` | fgrep inux > /dev/null; then
    NDS_ROOT=`pwd`
elif echo `uname` | fgrep CYGWIN > /dev/null; then
	if [ ! -d "w:/" ] ; then
		echo
	    echo \n "Need to set 'w:' for the build directory" \n	    
	    exit 4
	fi
# [MIKE] I can't figure out what we do with this
#	BUILD_DIR="w:"
	NDS_ROOT=$(/bin/cygpath -m `pwd`)
fi

LABRAT_NDS_ROOT=${NDS_ROOT}

NDS_BUILD_PROJECT="fusion2_msl"

# Taken from DMS's make_scenario.sh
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
           grep "^$_keyword[ ]*="`
    _value=`echo $_line | sed "s/${_keyword}[ ]*=[ ]*//"`

    eval "$_value_name=\"$_value\""
}

# This needs to be before the call to source gen_makecomponent, because the help is done in the source, and not in the call to run_make at the end of the script
local_help()
{
	echo ""
	echo "In addition to the normal makecomponent.sh parameters (given below), the MSL allows (and in some cases requires) the following options to be passed as parameters to -e / --extra. When passing multiple values, they should be separated by spaces and the entire sequence enclosed in double quotes."
	echo "    --cfg_stream=X.cfg : Use X.cfg for msl_streams.cfg. MANDATORY except for CI."
	echo "    --cfg_avds=X.cfg : Use X.cfg for msl_avds.cfg. MANDATORY."
	echo "    --numClients=X : For Labrat builds, specifiy the total number of clients that will be built."
	echo "    --client=X : For Labrat builds, identify this build as client # X."
	echo "    --cpumon : Include CPU_MON diagnositic code to MSL."
	echo "    --labrat-gen-only : Only generate the labrat files. Not needed if you already ran a full STB compilation"
	echo "    --labrat-build-only : Only compile labrat_win.exe and labrat_cmd.exe."
	echo "    --labrat-gen-build : Generate and compile labrat_win.exe and labrat_cmd.exe. Used by CI"
	echo "    --copy-boot : Copy the boot files to /tftpboot."
	echo "    --copy-automation : Copy the automation files to the output directory. Used by CI"
	echo "    --fragtool: Build the XTVFS Fragmenter as well"
	echo "    --python : Build MSL/Python instead of MSL/Labrat."
	echo "    --ms-cunit : Skip Labrat, define MS_CUNIT. For MediaStreamer use only."
    echo "    --bin-diag : Compile Binary Diag."
	echo "    NDS_OS_BUILD_TYPE=X : Set either release, release_dbg, or debug for the OS components. Default is release_dbg"
	echo "    NDS_BUILD_TYPE_DEFAULT=X : Set either release, release_dbg, or debug for the MW components. Default is debug"
	echo ""
	echo "Examples:"
	echo "UPC GW: with one client"
	echo "./makecomponent.sh -b /mnt/ms/stb_storage/7401_fs/build/`whoami`/UPC_GW -p upgw-sam0601 -e \"--cfg_stream=msl_streams_upc_fosh.cfg --cfg_avds=msl_avds_upc.cfg --numClients=1\""
	echo "./makecomponent.sh -b /mnt/ms/stb_storage/7401_fs/build/`whoami`/UPC_CL1 -p upze-sam0401 -e \"--cfg_stream=msl_streams_upc_fosh.cfg --cfg_avds=msl_avds_upc.cfg --numClients=1 --client=1\""
	echo "Compile Labrat only: [the first is only required if the STB build in the same buildroot has not yet been run]"
	echo "./makecomponent.sh -b /mnt/ms/stb_storage/7401_fs/build/`whoami`/UPC_GW -p upgw-sam0601 -e \"--labrat-gen-only\""
	echo "./makecomponent.sh -b /mnt/ms/stb_storage/7401_fs/build/`whoami`/UPC_GW -p upgw-sam0601 -e \"--labrat-build-only\""
	echo "SkyD using Python and CPU Monitor"
	echo "./makecomponent.sh -b /mnt/ms/stb_storage/7401_fs/build/`whoami`/SkyD -p pmpv-pac0307 -e \"--cfg_stream=msl_streams_gpvr.cfg --cfg_avds=msl_avds_gpvr.cfg --python --cpumon\""
	echo ""
	echo "NOTE: DO NOT SET DEBUG LEVELS FOR MSL USING -t! [THIS MAY CHANGE, BUT FOR NOW, DON\'T DO IT"
	echo "Instead, please pass NDS_DEBUG_TYPE_DEFAULT=xxx and/or NDS_DEBUG_TYPE_foo=xxx using -e"
	echo ""
}
##################################################################################################################
# It is possible to define one's own targets. 
# Targets which have the same name and variant as exisiting ones WILL OVERRIDE the ones defined by the generic build system
# This may be necessary in case one needs to use a different NDS_MW_PROJECT for instance
# variant may be used to run different builds and tests on the same configuration (in this case it will usually be the 
# NDS_MW_PROJECT which will changed)
# 
# It is possible to create component specific NDS_MW_PROJECT. Templates are avialable in the build/scripts/templates directory
# Make sure that the name is not the same as an official NDS_MW_PROJECT and store it in the $(NDS_BUILD_PROJECT) directory
#
# Params here are target name, variant, NDS_PLATFORM, target args, NDS_VGV_PROJECT, configuration profile, NDS_MW_PROJECT
#
##################################################################################################################
#TARGET_PLATFORMS=(skpd-sbs0102 1 NDS_INTEL_X86_WIN_STBS_02 " " darwin BASESET BSKYB_HD_PVR
#                  fupd-nat0302 0 NDS_INTEL_X86_NATIVE " " darwin BASESET PRODUCT_XSI_HD_PVR
#                  fupv-pac0302 2 FUSION_PACE865_BCM7335_LNUX_01 " " gpvr BASESET  PRODUCT_DVB_MH_HD_PVR)


##################################################################################################################
# When using the -a or --all option, it is possible to override the default list of targets and build types
# that will be run for the different builds.
# To do so, uncomment the below lists, and fill them with the required values
##################################################################################################################
all_targets='fupd-pac0302 fupv-pac0302 '
all_build_types='debug'

# DO NOT REMOVE THIS LINE
source scripts/make_component/gen_makecomponent.sh
##################################################################################################################
# Parameters that may depend on the target can be defined here
# At this stage, TARGET_NAME, NDS_PLATFORM, NDS_VGV_PROJECT and NDS_MW_PROJECT are available:
#
##################################################################################################################
component_settings()
{
	if [ "${NDS_BUILD_ROOT}" == "" ] ; then
		if [ `uname` != "Linux" ]; then
			NDS_BUILD_ROOT="/cygdrive/c/buildroot/${TARGET_NAME}"
		else
			NDS_BUILD_ROOT="`pwd`/buildroot/${TARGET_NAME}"
		fi
	fi

	# If the user didn't explicitely set a build type default, set one here
	# TODO: straighten out NDS_BUILD_TYPE vs NDS_BUILD_TYPE_DEFAULT
	if [[ ! ${EXTRA} == *NDS_OS_BUILD_TYPE* ]] ; then
		EXTRA="${EXTRA} NDS_OS_BUILD_TYPE=\"release_dbg\""
	fi
	if [[ ! ${EXTRA} == *NDS_BUILD_TYPE_DEFAULT* ]] ; then
		EXTRA="${EXTRA} NDS_BUILD_TYPE_DEFAULT=\"debug\""
	fi
	# Process the extra (-e) defines. Each of these is then removed from ${EXTRA}, lest it confuse make at a later point

	# Use python instead of Labrat.
	if [[ ${EXTRA} == *--python* ]] ; then
		PROJECT_DEFINES_MSL="${PROJECT_DEFINES_MSL} MSL_PYTHON"
		PYTHON=1
		echo "Adding Python"
		EXTRA=${EXTRA//--python/}
	fi

	if [[ ${EXTRA} == *--bin-diag* ]] ; then
		PROJECT_DEFINES_MSL="${PROJECT_DEFINES_MSL} MSL_PYTHON"
		BINARY_DIAG=1
		echo "Compiling Binary Diag"
		EXTRA=${EXTRA//--bin-diag/}
        EXTRA="${EXTRA} DIAG_BINARY_MODE=YES DIAG_ENABLE_ALL_LEVELS=YES"
        DIAG_BIN_USE_SSH=0
        `dirname $0`/scripts/diag_binary_mode/copy_diag_binary_tables.sh ssh-check && \
        DIAG_BIN_USE_SSH=1
	fi
	
	# (Attempt to) copy boot files to /tftpboot. Not meaningful for CI. This a heuristic [implemented in postbuild()], and may not work correctly for every platform (but if it doesn't, please update it there!)
	if [[ ${EXTRA} == *--copy-boot* ]]; then
		COPY_BOOT=1
		EXTRA=${EXTRA//--copy-boot/}
	fi

	# Copy the automation files to ${NDS_BUILD_ROOT)/automation
	if [[ {$EXTRA} == *--copy-automation* ]]; then
		COPY_AUTOMATION=1
		EXTRA=${EXTRA//--copy-automation/}
	fi

	# Compile the fragtool
	if [[ ${EXTRA} == *--fragtool* ]]; then
		FRAGTOOL=1
		EXTRA=${EXTRA//--fragtool/}
	fi
		
	# MS's CUnit environment. This will not build Labrat
	if [[ ${EXTRA} == *--ms-cunit* ]]; then
		echo "Building for MS CUnit"
		PROJECT_DEFINES_MSL="${PROJECT_DEFINES_MSL} MS_CUNIT_AUTORUN"
		EXTRA=${EXTRA//--ms-cunit/}
	fi

	# We will get the target-config from DMS's as well, and append to the Fusion_Targets value. This is what's done in DMS's dms_startup.sh
	get_value ${NDS_ROOT}/projects/DMS_xml_files/Targets.ini "target:${TARGET_NAME}" "target-test-config" "DMS_CONFIG_PROFILE"
	CONFIG_PROFILE="${CONFIG_PROFILE} ${DMS_CONFIG_PROFILE} MSL"
	# LABRAT ONLY
	# Labrat needs to know how many STBs there in total (and how how many clients) to properly define the executers.cfg and processes.cfg file.
	# To be compatible with bash 3.1 (mandatory regex quoting), 3.2 (optional regex quoting) and 4.0 (forbidden regex quoting)
	PATTERN="--numClients=([0-9]*)"
	if [[ ${EXTRA} =~ $PATTERN ]]; then
		NUMCLIENTS=${BASH_REMATCH[1]}
		EXTRA=${EXTRA//--numClients=${NUMCLIENTS}/}
		echo "Building for ${NUMCLIENTS} client(s)"
		PATTERN="--client=([0-9]*)"
		if [[ ${EXTRA} =~ $PATTERN ]]; then
			CUR_CLIENT=${BASH_REMATCH[1]}
			EXTRA=${EXTRA//--client=${CUR_CLIENT}/}
			echo "This is client number ${CUR_CLIENT}"
			CONFIG_PROFILE="${CONFIG_PROFILE} MSL_CLIENT_${CUR_CLIENT}"
		fi
	fi

	# Add support for the CPU_MON debug prints. This will also change the run instructions given at the end
	if [[ ${EXTRA} == *--cpumon* ]]; then
		PROJECT_DEFINES_MSL="${PROJECT_DEFINES_MSL} CPU_MON"
		CPU_MON_ARG="cpu_mon"
		EXTRA=${EXTRA//--cpumon/}
	fi

	# LABRAT ONLY
	# This option does not compile any STB processes; only the Labrat GUI and command line executers. Most useful for Win32 or MinGW cross compilation. Generation is not include
	if [[ ${EXTRA} == *--labrat-build-only* ]]; then
		EXTRA=${EXTRA//--labrat-build-only/}
		EXTRA="${EXTRA} LABRAT_SPECIAL=build"
		# Force the platform to STBS_02. We'll still use the regular options, though; we need to make sure we get the proper defines
		NDS_PLATFORM="NDS_INTEL_X86_WIN_STBS_02"
		NDS_PLATFORM_ENDIAN="LittleEndian"
	fi
	# This option does not compile anything; it only generates labrat. Needed if (a) not done and (b) not compiling a full build
	if [[ ${EXTRA} == *--labrat-gen-only* ]]; then
		EXTRA=${EXTRA//--labrat-gen-only/}
		EXTRA="${EXTRA} LABRAT_SPECIAL=gen"
	fi
	if [[ ${EXTRA} == *--labrat-gen-build* ]]; then
		EXTRA=${EXTRA//--labrat-gen-build/}
		EXTRA="${EXTRA} LABRAT_SPECIAL=genbuild"
		# Force the platform to STBS_02. We'll still use the regular options, though; we need to make sure we get the proper defines
		NDS_PLATFORM="NDS_INTEL_X86_WIN_STBS_02"
		NDS_PLATFORM_ENDIAN="LittleEndian"
	fi

	# Which file should be usd as msl_streams.cfg. The actual copy is done during postbuild().
    # If present in the user's home directory, that will be used. If not, ClearCase will be checked
	PATTERN="--cfg_stream=([-0-9A-Za-z_\.]*)"
	if [[ ${EXTRA} =~ $PATTERN ]]; then
		CFG_STREAM=${BASH_REMATCH[1]}
		EXTRA=${EXTRA//--cfg_stream=${CFG_STREAM}}
		if [ -e ${HOME}/${CFG_STREAM} ]; then
			echo "Using ${CFG_STREAM} from your home directory"
			CFG_STREAM="${HOME}/${CFG_STREAM}"
		elif [ -e ${NDS_ROOT}/projects/fusion2_msl/fs/NDS/config.MSL/${CFG_STREAM} ]; then
			echo "Using ${CFG_STREAM} from ClearCase"
			CFG_STREAM="${NDS_ROOT}/projects/fusion2_msl/fs/NDS/config.MSL/${CFG_STREAM}"
		else
			echo "Couldn't find a file named ${CFG_STREAM} to use";
		fi
	fi

	# Which file should be usd as msl_avds.cfg. The actual copy is done during postbuild().
    # If present in the user's home directory, that will be used. If not, ClearCase will be checked
	PATTERN="--cfg_avds=([-0-9A-Za-z_\.]*)"
	if [[ ${EXTRA} =~ $PATTERN ]]; then
		CFG_AVDS=${BASH_REMATCH[1]}
		EXTRA=${EXTRA//--cfg_avds=${CFG_AVDS}}
		if [ -e ${HOME}/${CFG_AVDS} ]; then
			echo "Using ${CFG_AVDS} from your home directory"
			CFG_AVDS="${HOME}/${CFG_AVDS}"
		elif [ -e ${NDS_ROOT}/projects/fusion2_msl/fs/NDS/config.MSL/${CFG_AVDS} ]; then
			echo "Using ${CFG_AVDS} from ClearCase"
			CFG_AVDS="${NDS_ROOT}/projects/fusion2_msl/fs/NDS/config.MSL/${CFG_AVDS}"
		else
			echo "Couldn't find a file named ${CFG_AVDS} to use";
		fi
	fi
	
	# Which file should be usd as diag.cfg. The actual copy is done during postbuild().
    # If present in the user's home directory, that will be used. If not, ClearCase will be checked
	CFG_DIAG="diag.cfg"
	if [ -e ${HOME}/${CFG_DIAG} ]; then
		echo "Using ${CFG_DIAG} from your home directory"
		CFG_DIAG="${HOME}/${CFG_DIAG}"
	else 
		CFG_DIAG=""
	fi

	# Which file should be usd as diagctl.cfg. The actual copy is done during postbuild().
    # If present in the user's home directory, that will be used. If not, ClearCase will be checked
	# When looking in the home directory, only a standalone / gateway STB will take diagctl.cfg; clients will take diagctl_client.cfg or diagctl_client2.cfg
	if [ "${CUR_CLIENT}" == "1" ]; then
		CFG_DIAGCTL="diagctl_client.cfg"
	elif [ "${CUR_CLIENT}" == "2" ]; then
		CFG_DIAGCTL="diagctl_client2.cfg"
	else
		CFG_DIAGCTL="diagctl.cfg"
	fi
	if [ -e ${HOME}/${CFG_DIAGCTL} ]; then
		echo "Using ${CFG_DIAGCTL} from your home directory"
		CFG_DIAGCTL="${HOME}/${CFG_DIAGCTL}"
	else 
		CFG_DIAGCTL="${NDS_ROOT}/projects/fusion2_msl/fs/NDS/config.MSL/diagctl.cfg"
	fi

	# Retrieve the profiling information from DMS, instead of what the makecomponent scripts say.
	# gen_makecomponent.sh calls this CONFIG_PROFILE. We call it CONFIG_PROFILES. Such is life...
	EXTRA="${EXTRA} CONFIG_PROFILES=\"${CONFIG_PROFILE}\""

	# Add Labrat support if neither python nor ms cunit are defined. The default.
	if [[ ${PROJECT_DEFINES_MSL} != *MSL_PYTHON* && ${PROJECT_DEFINES_MSL} != *MS_CUNIT* ]]; then
		PROJECT_DEFINES_MSL="${PROJECT_DEFINES_MSL} WITH_LABRAT"
	fi

	# LABRAT ONLY
	# Where the Labrat config files are
	LABRAT_CONFIG_DIR="LABRAT_CONFIG_DIR:=${NDS_ROOT}/integration/msl/config"
	# Where the Labrat sources are
	LABRAT_DIR="LABRAT_DIR:=${NDS_ROOT}/components/tests/labrat"
	# Which project this is. No MSL tests use this, so we hard code it to Darwin.
	PROJECT_DEF="PROJECT_DEF:=Darwin"

	# Create the processes.cfg and executers.cfg files
	cd ${NDS_ROOT}/integration/msl/config
	./creat_files.sh ${NUMCLIENTS}
	cd -

	# For some reason, the Labrat makefile doesn't have access to NDS_BUILD_ROOT / BUILD_OUTPUT_ROOT. The others are, of course, Labrat only
	PROJECT_DEFINES_MSL_LABRAT="BUILD_OUTPUT_ROOT=${NDS_BUILD_ROOT} LABRAT_NDS_ROOT:=${LABRAT_NDS_ROOT} ${LABRAT_CONFIG_DIR} ${LABRAT_DIR} ${PROJECT_DEF}"

    if [ "$RUN_GCOV" == "yes" ] ; then
		PROJECT_DEFINES_MSL="${PROJECT_DEFINES_MSL} MSL_GCOV_INCLUDED"
	fi

	# Add the local variables we created
	EXTRA="${EXTRA} PROJECT_DEFINES_MSL=\"${PROJECT_DEFINES_MSL} MS_CUNIT\" ${PROJECT_DEFINES_MSL_LABRAT}"

	# If we're only compiling labrat, there's no need for a full build (the normal "install" target does some copying, etc)
	if [[ ${EXTRA} == *LABRAT_SPECIAL* ]]; then
		EXTRA="${EXTRA} MAKECMDGOALS=all"
	fi
 
    # append the TARGET_NAME in capital and replace - with _, so it can be used inside test to define expected results or need behviers
    TARGET_NAME_DEFINE=`echo $TARGET_NAME | tr '[:lower:]' '[:upper:]' | tr '-' '_'`
    EXTRA="${EXTRA} TARGET_NAME=\"${TARGET_NAME_DEFINE}\""
    

}



##################################################################################################################
# If you have a component THAT DOES NOT FOLLOW THE USUAL RULES for LINT or GCOV
# (run Lint on files in src and test subdirectories, run GCOV on files in src subdirectories)
# you can specify your LINT or GCOV string.
#
# PLEASE MAKE SURE THIS IS REALLY NECESSARY FOR YOUR COMPONENT
#
##################################################################################################################

##################################################################################################################
#											LINT DEFINES
##################################################################################################################

##################################################################################################################
#											GCOV DEFINES
##################################################################################################################

##################################################################################################################
# In case the generic text displayed to run your test
# is not convenient, it is possible to override it
# in a display_test function
##################################################################################################################
display_test()
{
	# If we only built labrat, there's no reason to try to run this
	if [[ ${EXTRA} == *LABRAT_SPECIAL* ]]; then
		echo "CI can't check return codes, so we print this. Please ignore it."
		echo " \\/  \\/  \\/  \\/"
		echo "Running the STB"
		echo " /\\  /\\  /\\  /\\"
		echo "Thank you for ignoring this."
		return 0
	fi
	
	UNIFIED_STARTUP_FLAGS=""
	#COGECO_IPCLIENT
	if [[ ${NDS_PLATFORM} == *COGECO_ARRISMP2100* ]]; then 
		UNIFIED_STARTUP_FLAGS="FORMAT_FLASH"
	fi
	#COGECO_GATEWAY
	if [[ ${NDS_PLATFORM} == *COGECO_ARRISMG6325* ]]; then 
		UNIFIED_STARTUP_FLAGS="FORMAT FORMAT_FLASH FOUR_K"
	fi
	# Special case for /mnt/ms, which is accessable is :/ms on NFS from ilstore6. 
	if [[ ${NDS_BUILD_ROOT} == *mnt\/ms* ]]; then
		IP_ADDR=`host ilstore6.il.nds.com | awk '/^[[:alnum:].-]+ has address/ { print $4 ; exit }'`
		NFS_PATH=${NDS_BUILD_ROOT/mnt\/ms/ms}
	else
		IP_ADDR=`/sbin/ifconfig | grep "inet addr" | head -n 1 | cut -d":" -f2 | cut -d" " -f1`
		NFS_PATH=${NDS_BUILD_ROOT}
	fi
	if [[ "$COPY_AUTOMATION" == "1" ]]; then
		echo ""
		echo "Running the test (remember to replace the INI file names and IPs)"
		echo "cd ${NDS_BUILD_ROOT}/automation/scripts"
		echo "./run_test2.sh -p $TARGET_NAME -m ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN} -i <INI_FILE_NAME> -g <GW_IP> [-1 <CL1_IP> [-2 <CL2_IP>]]"
	fi
	echo ""
	echo "Running the STB:"
	echo "mkdir /host"
	echo "umount /dev/sda* > /dev/null 2>&1"
	echo "mount -t nfs -o nolock,rw ${IP_ADDR}:${NFS_PATH}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN} /host"
	echo "/host/scripts/start.sh ${CPU_MON_ARG} ${UNIFIED_STARTUP_FLAGS}"
	echo ""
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
	# If we only built labrat, there's no reason to try to run this
	if [[ ${EXTRA} == *LABRAT_SPECIAL* ]]; then
		return 0
	fi

	# TODO: this must be moved to a normal Fusion component, to be called from LOCAL_COMPONENTS
	if [[ "${FRAGTOOL}" == "1" ]]; then
		mkdir -p ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fragtool
		sh -c "cd ${VOB_ROOT}/FUSIONOS/XTVFS/build; ./fusion_fragmenter_compile.sh ${NDS_PLATFORM} ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fragtool"
	fi

	# Optionally, copy the tftp boot files
	if [[ "${COPY_BOOT}" == "1" ]]; then
		BOOT_SRC=${FUSIONOS_PLATFORM_PATH}/platform_cfg/linux/${NDS_PLATFORM_ENDIAN}/${NDS_OS_BUILD_TYPE}/BootImage/
		BOOT_DEST=/tftpboot/ird-kernels/msl/`whoami`/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/${NDS_OS_BUILD_TYPE}/boot
		mkdir -p ${BOOT_DEST}

		if [ -f ${BOOT_SRC}/bzImage ]; then
			cp -f ${BOOT_SRC}/bzImage ${BOOT_DEST} 
		fi

		if [ -f ${BOOT_SRC}/vmlinuz ]; then
			cp -f ${BOOT_SRC}/vmlinuz ${BOOT_DEST} 
		fi

		echo "Boot files copied to ${BOOT_DEST}"
	fi

	# Create some directories we'll need
	mkdir -p ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/scripts
	mkdir -p ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/lib
	mkdir -p ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/lib
	rm -rf ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/results
	mkdir -p ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/results

	# Copy scripts that are on the STB at /NDS/ to be available at /host as well [DMS-style]
	#cp -fLR ${NDS_ROOT}/projects/fusion2_msl/fs/NDS/scripts/start.sh ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/scripts/
	cp -f ${NDS_ROOT}/projects/fusion2_msl/fs/NDS/dms_startup.sh ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}
	cp -f ${NDS_ROOT}/projects/fusion2_msl/fs/NDS/monitor_core_dumps.sh ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}
	cp -f ${NDS_ROOT}/projects/fusion2_msl/fs/NDS/monitor_core_dumps_msl.sh ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}
	cp -f ${NDS_ROOT}/projects/fusion2_msl/fs/NDS/replace_diag_config_level.sh ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}
	cp -f ${NDS_ROOT}/projects/fusion2_msl/fs/NDS/set_ci_interface.sh ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}
	cp -f ${NDS_ROOT}/projects/fusion2_msl/fs/NDS/set_diag_level.sh ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}
	cp -f ${NDS_ROOT}/projects/fusion2_msl/fs/NDS/set_diag_output.sh ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}
	cp -f ${NDS_ROOT}/projects/fusion2_msl/fs/NDS/set_sgw_region.sh ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}
	cp -f ${NDS_ROOT}/projects/fusion2_msl/fs/NDS/set_stb_id.sh ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}
    if [ "$BINARY_DIAG" = "1" ]; then
        cp -f ${NDS_ROOT}/projects/fusion2_msl/fs/NDS/DiagBinary.sh ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}
	fi
    echo "#!/bin/sh" > ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/scripts/start.sh
	echo "/host/dms_startup.sh $TARGET_NAME NOT_IN_CI_SO_NO_TEST_INI \$@" >> ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/scripts/start.sh
	chmod 755 ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/scripts/start.sh
	
	mkdir ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/CI
	cp -rPf ${NDS_ROOT}/integration/msl/CI/run/* ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/CI
	

	# This is necessary for gcov. Possibly other things as well; in any case, it's mostly harmless(tm)
	chmod a+w ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/ -Rf

#	echo "Removing non-MSL components from ${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config/sysinit.cfg"
#	cd ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config
#	mv sysinit.cfg sysinit.cfg.dms || return 3
#	python ../config.MSL/adapt_sysinit.py sysinit.cfg.dms ../config.MSL/sysinit.cfg.msl-selections ../config.MSL/sysinit.cfg.msl-additions > ../config.MSL/sysinit.cfg || return 3
#	rm sysinit.cfg.dms
#	cd -

	# For some projects (e.g., Arris), these weren't copied because the driver's directory format doesn't match what the fusion2 makefile expects. In DMS, this copy is done manually, so we'll do the same thing here.
	cp -f ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/drivers/fusion_os_cdi_labels.cfg ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config.MSL/
	cp -f ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/drivers/fusion_os_storage_labels.cfg ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config.MSL/

	# Copy the config files set in component_settings(). We didn't check if they exist there.
	if [[ "$COPY_AUTOMATION" != "1" ]]; then
		cp -f ${CFG_STREAM} ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config.MSL/msl_streams.cfg || return 3
	elif [[ "x$CFG_STREAM" != "x" ]]; then
		# This is allowed to fail if we set --copy-automation
		cp -f ${CFG_STREAM} ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config.MSL/msl_streams.cfg
	fi
	 #echo cp -f ${CFG_AVDS} ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config.MSL/msl_avds.cfg #hadar
	 #cp -f ${CFG_AVDS} ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config.MSL/msl_avds.cfg || return 3
	 #echo 	cp -f ${CFG_DIAGCTL} ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config.MSL/diagctl.cfg
	 #cp -f ${CFG_DIAGCTL} ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config.MSL/diagctl.cfg || return 3
	if [[ "x${CFG_DIAG}" != "x" ]]; then
	    echo cp -f ${CFG_DIAG} ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config.MSL/diag.cfg
	    cp -f ${CFG_DIAG} ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config.MSL/diag.cfg || return 3
	fi

	# CI Specific copies
	if [[ "$COPY_AUTOMATION" == "1" ]]; then
		mkdir -p ${NDS_BUILD_ROOT}/automation;
		mkdir -p ${NDS_BUILD_ROOT}/automation/logs/
		# -H will keep all symlinks as symlinks. This is because some of these directories have _internal_ symlinks. If there are _external_ symlinks (e.g., to something above the directory being copied, such as another VOB or ${NDS_ROOT}/components/whatever), this will fail, and -L must be used instead
		# --copy-unsafe-links "This tells rsync to copy the referent of symbolic links that point outside the copied tree." This preserves the internal symlinks, but follows the ClearCase symlink
        cp -rfH ${NDS_ROOT}/integration/msl/automation/mono-32bit ${NDS_BUILD_ROOT}/automation/
        if [[ "$PYTHON" == "1" ]]; then
            rsync -a --copy-unsafe-links ${NDS_ROOT}/integration/msl/automation/IronPython2.7 ${NDS_BUILD_ROOT}/automation/
            rsync -a --copy-unsafe-links ${NDS_ROOT}/integration/msl/automation/cerberus ${NDS_BUILD_ROOT}/automation/
            rsync -a --copy-unsafe-links ${NDS_ROOT}/integration/msl/automation/python2.7_linux ${NDS_BUILD_ROOT}/automation/
        fi
		rsync -a --copy-unsafe-links ${NDS_ROOT}/integration/msl/automation/mono-32bit ${NDS_BUILD_ROOT}/automation/
		rsync -a --copy-unsafe-links ${NDS_ROOT}/integration/msl/automation/scripts ${NDS_BUILD_ROOT}/automation/
		# The suites directory is needed both on the STB and by CI
		rsync -a --copy-unsafe-links ${NDS_ROOT}/integration/msl/CI/suites ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/
		ln -s -f ../${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/suites ${NDS_BUILD_ROOT}/automation/ 
		rsync -a --copy-unsafe-links ${NDS_ROOT}/integration/msl/automation/mscunit/* ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/bin/
		cp ${NDS_ROOT}/projects/DMS_xml_files/Targets.ini  ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/suites/
		cp ${NDS_ROOT}/projects/fusion2/Fusion_Targets.ini ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/suites/
		# Removed since we don't have ATA in CI
		#cp -rfH ${NDS_ROOT}/integration/msl/automation/ata_log_parser ${NDS_BUILD_ROOT}/automation/scripts/
		rsync -a --copy-unsafe-links ${NDS_ROOT}/integration/msl/automation/dropbear-rsync ${NDS_BUILD_ROOT}/automation/
		if [[ "$PYTHON" != "1" ]]; then
			rsync -a --copy-unsafe-links ${NDS_ROOT}/integration/msl/tests ${NDS_BUILD_ROOT}/automation/
		fi
		# Symlinks to vobs/DARWIN_PLATFORM/dms here...
		rsync -a --copy-unsafe-links ${NDS_ROOT}/integration/msl/automation/gdb ${NDS_BUILD_ROOT}/automation/
	fi
    # Binary Diag Copy tables to taloslogs.il.nds.com
    if [ "$BINARY_DIAG" = "1" ]; then
        echo "Now Calling copy_diag_binary_tables.sh"
        CRNT_PATH=`dirname $0`
        $CRNT_PATH/scripts/diag_binary_mode/copy_diag_binary_tables.sh -use_ssh $DIAG_BIN_USE_SSH \
            -bldpath "$NDS_BUILD_ROOT/$NDS_PLATFORM" -project "MSL_$TARGET_NAME"
    fi

	return 0
}
##################################################################################################################
#											EXTRA DEFINES
##################################################################################################################
# Copied from MSM
EXTRA="${EXTRA} NDS_CHECK_DEF:=NO NDS_CAROUSEL:=OTV NDS_PVR=YES CI:=YES NDS_CODE_ORIGIN:=TI NDS_DIAG_MODE=sync"

# Currently, we only enable GCOV for MSM components; we may need to revisit this later if DRM or other components want their own.
GCOV_COMPONENTS="mediastreamer mfs msm metadata fs_fos rasphigh msm_dispatcher xosglue xdebug2diag xi64 msm_shared carange"
for comp in $GCOV_COMPONENTS
do
	GCOV_STRING="$GCOV_STRING NDS_GCOV_$comp=YES"
done
GCOV_STRING="$GCOV_STRING NDS_LNK_GCOV=YES "
echo "GCOV_STRING is $GCOV_STRING"

##################################################################################################################
#											RUNNING MAKE COMMAND
#										!!!!!!!!!!! DO NOT REMOVE THIS LINE !!!!!!!!!!!!!!!!!
##################################################################################################################

# DO NOT REMOVE THIS LINE

run_make
